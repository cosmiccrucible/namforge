/*
 * The SIMD engine for one channel count: everything except the kernel.
 *
 * Derived from TONE3000's nam-a2-engine (MIT, see LICENSE-nam-a2-engine). Included by a2_engines.h
 * inside a namespace, after a2_simd_api.h, with A2_SIMD_CHANNELS set. The system headers, the
 * instruction-set macros (A2_SIMD_SET_*, A2_SIMD_TARGET) and the shared architecture tables
 * (a2_simd_kernel_sizes, a2_simd_dilations_base) are provided by a2_engines.h. No include guard.
 *
 * It picks the instruction sets to build from the compiler's target and
 * includes a2_simd_kernel.h once for each:
 *
 *   AArch64, ARMv7 with NEON   neon
 *   x86-64                     sse2, avx and avx2+fma, chosen at run time from what the
 *                              processor and the operating system support. The AVX/AVX2 kernels
 *                              are built with per-function target attributes (gcc, clang) or
 *                              plain intrinsics (MSVC), so NO arch flag is needed on the host build.
 *   WebAssembly with simd128   wasm simd128
 *   anything else              scalar
 *
 * Build settings (per translation unit, before the first include of NamEngine.h):
 *   NAM_A2_SIMD_SCALAR         build the scalar kernel on any target
 *   NAM_A2_SIMD_X86_LEVEL=n    on x86-64, use nothing above sse2 (0) or avx (1)
 */

/* ---------------------------------------------------------------------------
 * Where each layer's history lives (the architecture tables are in a2_engines.h)
 * ------------------------------------------------------------------------- */

/* The dilation scale is a runtime value (A2_SIMD_MIN_SCALE .. A2_SIMD_MAX_SCALE), held in the instance. */
inline int a2_simd_dil(int l, int scale)
{
    return a2_simd_dilations_base[l] * scale;
}

/* How far back layer l's furthest tap reaches. */
inline int a2_simd_lookback_of(int l, int scale)
{
    return (a2_simd_kernel_sizes[l] - 1) * a2_simd_dil(l, scale);
}

/* v5: MIRRORED (double-written) HISTORY RING. v3/v4 kept a linear history and, when it was full, memmoved the
 * newest `lookback` frames of every plane back to the front: up to ~1 MB in one callback at scale 16.
 * v5 never moves history in bulk. Each plane holds a period of P = lookback + MAX + PAD frames and
 * 2 * P + MAX + PAD physical columns. A block of n frames is written at physical column P + pos
 * (pos in [0, P) is the write position, wrapping mod P) and copied to column pos (n floats per channel, the
 * mirror, a distance P lower). Any frame is therefore present at physical column y and y + P, so the read
 * window [P + pos - lookback, P + pos + n) is always contiguous and in range: the tap loops are plain
 * contiguous loads with no wrap test. A block that crosses P is written whole into the tail columns past 2P.
 * P >= lookback + MAX is what keeps the mirror write [pos, pos + n) and the kernel's up-to-7-frame overshoot
 * away from any frame a later window reads (QC5 checked this exhaustively); the extra PAD in P is spare margin.
 * Extra cost per layer and callback: one n-float memcpy per channel, i.e. O(n * C), independent of lookback.
 * Memory grows by 2 * (MAX + PAD) columns per plane (a few KB per layer) relative to v4.
 * Alternatives considered: amortised incremental copy of a chunk per call (bounded but needs a
 * look-ahead schedule and a larger linear ring, and makes the cost depend on lookback); not chosen.
 * The v4 stagger of ring-shift positions is dropped: with no shifts it has no purpose, and every layer
 * starts at pos = 0. The data the taps read is unchanged, so output is bit-identical to v3/v4. */
inline int a2_simd_period_of(int lookback, int max_frames)
{
    return lookback + max_frames + A2_SIMD_PAD;
}

/* Frames per channel in layer l's history. */
inline int a2_simd_ring_columns_of(int l, int max_frames, int scale)
{
    return 2 * a2_simd_period_of(a2_simd_lookback_of(l, scale), max_frames) + max_frames + A2_SIMD_PAD;
}

/* The head is a dilated convolution too: its 16 taps are `scale` frames apart, so at 48 kHz * scale they
 * span the same time as at 48 kHz. (Before 2026-12-17 the head was not scaled, which changed the tone at
 * scale 2 and above: too bright, a 2x-vs-48k ESR of -4 to -11 dB instead of -22 to -48 dB.) */
inline int a2_simd_head_lookback_of(int scale)
{
    return (A2_SIMD_HEAD_KERNEL - 1) * scale;
}

inline int a2_simd_head_columns_of(int max_frames, int scale)
{
    return 2 * a2_simd_period_of(a2_simd_head_lookback_of(scale), max_frames) + max_frames + A2_SIMD_PAD;
}

/* Floats of history planes (all layers, all channels) at a scale. */
inline size_t a2_simd_ring_floats(int scale)
{
    size_t n = 0;
    for (int l = 0; l < A2_SIMD_LAYERS; l++)
        n += (size_t)A2_SIMD_CHANNELS * (size_t)a2_simd_ring_columns_of(l, A2_SIMD_MAX, scale);
    return n;
}

/* Header of the state block, padded so the float planes start 64-byte aligned. */
#define A2_SIMD_STATE_HEADER ((sizeof(state_t) + 63u) & ~(size_t)63u)

/* Physical column where a block of the history with write position pos and period P goes. */
inline int a2_simd_block_at(int period, int pos)
{
    return period + pos;
}

/* After a block was written at `at`: copy its n frames of every plane one period down (the mirror). */
inline void a2_simd_mirror(float* ring, int channels, int columns, int period, int at, int n)
{
    for (int c = 0; c < channels; c++) {
        float* plane = ring + (size_t)c * (size_t)columns;
        memcpy(plane + at - period, plane + at, (size_t)n * sizeof(float));
    }
}

inline int32_t a2_simd_advance(int32_t pos, int n, int period)
{
    pos += n;
    return pos >= period ? pos - period : pos;
}

/* ---------------------------------------------------------------------------
 * Kernels. A layer has channels * NV_LAYER accumulators, which must fit the
 * instruction set's registers: 32 on AArch64, 16 elsewhere.
 * ------------------------------------------------------------------------- */
#if defined(A2_SIMD_SET_NEON)

#define K_NAME(x) a2_simd_neon_##x
#define K_TARGET
#define VF float32x4_t
#define VL 4
#define V_LOAD(p) vld1q_f32(p)
#define V_STORE(p, v) vst1q_f32(p, v)
#define V_SPLAT(x) vdupq_n_f32(x)
#define V_ADD(a, b) vaddq_f32(a, b)
#define V_MUL(a, b) vmulq_f32(a, b)
#define V_MAX(a, b) vmaxq_f32(a, b)
#if defined(__aarch64__) || defined(_M_ARM64) || defined(__ARM_FEATURE_FMA)
#define V_MADD(c, a, b) vfmaq_f32(c, a, b)
#else
#define V_MADD(c, a, b) vmlaq_f32(c, a, b)
#endif
#if defined(__aarch64__) || defined(_M_ARM64)
/* 4 vectors per tile for 3- and 4-channel models (Eco: 16 accumulators, measured 9-20% faster on Cortex-X4 and
 * Kryo 385, 2026-12-16); 2 for 8 channels (16 accumulators; 4 would need 32, beyond the kernel's limit of 16). */
#define NV_LAYER ((A2_SIMD_CHANNELS == 3 || A2_SIMD_CHANNELS == 4) ? 4 : 2)
#define NV_HEAD 4
#else
#define NV_LAYER (A2_SIMD_CHANNELS == 3 ? 2 : 1)
#define NV_HEAD 2
#endif
#include "a2_simd_kernel.h"
#define A2_SIMD_RUN a2_simd_neon_run
#define A2_SIMD_INSTRUCTION_SET() "neon"

#elif defined(A2_SIMD_SET_X86)

/* v3: frame-vectors per layer tile on x86, a per-channel-count default (tuned in v2.3c:
 * 4 channels -> 2, 3 -> 2, else 1). The override macro is kept for experiments; whatever
 * the value, the kernel's static assert enforces channels * NV <= 16 accumulators. */
#define A2_SIMD_DEFAULT_NV (A2_SIMD_CHANNELS == 4 ? 2 : (A2_SIMD_CHANNELS == 3 ? 2 : 1))
#ifndef A2_SIMD_X86_NV_LAYER
#define A2_SIMD_X86_NV_LAYER A2_SIMD_DEFAULT_NV
#endif

#define K_NAME(x) a2_simd_sse2_##x
#define K_TARGET
#define VF __m128
#define VL 4
#define V_LOAD(p) _mm_loadu_ps(p)
#define V_STORE(p, v) _mm_storeu_ps(p, v)
#define V_SPLAT(x) _mm_set1_ps(x)
#define V_ADD(a, b) _mm_add_ps(a, b)
#define V_MUL(a, b) _mm_mul_ps(a, b)
#define V_MAX(a, b) _mm_max_ps(a, b)
#define V_MADD(c, a, b) _mm_add_ps(c, _mm_mul_ps(a, b))
#define NV_LAYER A2_SIMD_X86_NV_LAYER
#define NV_HEAD 4
#include "a2_simd_kernel.h"

#define K_NAME(x) a2_simd_avx_##x
#define K_TARGET A2_SIMD_TARGET("avx")
#define VF __m256
#define VL 8
#define V_LOAD(p) _mm256_loadu_ps(p)
#define V_STORE(p, v) _mm256_storeu_ps(p, v)
#define V_SPLAT(x) _mm256_set1_ps(x)
#define V_ADD(a, b) _mm256_add_ps(a, b)
#define V_MUL(a, b) _mm256_mul_ps(a, b)
#define V_MAX(a, b) _mm256_max_ps(a, b)
#define V_MADD(c, a, b) _mm256_add_ps(c, _mm256_mul_ps(a, b))
#define NV_LAYER A2_SIMD_X86_NV_LAYER
#define NV_HEAD 4
#include "a2_simd_kernel.h"

#define K_NAME(x) a2_simd_avx2_##x
#define K_TARGET A2_SIMD_TARGET("avx2,fma")
#define VF __m256
#define VL 8
#define V_LOAD(p) _mm256_loadu_ps(p)
#define V_STORE(p, v) _mm256_storeu_ps(p, v)
#define V_SPLAT(x) _mm256_set1_ps(x)
#define V_ADD(a, b) _mm256_add_ps(a, b)
#define V_MUL(a, b) _mm256_mul_ps(a, b)
#define V_MAX(a, b) _mm256_max_ps(a, b)
#define V_MADD(c, a, b) _mm256_fmadd_ps(a, b, c)
#define NV_LAYER A2_SIMD_X86_NV_LAYER
#define NV_HEAD 4
#include "a2_simd_kernel.h"

/* CPUID leaf `leaf`, subleaf 0, as eax, ebx, ecx, edx; and XCR0. */
inline void a2_simd_cpuid(unsigned leaf, unsigned r[4])
{
#if defined(_MSC_VER) && !defined(__clang__)
    __cpuidex((int*)r, (int)leaf, 0);
#else
    __asm__("cpuid" : "=a"(r[0]), "=b"(r[1]), "=c"(r[2]), "=d"(r[3]) : "a"(leaf), "c"(0));
#endif
}

inline unsigned a2_simd_xcr0(void)
{
#if defined(_MSC_VER) && !defined(__clang__)
    return (unsigned)_xgetbv(0);
#else
    unsigned lo, hi;
    __asm__("xgetbv" : "=a"(lo), "=d"(hi) : "c"(0));
    return lo;
#endif
}

/* 0: sse2, 1: avx, 2: avx2 and fma. AVX needs the operating system to save
 * the YMM registers (OSXSAVE, and XCR0 bits 1 and 2) as well as a processor
 * that has them. */
inline int a2_simd_x86_level_detect(void)
{
    unsigned r[4];
    a2_simd_cpuid(0, r);
    const unsigned leaves = r[0];
    a2_simd_cpuid(1, r);
    const unsigned ecx = r[2];
    int found = 0;
    if ((ecx & (1u << 27)) && (a2_simd_xcr0() & 6) == 6 && (ecx & (1u << 28))) {
        found = 1;
        if (leaves >= 7 && (ecx & (1u << 12))) {
            a2_simd_cpuid(7, r);
            if (r[1] & (1u << 5))
                found = 2;
        }
    }
#if defined(NAM_A2_SIMD_X86_LEVEL)
    if (found > NAM_A2_SIMD_X86_LEVEL)
        found = NAM_A2_SIMD_X86_LEVEL;
#endif
    return found;
}
/* A function-local static: initialised once, thread-safe, shared by every translation unit. */
inline int a2_simd_x86_level(void)
{
    static const int level = a2_simd_x86_level_detect();
    return level;
}
#define A2_SIMD_RUN                                                                                                 \
    (a2_simd_x86_level() == 2 ? a2_simd_avx2_run : a2_simd_x86_level() == 1 ? a2_simd_avx_run : a2_simd_sse2_run)
#define A2_SIMD_INSTRUCTION_SET() (a2_simd_x86_level() == 2 ? "avx2+fma" : a2_simd_x86_level() == 1 ? "avx" : "sse2")

#elif defined(A2_SIMD_SET_WASM)

#define K_NAME(x) a2_simd_wasm_##x
#define K_TARGET
#define VF v128_t
#define VL 4
#define V_LOAD(p) wasm_v128_load(p)
#define V_STORE(p, v) wasm_v128_store(p, v)
#define V_SPLAT(x) wasm_f32x4_splat(x)
#define V_ADD(a, b) wasm_f32x4_add(a, b)
#define V_MUL(a, b) wasm_f32x4_mul(a, b)
#define V_MAX(a, b) wasm_f32x4_pmax(a, b)
#define V_MADD(c, a, b) wasm_f32x4_add(c, wasm_f32x4_mul(a, b))
#define NV_LAYER (A2_SIMD_CHANNELS == 4 ? 2 : (A2_SIMD_CHANNELS == 3 ? 2 : 1))
#define NV_HEAD 2
#include "a2_simd_kernel.h"
#define A2_SIMD_RUN a2_simd_wasm_run
#define A2_SIMD_INSTRUCTION_SET() "wasm simd128"

#else

/* One frame per "vector": plain C, which the compiler may vectorise. */
#define K_NAME(x) a2_simd_scalar_##x
#define K_TARGET
#define VF float
#define VL 1
#define V_LOAD(p) (*(p))
#define V_STORE(p, v) (*(p) = (v))
#define V_SPLAT(x) (x)
#define V_ADD(a, b) ((a) + (b))
#define V_MUL(a, b) ((a) * (b))
#define V_MAX(a, b) ((a) > (b) ? (a) : (b))
#define V_MADD(c, a, b) ((c) + (a) * (b))
#define NV_LAYER (A2_SIMD_CHANNELS == 3 ? 4 : 2)
#define NV_HEAD 8
#include "a2_simd_kernel.h"
#define A2_SIMD_RUN a2_simd_scalar_run
#define A2_SIMD_INSTRUCTION_SET() "scalar"

#endif

/* ---------------------------------------------------------------------------
 * The API
 * ------------------------------------------------------------------------- */
inline const char* instruction_set(void)
{
    return A2_SIMD_INSTRUCTION_SET();
}

inline void reset(inst_t * inst)
{
    state_t* s = inst->state;
    memset(inst->rings, 0, a2_simd_ring_floats(inst->scale) * sizeof(float));
    memset(inst->head_ring, 0, (size_t)A2_SIMD_CHANNELS * (size_t)inst->head_columns * sizeof(float));
    for (int l = 0; l < A2_SIMD_LAYERS; l++)
        s->write_pos[l] = 0;
    s->head_write_pos = 0;
    memset(inst->input, 0, sizeof(inst->input));
    memset(inst->output, 0, sizeof(inst->output));
}

inline size_t state_bytes(int scale)
{
    if (scale < A2_SIMD_MIN_SCALE || scale > A2_SIMD_MAX_SCALE)
        return 0;
    return A2_SIMD_STATE_HEADER +
           (a2_simd_ring_floats(scale) + (size_t)A2_SIMD_CHANNELS * (size_t)a2_simd_head_columns_of(A2_SIMD_MAX, scale)) *
               sizeof(float);
}

inline int init(inst_t * inst, const weights_t * weights, void* state,
                        size_t avail_bytes, int scale)
{
    const size_t need = state_bytes(scale);
    if (need == 0 || state == NULL || avail_bytes < need || ((uintptr_t)state & 15u) != 0)
        return -1;
    state_t* s = (state_t*)state;
    float* base = (float*)((char*)state + A2_SIMD_STATE_HEADER);
    inst->weights = weights;
    inst->state = s;
    inst->scale = scale;
    s->scale = scale;
    size_t off = 0;
    for (int l = 0; l < A2_SIMD_LAYERS; l++) {
        inst->lookback[l] = a2_simd_lookback_of(l, scale);
        inst->ring_columns[l] = a2_simd_ring_columns_of(l, A2_SIMD_MAX, scale);
        inst->ring_offset[l] = off;
        off += (size_t)A2_SIMD_CHANNELS * (size_t)inst->ring_columns[l];
    }
    inst->rings = base;
    inst->head_ring = base + off;
    inst->head_lookback = a2_simd_head_lookback_of(scale);
    inst->head_columns = a2_simd_head_columns_of(A2_SIMD_MAX, scale);
    inst->run = A2_SIMD_RUN;
    reset(inst);
    return 0;
}

inline void set_weights(inst_t * inst, const weights_t * weights)
{
    inst->weights = weights;
}

inline void process(inst_t * inst, const float* const* input, float* const* output, int num_frames)
{
    inst->run(inst, input[0], output[0], num_frames);
}

/* A constant input leaves every history constant in time, one value per
 * channel, so the state it settles to is found by taking one frame through
 * the layers and writing each layer's input across its history. */
inline float prewarm_constant(inst_t * inst, float x)
{
    enum { C = A2_SIMD_CHANNELS };
    const weights_t* w = inst->weights;
    state_t* s = inst->state;
    float h[C], head[C];
    for (int c = 0; c < C; c++) {
        h[c] = w->rechannel[c] * x + w->rechannel_bias[c];
        head[c] = 0.0f;
    }

    float* ring = inst->rings;
    const float* conv = w->conv;
    for (int l = 0; l < A2_SIMD_LAYERS; l++) {
        const int K = a2_simd_kernel_sizes[l];
        const int lookback = inst->lookback[l];
        const int stride = inst->ring_columns[l];
        const int period = a2_simd_period_of(lookback, A2_SIMD_MAX);
        const int at = a2_simd_block_at(period, 0);
        assert(at >= lookback && at + A2_SIMD_MAX + A2_SIMD_PAD <= stride);
        /* the first block reads [at - lookback, at + n + PAD), written frames come from here */
        for (int c = 0; c < C; c++)
            for (int f = at - lookback; f < at; f++)
                ring[(size_t)c * (size_t)stride + f] = h[c];
        s->write_pos[l] = 0;

        float a[C];
        for (int i = 0; i < C; i++)
            a[i] = w->conv_bias[l * C + i];
        for (int k = 0; k < K; k++)
            for (int j = 0; j < C; j++)
                for (int i = 0; i < C; i++)
                    a[i] += h[j] * conv[(k * C + j) * C + i];
        for (int i = 0; i < C; i++) {
            a[i] += x * w->mixin[l * C + i];
            a[i] = a[i] > 0.01f * a[i] ? a[i] : 0.01f * a[i];
            head[i] += a[i];
        }
        for (int i = 0; i < C; i++) {
            float r = w->layer1x1_bias[l * C + i];
            for (int j = 0; j < C; j++)
                r += a[j] * w->layer1x1[(l * C + j) * C + i];
            h[i] += r;
        }
        conv += (size_t)K * C * C;
        ring += (size_t)C * (size_t)stride;
    }

    {
        const int hat = a2_simd_block_at(a2_simd_period_of(inst->head_lookback, A2_SIMD_MAX), 0);
        for (int c = 0; c < C; c++)
            for (int f = hat - inst->head_lookback; f < hat; f++)
                inst->head_ring[(size_t)c * (size_t)inst->head_columns + f] = head[c];
    }
    s->head_write_pos = 0;

    float y = w->head_bias;
    for (int k = 0; k < A2_SIMD_HEAD_KERNEL; k++)
        for (int j = 0; j < C; j++)
            y += head[j] * w->head[k * C + j];
    return y * w->head_scale;
}

inline void prewarm(inst_t * inst)
{
    (void)prewarm_constant(inst, 0.0f);
}

/* ---------------------------------------------------------------------------
 * Parametric models
 * ------------------------------------------------------------------------- */
inline int load_weights_param(weights_t * dst, param_t * prm,
                                      const float* weights, int num_weights, int ic)
{
    enum { C = A2_SIMD_CHANNELS, NP = A2_SIMD_MAX_PARAMS };
    if (ic < 1 || ic - 1 > NP)
        return -1;
    const int np = ic - 1;
    const int count = C * ic + A2_SIMD_CONV_TAPS * C * C + A2_SIMD_LAYERS * (C + C * ic + C * C + C) +
                      A2_SIMD_HEAD_KERNEL * C + 2;
    if (num_weights != count)
        return -1;
    const float* w = weights;
    float rp[C][NP];
    for (int o = 0; o < C; o++)
        for (int i = 0; i < ic; i++) {
            const float v = *w++;
            if (i == 0)
                dst->rechannel[o] = v;
            else
                rp[o][i - 1] = v;
        }
    memset(prm, 0, sizeof(*prm));
    memset(dst->rechannel_bias, 0, sizeof(dst->rechannel_bias));
    prm->num_params = np;
    for (int o = 0; o < C; o++)
        for (int p = 0; p < np; p++)
            prm->rech[o][p] = rp[o][p];
    float* conv = dst->conv;
    for (int l = 0; l < A2_SIMD_LAYERS; l++) {
        const int K = a2_simd_kernel_sizes[l];
        for (int i = 0; i < C; i++)
            for (int j = 0; j < C; j++) {
                for (int k = 0; k < K; k++)
                    conv[(k * C + j) * C + i] = *w++;
            }
        conv += K * C * C;
        for (int i = 0; i < C; i++)
            dst->conv_bias[l * C + i] = prm->base_bias[l * C + i] = *w++;
        for (int i = 0; i < C; i++)
            for (int q = 0; q < ic; q++) {
                const float v = *w++;
                if (q == 0)
                    dst->mixin[l * C + i] = v;
                else
                    prm->gain[l * C + i][q - 1] = v;
            }
        for (int i = 0; i < C; i++)
            for (int j = 0; j < C; j++)
                dst->layer1x1[(l * C + j) * C + i] = *w++;
        for (int i = 0; i < C; i++)
            dst->layer1x1_bias[l * C + i] = *w++;
    }
    for (int j = 0; j < C; j++)
        for (int k = 0; k < A2_SIMD_HEAD_KERNEL; k++)
            dst->head[k * C + j] = *w++;
    dst->head_bias = *w++;
    dst->head_scale = *w++;
    return 0;
}

inline void apply_params(weights_t * dst, const param_t * prm,
                                 const float* cond)
{
    const int np = prm->num_params;
    for (int c = 0; c < A2_SIMD_CHANNELS; c++) {
        float b = 0.0f;
        for (int p = 0; p < np; p++)
            b += prm->rech[c][p] * cond[p];
        dst->rechannel_bias[c] = b;
    }
    for (int i = 0; i < A2_SIMD_LAYERS * A2_SIMD_CHANNELS; i++) {
        float a = prm->base_bias[i];
        for (int p = 0; p < np; p++)
            a += prm->gain[i][p] * cond[p];
        dst->conv_bias[i] = a;
    }
}

#pragma once
/*
 * Header-only SIMD engine for the NAM A2 architecture (23 layers, head kernel 16, LeakyReLU), 4- and
 * 8-channel variants, with runtime CPU dispatch.
 *
 * Derived from TONE3000's nam-a2-engine (MIT, see ../LICENSE-nam-a2-engine). NAM Forge changes:
 * parametric inputs, a runtime dilation scale 1..16, mirrored history rings, a NEON tile for 3/4
 * channels, C++ header-only packaging.
 *
 * Packaging rules (so a host needs only to include this file, with no arch flags and no .c file):
 *   - Everything is `inline` in a versioned inline namespace whose name carries the build configuration
 *     (namforge::nam_engine_v2_<level>_<arch>_<hooks>::a2::c4 / c8): any number of translation units, nodes or
 *     includes in one binary link without clashes, and TUs built with different switches never merge. MSVC
 *     additionally rejects such a mix at link time (detect_mismatch, LNK2038).
 *   - x86-64: the SSE2, AVX and AVX2+FMA kernels are always compiled (gcc/clang: per-function
 *     __attribute__((target)); MSVC: plain intrinsics) and one is picked at run time with CPUID/XGETBV.
 *     Nothing is gated on __AVX2__, so a host built with default flags still reaches AVX2.
 *   - arm64 / ARMv7 with NEON: the NEON kernel. wasm simd128: the wasm kernel. Anything else: scalar.
 *   - Build settings (define identically in every translation unit of one binary):
 *       NAM_A2_SIMD_SCALAR        scalar kernel on any target
 *       NAM_A2_SIMD_X86_LEVEL=n   on x86-64 use nothing above SSE2 (0) or AVX (1)
 *
 * Besides the public names of the namespace and the NAM_A2_* build switches, the NAMFORGE_CFG_* and
 * NAMFORGE_ENGINE_NS* macros stay defined on purpose (NamEngine.h and the namespace closers use them);
 * every other helper macro (A2_SIMD_*, A2_ENGINE_TRAITS) is undefined again at the end.
 */

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Build configuration, folded into the inline namespace name so that translation units compiled with different
 * switches (forced SSE2 / AVX / scalar level, arch flags, test hooks) get DIFFERENT symbols and never merge
 * inline functions of different meaning. On MSVC the same facts are also recorded with detect_mismatch, so
 * mixing them in one binary is a link error (LNK2038) instead of a silent wrong-ISA kernel. */
#if defined(NAM_A2_SIMD_SCALAR)
#define NAMFORGE_CFG_LEVEL scalar
#define NAMFORGE_CFG_LEVEL_STR "scalar"
#elif defined(NAM_A2_SIMD_X86_LEVEL)
#if NAM_A2_SIMD_X86_LEVEL == 0
#define NAMFORGE_CFG_LEVEL x86L0
#define NAMFORGE_CFG_LEVEL_STR "x86L0"
#else
#define NAMFORGE_CFG_LEVEL x86L1
#define NAMFORGE_CFG_LEVEL_STR "x86L1"
#endif
#else
#define NAMFORGE_CFG_LEVEL auto
#define NAMFORGE_CFG_LEVEL_STR "auto"
#endif
#if defined(__AVX2__)
#define NAMFORGE_CFG_ARCH avx2
#define NAMFORGE_CFG_ARCH_STR "avx2"
#elif defined(__AVX__)
#define NAMFORGE_CFG_ARCH avx
#define NAMFORGE_CFG_ARCH_STR "avx"
#else
#define NAMFORGE_CFG_ARCH noavx
#define NAMFORGE_CFG_ARCH_STR "noavx"
#endif
#if defined(NAMFORGE_ENGINE_TEST_HOOKS)
#define NAMFORGE_CFG_HOOKS hooks
#define NAMFORGE_CFG_HOOKS_STR "hooks"
#else
#define NAMFORGE_CFG_HOOKS nohooks
#define NAMFORGE_CFG_HOOKS_STR "nohooks"
#endif
#define NAMFORGE_ENGINE_NS_CAT2(l, a, h) nam_engine_v2_##l##_##a##_##h
#define NAMFORGE_ENGINE_NS_CAT(l, a, h) NAMFORGE_ENGINE_NS_CAT2(l, a, h)
#define NAMFORGE_ENGINE_NS NAMFORGE_ENGINE_NS_CAT(NAMFORGE_CFG_LEVEL, NAMFORGE_CFG_ARCH, NAMFORGE_CFG_HOOKS)
#if defined(_MSC_VER)
#pragma detect_mismatch("namforge_engine_simd_level", NAMFORGE_CFG_LEVEL_STR)
#pragma detect_mismatch("namforge_engine_arch", NAMFORGE_CFG_ARCH_STR)
#pragma detect_mismatch("namforge_engine_test_hooks", NAMFORGE_CFG_HOOKS_STR)
#endif

/* The instruction-set family to build. */
#if defined(NAM_A2_SIMD_SCALAR)
#define A2_SIMD_SET_SCALAR
#elif defined(__aarch64__) || defined(_M_ARM64) || (defined(__arm__) && defined(__ARM_NEON))
#define A2_SIMD_SET_NEON
#include <arm_neon.h>
#elif defined(__x86_64__) || defined(_M_X64)
#define A2_SIMD_SET_X86
#include <immintrin.h>
#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#define A2_SIMD_TARGET(x)
#else
#define A2_SIMD_TARGET(x) __attribute__((target(x)))
#endif
#elif defined(__wasm_simd128__)
#define A2_SIMD_SET_WASM
#include <wasm_simd128.h>
#else
#define A2_SIMD_SET_SCALAR
#endif

namespace namforge {
inline namespace NAMFORGE_ENGINE_NS {
namespace a2 {

/* The A2 architecture: kernel size and base dilation of each of the 23 layers. */
inline constexpr int a2_simd_kernel_sizes[23] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 15, 15, 6, 6, 6, 6, 6, 6, 6};
inline constexpr int a2_simd_dilations_base[23] = {1,   3,   7,  17, 41, 101, 239, 1,  3,  7,   17, 41,
                                                   101, 239, 1,  13, 1,  3,   7,   17, 41, 101, 239};

constexpr int kLayers = 23;
constexpr int kHeadKernel = 16;
constexpr int kMinScale = 1;
constexpr int kMaxScale = 16;
constexpr int kMaxKnobs = 7;   /* A2_SIMD_MAX_PARAMS */
constexpr int kEngineBlock = 64; /* A2_SIMD_MAX: the largest block one engine call takes */

namespace c4 {
#define A2_SIMD_CHANNELS 4
#include "a2_simd_api.h"
#include "a2_simd_engine.h"
#undef A2_SIMD_CHANNELS
} // namespace c4

namespace c8 {
#define A2_SIMD_CHANNELS 8
#include "a2_simd_api.h"
#include "a2_simd_engine.h"
#undef A2_SIMD_CHANNELS
} // namespace c8

/* Channel count -> engine, so that wrappers can be templates (a namespace is not a template argument). */
template <int C>
struct Engine;
#define A2_ENGINE_TRAITS(CH, NSN)                                                                                   \
    template <>                                                                                                     \
    struct Engine<CH>                                                                                               \
    {                                                                                                               \
        using weights_t = NSN::weights_t;                                                                           \
        using param_t = NSN::param_t;                                                                               \
        using inst_t = NSN::inst_t;                                                                                 \
        static size_t state_bytes(int scale) { return NSN::state_bytes(scale); }                                    \
        static int init(inst_t* i, const weights_t* w, void* st, size_t n, int scale) { return NSN::init(i, w, st, n, scale); } \
        static void reset(inst_t* i) { NSN::reset(i); }                                                             \
        static float prewarm_constant(inst_t* i, float x) { return NSN::prewarm_constant(i, x); }                   \
        static void process(inst_t* i, const float* const* in, float* const* out, int n) { NSN::process(i, in, out, n); } \
        static int load_weights_param(weights_t* d, param_t* p, const float* w, int n, int ic)                      \
        {                                                                                                           \
            return NSN::load_weights_param(d, p, w, n, ic);                                                         \
        }                                                                                                           \
        static void apply_params(weights_t* d, const param_t* p, const float* cond) { NSN::apply_params(d, p, cond); } \
        static const char* instruction_set() { return NSN::instruction_set(); }                                     \
    }
A2_ENGINE_TRAITS(4, c4);
A2_ENGINE_TRAITS(8, c8);
#undef A2_ENGINE_TRAITS

} // namespace a2
} // namespace NAMFORGE_ENGINE_NS
} // namespace namforge

#undef A2_SIMD_SET_SCALAR
#undef A2_SIMD_SET_NEON
#undef A2_SIMD_SET_X86
#undef A2_SIMD_SET_WASM
#undef A2_SIMD_TARGET
#undef A2_SIMD_LAYERS
#undef A2_SIMD_HEAD_KERNEL
#undef A2_SIMD_CONV_TAPS
#undef A2_SIMD_MIN_SCALE
#undef A2_SIMD_MAX_SCALE
#undef A2_SIMD_MAX
#undef A2_SIMD_PAD
#undef A2_SIMD_MAX_PARAMS
#undef A2_SIMD_STATE_HEADER
#undef A2_SIMD_RUN
#undef A2_SIMD_INSTRUCTION_SET
#undef A2_SIMD_DEFAULT_NV
#undef A2_SIMD_X86_NV_LAYER

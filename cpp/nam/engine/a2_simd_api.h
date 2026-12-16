/*
 * The types and functions of one SIMD engine, for one channel count.
 *
 * Derived from TONE3000's nam-a2-engine (MIT, see LICENSE-nam-a2-engine), modified for NAM Forge:
 * parametric models (knob inputs), a runtime dilation scale, mirrored history rings, NEON/AVX tiles.
 * Compiled as C++ and header-only: a2_engines.h includes this file inside a namespace once per channel
 * count, after defining
 *
 *   A2_SIMD_CHANNELS   4 or 8
 *
 * Every function is `inline` (external linkage, merged by the linker), so any number of translation
 * units may include it. This file has no include guard on purpose; do not include it directly.
 */

/* Geometry macros are (re)defined by a2_engines.h and removed again at its end. */
#define A2_SIMD_LAYERS 23
#define A2_SIMD_HEAD_KERNEL 16
#define A2_SIMD_CONV_TAPS 156     /* kernel sizes, summed over the layers */
#define A2_SIMD_MIN_SCALE 1
#define A2_SIMD_MAX_SCALE 16      /* every layer dilation is multiplied by the scale; the head is not */
/* The largest num_frames process accepts. */
#define A2_SIMD_MAX 64
/* The kernels work in whole vectors of up to 8 frames, so a block may be
 * read and written up to 7 frames past its end. Every buffer has this much
 * room after the largest block. */
#define A2_SIMD_PAD 8
#define A2_SIMD_MAX_PARAMS 7

enum {
    /* mirrored ring, period P = lookback + MAX + PAD, columns = 2 * P + MAX + PAD (see a2_simd_engine.h) */
    head_columns = 2 * ((A2_SIMD_HEAD_KERNEL - 1) + A2_SIMD_MAX + A2_SIMD_PAD) + A2_SIMD_MAX + A2_SIMD_PAD
};

/* A capture, laid out for the kernels. Read-only while processing. Parametric: apply_params writes
 * conv_bias and rechannel_bias, so instances must NOT share a weights struct; one per instance. */
struct weights_t
{
    float rechannel[A2_SIMD_CHANNELS];
    float rechannel_bias[A2_SIMD_CHANNELS]; /* sum_p rechannel[c][p+1]*cond[p]; added in the ring write */
    float conv[A2_SIMD_CONV_TAPS * A2_SIMD_CHANNELS * A2_SIMD_CHANNELS]; /* per layer: [tap][in][out] */
    float conv_bias[A2_SIMD_LAYERS * A2_SIMD_CHANNELS];
    float mixin[A2_SIMD_LAYERS * A2_SIMD_CHANNELS];
    float layer1x1[A2_SIMD_LAYERS * A2_SIMD_CHANNELS * A2_SIMD_CHANNELS]; /* per layer: [in][out] */
    float layer1x1_bias[A2_SIMD_LAYERS * A2_SIMD_CHANNELS];
    float head[A2_SIMD_HEAD_KERNEL * A2_SIMD_CHANNELS]; /* [tap][in] */
    float head_bias;
    float head_scale;
};

/* The signal state of one running engine: a caller-provided block of memory of state_bytes(scale)
 * bytes (the engine never allocates). It starts with this header (padded to 64 bytes); each layer's
 * input history and the head's history follow, one plane per channel, their sizes depending on the
 * scale. The block should be 64-byte aligned (16 is the minimum accepted). The caller keeps it alive
 * and unshared for as long as the instance uses it. */
struct state_t
{
    int32_t write_pos[A2_SIMD_LAYERS];
    int32_t head_write_pos;
    int32_t scale;
};

/* Parametric support (exact). The model's parameter inputs (cond[1..IC-1], constant within a block)
 * enter only as per-channel constants:
 *   - through the rechannel: an offset rechannel_bias[c] added to the residual stream when the first
 *     ring is written (and in prewarm), exactly as the reference carries it, so a parameter jump has
 *     the reference's transient;
 *   - through each layer's mixin, folded into that layer's conv bias (instantaneous):
 *       bias[l][o] = base[l][o] + sum_p cond[p] * gain[l][o][p],  gain = mixin[o][p+1]. */
struct param_t
{
    int num_params;
    float base_bias[A2_SIMD_LAYERS * A2_SIMD_CHANNELS];
    float gain[A2_SIMD_LAYERS * A2_SIMD_CHANNELS][A2_SIMD_MAX_PARAMS];
    float rech[A2_SIMD_CHANNELS][A2_SIMD_MAX_PARAMS]; /* rechannel[c][p+1] */
};

/* One running engine. Fields are private. */
struct inst_t
{
    float input[A2_SIMD_MAX + A2_SIMD_PAD];
    float output[A2_SIMD_MAX + A2_SIMD_PAD];
    const weights_t* weights;
    state_t* state;
    /* layout derived from the scale at init (private) */
    int scale;
    int ring_columns[A2_SIMD_LAYERS];  /* frames per channel plane in layer l's history */
    int lookback[A2_SIMD_LAYERS];      /* (K - 1) * dilation * scale, layer l */
    size_t ring_offset[A2_SIMD_LAYERS]; /* floats from `rings` to layer l's first plane */
    float* rings;
    float* head_ring;
    void (*run)(inst_t* inst, const float* in, float* out, int num_frames);
};

/* Bytes of state memory an instance needs for a dilation scale (every layer's dilation is multiplied
 * by it). Returns 0 if scale is outside A2_SIMD_MIN_SCALE .. A2_SIMD_MAX_SCALE. */
inline size_t state_bytes(int scale);

/* Bind an instance to a capture and a caller-provided state memory block of avail_bytes >=
 * state_bytes(scale) bytes, set the dilation scale, and reset. Returns 0, or -1 (instance untouched)
 * for a scale out of range, a null or misaligned (not 16-byte) state, or a too small block. Never
 * allocates. */
inline int init(inst_t* inst, const weights_t* weights, void* state, size_t avail_bytes, int scale);

/* Switch the capture an instance uses; call reset and prewarm afterwards. */
inline void set_weights(inst_t* inst, const weights_t* weights);

/* Clear the instance's signal state. */
inline void reset(inst_t* inst);

/* Put the instance in the state that silence settles it to, so that output starts without a
 * transient. Call after init and after set_weights. It replaces the whole signal state, in about the
 * time of one frame, and must not run at the same time as process. */
inline void prewarm(inst_t* inst);

/* The same for an input held at x. Returns the output the model settles to for that input. */
inline float prewarm_constant(inst_t* inst, float x);

/* Process num_frames of audio, 1 <= num_frames <= A2_SIMD_MAX. Real-time safe. input[0] and output[0]
 * may be the same buffer. */
inline void process(inst_t* inst, const float* const* input, float* const* output, int num_frames);

/* Weight stream of a model with ic input channels (audio + ic-1 params), NeuralAmpModelerCore order,
 * as a .nam file holds it. Fills dst (audio path) and prm (bias gains). Returns 0 or -1 (wrong weight
 * count or ic), with dst untouched on a wrong count. */
inline int load_weights_param(weights_t* dst, param_t* prm, const float* weights, int num_weights, int ic);

/* Set conv_bias and rechannel_bias for normalised params cond[0..num_params-1]. Not safe against a
 * concurrent process on the same weights (call between blocks, same thread). */
inline void apply_params(weights_t* dst, const param_t* prm, const float* cond);

/* The instruction set this build runs on this machine: "neon", "avx2+fma", "avx", "sse2",
 * "wasm simd128" or "scalar". */
inline const char* instruction_set(void);

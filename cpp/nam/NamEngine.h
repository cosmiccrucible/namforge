#pragma once
/*
 * NamEngine.h - the NAM Forge inference engine, header only. Include this file and nothing else.
 *
 *   #include "nam/NamEngine.h"
 *   namforge::NamEngine eng;
 *   eng.load(fullDesc, &ecoDesc);     // or eng.load(desc);  before prepare, may allocate
 *   eng.prepare(sampleRate, maxBlock, dilationScale);
 *   eng.setModelParam(0, v);          // any thread
 *   eng.process(in, out, n);          // audio thread; in == out is allowed; n may exceed maxBlock
 *
 * It replaces namforge::NamA2DualCore with the same call surface (see "Differences from NamA2DualCore"
 * below) and adds the parametric engine prototype's features: CPU-tier dispatch and Full lock, knob
 * groups, NaN drop, click-free Full/Eco switch.
 *
 * Backend, chosen per model at load():
 *   - the A2 SIMD engine (engine/a2_engines.h) when every given ModelDesc fits it: 23 layers, head kernel
 *     16, LeakyReLU slope 0.01, 4 or 8 channels, the A2 kernel-size and dilation pattern,
 *     input_channels 1..8 (0..7 knobs). Static models (input_channels 1, no knobs) run here too.
 *   - otherwise the old NamA2Core (through NamA2DualCore, which for a model without Eco is NamA2Core):
 *     e.g. Peavey R5P5 static (8 layers, tanh, head kernel 1). Bit-identical to NamA2Core.
 *   usesA2Engine() tells which one is in use.
 *
 * Header-only packaging: see engine/a2_engines.h. All code is inline in a versioned inline namespace
 * that also encodes the SIMD-level / arch / test-hook switches (see engine/a2_engines.h), so several nodes
 * or translation units including this file link cleanly.
 *
 * Threading: setModelParam / setModelParams / setQualityMode / setFadeMs and the queries may be called
 * from any thread. prepare / reset / process / destruction must be on one (audio) thread, never
 * concurrently. process() never allocates, locks or waits.
 *
 * Differences from NamA2DualCore a host may notice:
 *   - qualityMode() reports the engine being heard (0 Eco, 1 Standard/Full). While Full is locked by the
 *     CPU tier it stays 0 although setQualityMode(1) was called; during a switch it is the outgoing engine
 *     until the fade completes (about 0.15 s later). NamA2DualCore's qualityMode() also reported its
 *     current_ field, which only changes when its fade ends (20 ms), so the real difference is the delay,
 *     0.15 s against 20 ms, plus the CPU-tier lock.
 *   - A quality change is click-free but not instant: both engines run for one receptive field plus the
 *     20 ms fade (about 0.15 s at any rate) before the new one is heard. The old class switched within
 *     20 ms but reset the incoming engine (an audible discontinuity).
 *   - The fade is 20 ms of the engine rate (48 kHz * dilationScale), not of the host sampleRate argument.
 *   - Default quality is Standard/Full (as before), but Full is refused where the CPU tier cannot carry
 *     it (SSE2 above scale 1, scalar, wasm; NEON above scale 2). fullLocked() says so.
 *   - A quality requested before the first block after prepare()/reset() is taken directly (no warm-up
 *     and no fade); load() restores the Standard default.
 *   - Without an Eco model the engine is Full only; a CPU-tier lock cannot fall back to Eco, so Full runs
 *     anyway (fullLocked() is false then).
 *   - Knob values: NaN is dropped (the old clamp let it through); setModelParams writes a group that
 *     process() applies whole.
 *   - prepare() returns bool; dilationScale below 1 is treated as 1, above 16 fails the A2 backend
 *     (prepare returns false and process() outputs zeros). load() returns bool.
 *   - Latency is 0 samples, as before.
 *   - NamEngine is movable but not copyable.
 *   - Memory is about twice the old core's: a Full + Eco pair holds 0.86 / 2.68 / 9.97 MB of state at dilation
 *     scale 1 / 4 / 16 against 0.30 / 1.22 / 4.86 MB (the weights are copied into the engine as well).
 *   - dilationScale above 16 gives silence on the A2 backend (prepare() returns false): hosts should log it.
 *
 * The A2 engine is derived from TONE3000's nam-a2-engine (MIT, see LICENSE-nam-a2-engine).
 */

#include "../NamA2Core.h"
#include "../NamA2DualCore.h"
#include "engine/a2_engines.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <thread>

namespace namforge {
inline namespace NAMFORGE_ENGINE_NS {

// ---------------------------------------------------------------------------------------------------------
// CPU tier policy. The tier comes from the engine's runtime dispatch, so it is the tier the kernels
// actually run at, including forced builds (NAM_A2_SIMD_X86_LEVEL / NAM_A2_SIMD_SCALAR).
enum class CpuTier { Scalar, Sse2, Avx, Avx2Fma, Neon, Wasm };

inline CpuTier detectCpuTier()
{
  const char* s = a2::Engine<4>::instruction_set(); // the 4ch engine exists in every build
  if (std::strcmp(s, "avx2+fma") == 0) return CpuTier::Avx2Fma;
  if (std::strcmp(s, "avx") == 0) return CpuTier::Avx;
  if (std::strcmp(s, "sse2") == 0) return CpuTier::Sse2;
  if (std::strcmp(s, "neon") == 0) return CpuTier::Neon;
  if (std::strcmp(s, "wasm simd128") == 0) return CpuTier::Wasm;
  return CpuTier::Scalar; // "scalar" and anything unknown
}

inline const char* cpuTierName(CpuTier t)
{
  switch (t)
  {
    case CpuTier::Scalar: return "scalar";
    case CpuTier::Sse2: return "sse2";
    case CpuTier::Avx: return "avx";
    case CpuTier::Avx2Fma: return "avx2+fma";
    case CpuTier::Neon: return "neon";
    case CpuTier::Wasm: return "wasm simd128";
  }
  return "scalar";
}

// THE rule: the largest dilation scale at which each tier may run the Full model (0 = never). One table,
// one-line change per tier. The scale is the model rate over 48 kHz including oversampling, so scale 1
// means the model runs at 44.1 or 48 kHz. Owner decisions 2026-12-16: AVX2+FMA and AVX at every scale
// (AVX measured within ~15% of AVX2); SSE2 only up to 48 kHz (Kraken Standard about 3.5% of a core there,
// 15% at scale 4, 31% at 8); plain C never; NEON up to 96 kHz (scale 2: Kraken Full 3.3% of a Cortex-X4,
// 17.6% of a Snapdragon 845 big core). wasm is untested, so it stays locked until measured.
inline constexpr int kFullMaxScaleByTier[] = {
  /* Scalar  */ 0,
  /* Sse2    */ 1,
  /* Avx     */ 16,
  /* Avx2Fma */ 16,
  /* Neon    */ 2,
  /* Wasm    */ 0,
};
constexpr bool fullQualityAllowed(CpuTier t, int scale)
{
  return scale >= 1 && scale <= kFullMaxScaleByTier[static_cast<int>(t)];
}

enum class Quality { Full, Eco };
enum class SwitchState { Steady, Warming, Fading };

namespace detail {

constexpr int kMaxParams = a2::kMaxKnobs; // == NamA2Core::kMaxParams

// Does a descriptor fit the A2 engine? Returns nullptr when it does, else the reason (for tests/logs).
inline const char* a2Mismatch(const ModelDesc& d)
{
  if (d.num_layers != a2::kLayers) return "num_layers != 23";
  if (d.channels != 4 && d.channels != 8) return "channels not 4 or 8";
  if (d.head_kernel != a2::kHeadKernel) return "head_kernel != 16";
  if (d.activation != 0) return "activation is not LeakyReLU";
  if (!(d.leaky_slope == 0.01f)) return "leaky_slope != 0.01";
  if (d.input_channels < 1 || d.input_channels - 1 > kMaxParams) return "input_channels outside 1..8";
  if (d.kernel_sizes == nullptr || d.dilations == nullptr || d.weights == nullptr) return "missing arrays";
  for (int l = 0; l < a2::kLayers; ++l)
  {
    if (d.kernel_sizes[l] != a2::a2_simd_kernel_sizes[l]) return "kernel sizes differ from the A2 pattern";
    if (d.dilations[l] != a2::a2_simd_dilations_base[l]) return "dilations differ from the A2 pattern";
  }
  return nullptr;
}

// Weight count of an A2-shaped descriptor (the .nam export order).
inline int a2WeightCount(const ModelDesc& d)
{
  const int C = d.channels, IC = d.input_channels;
  int taps = 0;
  for (int l = 0; l < a2::kLayers; ++l) taps += a2::a2_simd_kernel_sizes[l];
  return C * IC + taps * C * C + a2::kLayers * (C + C * IC + C * C + C) + a2::kHeadKernel * C + 2;
}

struct IKernel
{
  virtual ~IKernel() = default;
  virtual int loadWeights(const float* w, int n, int ic) = 0;
  virtual int prepare(int scale) = 0; // allocate the state block and bind it
  virtual void releaseState() = 0;
  virtual std::size_t stateBytes() const = 0;
  virtual void apply(const float* cond) = 0;
  virtual void resetPrewarm() = 0;
  virtual int receptiveField() const = 0;
  virtual void run(const float* in, float* out, int n) = 0;
  virtual const char* isa() const = 0;
};

// 64-byte aligned block; allocated only in prepare().
struct AlignedBlock
{
  std::unique_ptr<unsigned char[]> raw;
  void* p = nullptr;
  std::size_t bytes = 0;
  void allocate(std::size_t n)
  {
    raw.reset(new unsigned char[n + 64]);
    p = reinterpret_cast<void*>((reinterpret_cast<std::uintptr_t>(raw.get()) + 63u) & ~static_cast<std::uintptr_t>(63u));
    bytes = n;
  }
  void release()
  {
    raw.reset();
    p = nullptr;
    bytes = 0;
  }
};

// One channel-count variant of the engine behind a virtual interface (C = 4 or 8).
template <int C>
struct Kernel final : IKernel
{
  using NS = a2::Engine<C>;
  std::unique_ptr<typename NS::weights_t> W{new typename NS::weights_t()};
  std::unique_ptr<typename NS::param_t> P{new typename NS::param_t()};
  std::unique_ptr<typename NS::inst_t> E{new typename NS::inst_t()};
  AlignedBlock S;
  int loadWeights(const float* w, int n, int ic) override { return NS::load_weights_param(W.get(), P.get(), w, n, ic); }
  int prepare(int scale) override
  {
    const std::size_t need = NS::state_bytes(scale);
    if (need == 0)
      return -1;
    S.allocate(need);
    return NS::init(E.get(), W.get(), S.p, S.bytes, scale);
  }
  void releaseState() override { S.release(); }
  std::size_t stateBytes() const override { return S.bytes; }
  void apply(const float* cond) override { NS::apply_params(W.get(), P.get(), cond); }
  void resetPrewarm() override
  {
    NS::reset(E.get());
    (void)NS::prewarm_constant(E.get(), 0.0f);
  }
  int receptiveField() const override
  {
    int rf = E->head_lookback; // (head kernel - 1) * scale
    for (int l = 0; l < a2::kLayers; ++l)
      rf += E->lookback[l];
    return rf;
  }
  void run(const float* in, float* out, int n) override
  {
    for (int d = 0; d < n; d += a2::kEngineBlock)
    {
      const int m = std::min(a2::kEngineBlock, n - d);
      const float* ip[1] = {in + d};
      float* op[1] = {out + d};
      NS::process(E.get(), ip, op, m);
    }
  }
  const char* isa() const override { return NS::instruction_set(); }
};

} // namespace detail

// ---------------------------------------------------------------------------------------------------------
// One A2 model (ported from the parametric engine prototype's NamParamEngine). Mirrors NamA2Core's surface:
//   NamParamEngine(desc) [loads], prepare(rate, maxBlock, dilationScale 1..16), reset(), setModelParam(i, v),
//   modelParam(i), numParams(), latencySamples(), process(in, out, n).
//
// Variants: 8ch / 4ch. The dilation scale is a runtime value, any integer 1..16 (prepare returns false
// otherwise). The engine never allocates: the constructor converts the weights (and copies the knob
// ranges, so the descriptor need not outlive it), prepare() allocates the (64-byte aligned) state block
// once with the size from state_bytes(scale); process() and reset() never allocate. prepare() may be
// called again (re-allocates; not real-time).
// Threading: setModelParam / setModelParams / modelParam are callable from any thread.
// prepare / reset / process / destructor must all be called from one (audio) thread, never concurrently.
// Knob groups (owner decision 2026-12-16): setModelParams(first, values, count) writes several knobs as one
// group, and process() never applies part of a group: the knob values sit behind a sequence lock, process()
// and reset() read them once and, if a group write is in progress, keep the values they applied last and pick
// up the group next block (they never wait). setModelParam (one knob) is wait-free: a single store needs no lock.
// Group writers serialise on the sequence number: setModelParams waits only while another group writer is
// inside its few-nanosecond store loop (spinning, then yielding). Audio-thread callers use
// setModelParamsFromAudioThread, which never waits and never loses the group: if another writer holds the
// lock, the group is kept in an audio-thread slot, applied whole from the next block, and published when free.
// Each instance owns its own weights struct (rechannel_bias and conv_bias are rewritten per instance).
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4324) // structure padded due to alignas: the sequence word has its own cache line
#endif
class NamParamEngine
{
public:
  static constexpr int kMaxParams = detail::kMaxParams;
  static_assert(std::atomic<float>::is_always_lock_free && std::atomic<std::uint32_t>::is_always_lock_free,
                "knob storage must be lock-free");

  explicit NamParamEngine(const ModelDesc& desc) : desc_(desc)
  {
    valid_ = detail::a2Mismatch(desc) == nullptr;
    // param ranges are read only for p < numParams() (input_channels - 1 entries); copied so that the
    // descriptor's arrays are not needed after construction.
    for (int p = 0; p < kMaxParams; ++p)
    {
      const bool used = valid_ && p < numParams();
      lo_[p] = (used && desc.param_min) ? desc.param_min[p] : 0.0f;
      hi_[p] = (used && desc.param_max) ? desc.param_max[p] : 1.0f;
      params_[p].store(0.5f * (lo_[p] + hi_[p]), std::memory_order_relaxed);
      applied_[p] = 0.5f * (lo_[p] + hi_[p]); // a whole, valid set from the start (reset() may fall back to it)
    }
    desc_.param_min = nullptr; // never dereference the caller's arrays after construction
    desc_.param_max = nullptr;
    desc_.kernel_sizes = nullptr;
    desc_.dilations = nullptr;
    if (valid_)
    {
      if (desc.channels == 8)
        eng_.reset(new detail::Kernel<8>);
      else
        eng_.reset(new detail::Kernel<4>);
      if (eng_->loadWeights(desc.weights, detail::a2WeightCount(desc), desc.input_channels) != 0)
      {
        eng_.reset();
        valid_ = false;
      }
    }
    desc_.weights = nullptr;
  }

  // Any integer dilation scale 1..16 (the engine multiplies every layer dilation and the head's tap spacing by it).
  // Allocates the aligned state block here. Returns false (and stays unprepared) for a scale outside 1..16
  // or an unsupported model.
  bool prepare(double /*sampleRate*/, int /*maxBlockSize*/, int dilationScale = 1)
  {
    prepared_ = false;
    if (!valid_ || !eng_)
      return false;
    eng_->releaseState();
    if (dilationScale < a2::kMinScale || dilationScale > a2::kMaxScale)
      return false;
    if (eng_->prepare(dilationScale) != 0)
    {
      eng_->releaseState();
      return false;
    }
    scale_ = dilationScale;
    prepared_ = true;
    reset();
    return true;
  }

  // Apply the current parameters, clear the state and prewarm to silence. Not real-time critical
  // (about one frame of work) but must not run concurrently with process().
  void reset()
  {
    if (!prepared_)
      return;
    snapshotAndApply(true);
    eng_->resetPrewarm();
  }

  // Any thread. Clamps to [min(lo,hi), max(lo,hi)] exactly as NamA2Core::setModelParam, but drops NaN.
  // Wait-free: one knob cannot be torn, and a lone store racing a group is simply ordered before or after it.
  void setModelParam(int index, float value) noexcept { storeChecked(index, value); }

  // Any thread. Sets knobs first .. first+count-1 as one group: process() applies all of them or none.
  // Each value is checked and clamped as in setModelParam; indices outside the model and NaN values are
  // skipped without affecting the rest of the group. Waits (spins, then yields) only while another group
  // writer is mid-store; on the audio thread use setModelParamsFromAudioThread.
  void setModelParams(int first, const float* values, int count) noexcept
  {
    int lo, hi;
    if (!groupRange(first, values, count, lo, hi))
      return;
    beginWrite(true);
    for (int i = lo; i < hi; ++i)
      storeChecked(i, values[i - first]);
    endWrite();
  }

  // Audio thread only (the thread that calls process). Never waits, never drops the group: it is published
  // now if the lock is free after a short spin; otherwise kept here, applied whole from the next block, and
  // published as soon as the lock is free. Until then it is overlaid on whatever group the other writers
  // last completed (the audio-thread group counts as the newer one).
  void setModelParamsFromAudioThread(int first, const float* values, int count) noexcept
  {
    int lo, hi;
    if (!groupRange(first, values, count, lo, hi))
      return;
    for (int i = lo; i < hi; ++i)
    {
      float v;
      if (checkedValue(i, values[i - first], v))
      {
        pending_[i] = v;
        pendingMask_ |= 1u << i;
      }
    }
    flushPending();
  }

  // Any thread; the latest value written for one knob (a reader on another thread may see part of a group).
  float modelParam(int index) const noexcept
  {
    return (index >= 0 && index < numParams()) ? params_[index].load(std::memory_order_relaxed) : 0.0f;
  }

  // Audio thread only: publish a kept audio-thread group if the lock is free (no wait). Dual calls this for its
  // inactive engine every block so that engine's kept group cannot go stale.
  void pumpPending() noexcept { flushPending(); }

#ifdef NAMFORGE_ENGINE_TEST_HOOKS
  // Tests only (define in every translation unit): hold the group lock as a stalled writer would (true), or
  // release it (false).
  void testHoldGroupLock(bool hold) noexcept
  {
    if (hold) (void)beginWrite(true);
    else endWrite();
  }
  bool testHasPendingGroup() const noexcept { return pendingMask_ != 0u; }
#endif

  // Audio thread only (tests, metering): the value the engine is currently running with.
  float appliedParam(int index) const noexcept
  {
    return (index >= 0 && index < numParams()) ? applied_[index] : 0.0f;
  }

  int numParams() const { return valid_ ? desc_.input_channels - 1 : 0; }
  int latencySamples() const { return 0; }
  int dilationScale() const { return scale_; }
  std::size_t stateBytes() const { return eng_ ? eng_->stateBytes() : 0; }
  bool prepared() const { return prepared_; }
  bool valid() const { return valid_; }
  int channelsOfDesc() const { return desc_.channels; }
  // Drop the state block (not real-time); the converted weights stay, prepare() may be called again.
  void release()
  {
    prepared_ = false;
    if (eng_)
      eng_->releaseState();
  }
  const char* instructionSet() const { return eng_ ? eng_->isa() : "none"; }
  // Receptive field in samples (0 when unprepared): sum over the layers of (kernel - 1) * dilation * scale, plus
  // (head kernel - 1) * scale. The model is feed-forward, so after this many samples of live input (with the live
  // knobs) the state is identical to that of an engine that has run forever; the output is then bit-identical.
  int receptiveField() const { return (eng_ && prepared_) ? eng_->receptiveField() : 0; }

  // Mono in/out, any n >= 0, in == out allowed. Allocation-free, lock-free. Blocks of any size work (they are
  // split into the engine's 64-frame calls internally).
  void process(const float* in, float* out, int n) noexcept
  {
    if (!prepared_)
    {
      if (out != nullptr)
        for (int i = 0; i < n; ++i)
          out[i] = 0.0f;
      return;
    }
    if (n <= 0)
      return;
    snapshotAndApply(false);
    eng_->run(in, out, n);
  }

private:
  // NaN dropped (owner decision 2026-12-16): Forge's std::clamp lets NaN through, which turns every output
  // sample into NaN and can jam downstream effects with feedback. Tested on the bit pattern so -ffast-math
  // / /fp:fast cannot fold the check away.
  bool checkedValue(int index, float value, float& out) const noexcept
  {
    if (index < 0 || index >= numParams())
      return false;
    std::uint32_t bits;
    std::memcpy(&bits, &value, sizeof bits);
    if ((bits & 0x7fffffffu) > 0x7f800000u)
      return false;
    out = std::clamp(value, std::min(lo_[index], hi_[index]), std::max(lo_[index], hi_[index]));
    return true;
  }
  void storeChecked(int index, float value) noexcept
  {
    float v;
    if (checkedValue(index, value, v))
      params_[index].store(v, std::memory_order_relaxed);
  }

  // Audio thread: publish the kept audio-thread group if the lock can be had without yielding.
  void flushPending() noexcept
  {
    if (pendingMask_ == 0u || !beginWrite(false))
      return;
    for (int p = 0; p < numParams(); ++p)
      if (pendingMask_ & (1u << p))
        params_[p].store(pending_[p], std::memory_order_relaxed);
    endWrite();
    pendingMask_ = 0u;
  }

  // The knob indices of a group that exist in this model, computed without int overflow.
  bool groupRange(int first, const float* values, int count, int& lo, int& hi) const noexcept
  {
    if (values == nullptr || count <= 0)
      return false;
    const long long a = first, b = (long long)first + count;
    lo = (int)std::max<long long>(a, 0);
    hi = (int)std::min<long long>(b, numParams());
    return lo < hi;
  }

  // Sequence lock, write side: take the sequence from even to odd (one group writer at a time), store, make
  // it even. With mayYield false, gives up after the spins and returns false.
  bool beginWrite(bool mayYield) noexcept
  {
    for (int spins = 0;; ++spins)
    {
      std::uint32_t s = seq_.load(std::memory_order_relaxed);
      if ((s & 1u) == 0u
          && seq_.compare_exchange_weak(s, s + 1u, std::memory_order_acquire, std::memory_order_relaxed))
        break;
      if (spins >= 64)
      {
        if (!mayYield)
          return false;
        std::this_thread::yield();
      }
    }
    std::atomic_thread_fence(std::memory_order_release); // the odd sequence is visible before any value store
    return true;
  }
  void endWrite() noexcept { seq_.fetch_add(1u, std::memory_order_release); }

  // Read side: a consistent copy of every knob, or false if a writer was active in each of a few tries.
  bool readParams(float* snap) const noexcept
  {
    const int np = numParams();
    for (int attempt = 0; attempt < 2; ++attempt) // QC: further back-to-back tries add about 1% success
    {
      const std::uint32_t s1 = seq_.load(std::memory_order_acquire);
      if (s1 & 1u)
        continue;
      for (int p = 0; p < np; ++p)
        snap[p] = params_[p].load(std::memory_order_relaxed);
      std::atomic_thread_fence(std::memory_order_acquire);
      if (seq_.load(std::memory_order_relaxed) == s1)
        return true;
    }
    return false;
  }

  void snapshotAndApply(bool force) noexcept
  {
    const int np = numParams();
    float snap[kMaxParams];
    flushPending();
    if (!readParams(snap))
    {
      if (!force && pendingMask_ == 0u)
        return; // a group is being written: keep the applied values, try again next block
      // Forced (reset, prepare) or an unpublished audio-thread group exists: start from the last
      // whole set. Never leave snap as readParams left it (uninitialised or part of a torn group).
      for (int p = 0; p < np; ++p)
        snap[p] = applied_[p];
    }
    for (int p = 0; p < np; ++p) // an audio-thread group not yet published counts as the newest write
      if (pendingMask_ & (1u << p))
        snap[p] = pending_[p];
    bool changed = force;
    for (int p = 0; p < np; ++p)
      if (snap[p] != applied_[p])
        changed = true;
    if (!changed)
      return;
    float cond[kMaxParams] = {0.0f};
    for (int p = 0; p < np; ++p)
    {
      const float lo = lo_[p], hi = hi_[p];
      const float span = (hi - lo) != 0.0f ? (hi - lo) : 1.0f;
      cond[p] = 2.0f * (snap[p] - lo) / span - 1.0f;
      applied_[p] = snap[p];
    }
    eng_->apply(cond);
  }

  ModelDesc desc_;
  bool valid_ = false;
  bool prepared_ = false;
  int scale_ = 1;
  float lo_[kMaxParams];
  float hi_[kMaxParams];
  std::atomic<float> params_[kMaxParams];
  alignas(64) std::atomic<std::uint32_t> seq_{0}; // own cache line: writers bump it, the audio thread polls it
  float applied_[kMaxParams];
  float pending_[kMaxParams] = {};  // audio thread only: a group not yet published (see setModelParamsFromAudioThread)
  std::uint32_t pendingMask_ = 0u;
  std::unique_ptr<detail::IKernel> eng_;
};

#if defined(_MSC_VER)
#pragma warning(pop)
#endif

// ---------------------------------------------------------------------------------------------------------
// Full + Eco pair behind one process() call (the prototype's NamParamDual). If the CPU tier does not allow
// Full the Full engine is never prepared (no memory) and the effective quality is locked to Eco regardless of
// what the UI requests, so a transition never starts. Threading: setQuality / the queries are callable from
// any thread (all relaxed atomics: the tier / lock / ready flags are written in prepare, the requested quality
// by setQuality); prepare / reset / process from the audio thread only.
//
// Click-free switch. The model is feed-forward with a finite receptive field RF (NamParamEngine::receptiveField:
// 6346 * scale samples for the 23-layer models: 6346 at scale 1, 25384 at scale 4). The engine state is only its history rings,
// so an engine that has processed RF samples of live input with the live knobs is bit-identical to one that ran
// the whole time. A quality change therefore never resets an engine:
//   Steady  - only the active engine runs.
//   Warming - the new engine also runs on the same input for RF samples; its output is discarded. The old engine
//             keeps playing, so the output does not change.
//   Fading  - both run; out = (1-g)*old + g*new, g linear 0..1 over F samples (default 20 ms at the engine rate:
//             F = round(0.020 * 48000 * scale); setFadeMs changes it). The models are highly correlated, so
//             equal-gain is right. When g reaches 1 the new engine is active and the old one stops.
// Requests during a transition (evaluated at the start of each process call): back to the active engine while
// Warming cancels (Steady); back while Fading reverses the fade from its current gain without a jump (both
// engines are warm); a request for the engine already being faded in is ignored. prepare()/reset() put the Dual in
// Steady (reset() resets both engines, which is an audible discontinuity by nature).
// Cost: both engines run for RF + F samples after a request (about 0.15 s at any rate), i.e. the CPU load during
// that time is Full + Eco; the steady load is that of the active engine only. process() never allocates (the
// scratch buffer for the discarded / faded-in output is allocated in prepare). Latency: the switch completes
// about RF + F samples after the request; the audio is never interrupted. switchState() / switchProgress()
// let a UI show it.
// The crossfade and mix loops must give the same samples whatever the call structure (block sizes), so keep
// them out of reach of /fp:fast and -ffast-math (FMA contraction and vectorised tails differ per block size).
#if defined(_MSC_VER) || defined(__clang__)
#pragma float_control(precise, on, push)
#endif
#if defined(__clang__)
#pragma clang fp contract(off)
#elif defined(_MSC_VER)
#pragma fp_contract(off)
#endif
class NamParamDual
{
public:
  static_assert(std::atomic<int>::is_always_lock_free && std::atomic<bool>::is_always_lock_free
                    && std::atomic<CpuTier>::is_always_lock_free,
                "quality controls and queries must be lock-free");
  NamParamDual(const ModelDesc& full, const ModelDesc& eco) : full_(full), eco_(eco) {}

  // Prepares Eco always, Full only when the tier allows it. forceTier is a test override of the detected tier.
  // Returns false (and the Eco engine may be unprepared) on a bad scale / desc; a locked Full is not a failure.
  bool prepare(double rate, int maxBlock, int scale = 1, std::optional<CpuTier> forceTier = std::nullopt)
  {
    ready_.store(false, std::memory_order_relaxed);
    const CpuTier tier = forceTier ? *forceTier : detectCpuTier();
    tier_.store(tier, std::memory_order_relaxed);
    fullLocked_.store(!fullQualityAllowed(tier, scale), std::memory_order_relaxed);
    if (!full_.valid() || !eco_.valid())
      return false;
    scale_.store(scale, std::memory_order_relaxed);
    state_ = SwitchState::Steady;
    publishState();
    {
      const int sn = std::max(maxBlock, 512);
      if (scratchN_ != sn)
      {
        scratch_.reset(new float[static_cast<std::size_t>(sn)]);
        scratchN_ = sn;
      }
    }
    setFadeMs(fadeMs_.load(std::memory_order_relaxed));
    if (!eco_.prepare(rate, maxBlock, scale))
      return false;
    fullReady_.store(false, std::memory_order_relaxed);
    if (!fullLocked_.load(std::memory_order_relaxed))
    {
      if (!full_.prepare(rate, maxBlock, scale))
        return false;
      fullReady_.store(true, std::memory_order_relaxed);
    }
    else
      full_.release(); // drop any state from an earlier prepare under a different tier
    active_ = effective();
    state_ = SwitchState::Steady;
    fresh_ = true;
    publishState();
    ready_.store(true, std::memory_order_relaxed);
    return true;
  }

  void reset()
  {
    if (!ready_.load(std::memory_order_relaxed))
      return;
    eco_.reset();
    if (fullReady_.load(std::memory_order_relaxed))
      full_.reset();
    active_ = effective(); // both engines are now in the same (silent) state: no transition needed
    state_ = SwitchState::Steady;
    fresh_ = true;
    publishState();
  }

  // Any thread. Length of the crossfade in milliseconds of the engine's own rate (default 20 ms, i.e.
  // round(0.020 * 48000 * scale) samples). Takes effect at the next fade start (a running fade keeps its length).
  void setFadeMs(double ms) noexcept
  {
    const double m = ms > 0.0 ? ms : 0.0;
    fadeMs_.store(static_cast<float>(m), std::memory_order_relaxed);
    const long long f = std::llround(m * 0.001 * 48000.0 * scale_.load(std::memory_order_relaxed));
    fadeSetting_.store(static_cast<int>(std::max<long long>(1, std::min<long long>(f, 1 << 24))), std::memory_order_relaxed);
  }
  int fadeSamples() const noexcept { return fadeSetting_.load(std::memory_order_relaxed); }

  // Any thread. Published once at the end of each process call as one atomic word, so the fields always belong
  // together. "What is playing" is active (Steady), or active fading out into target (Warming / Fading);
  // effectiveQuality() is the request after the CPU lock, not the engine being heard.
  struct SwitchInfo
  {
    SwitchState state;
    Quality active;   // the engine being heard; during a transition the outgoing one
    Quality target;   // during a transition the incoming one; equals active when Steady
    float progress;   // 0..1 of the current phase (Warming: warm-up; Fading: fade); 0 when Steady
  };
  SwitchInfo switchInfo() const noexcept { return unpack(packed_.load(std::memory_order_relaxed)); }
  SwitchState switchState() const noexcept { return switchInfo().state; }
  float switchProgress() const noexcept { return switchInfo().progress; }
  Quality activeQuality() const noexcept { return switchInfo().active; }
  Quality targetQuality() const noexcept { return switchInfo().target; }

  // Any thread.
  void setQuality(Quality q) noexcept { requested_.store(static_cast<int>(q), std::memory_order_relaxed); }
  Quality requestedQuality() const noexcept { return static_cast<Quality>(requested_.load(std::memory_order_relaxed)); }
  bool fullLocked() const noexcept { return fullLocked_.load(std::memory_order_relaxed); }
  Quality effectiveQuality() const noexcept { return effective(); }
  CpuTier cpuTier() const noexcept { return tier_.load(std::memory_order_relaxed); }
  bool prepared() const noexcept { return ready_.load(std::memory_order_relaxed); }
  std::size_t stateBytes() const { return eco_.stateBytes() + full_.stateBytes(); }
  std::size_t fullStateBytes() const { return full_.stateBytes(); }
  std::size_t ecoStateBytes() const { return eco_.stateBytes(); }

  void setModelParam(int index, float value) noexcept
  {
    eco_.setModelParam(index, value);
    full_.setModelParam(index, value);
  }
  // Any thread. One group per engine (each engine applies all of it or none). Two concurrent group writers
  // may leave the two engines on different final groups (pre-existing for single knobs too); only the
  // active engine is audible and the next write realigns them.
  void setModelParams(int first, const float* values, int count) noexcept
  {
    eco_.setModelParams(first, values, count);
    full_.setModelParams(first, values, count);
  }
#ifdef NAMFORGE_ENGINE_TEST_HOOKS
  void testHoldGroupLock(bool hold) noexcept { eco_.testHoldGroupLock(hold); full_.testHoldGroupLock(hold); }
  // Record the discarded / faded-in engine's output (Warming and Fading) into buf[0..cap), from index 0.
  void testSetCapture(float* buf, int cap) noexcept { capBuf_ = buf; capCap_ = cap; capN_ = 0; }
  int testCaptureCount() const noexcept { return capN_; }
  // Warm for receptiveField() + delta samples (delta -1: one sample short).
  void testWarmDelta(int delta) noexcept { warmDelta_ = delta; }
  int testReceptiveField(Quality q) const { return (q == Quality::Full ? full_ : eco_).receptiveField(); }
  float testAppliedParam(Quality q, int i) const noexcept { return (q == Quality::Full ? full_ : eco_).appliedParam(i); }
#endif
  // Audio thread only. Never waits or fails, so the two engines cannot end up on different groups from it.
  void setModelParamsFromAudioThread(int first, const float* values, int count) noexcept
  {
    eco_.setModelParamsFromAudioThread(first, values, count);
    full_.setModelParamsFromAudioThread(first, values, count);
  }
  float modelParam(int index) const noexcept { return eco_.modelParam(index); }
  int numParams() const { return eco_.numParams(); }
  int latencySamples() const { return 0; }

  void process(const float* in, float* out, int n) noexcept
  {
    if (!ready_.load(std::memory_order_relaxed))
    {
      if (out != nullptr)
        for (int i = 0; i < n; ++i)
          out[i] = 0.0f;
      return;
    }
    if (n <= 0)
      return;
    handleRequest(effective());
    int d = 0;
    while (d < n)
    {
      const int left = n - d;
      if (state_ == SwitchState::Steady)
      {
        engine(other(active_)).pumpPending(); // keep the idle engine's kept group from going stale
        engine(active_).process(in + d, out + d, left);
        break;
      }
      int m = std::min(left, scratchN_);
      if (state_ == SwitchState::Warming)
        m = std::min(m, warmLeft_);
      else
        m = std::min(m, std::max(1, fadeLen_ - fadePos_));
      // The incoming engine runs first: with in == out the old engine overwrites the input.
      engine(target_).process(in + d, scratch_.get(), m);
#ifdef NAMFORGE_ENGINE_TEST_HOOKS
      for (int i = 0; i < m && capBuf_ != nullptr && capN_ < capCap_; ++i)
        capBuf_[capN_++] = scratch_[static_cast<std::size_t>(i)];
#endif
      engine(active_).process(in + d, out + d, m);
      if (state_ == SwitchState::Warming)
      {
        warmLeft_ -= m;
        if (warmLeft_ <= 0)
        {
          state_ = SwitchState::Fading;
          fadePos_ = 0;
          fadeLen_ = fadeSetting_.load(std::memory_order_relaxed);
        }
      }
      else
      {
        const float inv = 1.0f / static_cast<float>(fadeLen_);
        for (int i = 0; i < m; ++i)
        {
          const float g = static_cast<float>(fadePos_ + i) * inv;
          out[d + i] = (1.0f - g) * out[d + i] + g * scratch_[static_cast<std::size_t>(i)];
        }
        fadePos_ += m;
        if (fadePos_ >= fadeLen_)
        {
          active_ = target_; // the old engine stops here; its state goes stale and is re-warmed on the next switch
          state_ = SwitchState::Steady;
        }
      }
      d += m;
    }
    fresh_ = false;
    publishState();
  }

private:
  static Quality other(Quality q) noexcept { return q == Quality::Full ? Quality::Eco : Quality::Full; }
  NamParamEngine& engine(Quality q) noexcept { return q == Quality::Full ? full_ : eco_; }

  // Start / cancel / reverse a transition (audio thread, once per process call).
  void handleRequest(Quality q) noexcept
  {
    switch (state_)
    {
      case SwitchState::Steady:
        if (q != active_ && fresh_)
        {
          // Nothing has been processed since prepare/reset: both engines hold the same reset state, so take the
          // requested one directly (a project restoring Eco after load never plays Full or pays for a switch).
          active_ = q;
        }
        else if (q != active_)
        {
          target_ = q;
          const int rf = std::max(0, engine(q).receptiveField() + warmDelta_);
          warmLeft_ = rf;
          fadePos_ = 0;
          if (rf > 0)
            state_ = SwitchState::Warming;
          else
          {
            state_ = SwitchState::Fading;
            fadeLen_ = fadeSetting_.load(std::memory_order_relaxed);
          }
        }
        break;
      case SwitchState::Warming:
        if (q == active_)
          state_ = SwitchState::Steady; // cancel; the half-warm engine is simply re-warmed next time
        break;
      case SwitchState::Fading:
        if (q == active_)
        {
          // Reverse from the current gain: the old engine becomes the incoming one; (1-g)*A + g*T is unchanged
          // at this sample, so there is no jump. Both engines are warm.
          std::swap(active_, target_);
          fadePos_ = std::max(0, fadeLen_ - fadePos_);
        }
        break;
    }
  }
  void publishState() noexcept
  {
    float pr = 0.0f;
    if (state_ == SwitchState::Warming)
    {
      const int w = std::max(1, engine(target_).receptiveField() + warmDelta_);
      pr = static_cast<float>(w - warmLeft_) / static_cast<float>(w);
    }
    else if (state_ == SwitchState::Fading)
      pr = static_cast<float>(fadePos_) / static_cast<float>(std::max(1, fadeLen_));
    const Quality tgt = state_ == SwitchState::Steady ? active_ : target_;
    const std::uint32_t p16 = static_cast<std::uint32_t>(std::lround(std::min(1.0f, std::max(0.0f, pr)) * 65535.0f));
    packed_.store(static_cast<std::uint32_t>(state_) | (static_cast<std::uint32_t>(active_) << 2)
                    | (static_cast<std::uint32_t>(tgt) << 3) | (p16 << 16),
                  std::memory_order_relaxed);
  }
  static SwitchInfo unpack(std::uint32_t w) noexcept
  {
    return SwitchInfo{static_cast<SwitchState>(w & 3u), static_cast<Quality>((w >> 2) & 1u),
                      static_cast<Quality>((w >> 3) & 1u), static_cast<float>(w >> 16) / 65535.0f};
  }

  Quality effective() const noexcept
  {
    return (fullLocked_.load(std::memory_order_relaxed) || !fullReady_.load(std::memory_order_relaxed)) ? Quality::Eco : requestedQuality();
  }

  NamParamEngine full_, eco_;
  std::atomic<CpuTier> tier_{CpuTier::Scalar};
  std::atomic<bool> fullReady_{false};
  std::atomic<bool> ready_{false};
  Quality active_ = Quality::Eco;
  // Transition state: audio thread only (the packed_ word mirrors it for queries from other threads).
  SwitchState state_ = SwitchState::Steady;
  Quality target_ = Quality::Eco;
  int warmLeft_ = 0, fadePos_ = 0, fadeLen_ = 1, warmDelta_ = 0;
  std::unique_ptr<float[]> scratch_; // allocated in prepare, size scratchN_ (>= max(maxBlock, 512))
  int scratchN_ = 0;
  std::atomic<int> scale_{1}, fadeSetting_{960};
  std::atomic<float> fadeMs_{20.0f};
  bool fresh_ = true; // audio thread: nothing processed since prepare/reset
  std::atomic<std::uint32_t> packed_{(static_cast<std::uint32_t>(Quality::Eco) << 2) | (static_cast<std::uint32_t>(Quality::Eco) << 3)};
#ifdef NAMFORGE_ENGINE_TEST_HOOKS
  float* capBuf_ = nullptr;
  int capCap_ = 0, capN_ = 0;
#endif
  std::atomic<int> requested_{static_cast<int>(Quality::Full)};
  std::atomic<bool> fullLocked_{true};
};
#if defined(_MSC_VER) || defined(__clang__)
#pragma float_control(pop)
#endif

// ---------------------------------------------------------------------------------------------------------
// The front class hosts use. Same call surface as NamA2DualCore (see the notes at the top of this file).
class NamEngine
{
public:
  using SwitchInfo = NamParamDual::SwitchInfo;

  NamEngine() = default;
  NamEngine(const NamEngine&) = delete;
  NamEngine& operator=(const NamEngine&) = delete;
  NamEngine(NamEngine&&) = default; // the engines live on the heap, so a move is cheap and keeps them in place
  NamEngine& operator=(NamEngine&&) = default;

  // Load only; before prepare(); may allocate. Not real-time. `eco` may be null (Full-only). Returns false if
  // the Full model could not be loaded (the engine then outputs silence). On the A2 backend the descriptors' weight
  // arrays and knob ranges are copied, so they need not outlive this call. On the FALLBACK, NamA2Core keeps its
  // desc_ and dereferences param_min / param_max (and the kernel arrays) while it runs: the descriptors must
  // outlive the engine there.
  bool load(const ModelDesc& full, const ModelDesc* eco = nullptr)
  {
    dual_.reset();
    single_.reset();
    legacy_.reset();
    hasEco_ = eco != nullptr && eco->num_layers > 0; // the old rule
    loaded_ = false;
    prepared_ = false;
    fitsA2_ = detail::a2Mismatch(full) == nullptr && (!hasEco_ || detail::a2Mismatch(*eco) == nullptr);
    if (fitsA2_)
    {
      if (hasEco_)
      {
        dual_.reset(new NamParamDual(full, *eco));
        loaded_ = true;
      }
      else
      {
        single_.reset(new NamParamEngine(full));
        loaded_ = single_->valid();
      }
    }
    else
    {
      legacy_.reset(new NamA2DualCore());
      legacy_->load(full, hasEco_ ? eco : nullptr);
      NamA2Core probe; // NamA2DualCore cannot say whether its core accepted the descriptor
      probe.load(full);
      loaded_ = probe.loaded();
    }
    return loaded_;
  }

  bool loaded() const { return loaded_; }
  // True when the A2 SIMD engine runs this model, false for the old NamA2Core fallback (and before load()).
  bool usesA2Engine() const { return loaded_ && fitsA2_; }
  bool hasEco() const { return hasEco_; }
  int numParams() const
  {
    if (dual_) return dual_->numParams();
    if (single_) return single_->numParams();
    if (legacy_) return legacy_->numParams();
    return 0;
  }
  // 0 = Eco, 1 = Standard/Full: the engine being heard (see "Differences from NamA2DualCore").
  int qualityMode() const
  {
    if (dual_) return dual_->activeQuality() == Quality::Eco ? 0 : 1;
    if (legacy_) return legacy_->qualityMode();
    return 1;
  }

  // Not real-time (allocates the state). Returns true when the engine is ready to process.
  bool prepare(double sampleRate, int maxBlockSize, int dilationScale = 1)
  {
    prepared_ = false;
    if (!loaded_)
      return false;
    maxBlock_ = std::max(1, maxBlockSize);
    const int scale = std::max(1, dilationScale); // as NamA2Core
    if (dual_)
    {
#ifdef NAMFORGE_ENGINE_TEST_HOOKS
      prepared_ = dual_->prepare(sampleRate, maxBlock_, scale, forcedTier_);
#else
      prepared_ = dual_->prepare(sampleRate, maxBlock_, scale);
#endif
    }
    else if (single_)
      prepared_ = single_->prepare(sampleRate, maxBlock_, scale);
    else if (legacy_)
    {
      legacy_->prepare(sampleRate, maxBlock_, scale);
      prepared_ = true;
    }
    return prepared_;
  }
  bool prepared() const { return prepared_; }

  // Not real-time; audio thread, not concurrent with process().
  void reset()
  {
    if (dual_) dual_->reset();
    else if (single_) single_->reset();
    else if (legacy_) legacy_->reset();
  }

  // Any thread.
  void setModelParam(int index, float value)
  {
    if (dual_) dual_->setModelParam(index, value);
    else if (single_) single_->setModelParam(index, value);
    else if (legacy_)
    {
      std::uint32_t bits; // NaN dropped here too (NamA2Core's clamp would let it through)
      std::memcpy(&bits, &value, sizeof bits);
      if ((bits & 0x7fffffffu) <= 0x7f800000u) legacy_->setModelParam(index, value);
    }
  }
  // Any thread. Knobs first .. first+count-1 as one group; process() applies all of them or none (A2 backend).
  void setModelParams(int first, const float* values, int count)
  {
    if (dual_) dual_->setModelParams(first, values, count);
    else if (single_) single_->setModelParams(first, values, count);
    else if (legacy_) legacyGroup(first, values, count);
  }
  // Audio thread only; never waits (see NamParamEngine).
  void setModelParamsFromAudioThread(int first, const float* values, int count)
  {
    if (dual_) dual_->setModelParamsFromAudioThread(first, values, count);
    else if (single_) single_->setModelParamsFromAudioThread(first, values, count);
    else if (legacy_) legacyGroup(first, values, count);
  }
  float modelParam(int index) const
  {
    if (dual_) return dual_->modelParam(index);
    if (single_) return single_->modelParam(index);
    return 0.0f; // the old Dual has no read-back; fallback models have no knobs
  }

  // 0 = Eco, 1 = Standard/Full (clamped). Any thread. Without an Eco model this is ignored (Full only).
  void setQualityMode(int mode)
  {
    if (dual_) dual_->setQuality(mode <= 0 ? Quality::Eco : Quality::Full);
    else if (legacy_) legacy_->setQualityMode(mode);
  }

  // Any thread. Crossfade length of a quality switch in ms of the engine rate (default 20). A2 pair only.
  void setFadeMs(double ms)
  {
    if (dual_) dual_->setFadeMs(ms);
  }

  // Mono in/out. in == out is allowed. n may exceed the maxBlockSize given to prepare(). Never allocates.
  void process(const float* in, float* out, int n)
  {
    if (!prepared_)
    {
      if (out != nullptr)
        for (int i = 0; i < n; ++i)
          out[i] = 0.0f;
      return;
    }
    if (dual_) dual_->process(in, out, n);
    else if (single_) single_->process(in, out, n);
    else if (legacy_)
    {
      // NamA2DualCore grows its scratch buffers inside process() for a block above maxBlockSize (only in a
      // crossfade, i.e. with an Eco model): split so that it never allocates here.
      for (int d = 0; d < n; d += maxBlock_)
        legacy_->process(in + d, out + d, std::min(maxBlock_, n - d));
    }
  }

  // Any thread. The switch phase and the engine being heard (Steady / Full for a single-engine or fallback
  // model). `active` is what qualityMode() maps to.
  SwitchInfo switchInfo() const
  {
    if (dual_) return dual_->switchInfo();
    const Quality q = qualityMode() == 0 ? Quality::Eco : Quality::Full;
    return SwitchInfo{SwitchState::Steady, q, q, 0.0f};
  }
  // True when the CPU tier does not allow Full at this scale, so Full requests play Eco. False without an
  // Eco model: there is nothing to fall back to, so Full runs anyway (a Full-only model on a slow tier
  // simply costs more CPU; the host can compare cpuTier() with fullQualityAllowed() to warn).
  bool fullLocked() const { return dual_ ? dual_->fullLocked() : false; }
  // The tier the kernels run at on this machine (after prepare, the one the engine was prepared with).
  CpuTier cpuTier() const { return dual_ ? dual_->cpuTier() : detectCpuTier(); }
  int latencySamples() const { return 0; }
  const char* instructionSet() const { return a2::Engine<4>::instruction_set(); }

#ifdef NAMFORGE_ENGINE_TEST_HOOKS
  // Tests only (define NAMFORGE_ENGINE_TEST_HOOKS in every translation unit): pretend the CPU tier is `t` at
  // the next prepare() of an A2 pair.
  void testForceTier(std::optional<CpuTier> t) { forcedTier_ = t; }
  NamParamDual* testDual() { return dual_.get(); }
#endif

private:
  // The old Dual has per-knob calls only; a group is applied knob by knob (no whole-group guarantee).
  void legacyGroup(int first, const float* values, int count)
  {
    if (values == nullptr || count <= 0) return;
    for (int i = 0; i < count; ++i)
    {
      float v = values[i];
      std::uint32_t bits;
      std::memcpy(&bits, &v, sizeof bits);
      if ((bits & 0x7fffffffu) > 0x7f800000u) continue; // NaN dropped, as in the A2 backend
      const long long idx = static_cast<long long>(first) + i;
      if (idx >= 0 && idx < legacy_->numParams()) legacy_->setModelParam(static_cast<int>(idx), v);
    }
  }

  std::unique_ptr<NamParamDual> dual_;     // A2 backend, Full + Eco
  std::unique_ptr<NamParamEngine> single_; // A2 backend, Full only
  std::unique_ptr<NamA2DualCore> legacy_;  // fallback: the old core
  bool hasEco_ = false, loaded_ = false, prepared_ = false, fitsA2_ = false;
  int maxBlock_ = 1;
#ifdef NAMFORGE_ENGINE_TEST_HOOKS
  std::optional<CpuTier> forcedTier_;
#endif
};

} // namespace NAMFORGE_ENGINE_NS
} // namespace namforge

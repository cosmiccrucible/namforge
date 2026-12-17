// Scale suite: does dilation scale s run the SAME model as scale 1, only at s times the rate?
//
// At scale s every convolution in the model (the 23 layers and the 16-tap head) has its taps s samples apart,
// and everything else is per-sample. So the scale-s model splits exactly into s independent scale-1 models,
// one per phase p = 0..s-1: feeding it the interleaved input x[n*s + p] = x_p[n] must give the interleaved
// scale-1 outputs y[n*s + p] = model_1(x_p)[n]. A convolution whose taps were NOT spread by s (the head before
// 2026-12-17) mixes the phases and breaks this by -4 to -11 dB ESR on the shipped models, so this check is
// what catches a 2x / 4x build that is brighter or darker than the 48 kHz model.
//
// Run for every shipped descriptor, NamEngine (both backends) and NamA2Core, scales 2, 3, 4 (or the given
// list), knobs mid and mixed, block sizes 1 and 1000. Criterion: ESR <= -110 dB and finite over the whole run
// from sample 0 (both sides start from the same zero-input prewarm). Prints whether a row is bit-exact.
#pragma once
#include "ne_common.h"

namespace scalecheck {

constexpr int M = 20000; // samples per phase: more than the 6346-sample receptive field at scale 1

inline Counts g_counts;

template <class Eng>
inline void runEngine(Eng& e, const ModelDesc& d, int scale, const float* p, const std::vector<float>& in, std::vector<float>& out,
                      int block)
{
  e.load(d);
  e.prepare(48000.0 * scale, 1024, scale);
  for (int i = 0; i < e.numParams(); ++i) e.setModelParam(i, p[i]);
  e.reset();
  out.assign(in.size(), 0.0f);
  for (size_t pos = 0; pos < in.size();)
  {
    const int n = static_cast<int>(std::min<size_t>(block, in.size() - pos));
    e.process(in.data() + pos, out.data() + pos, n);
    pos += n;
  }
}

template <class Eng>
inline void doOne(const char* label, const char* impl, const ModelDesc& d, int scale)
{
  const ModelInfo mi = infoOf(d);
  const std::vector<float> in = makeInput(M * scale, 777u + scale);
  double worst = -1e9, worstabs = 0;
  bool finite = true, bitExact = true;
  int cases = 0;
  for (int k : {1, 3})
  {
    if (mi.nparams == 0 && k != 1) break;
    float p[8] = {0};
    fracParams(mi, k, p);
    // scale-1 reference per phase
    std::vector<float> ref(in.size()), xp(M), yp;
    for (int ph = 0; ph < scale; ++ph)
    {
      for (int n = 0; n < M; ++n) xp[n] = in[static_cast<size_t>(n) * scale + ph];
      Eng e1;
      runEngine(e1, d, 1, p, xp, yp, 1000);
      for (int n = 0; n < M; ++n) ref[static_cast<size_t>(n) * scale + ph] = yp[n];
    }
    for (int block : {1, 1000})
    {
      Eng es;
      std::vector<float> ys;
      runEngine(es, d, scale, p, in, ys, block);
      const Metric m = metric(ys.data(), ref.data(), 0, static_cast<int>(in.size()));
      worst = std::max(worst, m.esr_db);
      worstabs = std::max(worstabs, m.maxabs);
      finite = finite && m.finite;
      if (!bitEq(ys, ref)) bitExact = false;
      ++cases;
    }
  }
  const bool ok = finite && worst <= -110.0;
  std::printf("SCALE %-46s impl=%-9s C=%d np=%d scale=%d cases=%d worst=%.1f dB maxabs=%.2e bit-exact=%d %s\n", label, impl,
              d.channels, d.input_channels - 1, scale, cases, worst, worstabs, (int)bitExact, ok ? "PASS" : "FAIL");
  std::fflush(stdout);
  if (ok) ++g_counts.pass; else ++g_counts.fail;
}

inline void run(const std::string& only)
{
  int n;
  const RegEntry* t = registry(n);
  std::printf("SCALE tier=%s isa=\"%s\" descriptors=%d\n", cpuTierName(detectCpuTier()), NamEngine().instructionSet(), n);
  for (int i = 0; i < n; ++i)
  {
    if (!(only.empty() || only == "all" || only == t[i].id || only == t[i].ns)) continue;
    const ModelDesc& d = *t[i].get();
    NamEngine probe;
    probe.load(d);
    const char* backend = probe.usesA2Engine() ? "NamEngine/a2" : "NamEngine/legacy";
    char label[96];
    std::snprintf(label, sizeof label, "%s [%s]", t[i].id, t[i].src);
    for (int scale : scalesOr({2, 3, 4}))
    {
      doOne<NamEngine>(label, backend, d, scale);
      doOne<NamA2Core>(label, "NamA2Core", d, scale);
    }
  }
  std::printf("SCALE SUMMARY rows pass=%d fail=%d %s\n", g_counts.pass, g_counts.fail, g_counts.fail ? "FAIL" : "ALL PASS");
}

} // namespace scalecheck

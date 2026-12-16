// CPU timing (informational): NamEngine against NamA2DualCore, Kraken and Peavey Full and Eco, block 64.
// Each model is loaded alone (no pair), so this is the steady cost of one engine. cpu% is the share of one
// core at the model rate (48 kHz * scale).
#pragma once
#include "ne_common.h"

namespace timing {

template <class F>
inline double bestOf(int reps, F&& f)
{
  double best = 1e30;
  for (int r = 0; r < reps; ++r)
  {
    const auto t0 = std::chrono::steady_clock::now();
    f();
    const auto t1 = std::chrono::steady_clock::now();
    best = std::min(best, std::chrono::duration<double>(t1 - t0).count());
  }
  return best;
}

inline void run(const std::string& only)
{
  struct M { const char* name; const char* id; };
  const M models[] = {{"kraken-full", "p_KrakenParametric_KrakenParametric"}, {"kraken-eco", "p_KrakenParametric_KrakenParametricEco"},
                      {"peavey-full", "p_Peavey6505Parametric_Peavey6505Parametric"}, {"peavey-eco", "p_Peavey6505Parametric_Peavey6505ParametricEco"}};
  const int N = 96000, B = 64;
  const std::vector<float> in = makeInput(N, 7);
  std::vector<float> out(N);
  std::printf("TIMING tier=%s isa=\"%s\" block=%d samples=%d (best of 3)\n", cpuTierName(detectCpuTier()), NamEngine().instructionSet(), B, N);
  for (const M& m : models)
  {
    if (!only.empty() && only != "all" && only != m.name) continue;
    const ModelDesc& d = *findDesc(m.id);
    for (int scale : scalesOr({1, 4}))
    {
      const double rate = 48000.0 * scale;
      NamA2DualCore oldCore;
      oldCore.load(d);
      oldCore.prepare(48000.0, B, scale);
      for (int p = 0; p < oldCore.numParams(); ++p) oldCore.setModelParam(p, 0.5f * (d.param_min[p] + d.param_max[p]));
      NamEngine ne;
      ne.load(d);
      ne.prepare(48000.0, B, scale);
      for (int p = 0; p < ne.numParams(); ++p) ne.setModelParam(p, 0.5f * (d.param_min[p] + d.param_max[p]));
      ne.reset();
      const double tOld = bestOf(3, [&] { for (int i = 0; i + B <= N; i += B) oldCore.process(in.data() + i, out.data() + i, B); });
      const double tNew = bestOf(3, [&] { for (int i = 0; i + B <= N; i += B) ne.process(in.data() + i, out.data() + i, B); });
      int k = 0;
      const double tKnob = bestOf(3, [&] {
        for (int i = 0; i + B <= N; i += B)
        {
          ne.setModelParam(0, d.param_min[0] + ((k++ & 1) ? 0.45f : 0.55f) * (d.param_max[0] - d.param_min[0]));
          ne.process(in.data() + i, out.data() + i, B);
        }
      });
      const double nsOld = tOld / N * 1e9, nsNew = tNew / N * 1e9, nsKnob = tKnob / N * 1e9;
      const double cpu = 1e9 / rate; // ns per sample of real time
      std::printf("TIMING %-12s C=%d scale=%d  old NamA2DualCore %8.1f ns/sample (%6.2f%% cpu)  new NamEngine %7.1f ns/sample (%5.2f%% cpu)  new+knob/block %7.1f  speedup x%.1f  backend=%s\n",
                  m.name, d.channels, scale, nsOld, 100.0 * nsOld / cpu, nsNew, 100.0 * nsNew / cpu, nsKnob, nsOld / nsNew,
                  ne.usesA2Engine() ? "a2" : "legacy");
      std::fflush(stdout);
    }
  }
}

} // namespace timing

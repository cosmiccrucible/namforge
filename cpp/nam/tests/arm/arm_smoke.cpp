// arm64 smoke test for NamEngine.h: prints the dispatched tier, checks Kraken Full + Eco against the old
// NamA2Core, and checks that the R5P5-like fallback model (StaticProbe, 8 layers, tanh) is bit-identical.
#include "nam/NamEngine.h"
#include "KrakenParametricWeights.h"
#include "KrakenParametricEcoWeights.h"
#include "StaticProbeWeights.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>
#include <cstring>

using namespace namforge;

static double esrDb(const std::vector<float>& a, const std::vector<float>& r)
{
  double se = 0, sr = 0;
  for (size_t i = 0; i < a.size(); ++i) { const double d = (double)a[i] - r[i]; se += d * d; sr += (double)r[i] * r[i]; }
  return 10 * std::log10(std::max(se, 1e-300) / std::max(sr, 1e-300));
}

int main()
{
  std::printf("arm_smoke tier=%s isa=\"%s\"\n", cpuTierName(detectCpuTier()), NamEngine().instructionSet());
  const int N = 30000;
  std::vector<float> in(N);
  std::mt19937 rng(1);
  std::uniform_real_distribution<float> u(-0.2f, 0.2f);
  for (float& x : in) x = u(rng);
  int bad = 0;
  struct Case { const char* name; const ModelDesc* d; };
  const Case cases[] = {{"KrakenParametric", &models::KrakenParametric::kDesc}, {"KrakenParametricEco", &models::KrakenParametricEco::kDesc}};
  for (const Case& c : cases)
    for (int scale : {1, 2})
    {
      NamA2Core ref;
      ref.load(*c.d);
      ref.prepare(48000.0, 512, scale);
      NamEngine e;
      e.load(*c.d);
      e.prepare(48000.0, 512, scale);
      for (int p = 0; p < e.numParams(); ++p) { ref.setModelParam(p, 0.4f); e.setModelParam(p, 0.4f); }
      ref.reset();
      e.reset();
      std::vector<float> r(N), o(N);
      ref.process(in.data(), r.data(), N);
      const auto t0 = std::chrono::steady_clock::now();
      for (int i = 0; i < N; i += 64) e.process(in.data() + i, o.data() + i, std::min(64, N - i));
      const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
      const double db = esrDb(o, r);
      const bool ok = e.usesA2Engine() && db <= -110.0;
      std::printf("%s scale=%d a2=%d ESR=%.1f dB  %.1f ns/sample %s\n", c.name, scale, (int)e.usesA2Engine(), db, us * 1000.0 / N, ok ? "PASS" : "FAIL");
      bad += ok ? 0 : 1;
    }
  {
    NamA2Core ref;
    ref.load(models::StaticProbe::kDesc);
    ref.prepare(48000.0, 512, 1);
    NamEngine e;
    e.load(models::StaticProbe::kDesc);
    e.prepare(48000.0, 512, 1);
    std::vector<float> r(N), o(N);
    ref.process(in.data(), r.data(), N);
    for (int i = 0; i < N; i += 64) e.process(in.data() + i, o.data() + i, std::min(64, N - i));
    const bool ok = !e.usesA2Engine() && std::memcmp(r.data(), o.data(), N * sizeof(float)) == 0;
    std::printf("StaticProbe fallback bit-exact=%d %s\n", (int)ok, ok ? "PASS" : "FAIL");
    bad += ok ? 0 : 1;
  }
  std::printf("arm_smoke %s\n", bad ? "FAIL" : "ALL PASS");
  return bad ? 1 : 0;
}

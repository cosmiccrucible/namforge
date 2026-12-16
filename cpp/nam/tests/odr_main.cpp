// ODR check, main: a third translation unit that includes the header twice (include guard) and links with
// two others. Reference outputs come from the old NamA2Core in this TU; the engine outputs from TU A and B
// must match them, and the inline functions must be merged to one address by the linker.
#include "nam/NamEngine.h"
#include "nam/NamEngine.h"
#include "registry.h"
#include "odr.h"
#include <cmath>
#include <cstdio>

static double esr(const std::vector<float>& a, const std::vector<float>& r)
{
  double se = 0, sr = 0;
  for (size_t i = 0; i < a.size(); ++i) { const double d = (double)a[i] - r[i]; se += d * d; sr += (double)r[i] * r[i]; }
  return 10 * std::log10(std::max(se, 1e-300) / std::max(sr, 1e-300));
}
static std::vector<float> ref(const char* id, int scale)
{
  namforge::NamA2Core c;
  c.load(*findDesc(id));
  c.prepare(48000.0, 256, scale);
  const std::vector<float> in = odrInput();
  std::vector<float> out(in.size(), 0.0f);
  c.process(in.data(), out.data(), static_cast<int>(in.size()));
  return out;
}

int main()
{
  std::vector<float> a, b;
  const void *fa = nullptr, *fb = nullptr;
  const int ua = odrRunA(a, &fa), ub = odrRunB(b, &fb);
  const double ea = esr(a, ref("p_KrakenParametric_KrakenParametric", 1)), eb = esr(b, ref("p_Peavey6505Parametric_Peavey6505Parametric", 2));
  const void* fm = reinterpret_cast<const void*>(&namforge::detectCpuTier);
  const bool merged = fa == fb && fb == fm;
  std::printf("ODR three TUs include NamEngine.h: A usesA2=%d ESR=%.1f dB | B usesA2=%d ESR=%.1f dB | inline detectCpuTier merged to one address=%d (A=%p B=%p main=%p)\n",
              ua, ea, ub, eb, (int)merged, fa, fb, fm);
  std::printf("ODR tier=%s\n", namforge::cpuTierName(namforge::detectCpuTier()));
  const bool ok = ua && ub && ea <= -110.0 && eb <= -110.0 && merged;
  std::printf("ODR %s\n", ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

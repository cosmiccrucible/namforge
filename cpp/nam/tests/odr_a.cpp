// ODR check, translation unit A: includes the engine header like a host node would.
#include "nam/NamEngine.h"
#include "registry.h"
#include "odr.h"

int odrRunA(std::vector<float>& out, const void** fnAddr)
{
  *fnAddr = reinterpret_cast<const void*>(&namforge::detectCpuTier);
  namforge::NamEngine e;
  e.load(*findDesc("p_KrakenParametric_KrakenParametric"), findDesc("p_KrakenParametric_KrakenParametricEco"));
  e.prepare(48000.0, 256, 1);
  const std::vector<float> in = odrInput();
  out.assign(in.size(), 0.0f);
  e.process(in.data(), out.data(), static_cast<int>(in.size()));
  return e.usesA2Engine() ? 1 : 0;
}

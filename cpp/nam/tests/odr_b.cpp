// ODR check, translation unit B: the same header, a different model and scale.
#include "nam/NamEngine.h"
#include "registry.h"
#include "odr.h"

int odrRunB(std::vector<float>& out, const void** fnAddr)
{
  *fnAddr = reinterpret_cast<const void*>(&namforge::detectCpuTier);
  namforge::NamEngine e;
  e.load(*findDesc("p_Peavey6505Parametric_Peavey6505Parametric"), findDesc("p_Peavey6505Parametric_Peavey6505ParametricEco"));
  e.prepare(48000.0, 256, 2);
  const std::vector<float> in = odrInput();
  out.assign(in.size(), 0.0f);
  e.process(in.data(), out.data(), static_cast<int>(in.size()));
  return e.usesA2Engine() ? 1 : 0;
}

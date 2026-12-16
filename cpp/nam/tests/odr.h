#pragma once
#include <vector>
#include <cstdint>
int odrRunA(std::vector<float>& out, const void** fnAddr);
int odrRunB(std::vector<float>& out, const void** fnAddr);
// Deterministic noise input (an impulse leaves a tiny output that is dominated by the prewarm offset).
inline std::vector<float> odrInput()
{
  std::vector<float> in(8192);
  std::uint32_t x = 12345u;
  for (float& v : in)
  {
    x = x * 1664525u + 1013904223u;
    v = (static_cast<float>(x >> 8) / 16777216.0f - 0.5f) * 0.4f;
  }
  return in;
}

// NamEngine test harness. Usage: ne_tests <mode> [model|all] [scales csv]
// Modes: info parity scale front policy group nan clamp xfade alloc stress guard timing
#include "ne_common.h"
#include "ne_parity.h"
#include "ne_front.h"
#include "ne_ported.h"
#include "ne_timing.h"
#include "ne_scale.h"

// ---- allocation counter: global operator new override ------------------------------------------------------------
void* operator new(std::size_t n)
{
  if (g_count.load(std::memory_order_relaxed)) g_allocs.fetch_add(1, std::memory_order_relaxed);
  void* p = std::malloc(n ? n : 1);
  if (!p) throw std::bad_alloc();
  return p;
}
void* operator new[](std::size_t n)
{
  if (g_count.load(std::memory_order_relaxed)) g_allocs.fetch_add(1, std::memory_order_relaxed);
  void* p = std::malloc(n ? n : 1);
  if (!p) throw std::bad_alloc();
  return p;
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

int main(int argc, char** argv)
{
  const std::string mode = argc > 1 ? argv[1] : "info";
  const std::string only = argc > 2 ? argv[2] : "";
  if (argc > 3)
  {
    const std::string a = argv[3];
    size_t pos = 0;
    while (pos < a.size())
    {
      size_t c = a.find(',', pos);
      if (c == std::string::npos) c = a.size();
      g_scales.push_back(std::atoi(a.substr(pos, c - pos).c_str()));
      pos = c + 1;
    }
  }
  if (mode == "info")
  {
    NamEngine e;
    int n;
    registry(n);
    std::printf("INFO engine isa=\"%s\" tier=%s descriptors=%d sizeof(NamEngine)=%zu\n", e.instructionSet(), cpuTierName(detectCpuTier()), n, sizeof(NamEngine));
#if defined(NAM_A2_SIMD_SCALAR)
    std::printf("INFO build: NAM_A2_SIMD_SCALAR\n");
#elif defined(NAM_A2_SIMD_X86_LEVEL)
    std::printf("INFO build: NAM_A2_SIMD_X86_LEVEL=%d\n", NAM_A2_SIMD_X86_LEVEL);
#else
    std::printf("INFO build: auto dispatch (no forcing macros)\n");
#endif
#if defined(__AVX2__)
    std::printf("INFO compiled with __AVX2__ defined (arch flag present)\n");
#else
    std::printf("INFO compiled WITHOUT __AVX2__ (no arch flag)\n");
#endif
    return 0;
  }
  if (mode == "parity") { parity::run(only); return parity::g_counts.fail ? 1 : 0; }
  if (mode == "scale") { scalecheck::run(only); return scalecheck::g_counts.fail ? 1 : 0; }
  if (mode == "front") { front::run(); return front::g_counts.fail ? 1 : 0; }
  if (mode == "timing") { timing::run(only); return 0; }
  return ported::run(mode, only);
}

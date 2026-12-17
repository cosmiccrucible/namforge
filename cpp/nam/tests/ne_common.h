// Shared helpers of the NamEngine test harness (included by ne_tests.cpp only).
#pragma once
#ifndef NAMFORGE_ENGINE_TEST_HOOKS
#define NAMFORGE_ENGINE_TEST_HOOKS
#endif
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "nam/NamEngine.h"
#include "registry.h"

using namespace namforge;

// ---- allocation counter (global operator new override lives in ne_tests.cpp) ----------------------------------
inline std::atomic<long> g_allocs{0};
inline std::atomic<bool> g_count{false};

// ---- per-model info and the Forge reference (NamA2Core) ------------------------------------------------------
struct ModelInfo
{
  const char* name;
  int C, IC, L, nw, nparams;
  const int* kernels;
  const float* weights;
  const float* pmin;
  const float* pmax;
  const ModelDesc* desc;
};
inline int weightCountOf(const ModelDesc& d)
{
  int nw = d.channels * d.input_channels;
  for (int l = 0; l < d.num_layers; ++l)
    nw += d.channels * d.channels * d.kernel_sizes[l] + d.channels + d.channels * d.input_channels
        + d.channels * d.channels + d.channels;
  nw += d.channels * d.head_kernel + 2;
  return nw;
}
inline ModelInfo infoOf(const ModelDesc& d)
{
  return ModelInfo{d.name, d.channels, d.input_channels, d.num_layers, weightCountOf(d), d.input_channels - 1,
                   d.kernel_sizes, d.weights, d.param_min, d.param_max, &d};
}
// A copy of a descriptor with other knob ranges (arrays with exactly numParams entries, or null).
inline ModelDesc descOf(const ModelInfo& m, const float* pmin = nullptr, const float* pmax = nullptr)
{
  ModelDesc d = *m.desc;
  if (pmin) d.param_min = pmin;
  if (pmax) d.param_max = pmax;
  return d;
}

struct ForgeIf
{
  virtual ~ForgeIf() {}
  virtual void prepare(int scale) = 0; // prepare + reset (prewarm) at the current params
  virtual void setParam(int i, float v) = 0;
  virtual float getParam(int i) = 0;
  virtual void process(const float* in, float* out, int n) = 0;
};
struct RefImpl : ForgeIf
{
  float lo_[8] = {0}, hi_[8] = {0};
  NamA2Core core;
  explicit RefImpl(const ModelDesc& d) { core.load(d); }
  RefImpl(const ModelDesc& d0, const float* lo, const float* hi)
  {
    for (int i = 0; i < 8; ++i) { lo_[i] = lo[i]; hi_[i] = hi[i]; }
    ModelDesc d = d0; d.param_min = lo_; d.param_max = hi_;
    core.load(d);
  }
  void prepare(int scale) override { core.prepare(48000.0, 512, scale); core.reset(); }
  void setParam(int i, float v) override { core.setModelParam(i, v); }
  float getParam(int i) override { return core.modelParam(i); }
  void process(const float* in, float* out, int n) override { core.process(in, out, n); }
};

// The four Kraken / Peavey parametric models of the prototype harness (pack descriptors).
struct Model
{
  const char* tag;
  const char* id;
  const ModelDesc& desc() const { return *findDesc(id); }
  ModelInfo info() const { return infoOf(desc()); }
  ForgeIf* mk() const { return new RefImpl(desc()); }
  ForgeIf* mkr(const float* lo, const float* hi) const { return new RefImpl(desc(), lo, hi); }
};
inline const Model* kModels()
{
  static const Model m[] = {
    {"kraken", "p_KrakenParametric_KrakenParametric"},
    {"krakeneco", "p_KrakenParametric_KrakenParametricEco"},
    {"peavey", "p_Peavey6505Parametric_Peavey6505Parametric"},
    {"peaveyeco", "p_Peavey6505Parametric_Peavey6505ParametricEco"},
  };
  return m;
}
constexpr int kNumModels = 4;

inline std::vector<int> g_scales;
inline std::vector<int> scalesOr(std::initializer_list<int> dflt)
{
  return g_scales.empty() ? std::vector<int>(dflt) : g_scales;
}

inline const int TOTAL = 480000;
inline std::vector<float> makeInput(int n = TOTAL, unsigned seed = 1234)
{
  std::vector<float> in(n);
  std::mt19937 rng(seed);
  std::uniform_real_distribution<float> dist(-0.2f, 0.2f);
  for (float& x : in) x = dist(rng);
  return in;
}
inline bool bitEq(const std::vector<float>& a, const std::vector<float>& b)
{
  return a.size() == b.size() && std::memcmp(a.data(), b.data(), a.size() * sizeof(float)) == 0;
}
struct Metric { double maxabs = 0, esr_db = 0, refpeak = 0; bool finite = true; };
inline Metric metric(const float* a, const float* r, int from, int to)
{
  double se = 0, sr = 0;
  Metric M;
  for (int k = from; k < to; ++k)
  {
    if (!std::isfinite(a[k])) M.finite = false;
    const double d = (double)a[k] - r[k];
    M.maxabs = std::max(M.maxabs, std::fabs(d));
    se += d * d;
    sr += (double)r[k] * r[k];
    M.refpeak = std::max(M.refpeak, (double)std::fabs(r[k]));
  }
  M.esr_db = 10 * std::log10(std::max(se, 1e-300) / std::max(sr, 1e-300));
  return M;
}
inline int rfOf(const ModelInfo& mi, int scale)
{
  static const int dil[23] = {1, 3, 7, 17, 41, 101, 239, 1, 3, 7, 17, 41, 101, 239, 1, 13, 1, 3, 7, 17, 41, 101, 239};
  int rfl = 15 * scale; // the head: 16 taps, scale apart
  for (int l = 0; l < mi.L; ++l) rfl += (mi.kernels[l] - 1) * dil[l] * scale;
  return rfl;
}
inline void fracParams(const ModelInfo& m, int k, float* p)
{
  static const double fixedF[3] = {0.0, 0.5, 1.0};
  for (int i = 0; i < m.nparams; ++i)
  {
    const double f = k < 3 ? fixedF[k] : (k == 3 ? (i % 2 == 0 ? 0.13 : 0.77) : (i % 2 == 0 ? 0.9 : 0.2));
    p[i] = (float)(m.pmin[i] + f * (m.pmax[i] - m.pmin[i]));
  }
}
// Suite result counters.
struct Counts { int pass = 0, fail = 0; };

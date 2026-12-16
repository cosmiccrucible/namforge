// Parity suite: NamEngine against the old NamA2Core for EVERY shipped model descriptor.
// Scales 1, 2, 4; block sizes 1, 64, 128, 1000 and an oversized 4000 (prepare gets maxBlock 1024); knobs
// min / mid / max / mixed and a mid-stream jump min -> max; both qualities where an Eco model exists.
// Criterion (as the prototype): zero-input prewarm on both sides, compare from sample 0, ESR in dB over the
// run; A2 backend passes at <= -110 dB and finite; the fallback backend must be bit-identical.
#pragma once
#include "ne_common.h"

namespace parity {

constexpr int N = 80000, T = 64000, kMaxBlockGiven = 1024;
inline const int kBlocks[] = {1, 64, 128, 1000, 4000};
struct Scenario { const char* name; int k0; int k1; }; // knob fractions via fracParams: 0 min,1 mid,2 max,3,4 mixed
inline const Scenario kScen[] = {{"min", 0, -1}, {"mid", 1, -1}, {"max", 2, -1}, {"mixed", 3, -1}, {"jump min->max", 0, 2}};

inline Counts g_counts;
inline double g_worstA2 = -1e9;
inline int g_bitExactRows = 0;

struct Cell
{
  double worst = -1e9, worstabs = 0;
  bool bitExact = true;
  int cases = 0;
  bool finite = true;
};

inline void refRun(const ModelDesc& d, int scale, const float* p0, const float* p1, const std::vector<float>& in, std::vector<float>& out)
{
  NamA2Core c;
  c.load(d);
  for (int i = 0; i < c.numParams(); ++i) c.setModelParam(i, p0[i]);
  c.prepare(48000.0, 512, scale); // resets: zero-input prewarm
  out.assign(N, 0.0f);
  if (!p1) { c.process(in.data(), out.data(), N); return; }
  c.process(in.data(), out.data(), T);
  for (int i = 0; i < c.numParams(); ++i) c.setModelParam(i, p1[i]);
  c.process(in.data() + T, out.data() + T, N - T);
}

// Run a NamEngine over the input. Returns the eng so the caller can read back state.
inline void engRun(NamEngine& eng, const std::vector<float>& in, std::vector<float>& out, int scale, int block, const float* p0,
                   const float* p1, int quality /* -1 none */)
{
  if (quality >= 0) eng.setQualityMode(quality);
  eng.prepare(48000.0, kMaxBlockGiven, scale);
  for (int i = 0; i < eng.numParams(); ++i) eng.setModelParam(i, p0[i]);
  eng.reset();
  out.assign(N, 0.0f);
  for (int pos = 0; pos < N;)
  {
    const int n = std::min(block, N - pos);
    if (p1 && pos == T)
      for (int i = 0; i < eng.numParams(); ++i) eng.setModelParam(i, p1[i]);
    eng.process(in.data() + pos, out.data() + pos, n);
    pos += n;
  }
}

inline void printRow(const char* label, const ModelDesc& d, int scale, const char* quality, const char* backend, const Cell& c, bool expectBitExact, const char* note)
{
  bool ok;
  char val[64];
  if (expectBitExact)
  {
    ok = c.bitExact && c.finite;
    std::snprintf(val, sizeof val, "bit-exact=%d", (int)c.bitExact);
    if (ok) ++g_bitExactRows;
  }
  else
  {
    ok = c.worst <= -110.0 && c.finite;
    std::snprintf(val, sizeof val, "worst=%.1f dB", c.worst);
    if (c.finite) g_worstA2 = std::max(g_worstA2, c.worst);
  }
  std::printf("PARITY %-34s C=%d np=%d scale=%d quality=%-5s backend=%-6s cases=%-3d %s maxabs=%.2e%s %s\n", label, d.channels,
              d.input_channels - 1, scale, quality, backend, c.cases, val, c.worstabs, note, ok ? "PASS" : "FAIL");
  std::fflush(stdout);
  if (ok) ++g_counts.pass; else ++g_counts.fail;
}

inline void accumulate(Cell& cell, const std::vector<float>& eo, const std::vector<float>& ro)
{
  const Metric m = metric(eo.data(), ro.data(), 0, N);
  cell.worst = std::max(cell.worst, m.esr_db);
  cell.worstabs = std::max(cell.worstabs, m.maxabs);
  cell.finite = cell.finite && m.finite;
  if (std::memcmp(eo.data(), ro.data(), eo.size() * sizeof(float)) != 0) cell.bitExact = false;
  ++cell.cases;
}

// Standalone: every descriptor on its own (Full-only NamEngine).
inline void doStandalone(const RegEntry& e, const std::vector<float>& in)
{
  const ModelDesc& d = *e.get();
  const ModelInfo mi = infoOf(d);
  NamEngine probe;
  probe.load(d);
  const bool a2 = probe.usesA2Engine();
  const char* backend = a2 ? "a2" : "legacy";
  std::vector<float> ro, eo;
  for (int scale : scalesOr({1, 2, 4}))
  {
    Cell cell;
    for (const Scenario& sc : kScen)
    {
      if (mi.nparams == 0 && &sc != &kScen[0]) break; // static model: one scenario
      float p0[8] = {0}, p1[8] = {0};
      fracParams(mi, sc.k0, p0);
      if (sc.k1 >= 0) fracParams(mi, sc.k1, p1);
      refRun(d, scale, p0, sc.k1 >= 0 ? p1 : nullptr, in, ro);
      for (int block : kBlocks)
      {
        NamEngine eng;
        eng.load(d);
        engRun(eng, in, eo, scale, block, p0, sc.k1 >= 0 ? p1 : nullptr, -1);
        accumulate(cell, eo, ro);
      }
    }
    char label[64];
    std::snprintf(label, sizeof label, "%s [%s]", e.id, e.src);
    printRow(label, d, scale, "full", backend, cell, !a2, a2 ? "" : " (fallback: must be bit-exact)");
  }
}

// A Full + Eco pair: both qualities, quality set before the first block (taken directly).
inline void doPair(const char* label, const char* fullId, const char* ecoId, const std::vector<float>& in)
{
  const ModelDesc& df = *findDesc(fullId);
  const ModelDesc& de = *findDesc(ecoId);
  const ModelInfo mi = infoOf(df);
  std::vector<float> rf, re, eo;
  for (int scale : scalesOr({1, 2, 4}))
  {
    Cell cellQ[2]; // [0]=Eco request, [1]=Full request
    bool locked = false;
    bool qmOk = true;
    for (const Scenario& sc : kScen)
    {
      float p0[8] = {0}, p1[8] = {0};
      fracParams(mi, sc.k0, p0);
      if (sc.k1 >= 0) fracParams(mi, sc.k1, p1);
      refRun(df, scale, p0, sc.k1 >= 0 ? p1 : nullptr, in, rf);
      refRun(de, scale, p0, sc.k1 >= 0 ? p1 : nullptr, in, re);
      for (int block : kBlocks)
        for (int q = 0; q < 2; ++q)
        {
          NamEngine eng;
          eng.load(df, &de);
          engRun(eng, in, eo, scale, block, p0, sc.k1 >= 0 ? p1 : nullptr, q);
          locked = eng.fullLocked();
          const int wantMode = (q == 1 && !locked) ? 1 : 0;
          if (eng.qualityMode() != wantMode) qmOk = false;
          accumulate(cellQ[q], eo, q == 1 && !locked ? rf : re);
        }
    }
    char note[96];
    std::snprintf(note, sizeof note, " tier=%s locked=%d qualityMode()ok=%d", cpuTierName(detectCpuTier()), (int)locked, (int)qmOk);
    char lab[96];
    std::snprintf(lab, sizeof lab, "%s", label);
    printRow(lab, de, scale, "eco", "a2", cellQ[0], false, note);
    printRow(lab, df, scale, locked ? "full*" : "full", "a2", cellQ[1], false, locked ? " (Full locked by tier: compared with Eco reference)" : note);
    if (!qmOk) { std::printf("PARITY %s scale=%d qualityMode() did not report the engine heard FAIL\n", label, scale); ++g_counts.fail; }
  }
}

inline void run(const std::string& only)
{
  const std::vector<float> in = makeInput(N, 4321);
  int n;
  const RegEntry* t = registry(n);
  std::printf("PARITY tier=%s isa=\"%s\" descriptors=%d\n", cpuTierName(detectCpuTier()), NamEngine().instructionSet(), n);
  for (int i = 0; i < n; ++i)
    if (only.empty() || only == "all" || only == t[i].id || only == t[i].ns)
      doStandalone(t[i], in);
  if (only.empty() || only == "all" || only == "pairs")
  {
    doPair("pair KrakenParametric [pack]", "p_KrakenParametric_KrakenParametric", "p_KrakenParametric_KrakenParametricEco", in);
    doPair("pair Peavey6505Parametric [pack]", "p_Peavey6505Parametric_Peavey6505Parametric", "p_Peavey6505Parametric_Peavey6505ParametricEco", in);
    doPair("pair Peavey6505 [gen]", "g_Peavey6505", "g_Peavey6505Eco", in);
  }
  std::printf("PARITY SUMMARY rows pass=%d fail=%d, worst A2 row %.1f dB, bit-exact fallback rows=%d %s\n", g_counts.pass, g_counts.fail,
              g_worstA2, g_bitExactRows, g_counts.fail ? "FAIL" : "ALL PASS");
}

} // namespace parity

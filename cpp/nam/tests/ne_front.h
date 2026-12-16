// Front-class suite: NamEngine API behaviour that hosts depend on (backend choice, static models, missing
// Eco, quality default and meaning, oversized and in-place blocks, allocation, lifecycle, groups).
#pragma once
#include "ne_common.h"

namespace front {

inline Counts g_counts;
inline void chk(bool ok, const char* what, const std::string& extra = "")
{
  std::printf("FRONT %s %s %s\n", what, extra.c_str(), ok ? "PASS" : "FAIL");
  std::fflush(stdout);
  if (ok) ++g_counts.pass; else ++g_counts.fail;
}
inline bool allZero(const std::vector<float>& v)
{
  for (float x : v) if (x != 0.0f) return false;
  return true;
}
// Bit-identical, except under gcc -ffast-math, which contracts and vectorises the crossfade per call structure
// (MSVC and clang are held exact by the pragma around NamParamDual): there 1e-6 is accepted.
inline bool sameOutput(const std::vector<float>& a, const std::vector<float>& b)
{
#if defined(__FAST_MATH__) && !defined(__clang__)
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); ++i)
    if (!(std::fabs((double)a[i] - b[i]) <= 1e-6)) return false;
  return true;
#else
  return bitEq(a, b);
#endif
}
inline const ModelDesc& D(const char* id) { return *findDesc(id); }

constexpr const char* kKrakenFull = "p_KrakenParametric_KrakenParametric";
constexpr const char* kKrakenEco = "p_KrakenParametric_KrakenParametricEco";
constexpr const char* kPeaveyFull = "p_Peavey6505Parametric_Peavey6505Parametric";
constexpr const char* kPeaveyEco = "p_Peavey6505Parametric_Peavey6505ParametricEco";
// Fallback-path fixture: a non-A2 shape (8 layers, 4 channels), static (input_channels 1, 0 knobs).
constexpr const char* kFallbackStatic = "g_StaticProbe";
// A2-shaped static fixture (23 layers, 8 channels, input_channels 1, 0 knobs).
constexpr const char* kStaticA2 = "g_KrakenFull";

inline void backendTable()
{
  int n;
  const RegEntry* t = registry(n);
  int a2 = 0, legacy = 0, bad = 0;
  for (int i = 0; i < n; ++i)
  {
    const ModelDesc& d = *t[i].get();
    NamEngine e;
    const bool loaded = e.load(d);
    const char* why = detail::a2Mismatch(d);
    const bool ok = loaded && e.usesA2Engine() == (why == nullptr) && e.numParams() == d.input_channels - 1;
    if (!ok) ++bad;
    (e.usesA2Engine() ? a2 : legacy)++;
    std::printf("FRONT backend %-52s -> %-6s layers=%d C=%d IC=%d head_k=%d act=%d%s%s\n", t[i].id, e.usesA2Engine() ? "a2" : "legacy",
                d.num_layers, d.channels, d.input_channels, d.head_kernel, d.activation, why ? " reason: " : "", why ? why : "");
  }
  chk(bad == 0, "backend choice matches the A2 fit rule for every descriptor", "a2=" + std::to_string(a2) + " legacy=" + std::to_string(legacy));
  NamEngine r;
  r.load(D(kFallbackStatic));
  chk(!r.usesA2Engine() && r.loaded() && r.numParams() == 0, "non-A2 static model (StaticProbe) takes the NamA2Core fallback");
  for (const char* id : {kStaticA2})
  {
    NamEngine s;
    s.load(D(id));
    chk(s.usesA2Engine() && s.numParams() == 0, "static model (input_channels 1, 0 knobs) runs on the A2 engine", id);
  }
  NamEngine none;
  chk(!none.loaded() && !none.usesA2Engine() && none.numParams() == 0 && !none.hasEco(), "before load(): nothing loaded");
}

inline void noEco(const std::vector<float>& in)
{
  const ModelDesc& d = D(kKrakenFull);
  for (int scale : {1, 4})
  {
    NamEngine e;
    e.load(d);
    e.testForceTier(CpuTier::Sse2); // would lock a pair at scale 4; there is no Eco to fall back to
    e.setQualityMode(0);
    e.prepare(48000.0, 512, scale);
    NamParamEngine ref(d);
    ref.prepare(48000.0, 512, scale);
    std::vector<float> o(8192), r(8192);
    for (int i = 0; i < 8192; i += 128) { e.process(in.data() + i, o.data() + i, 128); ref.process(in.data() + i, r.data() + i, 128); }
    const NamEngine::SwitchInfo si = e.switchInfo();
    chk(!e.hasEco() && e.qualityMode() == 1 && !e.fullLocked() && bitEq(o, r) && si.state == SwitchState::Steady && si.active == Quality::Full,
        "no Eco: Full only, setQualityMode(0) ignored, runs Full even where a pair would lock", "scale=" + std::to_string(scale));
  }
  // an Eco descriptor with zero layers counts as "no Eco" (the old rule)
  ModelDesc empty{};
  NamEngine e2;
  e2.load(d, &empty);
  chk(!e2.hasEco() && e2.usesA2Engine(), "an Eco descriptor with 0 layers is no Eco");
}

inline void qualitySemantics(const std::vector<float>& in)
{
  const ModelDesc& df = D(kKrakenFull);
  const ModelDesc& de = D(kKrakenEco);
  for (int scale : {1, 4})
  {
    char tag[64];
    std::snprintf(tag, sizeof tag, "scale=%d", scale);
    // default quality is Standard/Full wherever the tier allows it
    {
      NamEngine e;
      e.load(df, &de);
      const bool allowed = fullQualityAllowed(detectCpuTier(), scale);
      e.prepare(48000.0, 512, scale);
      std::vector<float> o(256);
      const int before = e.qualityMode();
      e.process(in.data(), o.data(), 256);
      chk(e.hasEco() && before == (allowed ? 1 : 0) && e.qualityMode() == before && e.fullLocked() == !allowed,
          "default quality is Standard/Full (0 = Eco only where the CPU tier locks Full)", std::string(tag) + " tier=" + cpuTierName(detectCpuTier()));
    }
    // qualityMode() reports the engine being heard, not the request
    {
      NamEngine e;
      e.load(df, &de);
      e.testForceTier(CpuTier::Avx2Fma);
      e.setFadeMs(2.0);
      e.prepare(48000.0, 512, scale);
      std::vector<float> o(512);
      e.process(in.data(), o.data(), 512);           // leave the fresh state
      e.setQualityMode(0);
      e.process(in.data() + 512, o.data(), 512);
      NamEngine::SwitchInfo s1 = e.switchInfo();
      const int q1 = e.qualityMode();
      int blocks = 0;
      while (e.switchInfo().state != SwitchState::Steady && blocks < 4000) { e.process(in.data() + 1024, o.data(), 512); ++blocks; }
      const NamEngine::SwitchInfo s2 = e.switchInfo();
      chk(s1.state == SwitchState::Warming && s1.active == Quality::Full && s1.target == Quality::Eco && q1 == 1 && s2.state == SwitchState::Steady
              && s2.active == Quality::Eco && e.qualityMode() == 0 && blocks > 0,
          "qualityMode() reports the engine heard: Full while warming/fading, Eco after the switch", std::string(tag) + " blocks_to_complete=" + std::to_string(blocks));
    }
    // fresh start: quality before the first block is taken directly, == a plain engine of that model
    {
      NamEngine e;
      e.load(df, &de);
      e.testForceTier(CpuTier::Avx2Fma);
      e.prepare(48000.0, 512, scale);
      e.setQualityMode(0);
      NamParamEngine pe(de);
      pe.prepare(48000.0, 512, scale);
      std::vector<float> o(4096), r(4096);
      for (int i = 0; i < 4096; i += 64) { e.process(in.data() + i, o.data() + i, 64); pe.process(in.data() + i, r.data() + i, 64); }
      const bool a = e.qualityMode() == 0 && e.switchInfo().state == SwitchState::Steady && bitEq(o, r);
      e.reset();
      e.setQualityMode(1);
      e.process(in.data(), o.data(), 64);
      const bool b = e.qualityMode() == 1 && e.switchInfo().state == SwitchState::Steady;
      chk(a && b, "fresh start: quality set before the first block (after prepare or reset) is taken directly", tag);
    }
    // load() restores the Standard default
    {
      NamEngine e;
      e.load(df, &de);
      e.testForceTier(CpuTier::Avx2Fma);
      e.setQualityMode(0);
      e.load(df, &de);
      e.testForceTier(CpuTier::Avx2Fma);
      e.prepare(48000.0, 512, scale);
      chk(e.qualityMode() == 1, "load() restores the Standard/Full default", tag);
    }
  }
}

// Same audio through one big call, 64-sample calls and in place: bit-identical, also across a quality switch.
inline void blocksAndInPlace(const std::vector<float>& in)
{
  struct Case { const char* name; const char* full; const char* eco; };
  const Case cases[] = {{"Kraken pair", kKrakenFull, kKrakenEco}, {"Peavey pair", kPeaveyFull, kPeaveyEco}, {"Kraken Full only", kKrakenFull, nullptr},
                        {"static fallback", kFallbackStatic, nullptr}, {"Kraken Full static", kStaticA2, nullptr}};
  const int total = 20000, req = 1024;
  for (const Case& c : cases)
    for (int scale : {1, 4})
    {
      auto make = [&](NamEngine& e) {
        e.load(D(c.full), c.eco ? &D(c.eco) : nullptr);
        e.testForceTier(CpuTier::Avx2Fma);
        e.setFadeMs(2.0);
        e.prepare(48000.0, 64, scale);
        for (int p = 0; p < e.numParams(); ++p) e.setModelParam(p, 0.37f);
        e.reset();
      };
      auto drive = [&](NamEngine& e, std::vector<float>& io, bool inPlace, int chunk) {
        std::vector<float> out(total);
        std::vector<float> buf = in;
        buf.resize(total);
        for (int pos = 0; pos < total;)
        {
          if (pos == req && c.eco) e.setQualityMode(0);
          const int stop = pos < req ? req : total;
          const int n = std::min(chunk > 0 ? chunk : stop - pos, stop - pos);
          if (inPlace) e.process(buf.data() + pos, buf.data() + pos, n);
          else e.process(in.data() + pos, out.data() + pos, n);
          pos += n;
        }
        io = inPlace ? buf : out;
      };
      NamEngine a, b, cEng, dEng;
      make(a); make(b); make(cEng); make(dEng);
      std::vector<float> oa, ob, oc, od;
      // one call per segment (far above the maxBlock given to prepare), 64-sample calls, in place, 7-sample calls
      std::vector<float> first(in.begin(), in.begin() + total);
      drive(a, oa, false, 0);
      drive(b, ob, false, 64);
      drive(cEng, oc, true, 0);
      drive(dEng, od, false, 7);
      std::vector<float> a2(oa.begin(), oa.begin() + total);
      // 7-sample calls start the switch on a different grid; compare it with the quality request at 1024 (a
      // multiple of 7? no) only for steady state parts: so check bit equality for a, b, c and just finiteness for d.
      bool fin = true;
      for (float x : od) fin = fin && std::isfinite(x);
      double md = 0;
      for (size_t i = 0; i < oa.size(); ++i) md = std::max({md, (double)std::fabs(oa[i] - ob[i]), (double)std::fabs(oa[i] - oc[i]), (double)std::fabs(oa[i] - od[i])});
      chk(sameOutput(oa, ob) && sameOutput(oa, oc) && sameOutput(oa, od) && fin && !allZero(oa), "blocks above maxBlock, 64-sample blocks and in-place give identical output (incl. a quality switch)",
          std::string(c.name) + " scale=" + std::to_string(scale) + " max_diff=" + std::to_string(md));
    }
}

inline void allocations(const std::vector<float>& in)
{
  struct Case { const char* name; const char* full; const char* eco; };
  const Case cases[] = {{"Kraken pair", kKrakenFull, kKrakenEco}, {"Peavey pair", kPeaveyFull, kPeaveyEco}, {"Kraken Full only", kKrakenFull, nullptr},
                        {"static fallback", kFallbackStatic, nullptr}};
  for (const Case& c : cases)
    for (int scale : {1, 4})
    {
      NamEngine e;
      e.load(D(c.full), c.eco ? &D(c.eco) : nullptr);
      e.testForceTier(CpuTier::Avx2Fma);
      e.setFadeMs(2.0);
      e.prepare(48000.0, 128, scale);
      std::vector<float> o(6000);
      std::vector<float> buf(in.begin(), in.begin() + 6000);
      std::mt19937 rng(5);
      int switches = 0;
      g_allocs = 0;
      g_count = true;
      for (int i = 0; i < 1500; ++i)
      {
        if (rng() % 100 < 7) { e.setQualityMode(e.qualityMode() == 1 ? 0 : 1); ++switches; }
        for (int p = 0; p < e.numParams(); ++p) e.setModelParam(p, 0.1f * (float)(rng() % 10));
        float grp[2] = {0.3f, 0.6f};
        e.setModelParams(0, grp, 2);
        e.setModelParamsFromAudioThread(0, grp, 2);
        (void)e.qualityMode(); (void)e.switchInfo(); (void)e.fullLocked(); (void)e.cpuTier(); (void)e.numParams(); (void)e.usesA2Engine();
        const int n = (i % 50 == 0) ? 5000 : (int)(rng() % 701); // 0..700, sometimes far above maxBlock 128
        if (i % 3 == 0) e.process(buf.data(), buf.data(), n);
        else e.process(in.data() + (i % 100) * 50, o.data(), n);
      }
      g_count = false;
      chk(g_allocs.load() == 0, "no allocation in process/setModelParam(s)/setQualityMode/queries (blocks 0..700 and 5000, in place, switches)",
          std::string(c.name) + " scale=" + std::to_string(scale) + " new_calls=" + std::to_string(g_allocs.load()) + " quality_requests=" + std::to_string(switches));
    }
}

inline void lifecycle(const std::vector<float>& in)
{
  // process before prepare / after a failed prepare outputs zeros
  {
    NamEngine e;
    e.load(D(kKrakenFull), &D(kKrakenEco));
    std::vector<float> o(256, 1.0f);
    e.process(in.data(), o.data(), 256);
    const bool z1 = allZero(o);
    const bool p0 = e.prepare(48000.0, 512, 0); // scale 0 -> 1, as NamA2Core
    const bool p17 = e.prepare(48000.0, 512, 17);
    std::fill(o.begin(), o.end(), 1.0f);
    e.process(in.data(), o.data(), 256);
    const bool z2 = allZero(o);
    NamEngine l; // the fallback has no scale limit
    l.load(D(kFallbackStatic));
    const bool pl = l.prepare(48000.0, 512, 17);
    chk(z1 && p0 && !p17 && z2 && pl, "unprepared / failed prepare outputs zeros; scale 0 is 1; scale 17 fails the A2 backend only", "");
  }
  // reload a different model on the same object, prepare twice
  {
    NamEngine e;
    e.load(D(kKrakenFull), &D(kKrakenEco));
    e.prepare(48000.0, 512, 1);
    const int np1 = e.numParams();
    e.load(D(kFallbackStatic));
    const bool legacyNow = !e.usesA2Engine() && !e.hasEco() && e.numParams() == 0 && !e.prepared();
    e.prepare(48000.0, 512, 1);
    e.prepare(48000.0, 256, 2);
    std::vector<float> o(512);
    e.process(in.data(), o.data(), 512);
    e.load(D(kPeaveyFull), &D(kPeaveyEco));
    e.prepare(48000.0, 512, 2);
    e.prepare(48000.0, 512, 4);
    e.process(in.data(), o.data(), 512);
    chk(np1 == 1 && legacyNow && e.usesA2Engine() && e.hasEco() && e.numParams() >= 1 && !allZero(o), "load() again swaps backends; prepare() again re-prepares", "");
  }
  // descriptor arrays are copied at load (A2 backend): scribbling over them afterwards changes nothing
  {
    const ModelDesc& d = D(kKrakenFull);
    const ModelDesc& de = D(kKrakenEco);
    auto copyOf = [](const ModelDesc& s, std::vector<float>& w, std::vector<float>& lo, std::vector<float>& hi) {
      ModelDesc c = s;
      const int nw = weightCountOf(s);
      w.assign(s.weights, s.weights + nw);
      lo.assign(s.param_min, s.param_min + (s.input_channels - 1));
      hi.assign(s.param_max, s.param_max + (s.input_channels - 1));
      c.weights = w.data(); c.param_min = lo.data(); c.param_max = hi.data();
      return c;
    };
    std::vector<float> w1, l1, h1, w2, l2, h2;
    ModelDesc c1 = copyOf(d, w1, l1, h1), c2 = copyOf(de, w2, l2, h2);
    NamEngine a, b;
    a.load(d, &de);
    b.load(c1, &c2);
    for (auto* v : {&w1, &l1, &h1, &w2, &l2, &h2}) std::fill(v->begin(), v->end(), 9.0f);
    a.testForceTier(CpuTier::Avx2Fma); b.testForceTier(CpuTier::Avx2Fma);
    a.prepare(48000.0, 512, 1); b.prepare(48000.0, 512, 1);
    for (int p = 0; p < a.numParams(); ++p) { a.setModelParam(p, 0.42f); b.setModelParam(p, 0.42f); }
    std::vector<float> oa(4096), ob(4096);
    for (int i = 0; i < 4096; i += 128) { a.process(in.data() + i, oa.data() + i, 128); b.process(in.data() + i, ob.data() + i, 128); }
    chk(bitEq(oa, ob) && !allZero(oa), "A2 backend copies weights and knob ranges at load (descriptor storage may be freed)", "");
  }
}

inline void groups(const std::vector<float>& in)
{
  for (const char* id : {kKrakenFull, kPeaveyFull})
  {
    NamEngine a, b, c;
    for (NamEngine* e : {&a, &b, &c}) { e->load(D(id), &D(id == kKrakenFull ? kKrakenEco : kPeaveyEco)); e->testForceTier(CpuTier::Avx2Fma); e->prepare(48000.0, 512, 1); }
    const int np = a.numParams();
    std::vector<float> oa(8192), ob(8192), oc(8192);
    for (int i = 0, k = 0; i < 8192; i += 128, ++k)
    {
      float v[8];
      for (int p = 0; p < np; ++p) v[p] = 0.05f + 0.09f * (float)((k + p) % 10);
      for (int p = 0; p < np; ++p) a.setModelParam(p, v[p]);
      b.setModelParams(0, v, np);
      c.setModelParamsFromAudioThread(0, v, np);
      a.process(in.data() + i, oa.data() + i, 128);
      b.process(in.data() + i, ob.data() + i, 128);
      c.process(in.data() + i, oc.data() + i, 128);
    }
    chk(np >= 1 && bitEq(oa, ob) && bitEq(oa, oc), "setModelParams / setModelParamsFromAudioThread == setModelParam per knob (NamEngine)", id);
  }
}

// NaN knob values are dropped on the fallback backend too (NamA2Core's clamp lets them through).
inline void legacyNan(const std::vector<float>& in)
{
  const ModelDesc& d = D("g_PeaveyEco6"); // 6 channels: not A2-shaped, has 2 knobs
  const float qn = std::numeric_limits<float>::quiet_NaN();
  std::uint32_t sb = 0x7fa00000u, ab = 0xffffffffu;
  float snan, anan;
  std::memcpy(&snan, &sb, 4);
  std::memcpy(&anan, &ab, 4);
  const float nans[4] = {qn, -qn, snan, anan};
  for (int k = 0; k < 4; ++k)
  {
    NamEngine a, b;
    a.load(d);
    b.load(d);
    a.prepare(48000.0, 512, 1);
    b.prepare(48000.0, 512, 1);
    const bool legacy = !a.usesA2Engine() && a.numParams() == 2;
    std::vector<float> oa(8192), ob(8192);
    bool finite = true;
    for (int i = 0, blk = 0; i < 8192; i += 128, ++blk)
    {
      for (int p = 0; p < 2; ++p)
      {
        const float v = d.param_min[p] + (0.2f + 0.15f * ((blk / 8 + p) % 5)) * (d.param_max[p] - d.param_min[p]);
        if (blk % 8 == 0) { a.setModelParam(p, v); b.setModelParam(p, v); }
        if (blk % 3 == 1) b.setModelParam(p, nans[k]);
      }
      float g[2] = {nans[k], 0.5f * (d.param_min[1] + d.param_max[1])};
      if (blk % 5 == 2) b.setModelParams(0, g, 2), a.setModelParams(1, g + 1, 1);
      a.process(in.data() + i, oa.data() + i, 128);
      b.process(in.data() + i, ob.data() + i, 128);
    }
    for (float x : ob) finite = finite && std::isfinite(x);
    chk(legacy && finite && bitEq(oa, ob), "fallback backend drops NaN knob values (single and group)", "g_PeaveyEco6 nan_kind=" + std::to_string(k));
  }
}

inline void run()
{
  const std::vector<float> in = makeInput(30000, 99);
  backendTable();
  noEco(in);
  qualitySemantics(in);
  blocksAndInPlace(in);
  allocations(in);
  lifecycle(in);
  groups(in);
  legacyNan(in);
  std::printf("FRONT SUMMARY pass=%d fail=%d %s\n", g_counts.pass, g_counts.fail, g_counts.fail ? "FAIL" : "ALL PASS");
}

} // namespace front

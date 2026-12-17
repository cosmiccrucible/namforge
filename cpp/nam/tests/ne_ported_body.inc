// ---- 2b. clamp equivalence -----------------------------------------------------------------------
static void doClamp(const Model& M, const std::vector<float>& in)
{
  ModelInfo mi = M.info();
  const float inf = std::numeric_limits<float>::infinity();
  for (int range = 0; range < 3; ++range) {
    float lo[8] = {0}, hi[8] = {0};
    for (int i = 0; i < mi.nparams; ++i) {
      const float a = mi.pmin[i], b = mi.pmax[i], mid = 0.5f * (a + b);
      if (range == 0) { lo[i] = a; hi[i] = b; } else if (range == 1) { lo[i] = b; hi[i] = a; } else { lo[i] = hi[i] = mid; }
    }
    const char* rn[] = {"normal", "reversed", "zero-span"};
    int readMismatch = 0, cases = 0; double worst = -1e9, worstabs = 0;
    for (int j = 0; j < 10; ++j) {
      ForgeIf* f = M.mkr(lo, hi); NamParamEngine w(descOf(mi, lo, hi));
      for (int i = 0; i < mi.nparams; ++i) {
        const float a = std::min(mi.pmin[i], mi.pmax[i]), b = std::max(mi.pmin[i], mi.pmax[i]), span = b - a;
        const float vals[10] = {a - 1e6f, a - 0.5f * span, a, 0.5f * (a + b), b, b + 0.5f * span, 1e30f, -1e30f, inf, -inf};
        const float v = vals[(i + j) % 10];
        f->setParam(i, v); w.setModelParam(i, v);
      }
      for (int i = 0; i < mi.nparams; ++i) {
        float fr = f->getParam(i), wr = w.modelParam(i);
        if (std::memcmp(&fr, &wr, sizeof(float)) != 0) ++readMismatch;
      }
      f->prepare(1); w.prepare(48000.0, 512, 1);
      std::vector<float> ro(4096), eo(4096);
      for (int i = 0; i < 4096; i += 128) { f->process(in.data() + i, ro.data() + i, 128); w.process(in.data() + i, eo.data() + i, 128); }
      Metric m = metric(eo.data(), ro.data(), 0, 4096); worst = std::max(worst, m.esr_db); worstabs = std::max(worstabs, m.maxabs); ++cases;
      delete f;
    }
    ne_printf("CLAMP model=%s range=%s cases=%d readback_mismatch=%d worst ESR=%.2f dB maxabs=%.2e %s\n", mi.name, rn[range], cases, readMismatch, worst, worstabs,
      (readMismatch == 0 && worst <= -110.0) ? "PASS" : "FAIL");
  }
}

// ---- NaN knob values are dropped (owner decision 2026-12-16) ---------------------------------------
static void doNan(const Model& M, const std::vector<float>& in)
{
  ModelInfo mi = M.info();
  const float qn = std::numeric_limits<float>::quiet_NaN();
  float nans[4]; nans[0] = qn; nans[1] = -qn;
  { std::uint32_t b = 0x7fa00000u; std::memcpy(&nans[2], &b, 4); } // signalling NaN
  { std::uint32_t b = 0xffffffffu; std::memcpy(&nans[3], &b, 4); } // all-ones NaN
  for (int scale : {1, 4}) {
    for (int k = 0; k < 4; ++k) {
      NamParamEngine a(descOf(mi)), b(descOf(mi));
      a.prepare(48000.0, 512, scale); b.prepare(48000.0, 512, scale);
      std::vector<float> oa(8192), ob(8192);
      bool readOk = true, finite = true;
      for (int i = 0, blk = 0; i < 8192; i += 128, ++blk) {
        if (blk % 16 == 0)
          for (int p = 0; p < mi.nparams; ++p) {
            const float v = mi.pmin[p] + (0.2f + 0.15f * ((blk / 16 + p) % 5)) * (mi.pmax[p] - mi.pmin[p]);
            a.setModelParam(p, v); b.setModelParam(p, v);
          }
        if (blk % 3 == 1)
          for (int p = 0; p < mi.nparams; ++p) {
            const float before = b.modelParam(p);
            b.setModelParam(p, nans[k]);
            const float after = b.modelParam(p);
            if (std::memcmp(&before, &after, 4) != 0) readOk = false;
          }
        a.process(in.data() + i, oa.data() + i, 128); b.process(in.data() + i, ob.data() + i, 128);
      }
      for (float x : ob) if (!std::isfinite(x)) finite = false;
      const bool same = std::memcmp(oa.data(), ob.data(), oa.size() * sizeof(float)) == 0;
      ne_printf("NAN model=%s scale=%d nan_kind=%d value_kept=%d output_finite=%d output_bit_equal_to_no_nan_run=%d %s\n", mi.name, scale, k,
        (int)readOk, (int)finite, (int)same, (readOk && finite && same) ? "PASS" : "FAIL");
    }
  }
}

// ---- knob groups apply whole (owner decision 2026-12-16) -------------------------------------------
static void doGroup(const Model& M, const std::vector<float>& in)
{
  ModelInfo mi = M.info();
  const int np = mi.nparams;
  // Deterministic: a stalled writer and NO audio-thread group: reset() and prepare() must use the last whole
  // set (prepare: the knob midpoints), never uninitialised or torn values. (QC round 3 regression test.)
  {
    NamParamEngine e(descOf(mi)); e.prepare(48000.0, 512, 1);
    float X[8], W[8], mid[8];
    for (int p = 0; p < np; ++p) { X[p] = mi.pmin[p] + 0.3f * (mi.pmax[p] - mi.pmin[p]); W[p] = mi.pmin[p] + 0.7f * (mi.pmax[p] - mi.pmin[p]); mid[p] = 0.5f * (mi.pmin[p] + mi.pmax[p]); }
    std::vector<float> o(64);
    e.setModelParams(0, X, np); e.process(in.data(), o.data(), 64);
    bool ok = true;
    e.testHoldGroupLock(true);
    for (int p = 0; p < np; ++p) e.setModelParam(p, W[p]); // the stalled writer's partial stores
    e.reset();
    for (int p = 0; p < np; ++p) ok = ok && e.appliedParam(p) == X[p];
    e.process(in.data(), o.data(), 64);
    for (int p = 0; p < np; ++p) ok = ok && e.appliedParam(p) == X[p];
    e.testHoldGroupLock(false);
    e.process(in.data(), o.data(), 64);                 // the finished group is picked up
    for (int p = 0; p < np; ++p) ok = ok && e.appliedParam(p) == W[p];
    NamParamEngine f(descOf(mi));
    f.testHoldGroupLock(true);
    ok = ok && f.prepare(48000.0, 512, 1);              // prepare with the lock held: midpoints
    for (int p = 0; p < np; ++p) ok = ok && f.appliedParam(p) == mid[p];
    NamParamEngine g(descOf(mi)); g.prepare(48000.0, 512, 1);
    std::vector<float> of(4096), og(4096);
    for (int i = 0; i < 4096; i += 64) { f.process(in.data() + i, of.data() + i, 64); g.process(in.data() + i, og.data() + i, 64); }
    ok = ok && std::memcmp(of.data(), og.data(), of.size() * sizeof(float)) == 0; // same as a normal prepare
    f.testHoldGroupLock(false);
    ne_printf("GROUP-STALL-RESET model=%s %s\n", mi.name, ok ? "PASS" : "FAIL");
  }
  // Dual: an audio-thread group kept on the inactive engine must be published by the per-block pump, so a
  // later UI write wins after a quality switch (QC round 3 N1).
  {
    const int fi = (std::strcmp(M.tag, "peavey") == 0) ? 2 : -1; // the Peavey Full + Eco pair, run once
    if (fi >= 0) {
      ModelInfo mf = kModels()[2].info(), me = kModels()[3].info();
      NamParamDual d(descOf(mf), descOf(me));
      bool ok = d.prepare(48000.0, 512, 1, CpuTier::Avx2Fma);
      float P[8], U[8];
      for (int p = 0; p < np; ++p) { P[p] = mi.pmin[p] + 0.25f * (mi.pmax[p] - mi.pmin[p]); U[p] = mi.pmin[p] + 0.75f * (mi.pmax[p] - mi.pmin[p]); }
      std::vector<float> o(64);
      d.setQuality(Quality::Full); d.process(in.data(), o.data(), 64);   // Full active, Eco inactive
      d.testHoldGroupLock(true);
      d.setModelParamsFromAudioThread(0, P, np);                               // kept on both engines
      d.testHoldGroupLock(false);
      d.process(in.data(), o.data(), 64);                                      // pump publishes Eco's kept group
      d.setModelParams(0, U, np);                                              // newer UI write
      d.setQuality(Quality::Eco); d.process(in.data(), o.data(), 64);   // switch: Eco must run U, not P
      for (int p = 0; p < np; ++p) ok = ok && d.testAppliedParam(Quality::Eco, p) == U[p] && d.modelParam(p) == U[p];
      d.setQuality(Quality::Full); d.process(in.data(), o.data(), 64);
      for (int p = 0; p < np; ++p) ok = ok && d.testAppliedParam(Quality::Full, p) == U[p];
      ne_printf("GROUP-DUAL-PUMP model=%s %s\n", mi.name, ok ? "PASS" : "FAIL");
    }
  }
  // Edge cases (any model): out-of-range indices, NaN and overflow-prone ranges inside a group.
  {
    NamParamEngine e(descOf(mi)); e.prepare(48000.0, 512, 1);
    float before[8]; for (int p = 0; p < np; ++p) before[p] = e.modelParam(p);
    const float qn = std::numeric_limits<float>::quiet_NaN();
    float v[12] = {0.123f, qn}; for (int k = 2; k < 12; ++k) v[k] = 1e30f;
    e.setModelParams(-1, v, 12);                       // idx -1 skipped, knob 0 <- NaN (dropped), knobs 1.. clamped
    bool ok = e.modelParam(0) == before[0];
    for (int p = 1; p < np; ++p) ok = ok && e.modelParam(p) == std::max(mi.pmin[p], mi.pmax[p]);
    e.setModelParams(0, nullptr, 3); e.setModelParams(0, v, 0); e.setModelParams(0, v, -5); e.setModelParams(np, v, 3);
    e.setModelParams(-100, v, 50); e.setModelParams(2147483647 - 1, v, 12); e.setModelParams(-2147483647 - 1, v, 12);
    ok = ok && e.modelParam(0) == before[0];
    for (int p = 1; p < np; ++p) ok = ok && e.modelParam(p) == std::max(mi.pmin[p], mi.pmax[p]);
    std::vector<float> o(64); e.process(in.data(), o.data(), 64);
    for (int p = 0; p < np; ++p) ok = ok && e.appliedParam(p) == e.modelParam(p);
    e.setModelParamsFromAudioThread(0, v + 2, np); e.process(in.data(), o.data(), 64);
    ok = ok && e.modelParam(0) == std::max(mi.pmin[0], mi.pmax[0]) && e.appliedParam(0) == e.modelParam(0);
    ne_printf("GROUP-EDGE model=%s %s\n", mi.name, ok ? "PASS" : "FAIL");
  }
  if (np < 2) { ne_printf("GROUP model=%s nparams=%d: concurrency cases need 2+ knobs, skipped\n", mi.name, np); return; }
  // Deterministic: a writer stalled mid-group (lock held) must not stop an audio-thread group, a reset or a
  // Dual switch, and must never let part of its own group through.
  {
    NamParamEngine e(descOf(mi)); e.prepare(48000.0, 512, 1);
    float X[8], Y[8], Z[8];
    for (int p = 0; p < np; ++p) { X[p] = mi.pmin[p] + 0.3f * (mi.pmax[p] - mi.pmin[p]); Y[p] = mi.pmin[p] + 0.6f * (mi.pmax[p] - mi.pmin[p]); Z[p] = mi.pmin[p] + 0.9f * (mi.pmax[p] - mi.pmin[p]); }
    e.setModelParams(0, X, np);
    std::vector<float> o(64);
    e.process(in.data(), o.data(), 64);
    bool ok = true;
    for (int p = 0; p < np; ++p) ok = ok && e.appliedParam(p) == X[p];
    e.testHoldGroupLock(true);                          // a writer stalls inside its group...
    e.setModelParam(0, Z[0]);                           // ...and stores half of a group (knob 0 only)
    e.process(in.data(), o.data(), 64);                 // the half group must not apply
    for (int p = 0; p < np; ++p) ok = ok && e.appliedParam(p) == X[p];
    e.setModelParamsFromAudioThread(0, Y, np);          // audio-thread group while the lock is held
    ok = ok && e.testHasPendingGroup();
    e.process(in.data(), o.data(), 64);                 // applies whole, in its own block, without waiting
    for (int p = 0; p < np; ++p) ok = ok && e.appliedParam(p) == Y[p];
    e.reset();                                          // reset with the lock held: no wait, keeps Y
    for (int p = 0; p < np; ++p) ok = ok && e.appliedParam(p) == Y[p];
    e.testHoldGroupLock(false);                         // the stalled writer finishes
    e.process(in.data(), o.data(), 64);                 // pending Y is published and still the newest
    ok = ok && !e.testHasPendingGroup();
    for (int p = 0; p < np; ++p) ok = ok && e.appliedParam(p) == Y[p] && e.modelParam(p) == Y[p];
    ne_printf("GROUP-STALL model=%s %s\n", mi.name, ok ? "PASS" : "FAIL");
  }

  float A[8], B[8], C[8];
  for (int p = 0; p < np; ++p) {
    A[p] = mi.pmin[p] + 0.2f * (mi.pmax[p] - mi.pmin[p]);
    B[p] = mi.pmin[p] + 0.8f * (mi.pmax[p] - mi.pmin[p]);
    C[p] = mi.pmin[p] + 0.5f * (mi.pmax[p] - mi.pmin[p]);
  }
  // mode 0: UI-thread groups; 1: per-knob control; 2: UI groups + setModelParamsFromAudioThread(C) every 5th block
  for (int mode = 0; mode < 3; ++mode) {
    NamParamEngine e(descOf(mi));
    e.prepare(48000.0, 512, 1);
    e.setModelParams(0, A, np);
    std::atomic<bool> stop{false};
    std::atomic<long> writes{0};
    std::thread w([&] {
      long k = 0;
      while (!stop.load(std::memory_order_relaxed)) {
        const float* S = (k & 1) ? B : A;
        if (mode != 1) e.setModelParams(0, S, np);
        else for (int p = 0; p < np; ++p) e.setModelParam(p, S[p]);
        ++k;
      }
      writes = k;
    });
    std::vector<float> out(64);
    long blocks = 0, whole = 0, mixed = 0, transitions = 0, tryFail = 0, nC = 0; bool finite = true; int last = -1;
    const auto t0 = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - t0 < std::chrono::seconds(3)) {
      if (mode == 2 && blocks % 5 == 0) e.setModelParamsFromAudioThread(0, C, np);
      e.process(in.data() + (blocks % 1000) * 64, out.data(), 64);
      for (float x : out) if (!std::isfinite(x)) finite = false;
      bool isA = true, isB = true, isC = true;
      for (int p = 0; p < np; ++p) { const float v = e.appliedParam(p); isA = isA && v == A[p]; isB = isB && v == B[p]; isC = isC && v == C[p]; }
      const int cur = isA ? 0 : isB ? 1 : isC ? 2 : 3;
      if (mode == 2 && blocks % 5 == 0 && cur != 2) ++tryFail; // informational: a newer UI group may win
      if (cur == 3) ++mixed; else { ++whole; if (cur == 2) ++nC; if (last >= 0 && cur != last) ++transitions; last = cur; }
      ++blocks;
    }
    stop = true; w.join();
    const char* names[] = {"setModelParams(group)", "setModelParam(per knob, control)", "group + setModelParamsFromAudioThread(C) every 5th block"};
    const char* verdict = mode == 1 ? (mixed > 0 ? "CONTROL-SHOWS-MIXING" : "CONTROL-NO-MIXING-SEEN")
                        : (mixed == 0 && finite && transitions > 0 && (mode != 2 || nC > 0)) ? "PASS" : "FAIL";
    ne_printf("GROUP model=%s writes=%s blocks=%ld writer_ops=%ld whole_sets=%ld mixed_sets=%ld transitions=%ld audio_group_overtaken_by_newer_ui_group=%ld sets_C=%ld finite=%d %s\n",
      mi.name, names[mode], blocks, writes.load(), whole, mixed, transitions, tryFail, nC, (int)finite, verdict);
  }
}

// ---- 3. stress: second thread hammers setModelParam ----------------------------------------------
static void doStress(const Model& M, const std::vector<float>& in)
{
  ModelInfo mi = M.info();
  for (int scale : scalesOr({1, 3, 16})) {
    NamParamEngine w(descOf(mi)); if (!w.prepare(48000.0, 512, scale)) { ne_printf("prepare failed\n"); return; }
    std::atomic<bool> stop{false}; std::atomic<long> ops{0};
    std::thread writer([&] {
      std::mt19937 r(99); std::uniform_real_distribution<float> u(0.0f, 1.0f); long n = 0;
      while (!stop.load()) {
        for (int p = 0; p < mi.nparams; ++p) {
          const float lo = mi.pmin[p], hi = mi.pmax[p], span = hi - lo;
          float v = lo - 0.25f * span + u(r) * 1.5f * span; // includes out-of-range
          w.setModelParam(p, v); ++n;
        }
      }
      ops = n;
    });
    std::vector<float> eo(TOTAL); std::mt19937 rng(5); std::uniform_int_distribution<int> rb(1, 200);
    int pos = 0; bool allFinite = true; double peak = 0;
    while (pos < TOTAL) { int n = std::min(rb(rng), TOTAL - pos); w.process(in.data() + pos, eo.data() + pos, n); pos += n; }
    stop = true; writer.join();
    for (int k = 0; k < TOTAL; ++k) { if (!std::isfinite(eo[k])) allFinite = false; peak = std::max(peak, (double)std::fabs(eo[k])); }
    // writer stopped: final values, compare with a fresh Forge at those values after the receptive field
    float p[8]; fracParams(mi, 3, p);
    ForgeIf* f = M.mk(); for (int i = 0; i < mi.nparams; ++i) { f->setParam(i, p[i]); w.setModelParam(i, p[i]); }
    f->prepare(scale);
    std::vector<float> ro(TOTAL), eo2(TOTAL);
    for (int i = 0; i < TOTAL; i += 64) { f->process(in.data() + i, ro.data() + i, 64); w.process(in.data() + i, eo2.data() + i, 64); }
    const int rfl = rfOf(mi, scale);
    Metric win = metric(eo2.data(), ro.data(), 0, rfl);
    Metric post = metric(eo2.data(), ro.data(), rfl + 64, TOTAL);
    ne_printf("STRESS model=%s scale=%d isa=%s writer_ops=%ld hammer: finite=%d peak=%.3f | after stop: first-RF(%d) maxabs=%.2e | beyond RF maxabs=%.3e ESR=%.2f dB %s\n",
      mi.name, scale, w.instructionSet(), ops.load(), (int)allFinite, peak, rfl, win.maxabs, post.maxabs, post.esr_db,
      (allFinite && post.esr_db <= -110.0) ? "PASS" : "FAIL");
    std::fflush(stdout);
    delete f;
  }
}

// ---- 3b. allocation count in process() ------------------------------------------------------------
static void doAlloc(const Model& M, const std::vector<float>& in)
{
  ModelInfo mi = M.info();
  for (int scale : scalesOr({1, 3, 16})) {
    g_allocs = 0; g_count = true;
    NamParamEngine w(descOf(mi)); const bool okp = w.prepare(48000.0, 512, scale);
    g_count = false; const long allocPrepare = g_allocs.load();
    if (!okp) { ne_printf("prepare failed\n"); return; }
    std::vector<float> out(TOTAL);
    std::atomic<bool> stop{false};
    std::thread writer([&] { std::mt19937 r(3); std::uniform_real_distribution<float> u(-1.0f, 2.0f);
      while (!stop.load()) for (int p = 0; p < mi.nparams; ++p) w.setModelParam(p, mi.pmin[p] + u(r) * (mi.pmax[p] - mi.pmin[p])); });
    std::vector<float> buf(in.begin(), in.begin() + 4096);
    g_allocs = 0; g_count = true;
    std::mt19937 rng(11); std::uniform_int_distribution<int> rb(0, 700); int pos = 0, calls = 0;
    while (pos < TOTAL) { int n = std::min(rb(rng), TOTAL - pos); w.setModelParam(0, mi.pmin[0]); w.process(in.data() + pos, out.data() + pos, n); pos += n; ++calls; }
    // in-place
    for (int i = 0; i < 4096; i += 100) w.process(buf.data() + i, buf.data() + i, std::min(100, 4096 - i));
    const long allocProcess = g_allocs.load();
    g_allocs = 0; w.reset(); const long allocReset = g_allocs.load();
    g_count = false; stop = true; writer.join();
    ne_printf("ALLOC model=%s scale=%d state=%zu B new_calls_in_prepare=%ld (expected >0) | process_calls=%d (n=0..700, in-place too, concurrent writer) new_calls_in_process=%ld new_calls_in_reset=%ld %s\n", mi.name, scale, w.stateBytes(), allocPrepare, calls, allocProcess, allocReset, (allocProcess == 0 && allocReset == 0 && allocPrepare > 0) ? "PASS" : "FAIL");
  }
}

// ---- guard: invalid scales, exact-size param arrays ----------------------------------------------------
static void doGuard(const Model& M)
{
  ModelInfo mi = M.info();
  int bad = 0;
  for (int sc : {-5, 0, 17, 32, 1000, 1, 16}) {
    NamParamEngine w(descOf(mi)); const bool ok = w.prepare(48000.0, 512, sc);
    const bool expect = sc >= 1 && sc <= 16;
    std::vector<float> o(256, 1.0f), i2(256, 0.1f); w.process(i2.data(), o.data(), 256);
    bool zero = true; for (float v : o) if (v != 0.0f) zero = false;
    const bool pass = (ok == expect) && (expect || zero);
    ne_printf("GUARD model=%s prepare(scale=%d) -> %d (expected %d), unprepared process() output zeros=%d %s\n", mi.name, sc, (int)ok, (int)expect, (int)zero, pass ? "PASS" : "FAIL");
    if (!pass) ++bad;
  }
  // param range arrays with exactly numParams entries (heap blocks sized exactly; overread would be visible under ASan)
  const int np = mi.nparams; std::unique_ptr<float[]> lo(new float[np]), hi(new float[np]);
  for (int i = 0; i < np; ++i) { lo[i] = mi.pmin[i]; hi[i] = mi.pmax[i]; }
  NamParamEngine w(descOf(mi, lo.get(), hi.get())); bool ok = w.prepare(48000.0, 512, 3);
  std::vector<float> o(512), i2(512, 0.1f); w.process(i2.data(), o.data(), 512);
  float mid = w.modelParam(np - 1); const float expectMid = 0.5f * (lo[np - 1] + hi[np - 1]);
  ne_printf("GUARD model=%s exact-size paramMin/paramMax (%d entries): prepare=%d lastParam midpoint=%.6f expected %.6f %s\n", mi.name, np, (int)ok, mid, expectMid, (ok && mid == expectMid) ? "PASS" : "FAIL");
  if (!(ok && mid == expectMid)) ++bad;
  ne_printf("GUARD model=%s %s\n", mi.name, bad ? "FAIL" : "ALL PASS");
}

static int g_polBad = 0;
static void polCheck(bool ok, const char* what, const char* extra = "")
{
  ne_printf("POLICY %s %s %s\n", what, extra, ok ? "PASS" : "FAIL");
  if (!ok) ++g_polBad;
}
static void doPolicy(const std::vector<float>& in)
{
  using namespace namforge;
  // expected tier for this build
#if defined(NAM_A2_SIMD_SCALAR)
  const CpuTier expectTier = CpuTier::Scalar;
#elif defined(__aarch64__)
  const CpuTier expectTier = CpuTier::Neon;
#elif defined(NAM_A2_SIMD_X86_LEVEL) && NAM_A2_SIMD_X86_LEVEL == 0
  const CpuTier expectTier = CpuTier::Sse2;
#elif defined(NAM_A2_SIMD_X86_LEVEL) && NAM_A2_SIMD_X86_LEVEL == 1
  const CpuTier expectTier = CpuTier::Avx;
#else
  const CpuTier expectTier = CpuTier::Avx2Fma; // auto dispatch on this (AVX2+FMA) machine
#endif
  ne_printf("POLICY real tier=%s (engine says \"%s\")\n", cpuTierName(detectCpuTier()), a2::Engine<4>::instruction_set());
  polCheck(detectCpuTier() == expectTier, "real tier matches build expectation", cpuTierName(expectTier));
  // Owner decisions, restated here so the test catches an accidental table edit: largest scale with Full.
  auto expectedMax = [](CpuTier t) {
    switch (t) { case CpuTier::Avx2Fma: case CpuTier::Avx: return 16; case CpuTier::Sse2: return 1; case CpuTier::Neon: return 2; default: return 0; }
  };
  bool ruleOk = true;
  for (CpuTier t : {CpuTier::Scalar, CpuTier::Sse2, CpuTier::Avx, CpuTier::Avx2Fma, CpuTier::Neon, CpuTier::Wasm})
    for (int sc = 0; sc <= 17; ++sc)
      ruleOk = ruleOk && fullQualityAllowed(t, sc) == (sc >= 1 && sc <= expectedMax(t));
  polCheck(ruleOk, "rule: Avx2Fma/Avx 1..16, Sse2 1, Neon 1..2, Scalar/Wasm never (every tier, scales 0..17)");
  polCheck(fullQualityAllowed(detectCpuTier(), 1) == (expectedMax(expectTier) >= 1) && fullQualityAllowed(detectCpuTier(), 2) == (expectedMax(expectTier) >= 2)
           && fullQualityAllowed(detectCpuTier(), 4) == (expectedMax(expectTier) >= 4), "fullQualityAllowed(real tier, scale 1 / 2 / 4) as expected");

  struct Pair { const char* name; int full, eco; };
  const Pair pairs[] = {{"kraken", 0, 1}, {"peavey", 2, 3}};
  const CpuTier allTiers[] = {CpuTier::Scalar, CpuTier::Sse2, CpuTier::Avx, CpuTier::Avx2Fma, CpuTier::Neon, CpuTier::Wasm};
  const int N = 20000;
  for (const Pair& pr : pairs) {
    ModelInfo mf = kModels()[pr.full].info(), me = kModels()[pr.eco].info();
    for (int scale : {1, 2, 4}) {
      // reference plain engines: params change every 1000 samples
      auto runPlain = [&](const ModelInfo& m, std::vector<float>& out) {
        NamParamEngine e(descOf(m)); e.prepare(48000.0, 512, scale);
        out.assign(N, 0.0f);
        for (int i = 0, k = 0; i < N; i += 100, ++k) {
          if (k % 10 == 0) for (int p = 0; p < m.nparams; ++p) e.setModelParam(p, m.pmin[p] + (0.1f + 0.08f * ((k / 10 + p) % 10)) * (m.pmax[p] - m.pmin[p]));
          e.process(in.data() + i, out.data() + i, 100);
        }
      };
      std::vector<float> refFull, refEco; runPlain(mf, refFull); runPlain(me, refEco);
      char tag[96];
      auto runDual = [&](NamParamDual& d, Quality q, std::vector<float>& out) {
        d.setQuality(q); out.assign(N, 0.0f);
        for (int i = 0, k = 0; i < N; i += 100, ++k) {
          if (k % 10 == 0) for (int p = 0; p < me.nparams; ++p) d.setModelParam(p, me.pmin[p] + (0.1f + 0.08f * ((k / 10 + p) % 10)) * (me.pmax[p] - me.pmin[p]));
          d.process(in.data() + i, out.data() + i, 100);
        }
      };
      // forced locked tiers
      for (CpuTier t : allTiers) {
        if (fullQualityAllowed(t, scale))
          continue;
        NamParamDual d(descOf(mf), descOf(me));
        std::snprintf(tag, sizeof tag, "model=%s scale=%d forced=%s", pr.name, scale, cpuTierName(t));
        const bool prep = d.prepare(48000.0, 512, scale, t);
        polCheck(prep && d.cpuTier() == t && d.fullLocked(), "locked: prepare ok, tier reported, fullLocked", tag);
        d.setQuality(Quality::Full);
        polCheck(d.requestedQuality() == Quality::Full && d.effectiveQuality() == Quality::Eco, "locked: requested Full, effective Eco", tag);
        NamParamEngine plainEco(descOf(me)); plainEco.prepare(48000.0, 512, scale);
        polCheck(d.fullStateBytes() == 0 && d.ecoStateBytes() == plainEco.stateBytes() && d.stateBytes() == plainEco.stateBytes(), "locked: Full state bytes 0, only Eco allocated", tag);
        std::vector<float> o; runDual(d, Quality::Full, o);
        polCheck(bitEq(o, refEco), "locked: output == plain Eco bit for bit (after setQuality(Full))", tag);
      }
      // unlocked tiers forced
      for (CpuTier ut : allTiers) {
        if (!fullQualityAllowed(ut, scale))
          continue;
        NamParamDual d(descOf(mf), descOf(me));
        std::snprintf(tag, sizeof tag, "model=%s scale=%d forced=%s", pr.name, scale, cpuTierName(ut));
        polCheck(d.prepare(48000.0, 512, scale, ut) && !d.fullLocked() && d.fullStateBytes() > 0, "unlocked: Full prepared", tag);
        std::vector<float> o;
        { NamParamDual d2(descOf(mf), descOf(me)); d2.prepare(48000.0, 512, scale, ut); runDual(d2, Quality::Full, o);
          polCheck(d2.effectiveQuality() == Quality::Full && bitEq(o, refFull), "unlocked Full: output == plain Full bit for bit", tag); }
        { NamParamDual d2(descOf(mf), descOf(me)); d2.setQuality(Quality::Eco); d2.prepare(48000.0, 512, scale, ut); runDual(d2, Quality::Eco, o);
          polCheck(d2.effectiveQuality() == Quality::Eco && bitEq(o, refEco), "unlocked Eco: output == plain Eco bit for bit", tag); }
      }
      // default (real tier) construction
      {
        NamParamDual d(descOf(mf), descOf(me));
        std::snprintf(tag, sizeof tag, "model=%s scale=%d real-tier", pr.name, scale);
        polCheck(d.prepare(48000.0, 512, scale) && d.cpuTier() == detectCpuTier() && d.fullLocked() == !fullQualityAllowed(detectCpuTier(), scale), "real tier: prepare matches policy", tag);
        std::vector<float> o; runDual(d, Quality::Full, o);
        polCheck(bitEq(o, d.fullLocked() ? refEco : refFull), "real tier: Full request output == expected plain engine", tag);
      }
      // switching Eco->Full (v5 click-free switch): the request starts a warm-up; the first blocks after it still
      // play the old (Eco) engine, bit for bit like a plain Eco engine that never stopped (was: the new engine
      // was reset and played at once). The full transition is checked in the xfade mode.
      {
        NamParamDual d(descOf(mf), descOf(me)); d.setQuality(Quality::Eco); d.prepare(48000.0, 512, scale, CpuTier::Avx2Fma);
        std::snprintf(tag, sizeof tag, "model=%s scale=%d", pr.name, scale);
        std::vector<float> o1(512), o2(512), p1(512), p2(512);
        d.setQuality(Quality::Eco); d.process(in.data(), o1.data(), 512);
        d.setQuality(Quality::Full); d.process(in.data() + 512, o2.data(), 512);
        NamParamEngine pe(descOf(me)); pe.prepare(48000.0, 512, scale); pe.process(in.data(), p1.data(), 512); pe.process(in.data() + 512, p2.data(), 512);
        polCheck(bitEq(o1, p1) && bitEq(o2, p2) && d.switchState() == SwitchState::Warming && d.activeQuality() == Quality::Eco, "switch Eco->Full: warm-up starts, old Eco engine keeps playing bit-exact", tag);
      }
      // no allocation
      {
        NamParamDual d(descOf(mf), descOf(me)); d.prepare(48000.0, 512, scale, CpuTier::Avx2Fma);
        std::vector<float> o(512);
        g_allocs = 0; g_count = true;
        for (int i = 0; i < 400; ++i) {
          d.setQuality((i / 7) % 2 ? Quality::Full : Quality::Eco); d.setModelParam(0, 0.01f * (i % 100));
          (void)d.effectiveQuality(); (void)d.fullLocked(); (void)d.cpuTier(); (void)d.requestedQuality();
          d.process(in.data() + (i % 8) * 512, o.data(), 1 + (i * 37) % 512);
        }
        g_count = false;
        std::snprintf(tag, sizeof tag, "model=%s scale=%d new_calls=%ld", pr.name, scale, g_allocs.load());
        polCheck(g_allocs.load() == 0, "no allocation in setQuality/process (incl. 57 quality switches)", tag);
      }
    }
  }
  ne_printf("POLICY SUMMARY %s\n", g_polBad ? "FAIL" : "ALL PASS");
}

// ---- xfade: click-free Full/Eco switch (NamParamDual warm-up + crossfade) ------------------------------------
static int g_xfBad = 0;
static void xfCheck(bool ok, const char* what, const char* extra = "")
{
  ne_printf("XFADE %s %s %s\n", what, extra, ok ? "PASS" : "FAIL");
  if (!ok) ++g_xfBad;
}
namespace xf {
using namespace namforge;
static const int B = 100; // block size of the scenarios; knobs change every 10 blocks
static float pval(const ModelInfo& m, int k, int p) { return m.pmin[p] + (0.1f + 0.08f * ((k / 10 + p) % 10)) * (m.pmax[p] - m.pmin[p]); }
static void plain(const ModelInfo& m, int scale, const std::vector<float>& in, int N, std::vector<float>& out)
{
  NamParamEngine e(descOf(m)); e.prepare(48000.0, 512, scale);
  out.assign(N, 0.0f);
  for (int k = 0; k * B < N; ++k) {
    if (k % 10 == 0) for (int p = 0; p < m.nparams; ++p) e.setModelParam(p, pval(m, k, p));
    e.process(in.data() + k * B, out.data() + k * B, B);
  }
}
struct Ctx {
  const ModelInfo *mf, *me; int scale; const std::vector<float>* in; int N;
  std::vector<float> ref[2]; // [Quality]
  int rf[2] = {0, 0};
};
static void drive(const Ctx& c, NamParamDual& d, std::vector<float>& out, const std::function<void(int, NamParamDual&)>& hook)
{
  out.assign(c.N, 0.0f);
  for (int k = 0; k * B < c.N; ++k) {
    if (k % 10 == 0) for (int p = 0; p < c.me->nparams; ++p) d.setModelParam(p, pval(*c.me, k, p));
    hook(k, d);
    d.process(c.in->data() + k * B, out.data() + k * B, B);
  }
}
static std::unique_ptr<NamParamDual> mk(const Ctx& c, Quality startQ, CpuTier t)
{
  std::unique_ptr<NamParamDual> d(new NamParamDual(descOf(*c.mf), descOf(*c.me)));
  d->setQuality(startQ);
  d->prepare(48000.0, 512, c.scale, t);
  return d;
}
// max |out - ((1-w)*refEco + w*refFull)| over [a,b), w = weight of Full
static double idealErr(const Ctx& c, const std::vector<float>& out, int a, int b, const std::function<double(int)>& w)
{
  double mx = 0;
  for (int i = a; i < b; ++i) {
    const double wf = w(i);
    mx = std::max(mx, std::fabs((double)out[i] - ((1.0 - wf) * c.ref[1][i] + wf * c.ref[0][i])));
  }
  return mx;
}
static double maxStep(const std::vector<float>& y, int a, int b)
{
  double mx = 0; for (int i = std::max(a, 1); i < b; ++i) mx = std::max(mx, (double)std::fabs(y[i] - y[i - 1])); return mx;
}
} // namespace xf

static void doXfade(const std::vector<float>& in)
{
  using namespace namforge; using namespace xf;
  struct Pair { const char* name; int full, eco; };
  const Pair pairs[] = {{"peavey", 2, 3}, {"kraken", 0, 1}};
  const int S0 = 8000;
  for (const Pair& pr : pairs) {
    ModelInfo mf = kModels()[pr.full].info(), me = kModels()[pr.eco].info();
    for (int scale : scalesOr({1, 4})) {
      char tag[160];
      Ctx c; c.mf = &mf; c.me = &me; c.scale = scale; c.in = &in;
      { NamParamEngine a(descOf(mf)), b(descOf(me)); a.prepare(48000.0, 512, scale); b.prepare(48000.0, 512, scale); c.rf[0] = a.receptiveField(); c.rf[1] = b.receptiveField(); }
      const int F = (int)std::lround(0.020 * 48000.0 * scale);
      const int RFmax = std::max(c.rf[0], c.rf[1]);
      c.N = ((S0 + RFmax + F + 3000 + B - 1) / B) * B;
      plain(mf, scale, in, c.N, c.ref[0]); plain(me, scale, in, c.N, c.ref[1]);
      std::snprintf(tag, sizeof tag, "model=%s scale=%d RF_full=%d RF_eco=%d (formula %d*%d for 23 layers) F=%d", pr.name, scale, c.rf[0], c.rf[1], 6346, scale, F);
      ne_printf("XFADE info %s\n", tag);
      xfCheck(rfOf(mf, scale) == c.rf[0] && rfOf(me, scale) == c.rf[1], "receptiveField() == harness rfOf (sum (K-1)*dil*scale + 15*scale)", tag);

      for (int dir = 0; dir < 2; ++dir) { // 0: Eco->Full, 1: Full->Eco
        const Quality startQ = dir == 0 ? Quality::Eco : Quality::Full, tgtQ = dir == 0 ? Quality::Full : Quality::Eco;
        const int si = startQ == Quality::Full ? 0 : 1, ti = 1 - si; // ref indices (0 = Full, 1 = Eco)
        const int RF = c.rf[ti], fs = S0 + RF;
        std::snprintf(tag, sizeof tag, "model=%s scale=%d %s", pr.name, scale, dir == 0 ? "Eco->Full" : "Full->Eco");
        // ---- 1/2. warm-up exactness + click metric ----
        std::vector<float> capbuf(RF + F + 2000), out;
        auto d = mk(c, startQ, CpuTier::Avx2Fma);
        d->testSetCapture(capbuf.data(), (int)capbuf.size());
        std::vector<int> states;
        drive(c, *d, out, [&](int k, NamParamDual& dd) { if (k * B == S0) dd.setQuality(tgtQ); if (k * B == S0 - 100) states.push_back((int)dd.switchState()); });
        int exactBad = 0; double exactMax = 0;
        for (int k = 0; k < F; ++k) { const float a = capbuf[RF + k], r = c.ref[ti][fs + k]; if (std::memcmp(&a, &r, 4) != 0) { ++exactBad; exactMax = std::max(exactMax, (double)std::fabs(a - r)); } }
        char ex[200]; std::snprintf(ex, sizeof ex, "%s mismatching_samples=%d/%d max_diff=%g capture_count=%d", tag, exactBad, F, exactMax, d->testCaptureCount());
        xfCheck(exactBad == 0 && d->testCaptureCount() >= RF + F, "warm-up exact: incoming engine output == reference engine, bit for bit over the fade window", ex);
        const double clickNew = idealErr(c, out, 0, c.N, [&](int i) -> double { double g = i < fs ? 0.0 : (i < fs + F ? (double)(i - fs) / F : 1.0); return tgtQ == Quality::Full ? g : 1.0 - g; });
        double beforeFs = 0; for (int i = 0; i < fs; ++i) beforeFs = std::max(beforeFs, (double)std::fabs(out[i] - c.ref[si][i]));
        double afterEnd = 0; for (int i = fs + F; i < c.N; ++i) afterEnd = std::max(afterEnd, (double)std::fabs(out[i] - c.ref[ti][i]));
        const double slope = maxStep(c.ref[si], S0 - 200, S0 + 200);
        // old behaviour: reset() of a fresh incoming engine at S0, no fade
        std::vector<float> yold(c.N);
        {
          const ModelInfo& mt = tgtQ == Quality::Full ? mf : me;
          NamParamEngine e(descOf(mt)); e.prepare(48000.0, 512, scale);
          for (int p = 0; p < mt.nparams; ++p) e.setModelParam(p, pval(mt, S0 / B, p));
          e.reset();
          for (int i = 0; i < S0; ++i) yold[i] = c.ref[si][i];
          for (int k = S0 / B; k * B < c.N; ++k) {
            if (k % 10 == 0) for (int p = 0; p < mt.nparams; ++p) e.setModelParam(p, pval(mt, k, p));
            e.process(in.data() + k * B, yold.data() + k * B, B);
          }
        }
        double oldWrong = 0, oldStep = std::fabs(yold[S0] - yold[S0 - 1]);
        for (int i = S0; i < S0 + RF; ++i) oldWrong = std::max(oldWrong, (double)std::fabs(yold[i] - c.ref[ti][i]));
        const double oldVsIdeal = idealErr(c, yold, 0, c.N, [&](int i) -> double { double g = i < fs ? 0.0 : (i < fs + F ? (double)(i - fs) / F : 1.0); return tgtQ == Quality::Full ? g : 1.0 - g; });
        std::snprintf(ex, sizeof ex, "%s NEW max|dual-ideal|=%.3g (before fade %.3g, after fade %.3g) | OLD(reset) max|y-ref_new| over RF=%.4f, step at switch=%.4f (normal slope %.4f), max|old-ideal|=%.4f", tag, clickNew, beforeFs, afterEnd, oldWrong, oldStep, slope, oldVsIdeal);
        xfCheck(clickNew <= 1e-6 && beforeFs == 0.0 && afterEnd == 0.0, "click metric: dual vs ideal crossfade of the two references <= 1e-6; exact before and after", ex);
        xfCheck(d->switchState() == SwitchState::Steady && d->activeQuality() == tgtQ && states.size() == 1 && states[0] == (int)SwitchState::Steady, "ends Steady on the target engine", tag);
        // bonus: warm one sample short (and shorter, to show how much of RF is real)
        for (int delta : {-1, -100, -1000, -3000}) {
          std::vector<float> cb2(RF + F + 2000), o2;
          auto d2 = mk(c, startQ, CpuTier::Avx2Fma); d2->testWarmDelta(delta); d2->testSetCapture(cb2.data(), (int)cb2.size());
          drive(c, *d2, o2, [&](int k, NamParamDual& dd) { if (k * B == S0) dd.setQuality(tgtQ); });
          int bad = 0; double mx = 0; const int fs2 = fs + delta;
          for (int k = 0; k < F; ++k) { const float a = cb2[RF + delta + k], r = c.ref[ti][fs2 + k]; if (std::memcmp(&a, &r, 4) != 0) { ++bad; mx = std::max(mx, (double)std::fabs(a - r)); } }
          ne_printf("XFADE info %s BONUS warm RF%+d: mismatching_samples=%d/%d max_diff=%g (informational) %s\n", tag, delta, bad, F, mx, bad > 0 ? "=> not exact" : "=> still exact");
        }
      }

      // ---- 3a. reversal mid-fade ----
      for (int dir = 0; dir < 2; ++dir) {
        const Quality startQ = dir == 0 ? Quality::Eco : Quality::Full, tgtQ = dir == 0 ? Quality::Full : Quality::Eco;
        const int si = startQ == Quality::Full ? 0 : 1, ti = 1 - si;
        const int RF = c.rf[ti], fs = S0 + RF;
        const int R = ((fs + (int)(0.4 * F)) / B) * B; // reversal at a block start inside the fade
        const int p = R - fs; // fade position at R
        std::snprintf(tag, sizeof tag, "model=%s scale=%d %s then reverse at fade %d/%d", pr.name, scale, dir == 0 ? "Eco->Full" : "Full->Eco", p, F);
        auto d = mk(c, startQ, CpuTier::Avx2Fma); std::vector<float> out; SwitchState atR = SwitchState::Steady; float progR = 0;
        drive(c, *d, out, [&](int k, NamParamDual& dd) { if (k * B == S0) dd.setQuality(tgtQ); if (k * B == R) { atR = dd.switchState(); progR = dd.switchProgress(); dd.setQuality(startQ); } });
        // weight of the TARGET engine: rises (i-fs)/F until R, then falls to 0 at R+p
        auto wT = [&](int i) -> double { if (i < fs) return 0.0; if (i < R) return (double)(i - fs) / F; return std::max(0.0, (double)(p - (i - R)) / F); };
        const double err = idealErr(c, out, 0, c.N, [&](int i) -> double { return tgtQ == Quality::Full ? wT(i) : 1.0 - wT(i); });
        // never jumps: step around R vs the step of the references and the fade slope
        const int wa = R - 300, wb = R + p + 300;
        const double dualStep = maxStep(out, wa, wb);
        double refStep = std::max(maxStep(c.ref[0], wa, wb), maxStep(c.ref[1], wa, wb)), dmax = 0;
        for (int i = wa; i < wb; ++i) dmax = std::max(dmax, (double)std::fabs(c.ref[0][i] - c.ref[1][i]));
        const double bound = refStep + dmax / F + 1e-6;
        double tail = 0; for (int i = R + p + 1; i < c.N; ++i) tail = std::max(tail, (double)std::fabs(out[i] - c.ref[si][i]));
        char ex[240]; std::snprintf(ex, sizeof ex, "%s | state_at_R=Fading(%d) progress=%.3f max|dual-ideal|=%.3g max|dy| around=%.5f (ref max|dy|=%.5f, bound=%.5f) exact_after=%.3g", tag, (int)(atR == SwitchState::Fading), progR, err, dualStep, refStep, bound, tail);
        xfCheck(atR == SwitchState::Fading && err <= 1e-6 && dualStep <= bound, "reversal mid-fade: no jump (within reference slope + fade slope), matches ideal reversed crossfade", ex);
        xfCheck(d->switchState() == SwitchState::Steady && d->activeQuality() == startQ && tail == 0.0, "reversal: ends Steady on the original engine, output bit-exact after", tag);
      }

      // ---- 3b. cancel mid-warm, then a full switch ----
      for (int dir = 0; dir < 2; ++dir) {
        const Quality startQ = dir == 0 ? Quality::Eco : Quality::Full, tgtQ = dir == 0 ? Quality::Full : Quality::Eco;
        const int si = startQ == Quality::Full ? 0 : 1, ti = 1 - si;
        const int RF = c.rf[ti];
        const int C0 = ((S0 + RF / 2) / B) * B, S1 = C0 + 3000, fs = S1 + RF;
        Ctx c2 = c; c2.N = ((S1 + RF + F + 2000 + B - 1) / B) * B;
        plain(mf, scale, in, c2.N, c2.ref[0]); plain(me, scale, in, c2.N, c2.ref[1]);
        std::snprintf(tag, sizeof tag, "model=%s scale=%d %s cancelled at warm %d/%d, re-requested later", pr.name, scale, dir == 0 ? "Eco->Full" : "Full->Eco", C0 - S0, RF);
        auto d = mk(c2, startQ, CpuTier::Avx2Fma); std::vector<float> out; SwitchState atC = SwitchState::Steady, afterC = SwitchState::Fading;
        drive(c2, *d, out, [&](int k, NamParamDual& dd) {
          if (k * B == S0 || k * B == S1) dd.setQuality(tgtQ);
          if (k * B == C0) { atC = dd.switchState(); dd.setQuality(startQ); }
          if (k * B == C0 + B) afterC = dd.switchState(); });
        double hold = 0; for (int i = 0; i < S1; ++i) hold = std::max(hold, (double)std::fabs(out[i] - c2.ref[si][i]));
        const double err = idealErr(c2, out, S1, c2.N, [&](int i) -> double { double g = i < fs ? 0.0 : (i < fs + F ? (double)(i - fs) / F : 1.0); return tgtQ == Quality::Full ? g : 1.0 - g; });
        char ex[240]; std::snprintf(ex, sizeof ex, "%s | state_at_cancel=Warming(%d) after=Steady(%d) max|out-ref_old| before 2nd request=%.3g, 2nd switch max|dual-ideal|=%.3g", tag, (int)(atC == SwitchState::Warming), (int)(afterC == SwitchState::Steady), hold, err);
        xfCheck(atC == SwitchState::Warming && afterC == SwitchState::Steady && hold == 0.0, "cancel mid-warm: back to Steady, output never changes (bit-exact old engine)", ex);
        xfCheck(err <= 1e-6 && d->switchState() == SwitchState::Steady && d->activeQuality() == tgtQ, "after a cancelled warm-up the next switch is still exact and ends on the target", tag);
      }
    }
  }

  // ---- 4. locked Full ----
  for (const Pair& pr : pairs) {
    ModelInfo mf = kModels()[pr.full].info(), me = kModels()[pr.eco].info();
    const std::pair<CpuTier, int> lockCases[2] = {{CpuTier::Sse2, 4}, {CpuTier::Scalar, 1}};
    for (const auto& lc : lockCases) {
      const CpuTier tier = lc.first; const int scale = lc.second;
      Ctx c; c.mf = &mf; c.me = &me; c.scale = scale; c.in = &in; c.N = 30000;
      plain(me, scale, in, c.N, c.ref[1]);
      auto d = mk(c, Quality::Full, tier); std::vector<float> out; int notSteady = 0, notEco = 0;
      drive(c, *d, out, [&](int k, NamParamDual& dd) { dd.setQuality(k % 4 < 2 ? Quality::Full : Quality::Eco); if (dd.switchState() != SwitchState::Steady) ++notSteady; if (dd.activeQuality() != Quality::Eco) ++notEco; });
      char tag[160]; std::snprintf(tag, sizeof tag, "model=%s scale=%d forced=%s locked=%d notSteady=%d notEco=%d", pr.name, scale, cpuTierName(tier), (int)d->fullLocked(), notSteady, notEco);
      xfCheck(d->fullLocked() && notSteady == 0 && notEco == 0 && bitEq(out, c.ref[1]) && d->switchProgress() == 0.0f, "locked Full: never leaves Steady/Eco, output == plain Eco", tag);
    }
  }

  // ---- 5. no allocation across many switches; groups stay whole during warm/fade ----
  for (const Pair& pr : pairs) {
    ModelInfo mf = kModels()[pr.full].info(), me = kModels()[pr.eco].info();
    for (int scale : scalesOr({1, 4})) {
      NamParamDual d(descOf(mf), descOf(me)); d.setFadeMs(2.0); d.prepare(48000.0, 512, scale, CpuTier::Avx2Fma);
      std::mt19937 rng(77); std::vector<float> o(1024);
      int switches = 0, cancels = 0, doneSw = 0;
      g_allocs = 0; g_count = true;
      for (int i = 0; i < 4000; ++i) {
        const int r = (int)(rng() % 100);
        if (r < 6) d.setQuality(d.requestedQuality() == Quality::Full ? Quality::Eco : Quality::Full);
        const int n = 1 + (int)(rng() % 700);
        const SwitchState before = d.switchState();
        d.process(in.data() + (i % 400) * 500, o.data(), n);
        const SwitchState after = d.switchState();
        if (before == SwitchState::Steady && after != SwitchState::Steady) ++switches;
        if (before == SwitchState::Warming && after == SwitchState::Steady) ++cancels;
        if (before != SwitchState::Steady && after == SwitchState::Steady) ++doneSw;
        (void)d.switchProgress(); (void)d.activeQuality();
      }
      g_count = false;
      char tag[200]; std::snprintf(tag, sizeof tag, "model=%s scale=%d new_calls=%ld transitions_started=%d returned_to_steady=%d (cancelled in warm %d)", pr.name, scale, g_allocs.load(), switches, doneSw, cancels);
      xfCheck(g_allocs.load() == 0 && switches > 5, "no allocation across many switches (random blocks 1..700, includes cancels/reversals)", tag);

      // groups (audio thread) during warm and fade: knobs 0 and 1 are written together as (f, 1-f) in fractions
      if (me.nparams >= 2) {
        NamParamDual g(descOf(mf), descOf(me)); g.setFadeMs(5.0); g.setQuality(Quality::Eco); g.prepare(48000.0, 512, scale, CpuTier::Avx2Fma);
        { std::vector<float> w0(64); g.process(in.data(), w0.data(), 64); } // leave the fresh state so the request switches
        g.setQuality(Quality::Full);
        auto frac = [&](int i, float v) { return (double)(v - me.pmin[i]) / (double)(me.pmax[i] - me.pmin[i]); };
        int viol = 0, seenW = 0, seenF = 0; std::vector<float> oo(64);
        const int nbg = g.testReceptiveField(Quality::Full) / 64 + 400;
        for (int i = 0; i < nbg; ++i) {
          const double f = 0.05 + 0.9 * ((i * 37) % 101) / 100.0;
          float v[2] = {(float)(me.pmin[0] + f * (me.pmax[0] - me.pmin[0])), (float)(me.pmin[1] + (1.0 - f) * (me.pmax[1] - me.pmin[1]))};
          g.setModelParamsFromAudioThread(0, v, 2);
          const SwitchState s = g.switchState(); seenW += s == SwitchState::Warming; seenF += s == SwitchState::Fading;
          g.process(in.data() + (i % 400) * 64, oo.data(), 64);
          for (Quality q : {Quality::Full, Quality::Eco}) { const double s2 = frac(0, g.testAppliedParam(q, 0)) + frac(1, g.testAppliedParam(q, 1)); if (std::fabs(s2 - 1.0) > 1e-4) ++viol; }
        }
        char t2[200]; std::snprintf(t2, sizeof t2, "model=%s scale=%d blocks_in_warm=%d blocks_in_fade=%d violations=%d", pr.name, scale, seenW, seenF, viol);
        xfCheck(viol == 0 && seenW > 0 && seenF > 0, "param groups written every block during warm and fade apply whole on both engines", t2);
      }
    }
  }
  // Fresh start: a quality restored after prepare/reset (before any audio) is taken directly, with no warm-up,
  // no fade and no Full heard first (QC note: projects restoring Eco after load). Also the packed UI word.
  for (int pair = 0; pair < 2; ++pair) {
    ModelInfo mf = kModels()[pair * 2].info(), me = kModels()[pair * 2 + 1].info();
    for (int scale : {1, 4}) {
      char tag[96]; std::snprintf(tag, sizeof tag, "model=%s scale=%d", pair ? "peavey" : "kraken", scale);
      NamParamDual d(descOf(mf), descOf(me));
      bool ok = d.prepare(48000.0, 512, scale, CpuTier::Avx2Fma); // request defaults to Full
      d.setQuality(Quality::Eco);                                  // project restores Eco after load
      NamParamEngine pe(descOf(me)); pe.prepare(48000.0, 512, scale);
      std::vector<float> o(4096), r(4096);
      for (int i = 0; i < 4096; i += 64) { d.process(in.data() + i, o.data() + i, 64); pe.process(in.data() + i, r.data() + i, 64); }
      const NamParamDual::SwitchInfo si = d.switchInfo();
      ok = ok && si.state == SwitchState::Steady && si.active == Quality::Eco && si.target == Quality::Eco
              && std::memcmp(o.data(), r.data(), o.size() * sizeof(float)) == 0;
      d.reset(); d.setQuality(Quality::Full);                      // same after an explicit reset
      d.process(in.data(), o.data(), 64);
      ok = ok && d.switchInfo().state == SwitchState::Steady && d.activeQuality() == Quality::Full;
      d.setQuality(Quality::Eco); d.process(in.data(), o.data(), 64); // after audio: a real switch again
      const NamParamDual::SwitchInfo s2 = d.switchInfo();
      ok = ok && s2.state == SwitchState::Warming && s2.active == Quality::Full && s2.target == Quality::Eco
              && s2.progress > 0.0f && s2.progress < 1.0f;
      xfCheck(ok, "fresh start: quality set before the first block is taken directly (no warm-up/fade, == plain engine); a later change switches; packed switchInfo consistent", tag);
    }
  }
  ne_printf("XFADE SUMMARY %s\n", g_xfBad ? "FAIL" : "ALL PASS");
}

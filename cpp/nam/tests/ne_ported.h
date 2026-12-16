// Suites ported from the parametric engine prototype's harness (scratch proto_v5.cpp), run against the
// shipped header: policy (CPU tier / Full lock table), group, nan, clamp, xfade (click-free switch, including
// the bit-exact warm-up and fresh-start checks), alloc (operator new counting), stress, guard.
// The bodies are in ne_ported_body.inc (the prototype code with the wrapper names changed). Every printed line
// ending in PASS / FAIL is tallied.
#pragma once
#include <cstdarg>
#include "ne_common.h"

namespace ported {

inline Counts g_counts;
inline void ne_printf(const char* fmt, ...)
{
  char buf[4096];
  va_list ap;
  va_start(ap, fmt);
  std::vsnprintf(buf, sizeof buf, fmt, ap);
  va_end(ap);
  std::fputs(buf, stdout);
  const std::string s(buf);
  if (s.find("SUMMARY") != std::string::npos || s.find("ALL PASS") != std::string::npos) return;
  auto endsWith = [&](const char* suf) {
    const std::string x = std::string(suf) + "\n";
    return s.size() >= x.size() && s.compare(s.size() - x.size(), x.size(), x) == 0;
  };
  if (endsWith(" PASS")) ++g_counts.pass;
  else if (endsWith(" FAIL")) ++g_counts.fail;
}

#include "ne_ported_body.inc"

inline int run(const std::string& mode, const std::string& only)
{
  const std::vector<float> in = makeInput();
  if (mode == "policy") doPolicy(in);
  else if (mode == "xfade") doXfade(in);
  else
    for (int i = 0; i < kNumModels; ++i)
    {
      const Model& M = kModels()[i];
      if (!only.empty() && only != "all" && only != M.tag) continue;
      if (mode == "clamp") doClamp(M, in);
      else if (mode == "nan") doNan(M, in);
      else if (mode == "group") doGroup(M, in);
      else if (mode == "stress") doStress(M, in);
      else if (mode == "alloc") doAlloc(M, in);
      else if (mode == "guard") doGuard(M);
      std::fflush(stdout);
    }
  std::printf("%s SUMMARY pass=%d fail=%d %s\n", mode.c_str(), g_counts.pass, g_counts.fail, g_counts.fail ? "FAIL" : "ALL PASS");
  return g_counts.fail ? 1 : 0;
}

} // namespace ported

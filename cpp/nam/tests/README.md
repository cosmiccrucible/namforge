# NamEngine tests

CMake project for `nam/NamEngine.h`. One harness exe per build flavour, selected on the command line.

## Build and run (Windows, Visual Studio)

```powershell
# e.g. the cmake bundled with Visual Studio (any cmake >= 3.20 works):
$cm = "C:/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe"
& $cm -G "Visual Studio 18 2026" -A x64 -S <repo>/namforge/cpp/nam/tests -B <build>
& $cm --build <build> --config Release -- /m
.\run_tests.ps1 -BuildDir <build> -LogDir <logs>        # every mode of ne_auto, ne_sse2, ne_avx, ne_scalar + timing
<build>\Release\ne_odr.exe                                # the ODR check
```

Any generator works; the Visual Studio one is what the workspace uses. Single mode: `ne_auto.exe parity` (add a
model id, or a comma-separated list of scales, as 2nd and 3rd argument: `ne_auto.exe parity g_KrakenParametric 1,4`).

`-DNAMFORGE_MODELS_DIR=<path>` points at the `namforge-models` checkout (descriptors). Default: the sibling folder
of the namforge repo, `<repo>/../namforge-models`. Every `cpp/generated/*Weights.h` and
`packs/*/src/*Weights.h` found there becomes one test model (one translation unit each, because several headers
share namespace names).

## Executables

| exe | build | what it checks |
|---|---|---|
| `ne_auto` | no arch flags (host-like) | must dispatch to AVX2+FMA at run time on an AVX2 machine |
| `ne_sse2` | `NAM_A2_SIMD_X86_LEVEL=0` | the SSE2 tier (Full lock above scale 1) |
| `ne_avx` | `NAM_A2_SIMD_X86_LEVEL=1` | the AVX tier |
| `ne_scalar` | `NAM_A2_SIMD_SCALAR` | the scalar kernel |
| `ne_archavx2` | `/arch:AVX2 /fp:fast` | a host that passes arch flags; best case of the old core (timing) |
| `ne_odr` | 3 translation units including the header | no clash, inline functions merged |

## Modes (`ne_<flavour> <mode> [model|all] [scales]`)

- `info`: dispatched ISA and tier of this build.
- `parity`: `NamEngine` against the old `NamA2Core` for every descriptor, scales 1/2/4, block sizes
  1/64/128/1000/4000, knobs min/mid/max/mixed and a mid-stream jump, both qualities for Full+Eco pairs. A2
  rows pass at <= -110 dB ESR; fallback rows (StaticProbe, PeaveyEco6 and other non-A2 shapes) must be bit-identical.
- `scale`: is dilation scale s the same model at s times the rate? Every convolution (layers and head) has
  its taps s samples apart, so scale s on an interleaved input must equal the interleaved scale-1 outputs of
  each phase. Every descriptor, `NamEngine` and `NamA2Core`, scales 2/3/4, pass at <= -110 dB ESR. This is the
  check that catches a convolution left unscaled (the head was, before 2026-12-17: 2x was audibly brighter).
- `front`: `NamEngine` API behaviour (backend choice, static models, missing Eco, quality default and meaning,
  oversized and in-place blocks, allocation, lifecycle, groups).
- `policy`, `group`, `nan`, `clamp`, `xfade`, `alloc`, `stress`, `guard`: suites ported from the prototype
  harness (CPU-tier Full lock table, knob groups, NaN drop, clamp, click-free switch, operator-new counting, ...).
- `timing`: informational CPU cost against `NamA2DualCore` (Kraken and Peavey, Full and Eco, block 64).

Every result line ends in `PASS` or `FAIL`; the exit code is non-zero if any failed.

## Linux / WSL (clang, gcc)

```bash
tests/run_clang.sh <build-dir> <log-dir>                      # all flavours and modes
tests/run_clang.sh <build-dir> <log-dir> address,undefined parity xfade   # ASan + UBSan on ne_auto and ne_odr
```

## arm64 (Android NDK), build only

```
cmake -G Ninja -S tests/arm -B build-arm -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=<ndk>/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29
```

`arm_smoke` checks Kraken against `NamA2Core` and the fallback bit-exactness; push it to a device to run it.

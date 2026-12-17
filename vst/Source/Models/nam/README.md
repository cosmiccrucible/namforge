# NAM Forge engine (`nam/`)

Header-only inference engine for NAM Forge models. Include one header:

```cpp
#include "nam/NamEngine.h"        // pulls in ../NamA2Core.h, ../NamA2DualCore.h and engine/*.h

namforge::NamEngine eng;
eng.load(fullDesc, &ecoDesc);     // or eng.load(desc);  before prepare, may allocate
eng.prepare(sampleRate, maxBlock, dilationScale);
eng.setModelParam(0, v);          // any thread
eng.process(in, out, n);          // audio thread; in == out allowed; n may exceed maxBlock
```

`NamEngine` has the call surface of `namforge::NamA2DualCore` (`load`, `hasEco`, `numParams`, `qualityMode`,
`prepare`, `reset`, `setModelParam`, `setQualityMode`, `process`) plus `setModelParams` (knob groups),
`setModelParamsFromAudioThread`, `switchInfo`, `fullLocked`, `cpuTier`, `setFadeMs`, `usesA2Engine`.
The header comment of `NamEngine.h` lists every behaviour that differs from `NamA2DualCore`.

## Backends

- **A2 SIMD engine** (`engine/`): used when every given `ModelDesc` is the A2 shape (23 layers, head kernel 16,
  LeakyReLU 0.01, 4 or 8 channels, the A2 kernel-size and dilation pattern, `input_channels` 1..8). Static models
  (no knobs) run here too.
- **Old `NamA2Core`** (through `NamA2DualCore`): any other model, for example Peavey R5P5 static (8 layers, tanh).
  The reference implementation. Since 2026-12-17 both backends space the head's taps by the dilation scale
  (engine `v2`); before, 2x/4x ran the head unscaled and sounded brighter than the 48 kHz model.

`usesA2Engine()` tells which one runs.

## Header-only, no arch flags

- No `.c`/`.cpp` file to add. Everything is `inline` in a versioned inline namespace `namforge::nam_engine_v2_<level>_<arch>_<hooks>`, so any
  number of translation units, or several nodes in one DLL, link without clashes. A host that ships a different
  engine version, or a TU built with other SIMD/arch switches, gets different symbols, not a silent ODR merge;
  on MSVC mixing such TUs is a link error (`detect_mismatch`).
- x86-64: the SSE2, AVX and AVX2+FMA kernels are always compiled (gcc/clang per-function
  `__attribute__((target))`, MSVC plain intrinsics) and one is picked at run time with CPUID/XGETBV. A build with
  default flags (HISE's DLL, a VST) still runs AVX2. Do not gate anything on `__AVX2__`.
- arm64 / ARMv7 NEON: the NEON kernel. wasm simd128: the wasm kernel (not built or tested here). Anything else: scalar.
- Switches (define identically in every translation unit of one binary): `NAM_A2_SIMD_SCALAR` forces the scalar
  kernel, `NAM_A2_SIMD_X86_LEVEL=0|1` caps x86 at SSE2 / AVX.
- Compile all translation units of one binary with the same arch flags (or none): MSVC enforces it at link time.
- C++17 or later (inline variables); the tests build as C++20.

## Licence and attribution

`engine/` is derived from TONE3000's nam-a2-engine (version 2.1.0, `plugin/nam-a2-engine` in
https://github.com/tone-3000/tone3000-plugin), MIT licence, Copyright (c) 2026 TONE3000: see `LICENSE-nam-a2-engine` (keep it with any copy of `engine/`). NAM Forge changes:
parametric (knob) inputs, a runtime dilation scale 1..16, mirrored history rings, a NEON tile for 4 channels, C++
header-only packaging with run-time dispatch. The rest of this folder follows the repository licence.

## Tests

`tests/` has the CMake project and `tests/README.md` says how to run it.

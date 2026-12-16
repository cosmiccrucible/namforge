# {{PLUGIN_NAME}} — test plugin scaffold

Generated from `vst/template` by `tools/New-TestPlugin.ps1`. The template has
no knob library of its own: the generator copies the current `vst/Source/Knobs`
into `Source/Knobs`, so copying `vst/template` by hand does not give a plugin
that builds. It does carry `Resources/fonts/CrucibleDisplay.ttf` and
`CrucibleDisplay-Bold.ttf` (embedded by
CMake as the default UI font, see the style guide's Font section) and
`Source/CrucibleFont.h`. The wizard skin (brushed metal, wood frame, bevel buttons,
segmented LED meters, wooden bands between rows; window 640 x 798) is `Source/CrucibleSkin.h`, with the frame images in
`Resources/skin` and the meter library in `Source/Meters` (a byte-identical copy of
`vst/Source/Meters`); `CrucibleSkin.h` and `CrucibleFont.h` are byte-identical to
`vst/Source`. `LedMeter.h` is no longer used by the editor.
Implements the mandatory feature set in
[docs/test-plugin-style-guide.md](../../docs/test-plugin-style-guide.md).

## Build

```powershell
$cmake = 'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'

& $cmake -S vst\{{TARGET}} -B ..\build-{{TARGET}} -G "Visual Studio 18 2026" -A x64 `
    -DJUCE_PATH="$PWD\..\build-vst\_deps\juce-src"
& $cmake --build ..\build-{{TARGET}} --config Release
```

`-DJUCE_PATH` reuses the JUCE checkout already fetched by the main build instead
of downloading it again; drop it if you prefer FetchContent.

Output:

```
..\build-{{TARGET}}\{{TARGET}}_artefacts\Release\VST3\{{PLUGIN_NAME}}.vst3
```

## What is already wired

- Input gain + meter, output gain + meter, Mono/Stereo, Bypass.
- Fixed **safety filters** with no UI: 10 Hz DC block in and out, plus a 19 kHz
  fourth-order low-pass on the output.
- Two stage panels with Drive knobs and STD/ECO switches.
- Inter-stage **5-band EQ** (bass shelf, low mid, mid, high mid, treble shelf;
  ±6 dB) in its own panel between the stages.
- Inter-stage level at the **end of the EQ chain**, right-aligned under the
  quality column, per the style guide.
- Guitar-knob look and feel, dual-scale (dBu/dBFS) LED meters.
- 48 kHz enforcement, zero latency, no allocation in `processBlock`,
  oversized-block splitting, parameter state save/restore.
- `{{TARGET}}SelfTest` and `{{TARGET}}UiShot` verification targets.

## What you must replace

Both stages are **placeholders** — a `tanh` drive — so the scaffold builds and
passes its self-test with no model present. In
`Source/PluginProcessor.cpp`, look for:

```cpp
// ================= REPLACE THIS BLOCK =================
```

Replace the `tanh` loop with your model, using `namforge::NamEngine` from
`Source/Models/nam/NamEngine.h`. The generator copies it in from `cpp/nam`
together with `NamA2Core.h` and `NamA2DualCore.h`. Add the model's weight
headers to `Source/Models`. Call `load()` and `prepare()` (both allocate) and
`reset()` in `prepareToPlay`, and `setModelParam` / `setQualityMode` per block.
See the reference implementation in `vst/Source/PluginProcessor.cpp`.

The engine picks AVX2, AVX, SSE2 or NEON at run time, so the template builds
without `/arch` and runs on any x64 CPU. Keep every file of the plugin on the
same arch flags: the engine turns a mismatch into a link error (LNK2038).

To add a stage:

1. Add `stage<n>Drive` / `stage<n>Quality` parameters.
2. Bump `kNumStages` in the header.
3. Add a `<model>Quality` button and panel in the editor.
4. Add a `stageLevel` parameter for the new boundary, drawn at the end of the
   EQ row (the inter-stage chain is EQ then level).

The EQ itself is shared: one `FiveBandEq` sits at each stage boundary, in order,
before that boundary's level control.

## Verify

```powershell
& ..\build-{{TARGET}}\{{TARGET}}SelfTest_artefacts\Release\{{TARGET}}SelfTest.exe
& ..\build-{{TARGET}}\{{TARGET}}UiShot_artefacts\Release\{{TARGET}}UiShot.exe 'ui-{{TARGET}}-1.png'
```

The self-test must print `ALL CHECKS PASSED`. Render to a **new** filename each
time; overwriting the same PNG has served stale content on this machine.

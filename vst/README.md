# NamForge Kraken Demo — VST3

Two parametric NAM models in series (Kraken → Peavey) with a mono/stereo
switch and LED level meters. Spec: [../docs/demo-vst-requirements.md](../docs/demo-vst-requirements.md).

Local-use only; not distributed.

## Build

```powershell
$cmake = 'C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
& $cmake -S vst -B ..\build-vst -G "Visual Studio 18 2026" -A x64
& $cmake --build ..\build-vst --config Release
```

Built plugin:

```
../build-vst/NamForgeKrakenDemo_artefacts/Release/VST3/NamForge Kraken Demo.vst3
```

Point REAPER's VST3 path at `../build-vst/NamForgeKrakenDemo_artefacts/Release/VST3`
to avoid copying into the system VST3 folder.

## Model headers

`Source/Models` is the **only** model include directory - never add a pack's
`src` folder as well. It tracks the two core headers (`NamA2Core.h`,
`NamA2DualCore.h`) and the header-only engine front `nam/` (`nam/NamEngine.h` plus `nam/engine/`, a
byte-identical copy of `cpp/nam`; see `Source/Models/README.md`), and expects the four weight headers
to be staged from a pack:

```powershell
pwsh -File tools\stage_vst_models.ps1 -PacksDir packs
pwsh -File tools\check_model_headers.ps1 -PacksDir packs
```

The staged weight headers are git-ignored. Without them the demo will not
compile, which is intentional.

## Status

| Check | Result |
|---|---|
| Release x64 build | Pass, no warnings |
| VST3 bundle (`moduleinfo.json` + DLL) | Pass, 5.2 MB |
| DLL dependencies (`LoadLibrary`) | Pass |
| VST3 exports (`GetPluginFactory`, `InitDll`, `ExitDll`) | Pass |
| Metadata vendor | `Cosmic Crucible Development` |
| Offline parameter self-test (41 checks incl. global 2x oversampling, host rates, full-chain parity + engine-state flags) | Pass |
| Host rates | 48/96/192 kHz accepted; 44.1/88.2 rejected cleanly |
| Oversampling 2x | Pass, one global resampler, PDC 49 samples; ~1.99x wall time |
| Offline 4x build | Pass, separate plugin, **PDC 61**, 4x alias sweep 22.73/22.85 dB, 3.92× offline wall ratio |
| Alias measurement (8-tone sweep) | 2x average reduction **11.33 dB mean / 11.31 dB peak**; 7–11 kHz (re-measured; earlier figures were half-scale); see [alias-measurement.md](../docs/alias-measurement.md) |
| Headless editor render | Pass |
| Parameters / audio in REAPER | **Not yet run** |
| Acceptance tests §12 | **Not yet run** |

## Editor

Layout, styling and meter rules follow
[../docs/test-plugin-style-guide.md](../docs/test-plugin-style-guide.md), which is
the minimum feature set every Nam Forge test plugin must meet.

## Safety filters

Fixed, no parameters, no UI: a 10 Hz DC block before the models, a 10 Hz DC block
after them, and a 19 kHz fourth-order low-pass on the output
([SafetyFilters.h](Source/SafetyFilters.h)). Measured −3 dB at both cutoffs,
−33 dB at 22 kHz, flat to ~18 kHz; ~0.04% of one core per channel.

This is a band-limit, not true anti-aliasing — see
[../docs/demo-vst-requirements.md](../docs/demo-vst-requirements.md) §4.

Guitar-style knobs (fluted body, spun-aluminium cap, high-contrast position dot,
no numeric readout) come from the Nam Forge knob collection in
[Source/Knobs](Source/Knobs). `JapanLookAndFeel` is the default in this editor;
`JapanSkirtedLookAndFeel` is the same knob with the wide gloss skirt, and
`LancashireLookAndFeel` is the straight-on fluted plastic knob with a recessed
top, and `MarconiLookAndFeel` is the straight-on Marconi knob with a pointer
bar and no clear skirt. The classic set adds `ChickenHeadLookAndFeel`,
`OblongLookAndFeel`, `NumberedLookAndFeel` (numbers only), `MiltonLookAndFeel`
and `DomedLookAndFeel`; the console set is `OxfordLookAndFeel`,
`OxfordCrenellatedLookAndFeel` and `AmericanLookAndFeel`. Every model renders axially
(flat rack-panel view) and is lit by one fixed 135/37 light; the three-quarter
Japan presentation was removed. Plastic colours use the modern/vintage palettes in
[KnobColours.h](Source/Knobs/KnobColours.h); Black is the default. The Japan and
Milton caps have their own brushed-metal finish: aluminium, gold or black.
`DomedLookAndFeel` is the exception: a skirtless metal body that uses the
metal finishes only (silver, gold, brushed black). The
LAF scales all of its details from the slider bounds, and the editor sets the
rotary travel to 7:30–4:30 so the dot sweeps like a physical amp knob.

The inter-stage chain is **Kraken → 5-band EQ → Stage Level → Peavey**: the EQ
gets its own panel between the model rows, and Stage Level sits at the end of
that row, right-aligned under the quality column. Both quality switches align on
the right edge. The two LED meters carry a dual scale: dBu above, dBFS below,
with `0 dBFS = +12 dBu`.

The editor wears the CompLens wizard's look ([Source/CrucibleSkin.h](Source/CrucibleSkin.h), header-only):
brushed-aluminium background, wood frame with engraved title and footer, bevel buttons,
engraved stage panels on the metal, Crucible Display type. The control rows (same sizes as
before) sit between the wood rails, with a wooden band below the input row and above the output
row, so the window is 640 x 798. The frame images are in `Resources/skin` and are
embedded by the `NamForgeFonts` binary-data target. The meters are the library's
`MeterStyle::Segmented` ([Source/Meters](Source/Meters)) wrapped in `crucibleSkin::LevelMeter`;
`LedMeter.h` is no longer used by the editors. `NamForgeUiShot` takes `--level=<dBFS>` to set the
test-tone level the meters show.

Render the editor to a PNG without a DAW (write to a *new* filename each run —
overwriting the same path has served stale content here):

```powershell
& ..\build-vst\NamForgeUiShot_artefacts\Release\NamForgeUiShot.exe '..\build-vst\ui-1.png'
```

For close-up work on the knobs, render three large instances (min / centre /
max) on light and dark backgrounds. The second argument selects the model and
the third the presentation:

```powershell
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\boss-red.png' japan-skirted topdown modern-red aluminium
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\boss-cream-gold.png' boss topdown vintage-cream gold
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\neve.png' lancashire topdown vintage-oxblood
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\marconi.png' marconi topdown black
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\fender.png' fender topdown black
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\domed-silver.png' domed topdown none silver
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\ssl.png' ssl topdown modern-blue
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\ssl-cren.png' oxford-crenellated topdown modern-blue
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\api.png' api topdown black
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\spaceship.png' spaceship topdown black aluminium
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\vaporwave.png' vaporwave topdown modern-orange
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\beacon.png' beacon topdown modern-orange
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\coin.png' coin topdown none aluminium
```

## Meter contact sheet

`NamForgeMeterShot` renders every meter style and mode. The same renderer is
compiled into HISE (`hi_tools/hi_tools/NamForgeMeters/`), so this sheet is the
designer preview:

```powershell
& ..\build-vst\NamForgeMeterShot_artefacts\Release\NamForgeMeterShot.exe '..\namforge\docs\meter-styles.png'
```

See `namforge/docs/meter-element.md` for the designer properties and the
`setMeterValue` API.

## Offline self-test

Renders a sine through the real processor and asserts every parameter reaches the
DSP. No DAW required, so "the knob moves but nothing happens" is caught here:

```powershell
& ..\build-vst\NamForgeSelfTest_artefacts\Release\NamForgeSelfTest.exe
```

Expected: `ALL CHECKS PASSED (0 failure(s))`.

Note: the models are compressive, so Input gain changes the *pre-model* level
exactly 4x for +12 dB but the audible output changes much less at hot levels.
That is the amps, not the gain stage.

## Notes

- The models run on `namforge::NamEngine`. It picks an SSE2, AVX or AVX2+FMA kernel at run time (CPUID),
  so the plugin is built without `/arch` and runs on any x64 CPU (about 1.2% of one core for the Kraken
  Full model at 48 kHz on an AVX2 machine). Standard (Full) is locked to Eco where the CPU cannot carry
  it: on SSE2-only above a 48 kHz model rate (2x oversampling or a 96/192 kHz host), and on a scalar
  CPU. The quality button then shows `ECO (CPU)`.
- 48/96/192 kHz hosts are accepted; 44.1/88.2 kHz are rejected as silence and
  flagged in the editor until host-rate conversion exists.
- Host blocks larger than the prepared size are split into chunks (the scratch buffers and
  smoothers are sized for it); `NamEngine` itself accepts any block size and never allocates, locks or
  waits in `process`.
- Quality switches are binary parameters (`Eco` / `Standard`), default `Standard`. A switch is
  click-free but not instant: both engines run for one receptive field plus a 20 ms fade (about 0.15 s)
  before the new one is heard. The button shows the engine actually heard.
- If a model fails to load or prepare, the plugin outputs silence and the editor says "Engine
  unavailable at this rate" (an unsupported host rate keeps its own message).
- Mono averages L/R into one chain and duplicates the result to all outputs.
  Stereo runs an independent chain per channel.

# Meter element

A meter in the HISE UI designer: pick a style on a `ScriptPanel`, push a value
from the interface script, and the engine draws it.

This mirrors the knob library: the engine owns the look, the script owns the
value. The same renderer is used by the demo VST's contact sheet
(`namforge/vst/Source/Meters/`), so what you see in `docs/meter-styles.png` is
what the designer draws.

## Why a panel and not a new component

Panels are already script-painted, so a meter needs no new component type, no
`Content.addMeter()` call and no new designer data format. The panel gained
twenty-one properties; everything else is the existing `ScriptPanel`.

The meter is drawn by `BorderPanel` after the panel background and **before**
the script's draw actions, so a paint routine can still print labels and scales
on top of it.

## Properties

| Property | Type | Default | Meaning |
|---|---|---|---|
| `meterStyle` | choice | `None` | `None`, `Segmented`, `Diodes`, `Arc`, `Bar`, `Needle`, `Vintage` |
| `meterMode` | choice | `Gain` | `Gain`, `GainReduction`, `Gate`, `Custom` |
| `meterOrientation` | choice | `Horizontal` | `Horizontal`, `Vertical` |
| `meterSegments` | number | `30` | Segment count for `Segmented`, `Diodes`, `Arc` |
| `meterThresholds` | multiline | empty | Explicit dB series; overrides `meterSegments` |
| `meterScale` | choice | `Linear` | `Linear`, `Log`, used when no series is given |
| `meterSpacing` | number | `0.28` | Gap between segments, as a fraction of one segment |
| `meterArc` | number | `240` | Sweep in degrees for `Arc` and `Needle`, 60..300 |
| `meterRelease` | number | `20` | Release in dB per second across the displayed range |
| `meterPeakHold` | toggle | `true` | Peak marker with a 1 s hold and the same release |
| `meterRangeMin` | number | `-60` | Bottom of the dB scale |
| `meterRangeMax` | number | `0` | Top of the dB scale |
| `meterTrack` | toggle | `false` | Dark plate behind the segments |
| `meterPreview` | number | `0` | Value drawn until the script pushes one |
| `meterScaleMarks` | toggle | `true` | dB ticks (segmented) and printed numbers (needle) |
| `meterPanelBackground` | toggle | `true` | The panel's own fill and border |
| `meterInvert` | toggle | `false` | Mirror which end the segments light from |
| `meterSource` | choice | `None` | `None`, `Master Output`, then effect modules (module id) |
| `meterData` | choice | empty | Depends on `meterSource`; reset to `Output level` when the source changes. Empty means `Output level`; the reset is not part of undo |
| `meterVuReference` | number | `-18` | `Vintage` only: the dBFS value that reads 0 VU, slider -30..0 in 0.5 steps |
| `meterFace` | choice | `Cream` | `Vintage` only: `Cream` (cream card) or `Backlit` (dark backlit face, see the Vintage section); presets without it load as `Cream` |
| `meterLed3D` | toggle | `true` | `Segmented`, `Diodes` and `Arc`: domed glass LEDs with a highlight and a glow. Off draws the flat colour blocks of earlier versions; presets without it load as `true` |

Two of these only apply to some styles - the designer does not hide them, so
this is the reference:

| Property | Applies to |
|---|---|
| `meterSpacing` | `Segmented`, `Diodes`, `Arc` |
| `meterArc` | `Arc`, `Needle` |
| `meterSegments` | `Segmented`, `Diodes`, `Arc` |
| `meterThresholds` | `Segmented`, `Diodes`, `Arc` |
| `meterTrack` | `Segmented`, `Diodes`, `Bar` |
| `meterLed3D` | `Segmented`, `Diodes`, `Arc` |
| `meterVuReference` | `Vintage` (Gain and Gate mode) |
| `meterFace` | `Vintage` |

`Vintage` ignores `meterArc`, `meterSegments`, `meterThresholds`, `meterSpacing`,
`meterScale`, `meterTrack`, `meterRelease` and `meterPeakHold` (see the Vintage
section). `Bar` and `Needle` ignore spacing; a straight `Diodes` row ignores the arc
sweep (that is what the `Arc` style is for).

Until the interface script pushes a value the panel stays dark, which is the
intended behaviour for a real plugin but useless while designing. Set
`meterPreview` to something like `0.62` to see the style in the designer; from
the first `setMeterValue()` call onwards the preview is ignored. Set it back to
0 for the shipped panel, or leave it: as soon as the timer pushes a value it
stops mattering.

`meterMode` changes direction and ballistics, not geometry:

- `Gain` fills from the near end and ramps green -> amber -> red.
- `GainReduction` fills from the far end and ramps amber -> red, so "more
  reduction" reads as "more lit".
- `Gate` is a switch: no release, and it ramps amber -> red.
- `Custom` takes the raw 0..1 with no release.

`meterInvert` flips the fill direction on top of that, for both ends of the
convention question. `Vintage` is the exception, see below.

## Vintage (analogue VU)

`meterStyle = Vintage` draws a cream VU face with a printed scale and a thin
black needle. The face, ink, red band and needle colours are renderer constants
(per-panel colours are not exposed); `meterPanelBackground` still decides whether
the panel's own fill and border are drawn around the card. The face itself is
always drawn.

- **Scale.** Real VU law: the needle deflection is proportional to voltage, so
  `position(vu) = 10^(vu/20) / 10^(3/20)` of the sweep. 0 % at rest, 0 VU at
  70.8 % of the sweep, -20 VU at 7.1 %, +3 VU at full deflection. Labels
  -20 -10 -7 -5 -3 -2 -1 0 +1 +2 +3 with ticks (minor ticks where a real VU has
  them), a red band 0..+3 with red +1/+2/+3 labels and red ticks, a second row of
  dots with 0 20 40 60 80 100 (100 at the 0 VU mark, linear in needle position)
  and a "VU" legend. The sweep is 96 degrees with the pivot on the centre line
  below the card, so the needle comes out of its lower edge.
- **Level.** In `Gain` (and `Gate`) the needle shows `dBFS - meterVuReference`
  VU. The value reaches the renderer normalised through `meterRangeMin/Max`, so
  the panel range has to cover the VU span you want to show: -20..+3 VU is
  `meterVuReference - 20 .. meterVuReference + 3` dBFS, and the default range
  -60..0 covers it for the default reference -18 (-38..-15 dBFS). The bottom of
  the range is silence and the needle rests there. `Custom`: the raw 0..1 is the
  needle deflection directly, no VU law. `meterVuReference` does not apply to
  `GainReduction` or `Custom`.
- **Gain reduction.** `GainReduction` draws a GR face: scale 0 -1 -2 -3 -5 -7 -10
  -20 (dB of reduction), black, no red band, no + labels, no percentage row, and a
  "GR" legend. The needle rests at the 0 mark (the same place as 0 VU) and swings
  towards the low end as the reduction grows, by the same voltage law with
  `-reduction` as the VU value. The reduction amount is the bound GR value in the
  0..span convention (span = `meterRangeMax - meterRangeMin`, so 0..20 for a 20 dB
  meter); from a script, push the reduction in dB through
  `setMeterValueFromDecibels` with `meterRangeMin = 0`.
- **Faces.** `meterFace` picks the printed face; both share the same needle, ballistics,
  geometry and degradation order. `Cream` is the face described above. `Backlit` is
  a near-black face with a cool glow rising from the bottom centre, light grey-white
  ink and tangential (rotated) numbers, a soft blue-grey legend and a slim needle
  with a faint glow. In `Gain`, `Gate` and `Custom` it prints the same VU scale and
  VU law as `Cream` (percentage row, "VU" legend, `meterVuReference`), with the
  0..+3 band and the + labels in a warm red. `GainReduction` on `Backlit` differs
  from the Cream GR face: a **linear** dB scale with 0 at the left (rest) and the
  reduction growing to the right, full scale = the span `meterRangeMax -
  meterRangeMin` (0..span as usual). One long tick per label, no minor ticks and no
  arc line; labels are positive, at a step that divides the span into 3..7 equal
  parts so the last label sits at full scale (span 20 -> 0 4 8 12 16 20, span 10 ->
  every 2, span 30 -> every 5, span 14 -> every 2, span 18 -> every 3). A span with
  no such step falls back to at most seven labels that may stop short of full scale. The legend is a small bold "dB" over "COMPRESSION". The needle
  position is `reduction / span` (linear) through the same ballistics. `meterInvert`
  mirrors the Backlit face like Cream (0 on the right for the linear scale).
- **Ballistics.** The needle is a damped mechanical system: 99 % of a step in
  300 ms with about 1.2 % overshoot (second order, damping 0.81, natural
  frequency 13.55 rad/s), integrated in steps of at most 1 ms so it does not
  depend on the push or repaint rate. It applies in every mode, including `Gate`
  and `Custom`, and it replaces `meterRelease` and `meterPeakHold`, which
  `Vintage` ignores (there is no peak marker). The needle keeps moving after the
  last value: the panel repaints at 30 Hz while it travels and stops when it
  has settled.
- **Reversal.** `meterInvert` mirrors the whole face left to right: the rest end
  on the right, +3 and the red band on the left, the percentage row mirrored and
  the needle swinging the other way. Text stays readable. Unlike the LED styles,
  `GainReduction` does **not** add its own implicit reversal on `Vintage` (the
  reduction face already falls from 0); only `meterInvert` mirrors.
- **Small sizes.** Legible from about 160 x 90 px (labels at the 6.5 px minimum); larger is better. When the face gets small the
  percentage row goes first, then minor ticks, then the printed numbers. A
  panel that is much taller than wide leaves empty card above and below the
  scale.
- `meterScaleMarks` off hides the printed numbers and the percentage row but
  keeps the ticks, the red band and the legend. `meterPreview` shows a needle
  position while designing (0.7 on the default range is 0 VU at the default
  reference).

## Binding a meter in the designer

`meterSource` removes the script from the equation: pick a module and then a
`meterData` entry, and the engine reads it at 30 Hz and drives the segments. The
binding reads external display buffer slots, so it is designed to work in the
HISE IDE and in exported plugins (confirmed by the test plan stages A2/B in
`plugin-template/docs/manual/11-meters.md`).

- `meterSource` lists `None`, `Master Output`, then effect modules only (Script
  FX, hardcoded FX, other effects), stored as module id.
- `meterData` lists, for the chosen source:
  - `Output level` (max of L/R), `Output level L`, `Output level R`: the
    post-effect peak of the module (`Processor::getDisplayValues()`). No input
    level from this route.
  - Script FX: one entry set per node whose display buffer is on an External
    slot. Known dynamics (`dynamics.gate`, `dynamics.comp`,
    `dynamics.limiter`, `dynamics.updown_comp`) show only `Gain reduction - slot
    N (nodeId)`; `core.peak` / `core.peak_unscaled` show only `Level - slot N
    (nodeId)`; every other node (`envelope_follower`, `jdsp.jcompressor`, project
    custom nodes) shows both, and you pick the one it writes. Visualiser nodes
    (`analyse.*`, `envelope.*`, `core.oscillator`, `core.ramp`) are not listed. This is in the
    HISE build after commit `f239d22`. Custom nodes:
    `plugin-template/docs/manual/12-custom-node-meters.md`.
  - Hardcoded FX (compiled network): `Gain reduction - slot N` and
    `Level - slot N` per compiled slot, without node names.
- The stored value is the label; only the kind and slot number matter at runtime,
  so renaming a node does not break the meter. An empty `meterData` is
  `Output level`; old `meterSourceNode` values are ignored.
- Required once per node: in the scriptnode editor, click the small slot icon
  at the right end of the node's bottom row (the "Drag to modulation target"
  bar; `dynamics.updown_comp` has it only in the build after `f239d22`; custom
  C++ nodes have it at the bottom right of their display widget) and set
  the node's display buffer to `External DisplayBuffer Slot #N` if that slot already exists,
  otherwise to `Add new external DisplayBuffer`, which creates the next slot (the
  first one is Slot #1). (The default Embedded buffer cannot
  be reached from the module). Slot #N is `slot N` in `meterData`. Two nodes must
  not share a slot. For an input level, put a `core.peak` node at the start of the
  network with its own External slot.
- Data: the deepest gain reduction (or highest level) of the last 50 ms of the
  slot buffer; resolution is one audio block plus up to about 30 ms UI lag.
- The console shows one warning per panel per problem, with the fix:
  `module '...' was not found`; `has no display buffers` / `slot N does not exist
  in '...'` (after the first slot exists it only reappears on reload); `slot N of
  '...' has no display buffer (no node writes to it)`; `has no display buffers
  (Master Output only supports Output level)` for sources without display buffers
  (Master Output, stock effects); `meterData '...' is not valid, pick an entry
  from the meterData list`.

So a gain-reduction meter is: `meterStyle = Segmented` (or `Diodes`),
`meterMode = GainReduction`, `meterRangeMin = 0`, `meterRangeMax = 20`,
`meterSource = <Script FX id>`, `meterData = Gain reduction - slot 1 (comp1)`,
no script. Recipes: `plugin-template/docs/manual/11-meters.md`.

Leave `meterSource` on `None` to keep driving the panel from `setMeterValue`;
the two paths do not have to be mixed per panel.

`meterPanelBackground` off removes the panel's own fill and border, so the meter
sits directly on the rack image; `meterTrack` off removes the renderer's plate
inside the segments. Both off is a fully transparent meter.

### 3D LEDs

`Segmented`, `Diodes` and `Arc` draw each LED as a glass lens by default
(`meterLed3D` on; in the VST `MeterOptions::led3D`). Light comes from the upper
left, as on the knobs. A lit LED keeps its full colour with a slightly
brighter core (same hue and saturation) and a darker rim, a thin dark edge and a small specular highlight; a
soft glow of its colour reaches about half an LED past it (the peak-hold LED is
lit and glows a little stronger). An unlit LED is a dark tinted lens with a
faint rim and a weaker highlight, so the off state reads as glass, not as a
flat block. Segments are shaded along their short axis like a cylinder, diodes
are round domes. On `Arc` the dots are domes and, on a thin arc, the short chord segments are lenses turned to the arc's tangent; the light stays upper left in panel space. Below about 4 px per LED the highlight is dropped and the glow
shrinks. The layout keeps up to a fifth of the cross size free for the glow; the
rest fades out before the component edge. Colours, thresholds, spacing,
`meterTrack` and `meterInvert` are unchanged. Peak hold shows the held LED lit
and slightly brighter instead of the flat strip or ring; with peak hold off no
peak is marked. The LEDs are a little smaller than in flat mode because of that
glow room (on `Arc` the arc is fitted a little smaller). `Bar`,
`Needle` and `Vintage` ignore the property. Turn it off to get the old flat
drawing exactly. The lower block of `docs/meter-styles.png` shows flat and 3D side by side for all three.

`meterScaleMarks` off drops the dB ticks above a segmented row and the printed
numbers on a needle (on `Vintage` also the percentage row, the ticks stay).

## Script API

```javascript
// normalised 0..1
vu_out_l.setMeterValue(0.63);

// decibels, mapped through meterRangeMin / meterRangeMax
gr_comp.setMeterValueFromDecibels(4.2);

// last pushed value
var v = vu_out_l.getMeterValue();
```

Attack, release, peak hold, segment rounding, the arc geometry and the needle
scale all live in the engine, so a meter costs one call per frame instead of a
paint routine.

## Segment series

A count alone gives equal dB steps, which is what a classic LED meter does:
30 segments over -60..0 dB is 2 dB per segment. When the steps should not be
equal, put the boundaries in `meterThresholds` instead:

```
-60, -48, -36, -24, -18, -12, -9, -6, -3, 0
```

Those are upper edges in dB, low to high; the field accepts commas, spaces or
newlines, sorts them, and the number of values becomes the number of segments
(10 here, whatever `meterSegments` says). A segment switches on when the signal
reaches its own edge, so the top few dB get five of the ten segments and the
noise floor gets one. Colour still follows the dB position, so the green, amber
and red ramps stay where they were.

`meterScale = Log` does the same without typing a list: it bends the equal-step
series so the steps shrink towards the top (`1 - (1 - u)^2`), which gives finer
resolution near 0 dB and coarser resolution at the bottom. Use it for a
low segment count; with 30 segments the difference is barely visible.

The `Segment series` block at the bottom of `docs/meter-styles.png` shows a
30 segment linear meter, a 10 segment log meter and an explicit 10 value array,
all at the same level.

## What it looks like

`docs/meter-styles.png` is generated by `NamForgeMeterShot` (`--flat` forces `led3D` off everywhere, `--led3d-review prefix` writes the Segmented / Diodes / Arc review sheets, `--led3d-measure` prints the lens saturation against the flat colour):

```
pwsh -File tools/build-vst.ps1          # or cmake --build ..\build-vst --config Release
& ..\build-vst\NamForgeMeterShot_artefacts\Release\NamForgeMeterShot.exe '..\namforge\docs\meter-styles.png'
```

The sheet is one row per style and one column per mode, plus a lower block for
orientation, arc sweep and needle sizes, and a `Vintage` block (Gain and
GainReduction, normal and inverted, at several needle positions, plus small
sizes). The same tool has `--ballistics` (prints the Vintage needle step
response and settling), `--compare ref.png out.png` and `--diff a.png b.png
[rows]`. Use square-ish panels for `Arc` and
`Needle`: a 240 degree arc in a 100 px tall panel is only about 60 px across,
because the sweep, not the width, sets the radius.

## Notes

- The engine draws the meter even when the panel also has a paint routine. Keep
  the paint routine for text, not for bars.
- `bufferToImage` should stay off for a live meter; the panel repaints on every
  value push.
- `meterTrack` is off by default: the meter sits on whatever the panel's
  `bgColour` (or an image) provides, so it does not bring its own black box.
  Turn it on for `Segmented`/`Diodes` when there is no designed plate behind
  them.
- Colours use the renderer defaults (green `#35D06A`, amber `#E8C84A`, red
  `#E85A4A`), which match the original `vu.js` / `gr.js` palette. Per-panel
  colours are not exposed yet.

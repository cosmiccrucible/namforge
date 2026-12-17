# Nam Forge knob collection

## Where this lives

The single source is the `nf_widgets` JUCE module in the `cce-shell` repository
(`cce-shell/modules/nf_widgets/Knobs/` and `.../Meters/`). `namforge/vst/Source/Knobs`
and `Source/Meters` and `hise-engine/hi_tools/hi_tools/NamForgeKnobs` and
`NamForgeMeters` are **generated copies**: edit only in `cce-shell`, then run
`python cce-shell/tools/sync_widgets.py` (`--check` verifies). The knob code
compiles on both JUCE 6.1.3 (HISE) and JUCE 8 through `NfJuceCompat.h`;
`python cce-shell/tools/check_juce_compat.py` proves it.

Vector JUCE LookAndFeel models. No images or fonts, and every dimension scales
from the slider bounds.

The model and class names are generic and carry no trade marks. HISE also
accepts the older model names (Boss, Neve Basic, SSL, Rectifier, Davies, ...)
as aliases, so saved projects still load.

| Model | Class | Description |
|---|---|---|
| Japan Skirted | `JapanSkirtedLookAndFeel` | Fluted body on a wide gloss-black skirt; the axial rack-panel view. |
| Japan | `JapanLookAndFeel` | The same body and spun-aluminium cap without the skirt. Axial view only. |
| Lancashire | `LancashireLookAndFeel` | Soft satin fluted knob: eighteen rounded flutes, a flat rim, a shallow recessed top and a radial pointer. Straight-on view. |
| Marconi | `MarconiLookAndFeel` | Dished plastic disc with two tapered wings and an index inlay along the pointer wing. Straight-on view. |
| Chicken-Head | `ChickenHeadLookAndFeel` | Asymmetric pointer knob with a wide tail, tapered pointer and raised hub. Straight-on view. |
| Chicken-Head Skirted | `ChickenHeadSkirtedLookAndFeel` | The Chicken-Head body on a softly domed round skirt of the same plastic; the tail overhangs it and the pointer protrudes past it. |
| Oblong | `OblongLookAndFeel` | Circular base with a raised rectangular pointer bar, a longitudinal white pointer stripe at its outer end, and a set-screw hole. Straight-on view. |
| Numbered | `NumberedLookAndFeel` | Two-tier skirt knob with large numbers near the outer edge descending 10→1 left to right, with 5 at top centre. No pointer; text labels omitted. Numbers are white except on White and Cream. Straight-on view. |
| Milton | `MiltonLookAndFeel` | Fluted black case with a flat shoulder and a steep wall, and a spun-metal cap; pointer black on silver/gold, white on brushed black. Straight-on view. |
| Domed | `DomedLookAndFeel` | Skirtless domed brushed-metal body with a large dot indicator; metal palette only (silver, gold, brushed black). Straight-on view. |
| Oxford | `OxfordLookAndFeel` | Thin segmented grey ring with a coloured insert and white pointer. Straight-on view. |
| Oxford Crenellated | `OxfordCrenellatedLookAndFeel` | Oxford body with five large raised grip sections separated by narrow recessed indents. Straight-on view. |
| American | `AmericanLookAndFeel` | Four-lobed metal body (metal palette, default brushed black), one lobe larger, with a coloured insert (plastic palette) and a Japan-style position dot. Straight-on view. |
| Spaceship | `SpaceshipLookAndFeel` | Brushed metal core, black knurled ring, metal skirt with a black triangular pointer. |
| Vaporwave | `VaporwaveLookAndFeel` | Flat plastic disc in a dark bevelled bezel (0.10 of the radius) with a straight bar pointer; plastic finish only. |
| Beacon | `BeaconLookAndFeel` | All-black plastic knob: beaded skirt, raised domed cap and a straight rectangular pointer. The palette colours the POINTER, not the body (default Modern Orange; warm white on Black). |
| Coin | `CoinLookAndFeel` | One-piece metal knob with a 24-bead scalloped edge, flat face and a straight bar pointer; metal finish only (aluminium, gold, brushed black), `knobFinish` is ignored. |
| Modernist | `ModernistLookAndFeel` | Flat plain plastic disc with a thin rounded edge and a square-ended bar pointer; plastic palette (default Modern Orange). |
| Locket | `LocketLookAndFeel` | Glossy black body with a short pointer tab and a white line along it, carrying a large raised cap in the plastic palette (default Modern Orange). |
| Dimple | `DimpleLookAndFeel` | Plain round brushed-metal knob whose pointer is a shallow circular dimple near the edge; metal finish only (aluminium, gold, brushed black), `knobFinish` is ignored. |
| Septo | `SeptoLookAndFeel` | Glossy seven-lobed plastic body: steep lobed flanks, a softly domed top with a gloss line along its edge, and an inlaid pointer bar from a lobe crest toward the centre; plastic palette (default Black). |
| Septo Skirted | `SeptoSkirtedLookAndFeel` | The Septo body on a round flat skirt of the same plastic. |
| Chunky | `ChunkyLookAndFeel` | All-plastic tiered knob: a flat skirt with a pointer triangle at its rim, a raised eight-tooth gear with a marker hole in the pointer tooth, a light grey plastic ring and a round centre cap; plastic palette on the skirt, gear and cap (default Black), the ring always grey. |
| Seventysix | `SeventysixLookAndFeel` | Brushed metal insert in a plastic ring; a small spherical dimple near the insert's edge is the pointer; plastic palette for the ring (default Black), metal finish for the insert (default aluminium). |
| Seventysix Skirted | `SeventysixSkirtedLookAndFeel` | The Seventysix ring and insert on a wide sloped plastic skirt, with an inlaid pointer line on the skirt lined up with the dimple. |
| Encoder | `EncoderLookAndFeel` | Black crenellated cap in a dark well, inside a matte black bezel with a fixed ring of 11 LEDs that light one after another with the value; the palette colours the LEDs (default White, Black lights them warm white). |
| Fader | `FaderLookAndFeel` | Linear slider (vertical or horizontal): ridged plastic cap with an inked centre line in a recessed slot with an 11-tick scale; plastic palette, default Black. |
| Fader Metal | `FaderLookAndFeel (FaderProfile::ridged, true)` | Fader with a ridged metal cap brushed along the travel; metal palette, default aluminium. |
| Classic Fader | `FaderLookAndFeel (FaderProfile::classic)` | Mixing-desk mountain-valley cap: crests near both ends, the value line in the central valley; plastic palette, default Black. |
| Classic Fader Metal | `FaderLookAndFeel (FaderProfile::classic, true)` | Classic Fader with a brushed metal cap; metal palette, default aluminium. |
| Crest Fader | `FaderLookAndFeel (FaderProfile::crest)` | Inverse of Classic: the value line on a narrow central crest, near-flat top beyond the valleys, rounded ends; plastic palette, default Black. |
| Crest Fader Metal | `FaderLookAndFeel (FaderProfile::crest, true)` | Crest Fader with a brushed metal cap; metal palette, default aluminium. |
| LED Fader | `FaderLookAndFeel (FaderProfile::crest, false, true)` | Crest cap in black plastic with an LED strip in place of the line; the plastic palette colours the LED (default White, Black lights warm white). |
| Round Fader | `FaderLookAndFeel (FaderProfile::round)` | Domed disc cap with the value line across it; plastic palette, default Black. |
| Round Fader Metal | `FaderLookAndFeel (FaderProfile::round, true)` | Round Fader in turned metal (concentric rings); metal palette, default aluminium. |
| Round Fader LED | `FaderLookAndFeel (FaderProfile::round, false, true)` | Black domed disc with an LED strip coloured by the plastic palette (default White, Black lights warm white). |
| Dimple Fader | `FaderLookAndFeel (FaderProfile::dimple)` | Disc cap with a large concave dimple inside a thin raised rim, no value line; plastic palette, default Black. |
| Dimple Fader Metal | `FaderLookAndFeel (FaderProfile::dimple, true)` | Dimple Fader in turned metal; metal palette, default aluminium. |
| Dimple Fader LED | `FaderLookAndFeel (FaderProfile::dimple, false, true)` | Black Dimple Fader with a lit LED ring round the dimple; the plastic palette colours the LED (default White, Black lights warm white). |
| Bevel Fader | `FaderLookAndFeel (FaderProfile::bevel)` | Wide, short block cap: a flat face with chamfered edges on all four sides and the value line across the face; plastic palette, default Black. |
| Bevel Fader Metal | `FaderLookAndFeel (FaderProfile::bevel, true)` | Bevel Fader in brushed metal; metal palette, default aluminium. |
| Bevel Fader LED | `FaderLookAndFeel (FaderProfile::bevel, false, true)` | Black Bevel Fader with an LED strip across the face; the plastic palette colours the LED (default White, Black lights warm white). |
| Bevel faders at Slim size | `FaderLookAndFeel (FaderProfile::bevel, ...)` + `setSlim (true)` | The Bevel faders with a smaller cap: width 10 % of the slider length, about half the normal cap, never wider than it. Regular track; ticks just clear of the cap. |
| Round and Dimple faders at Slim size | `FaderLookAndFeel (...)` + `setSlim (true)` | The round and dimple faders with a smaller disc: diameter 9 % of the slider length, about half the normal disc on a typical fader, never wider than it. Slim keeps the regular track, tick positions and travel; its ticks sit closer to the track, just clear of the slim cap. |
| Block-cap faders at Slim size | `FaderLookAndFeel (...)` + `setSlim (true)` | The block-cap faders with a smaller cap: the normal proportions sized from the track length (cap length 11.2 % of the slider length, width length / 1.55), about half the normal cap each way on a typical fader. Same palettes and track. |

Fader size and ticks are options, not models: `setSlim (true)` and `setShowTicks (false)`, in HISE the slider properties `faderSize` (`Regular` / `Slim`) and `faderTicks` (on / off); the factory takes them as `namforge::FaderOptions`. The older `Slim ...` model names still load at Slim size. The preview has Fader size and Fader ticks controls, and `--shot ... --no-ticks`.

The two Japan models derive from `JapanKnobLookAndFeel`, which owns the shared
renderer. A model only chooses the `skirted` flag; shading, fluting, cap
brushing and the position dot stay consistent by construction.

## Lighting

Every model in the collection is lit by one fixed source, `KnobLight` in
`KnobColours.h`: **Photoshop 135 deg azimuth / 37 deg altitude**, which is
upper-left. Photoshop angles use 0 deg = right and 90 deg = up, and the helper
converts to screen space (y down) internally.

- Diffuse, specular, gradient and rim terms all derive from `light.key()`,
  `light.spec()`, `light.litPoint()`/`shadedPoint()` and `KnobLight::toArcAngle()`.
- Nothing derives a light angle from a knob position.
- A part that rotates with the control (the Chicken-Head body, the Oblong
  pointer bar) asks for `light.unitDirectionInRotatedSpace (angle)`,
  so the highlight stays upper-left while the part turns.
- Every model exposes `setLightSourceDegrees (azimuth, altitude)` if a plugin
  needs to match a lit background image.
- A host that rotates the finished drawing (HISE's rotating slider wrapper)
  calls `setLightPreRotation (angle)`; the light and the contact shadows
  (`light.panelPoint()`, `light.panelRect()`) then stay put on the panel.

Do not add a new hardcoded `cos (a - 2.35f)` style constant; add the term from
`KnobLight` instead, or the highlight will drift with the body and disagree with
the rest of the collection.

### Shadow and metal tuning

`KnobLight` also carries three shared amounts that every model reads:

| Member | Default | Effect |
|---|---|---|
| `shadowDepth` | 0.65 | Depth of the dark side of plastic faces, hubs and bodies (`light.shade()`). 1 is the original, harder look. Contact shadows, outlines and pointers are not affected. |
| `metalBrightness` | 1.30 | Lift for metal key reflections and speculars (`light.metalHighlight()`), never past 0.90. |
| `metalContrast` | 1.12 | Depth of the dark reflection bands on metal (`light.metalDark()`). |

Per instance: `laf.setShadowDepth (0.8f)` and `laf.setMetalLighting (1.3f, 1.12f)`.

A disabled slider is drawn through `KnobDisabledLayer`, a transparency layer at
52 %. Do not use `g.setOpacity` for this: the next `setColour` or gradient fill
replaces the opacity, so the knob would not dim.


## Lancashire

`LancashireLookAndFeel` is intentionally axial only: the straight-on view shows
the softly scalloped fluted edge, the shallow recessed top and the pointer. It
has no metal cap.
It supports the same plastic palette:

```cpp
#include "Knobs/LancashireLookAndFeel.h"

LancashireLookAndFeel laf;
laf.setPlasticFinish (KnobFinish::vintageOxblood);   // default is Lancashire oxblood
slider.setLookAndFeel (&laf);
```

## Marconi

`MarconiLookAndFeel` is the straight-on Marconi knob: a dished plastic disc
with two tapered wings and a white index line inlaid along the pointer wing.
The outline turns with the value; its shading is laid out in panel space.

```cpp
#include "Knobs/MarconiLookAndFeel.h"

MarconiLookAndFeel laf;                    // black by default
laf.setPlasticFinish (KnobFinish::modernRed);  // optional palette colour
slider.setLookAndFeel (&laf);
```

## Classic amp knobs

The reference-derived set uses the same construction rules: straight-on, vector
only, no baked assets.

- `ChickenHeadLookAndFeel` — asymmetric pointer and wide tail.
- `OblongLookAndFeel` — circular base, raised rectangular pointer bar,
  longitudinal white pointer stripe, set screw.
- `NumberedLookAndFeel` — numbered skirt; no VOLUME/TONE text and no pointer.
  Large numbers, set toward the outer edge clear of the top ring, run 10→1 left to right with 5 at top centre,
  white on every finish except White and Cream, which use charcoal. The scale
  is anchored for the top readout: 1 at the minimum, 5 at the centre, 10 at the
  maximum, so the gaps above 5 are slightly tighter than those below.
- `MiltonLookAndFeel` — fluted body and spun-metal cap; black pointer on
  silver/gold, white on brushed black.
- `DomedLookAndFeel` — skirtless brushed-metal body with a large dot
  indicator; black on silver/gold, white on brushed black; metal palette only.

Milton also accepts the brushed-metal finishes:

```cpp
MiltonLookAndFeel marshall;
marshall.setPlasticFinish (KnobFinish::black);
marshall.setMetalFinish (KnobMetalFinish::gold);
```

Domed is metal-only:

```cpp
DomedLookAndFeel domed;
domed.setMetalFinish (KnobMetalFinish::aluminium); // or gold / black
```

## Console knobs

- `OxfordLookAndFeel` — thin segmented grey grip ring with a raised coloured insert.
  The palette colour applies to the insert.
- `OxfordCrenellatedLookAndFeel` — the same Oxford insert with a five-tooth crenulated
  skirt: large raised sections separated by the same narrow indents as before.
- `AmericanLookAndFeel` — four-lobed metal body with one slightly larger lobe, a
  coloured insert and a Japan-style position dot aligned with the knob angle.
  The plastic palette colours the insert, the metal palette the body (default
  brushed black); the dot is black on aluminium and gold, warm white on brushed
  black. There is no pointer line.

Oxford uses white pointer lines except on White and Cream, which use charcoal.

## Plastic texture

Plastic surfaces get a fine matte grain through the shared
`KnobLookAndFeel::texturePlastic (g, pathOrEllipse, side [, anchor])`, called
after a plastic fill and before its gloss. A part that slides (a fader cap)
passes its corner as `anchor` so the grain moves with it; rotating knobs leave
it at the origin. Strength `setPlasticTexture (0..1)`, default
0.4; 0 is smooth. A new model calls `texturePlastic` on each plastic part and
never on metal, LEDs or pointers. The preview app has a Plastic texture slider;
KnobShot reads `NAMFORGE_PLASTIC_TEXTURE` for direct (non-`eng:`) renders.

## Pointer rules

- Every pointer/dot/stripe rotates with the knob and reads the current position:
  12 o'clock at centre, 7:30/4:30 at the extremes.
- Pointer colour follows the body/plinth: warm white `#FFF8E8`, charcoal
  `#1B1B1B` only for White and Cream. Inserts do not change it.
- Metal-surface pointers are black `#111111` on silver/aluminium and gold, and
  warm white `#FFF8E8` on brushed black. Use a contrasting edge.
- Numbered has no pointer. Chicken-Head's body is the pointer; its index line
  follows the same colour rule.

## Colours

`KnobColours.h` defines two curated plastic palettes, plus Black and White:

- Modern: red, blue, green, purple, yellow, orange
- Vintage: oxblood, royal blue, sage green, grey, cream

Use a named finish or any `juce::Colour`:

```cpp
laf.setPlasticFinish (KnobFinish::modernBlue);
laf.setPlasticColour (juce::Colour (0xff5b262b));   // custom oxblood
```

The renderer derives highlight, shadow and indicator contrast from the plastic
colour. Light finishes get a charcoal indicator; dark finishes keep the off-white
dot.

The metal cap has a separate finish set:

```cpp
laf.setMetalFinish (KnobMetalFinish::gold);   // aluminium, gold or black
laf.setMetalColour (juce::Colour (0xffd3a64c));
```

| Finish | Base colour |
|---|---|
| Brushed Aluminium | `#C8C3B7` |
| Brushed Gold | `#D3A64C` |
| Brushed Black | `#383838` |

## Palette preview requirement

Every new knob model must ship with a full contact sheet covering all thirteen
plastic finishes:

- Black, White
- Modern: red, blue, green, purple, yellow, orange
- Vintage: oxblood, royal blue, sage green, grey, cream

Use one large render per finish, label each swatch, and rely on the automatic
indicator contrast. Save the sheet as `docs/<model>-palette.png` and link it from
the model's documentation.

## Use

```cpp
#include "Knobs/JapanSkirtedLookAndFeel.h"   // or JapanLookAndFeel.h / JapanKnobs.h

JapanSkirtedLookAndFeel laf;

slider.setLookAndFeel (&laf);
```

Or use the family factory:

```cpp
#include "Knobs/JapanKnobs.h"

auto laf = makeJapanLookAndFeel (JapanModel::japan);          // no skirt
auto skirted = makeJapanLookAndFeel (JapanModel::japanSkirted,
                                    KnobFinish::vintageCream,
                                    KnobMetalFinish::gold);
```

Set the LAF on the editor so every child slider inherits it, keep the member
before the sliders, and call `setLookAndFeel (nullptr)` in the editor destructor.

## Preview

`NamForgeKnobPreview` is a live window: one large and three small draggable
knobs sharing a value, with Model / Finish / Metal lists, an Enabled toggle and
a light or dark panel. It draws through the library's
`namforge::createLookAndFeel` factory (`NamForgeKnobs.h`), rotating wrapper included,
so a knob moves and lights as it will in the designer; the lists come from the same
factory. Drag or scroll a knob; double-click resets it to the middle.
`--model <name>` opens it on that model (a designer `knobModel` name);
`--shot <file.png> [model] [value]` writes the window to a PNG and exits.
For a linear model (Fader) it shows a tall vertical fader, a long horizontal
one and a small pair. `--palette <file.png> <model> [light|dark] [value]`
writes a contact sheet of every plastic finish (faders: verticals, then
horizontals).

```powershell
& $cmake --build build-vst --config Release --target NamForgeKnobPreview
& build-vst\NamForgeKnobPreview_artefacts\Release\NamForgeKnobPreview.exe
```

`NamForgeKnobShot` renders min / centre / max at 560 px. Pass a comma-separated
position list as the last argument to check the light at angles that are not
multiples of 45 deg:

```powershell
& build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe 'build-vst\boss.png' boss topdown black aluminium
& build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe 'build-vst\boss-gold.png' japan-skirted topdown black gold
& build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe 'build-vst\neve.png' lancashire topdown vintage-oxblood
& build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe 'build-vst\marconi.png' marconi topdown black
& build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe 'build-vst\fender.png' fender topdown black
& build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe 'build-vst\domed-silver.png' domed topdown none silver
& build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe 'build-vst\ssl.png' ssl topdown modern-blue
& build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe 'build-vst\ssl-cren.png' oxford-crenellated topdown modern-blue
& build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe 'build-vst\api.png' api topdown black

# Light check: the highlight must stay upper-left at every position.
& build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe 'build-vst\light-check.png' chicken-head topdown modern-red none '0.12,0.27,0.41'
```

## QC colour checks

Never sign off a model on one finish. Render at least **black, white and a
saturated colour** (green is the reference swatch) before it counts as done:

| Finish | What it proves |
|---|---|
| `black` | Silhouette, rim highlights and pointer contrast. Also the trap: near-black gradients are nearly indistinguishable, so a wrong shading direction hides here. |
| `white` | Exposes inverted or misplaced gradients, bad clipping and anything drawn on the shaded side. |
| `modern-green` | Saturated mid-tone: shows hue shifts, washed specular and highlights that are too weak or too strong. |

Metal models need the same treatment with their own set: `aluminium` (light),
`gold` (saturated) and `brushed black` (dark).

Check three positions as well, not just the centre, and check both drawing
paths - the direct one and `eng:`, which is what the designer uses:

```powershell
# three finishes, three positions
& build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe 'build-vst\qc-black.png' marconi topdown black none '0.25,0.5,0.75'
& build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe 'build-vst\qc-white.png' marconi topdown white none '0.25,0.5,0.75'
& build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe 'build-vst\qc-green.png' marconi topdown modern-green none '0.25,0.5,0.75'

# the same through the HISE path
& build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe 'build-vst\qc-green-eng.png' eng:marconi topdown modern-green none '0.25,0.5,0.75'
```

What each check is looking for:

- the pointer sits at the value (7:30 / 12:00 / 4:30 for min / centre / max),
- the highlight stays upper-left at every position and in every finish,
- no shadow or specular sits on the lit side,
- nothing rotates that should not: the body, grain and flutes may turn, the
  light must not.

This is not theoretical. The Marconi cap was shaded from the wrong side for
several rounds and looked acceptable on black; rendering it with
`modern-yellow` showed a dark blob on the lit side immediately.

## Add a model

Create a thin wrapper rather than copying the renderer:

```cpp
class MyJapanLookAndFeel : public JapanKnobLookAndFeel
{
public:
    MyJapanLookAndFeel() : JapanKnobLookAndFeel (true) {}   // true = skirted
};
```

If the new model needs a different proportion, add it to the parameterised
geometry in `JapanKnobLookAndFeel::drawTopDown` instead of forking the drawing
code. The named model should remain a thin constructor.

# Nam Forge knob collection

A small collection of vector JUCE LookAndFeel models. The Japan family shares
[`JapanKnobLookAndFeel.h`](../vst/Source/Knobs/JapanKnobLookAndFeel.h); named
models are thin subclasses in [`vst/Source/Knobs`](../vst/Source/Knobs).

## Pointer rule

Every pointer, dot, stripe or index indicates the knob's position: it rotates
with the knob, points to 12 o'clock at centre and 7:30/4:30 at the extremes.
Pointers follow the **body/plinth** colour: warm white `#FFF8E8` on every body
colour except White and Cream, which use charcoal `#1B1B1B`. Inserts do not
change the pointer colour (the American dot follows its metal body, never the
insert). Metal-surface pointers are black `#111111` on
silver/aluminium and gold, and warm white `#FFF8E8` on brushed black.
Numbered has no pointer; Chicken-Head's body is the pointer and its index line
follows the same rule. Full specification:
[test-plugin-style-guide.md](test-plugin-style-guide.md#pointers-and-indicators-must).

![Pointer conformance](pointer-conformance.png)

## Lighting

All thirteen models are lit by one fixed source: Photoshop convention, **135 deg
azimuth / 37 deg altitude**, i.e. upper-left. The single description is
`KnobLight` in [`KnobColours.h`](../vst/Source/Knobs/KnobColours.h); every
diffuse, specular, face-gradient and rim term is derived from it, and no model
carries its own light angle. Each model also accepts
`setLightSourceDegrees (azimuth, altitude)` if a plugin has to match a lit
background image.

The light is fixed in panel space while the knob turns. Models whose body or
pointer bar rotates (Chicken-Head, Oblong) pull the light into
their local frame, so the highlight stays upper-left at every position instead
of travelling around with the part.

![Fixed light at 0.12, 0.27 and 0.41](light-check-rotating.png)

Full specification and the migration notes:
[knob-light-source.md](knob-light-source.md).


> **Domed update (2026-11-18):** the Domed is now skirtless brushed
> metal with a large dot indicator and a silver/gold/brushed-black metal palette.
> See [domed-knob.md](domed-knob.md); the Domed entry below uses the
> metal palette, not the plastic one.

The model and class names are generic and carry no trade marks. HISE also
accepts the older model names (Boss, Neve Basic, SSL, Rectifier, Davies, ...)
as aliases, so saved projects still load.

| Model | Class | Description |
|---|---|---|
| Japan Skirted | `JapanSkirtedLookAndFeel` | Fluted body on a wide gloss-plastic skirt — the reference reconstruction. |
| Japan | `JapanLookAndFeel` | Same body and spun-aluminium cap with no skirt; the fluted body is the outer diameter. |
| Lancashire | `LancashireLookAndFeel` | Soft satin fluted knob: eighteen rounded flutes, a flat rim, a shallow recessed top and a radial pointer. Straight-on view only. |
| Marconi | `MarconiLookAndFeel` | Dished plastic disc with two tapered wings and an index inlay along the pointer wing. Straight-on view only. |
| Chicken-Head | `ChickenHeadLookAndFeel` | Asymmetric pointer knob with wide tail, tapered pointer and raised hub. |
| Chicken-Head Skirted | `ChickenHeadSkirtedLookAndFeel` | The Chicken-Head body on a softly domed round skirt of the same plastic, a little smaller than the tail's reach, so the tail overhangs it and the pointer protrudes past it; cast shadow onto the skirt. |
| Oblong | `OblongLookAndFeel` | Circular base with a raised rectangular pointer bar, a longitudinal white pointer stripe at its outer end, and a set-screw hole. |
| Numbered | `NumberedLookAndFeel` | Numbered skirt and knurled top; text and pointer omitted. Numbers descend 10→1 left to right with 5 at top centre, large and set toward the outer edge, clear of the top ring, white except on White and Cream. |
| Milton | `MiltonLookAndFeel` | Fluted black case with a flat shoulder and a steep wall, and a spun-metal cap; pointer black on silver/gold, white on brushed black. |
| Domed | `DomedLookAndFeel` | Skirtless domed brushed-metal body with a large dot indicator; black on silver/gold, white on brushed black; metal palette only. |
| Oxford | `OxfordLookAndFeel` | Thin segmented grey ring with a coloured insert and white pointer. |
| Oxford Crenellated | `OxfordCrenellatedLookAndFeel` | Oxford body with five large raised grip sections and the same narrow recessed indents. |
| American | `AmericanLookAndFeel` | Four-lobed metal body (metal palette, default brushed black), one lobe larger, with a coloured insert (plastic palette) and a Japan-style position dot. |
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
| Bevel faders, `faderSize` Slim | `FaderLookAndFeel (FaderProfile::bevel, ...)` + `setSlim (true)` | The Bevel faders with a smaller cap: width 10 % of the slider length, about half the normal cap, never wider than it. Regular track; ticks just clear of the cap. |
| Round and Dimple faders, `faderSize` Slim | `FaderLookAndFeel (...)` + `setSlim (true)` | The round and dimple faders with a smaller disc: diameter 9 % of the slider length, about half the normal disc on a typical fader, never wider than it. |
| Block-cap faders, `faderSize` Slim | `FaderLookAndFeel (...)` + `setSlim (true)` | The block-cap faders with a smaller cap: the normal proportions sized from the track length (cap length 11.2 % of the slider length, width length / 1.55), about half the normal cap each way on a typical fader. Same palettes and track. |

![Nam Forge knob collection](knob-collection.png)

![Japan Skirted and Japan](knob-models.png)

Both Japan models are shown at minimum, centre and maximum in the contact sheet:

![Japan library contact sheet](knob-library.png)

## Lancashire

[`LancashireLookAndFeel`](../vst/Source/Knobs/LancashireLookAndFeel.h) is the
straight-on reinterpretation of the MAF Audio plastic knob: a fluted cylinder
with a raised outer rim, recessed top and one radial pointer. It is axial only —
there is deliberately no three-quarter view.

![Lancashire](lancashire.png)

It uses the same plastic palettes and defaults to a Lancashire oxblood (`#6B363A`).
It has no metal cap.

![Lancashire plastic palette](lancashire-palette.png)

## Marconi

[`MarconiLookAndFeel`](../vst/Source/Knobs/MarconiLookAndFeel.h) is the
straight-on Marconi knob: one moulded plastic part with a round body, a broad
flat rim around a shallow recessed dish, and two tapered wings blended in with
soft fillets. A white index line is inlaid along the pointer wing. The wings
are the widest part of the control and point straight up at mid travel.

![Marconi](marconi.png)

Black is the default. The plastic palette colours the whole part:

```cpp
MarconiLookAndFeel marconi;
marconi.setPlasticFinish (KnobFinish::modernRed);
```

![Marconi plastic palette](marconi-palette.png)

## Classic amp knobs

Five reference-derived models, all straight-on and palette-aware:

![Plastic-palette knobs](classic-knobs-palette.png)

| Model | Notes | Full palette |
|---|---|---|
| Chicken-Head | Asymmetric pointer and wide tail | [chicken-head-palette.png](chicken-head-palette.png) |
| Oblong | Raised rectangular pointer bar, longitudinal white pointer, set-screw hole | [oblong-palette.png](oblong-palette.png) |
| Numbered | Numbers descend 10→1 left to right, with 5 at top centre; no text or pointer. Large white numbers near the outer edge, charcoal on White and Cream | [numbered-palette.png](numbered-palette.png) |
| Milton | Fluted black body, spun-metal cap | [milton-palette.png](milton-palette.png) |
| Domed | Skirtless brushed-metal body, large dot indicator; metal palette only | [domed-metal-palette.png](domed-metal-palette.png) |

The Numbered model keeps the numbered scale but omits all text and the pointer;
the numbers sit in the outer part of the skirt, clear of the top ring, run 10→1 left to right, and centre **5** at
the top. The scale is anchored so that the number under 12 o'clock reads the
position when the body turns with the value (HISE): **1** at the minimum, **5**
at the centre and **10** at the maximum. Equal gaps cannot do that and still line
the end numbers up, so the five gaps from 10 to 5 are slightly tighter than the
four from 5 to 1. Milton also supports the brushed-metal finishes. Domed
uses the metal palette exclusively (silver, gold, brushed black); see
[domed-knob.md](domed-knob.md).

![Numbered scale readout at 0, 0.25, 0.5, 0.75 and 1](numbered-scale-check.png)

## Console knobs

Three straight-on console-style models:

![Oxford palette](oxford-palette.png)

**Oxford** — thin segmented grey grip ring, raised coloured insert and a white
pointer line. The palette controls the insert; the ring stays grey.

![Oxford Crenellated palette](oxford-crenellated-palette.png)

**Oxford Crenellated** — the same Oxford insert and pointer, with a skirt of five large
raised grip sections separated by narrow recessed indents.

![American palette](american-palette.png)

**American** — four-lobed metal body with one slightly larger lobe, a coloured
insert and a Japan-style position dot. There is no pointer line; the dot sits
on the knob's angle and provides the position reference. The plastic palette
controls the insert; the metal palette (`setMetalFinish`, HISE `knobMetal`)
the body, default brushed black. The dot follows the metal-surface pointer
rule: black on aluminium and gold, warm white on brushed black. The dark ring
that bounds the insert is concentric and of constant width, and the offset
shadows are placed in panel space, so nothing changes width as the knob turns.

![American body in brushed black, aluminium and gold](knob-american-metals.png)

Oxford uses white pointer lines except on White and Cream, which switch to charcoal.

## Vaporwave

[`VaporwaveLookAndFeel`](../vst/Source/Knobs/VaporwaveLookAndFeel.h) is a flat
plastic disc in a thin dark bezel (about 10% of the outer radius). Like the
rest of the collection it is lit from the upper left: the bezel lightens to
grey toward the light and is darkest on the far side; the face is one solid
plastic colour with a thin light rim on the lit edge and a soft shadow along
the far edge. A straight, square-ended bar pointer runs
from the face edge to 0.2 of the radius from the centre. Only the pointer
moves; the bezel and face shading are derived from `KnobLight` and stay put on
the panel, including through the HISE rotating wrapper. Default finish is
`modern-orange`; the pointer follows the usual rule (warm white, charcoal on
White and Cream). There is no metal part.

![Vaporwave at minimum, centre and maximum](knob-vaporwave.png)

## Beacon

[`BeaconLookAndFeel`](../vst/Source/Knobs/BeaconLookAndFeel.h) is an all-black
plastic knob: a smooth skirt with a faint ring of 32 small beads inside its edge, a slightly smaller,
concentric raised cap that casts a thin shadow onto the skirt, and a straight
rectangular pointer bar (0.60 of the radius long) on the cap. The body is
always the collection's Black plastic (`#202020`). Unlike every other model the
palette colours the **pointer**: `setPlasticFinish` / `setPlasticColour` (HISE
`knobFinish`) set the bar colour, default `modern-orange`. The bar is a coloured
insert with lens shading (HSB brightness changes, so it stays saturated). With
the Black finish the pointer would vanish on the body, so it is drawn warm white
`#FFF8E8`. There is no metal part. The beads turn with the body; highlights,
shadows and gradients come from `KnobLight` and stay on the panel.

![Beacon at minimum, centre and maximum](knob-beacon.png)

## Coin

[`CoinLookAndFeel`](../vst/Source/Knobs/CoinLookAndFeel.h) is a one-piece metal
body whose outline is a ring of 24 rounded beads, with one flat brushed face
right up to the beaded edge and a straight bar pointer from near the edge to near the
centre. It is all metal: `setMetalFinish` / HISE `knobMetal` choose aluminium
(default), gold or brushed black, and the plastic palette does not apply
(`knobFinish` is ignored). The pointer is black `#111111` on aluminium and gold
and warm white `#FFF8E8` on brushed black. Metal shading uses the shared
`light.metalHighlight` / `light.metalDark` tuning.

![Coin at minimum, centre and maximum](knob-coin.png)

## Modernist

[`ModernistLookAndFeel`](../vst/Source/Knobs/ModernistLookAndFeel.h) is a flat,
plain plastic disc: a matte face with only a slight lift toward the light, a
thin rounded edge (lit upper-left, shaded lower-right) and a straight,
square-ended bar pointer from just inside the edge toward the hub, with a
narrow bevel outline. The plastic palette colours the body (default Modern
Orange); the pointer follows the collection rule (warm white, or near black on
White and Cream).

![Modernist at minimum, centre and maximum](knob-modernist.png)

## Locket

[`LocketLookAndFeel`](../vst/Source/Knobs/LocketLookAndFeel.h) is a glossy
black body with one short tab on its edge, like the bail of a locket, blended
in with small fillets. A warm-white pointer line is inlaid along the tab. A
large raised cap in the plastic finish (default Modern Orange) fills the body,
with a lit lip toward the light and a soft shadow cast onto the black ring. The
palette colours only the cap; the body is always Black plastic, so the pointer
is always warm white. The outline turns with the value and the tab points
straight up at mid travel.

![Locket at minimum, centre and maximum](knob-locket.png)

## Dimple

[`DimpleLookAndFeel`](../vst/Source/Knobs/DimpleLookAndFeel.h) is a plain
round, all-metal knob: a brushed face with a rounded edge, and a pointer that
is only a shallow circular indent at 0.70 of the radius. The indent is shaded
as a hollow: its wall is in shadow on the side toward the light and shows a
bright lip on the far side. `setMetalFinish` / HISE `knobMetal` choose
aluminium (default), gold or brushed black; the plastic palette does not apply
(`knobFinish` is ignored). The dimple is darkened a little more on brushed
black so it stays legible.

![Dimple in aluminium, gold and brushed black](knob-dimple.png)

## Septo and Septo Skirted

[`SeptoLookAndFeel.h`](../vst/Source/Knobs/SeptoLookAndFeel.h) holds both
models (shared base `SeptoKnobLookAndFeel`). The body has seven rounded lobes:
steep lobed flanks, lit on one side only, around a softly domed lobed top with
a gloss line along its edge. An inlaid pointer bar runs from a lobe crest toward
the centre. `SeptoSkirtedLookAndFeel` sets the body on a round flat skirt of the
same plastic, which the body shades away from the light; `SeptoLookAndFeel` is
the body alone, filling the knob. The plastic palette colours body and skirt
(default Black); the pointer follows the collection rule.

![Septo Skirted at minimum, centre and maximum](knob-septo-skirted.png)

![Septo at minimum, centre and maximum](knob-septo.png)

## Chunky

[`ChunkyLookAndFeel.h`](../vst/Source/Knobs/ChunkyLookAndFeel.h) is an
all-plastic knob in tiers. A round flat skirt (lit rounded edge) carries a
small pointer triangle at its rim. On it stands an eight-tooth gear with
trapezoid, round-cornered teeth: its wall shows on the side away from the
light, its top edge is bevelled (lit toward the light, dark away) and it casts
a shadow onto the skirt. The tooth under the pointer has a marker hole near
its tip, a ring round a dark bore. Set into the gear is a light grey plastic
ring with a rounded, lit crown, and inside it a flat-topped centre cap with a
rolled edge, shaded by the ring on the light side.

The plastic palette (`knobFinish`) colours the skirt, the gear and the cap,
default Black; the ring is always light grey plastic. The triangle and the
hole's ring follow the pointer rule (warm white, charcoal on White and Cream).
The gear, triangle and hole turn with the value; the lighting stays on the
panel. Every plastic part has the plastic grain.

![Chunky in the preview](knob-chunky-preview.png)

![Chunky in every finish, light panel](knob-chunky-palette.png)

![Chunky in every finish, dark panel](knob-chunky-palette-dark.png)

## Chicken-Head Skirted

`ChickenHeadSkirtedLookAndFeel` (in
[`ChickenHeadLookAndFeel.h`](../vst/Source/Knobs/ChickenHeadLookAndFeel.h))
sets the Chicken-Head body on a round, softly domed skirt of the same plastic,
0.70 of the body radius: a little inside the tail's reach (0.80), so the end of
the tail overhangs it and the pointer runs out past it over the panel. The
skirt stays on the panel: a broad radial dome with its hotspot toward the
light, a gentle falloff toward the rim and a soft sheen on the lit shoulder,
with no hard edge band. The body throws a cast shadow onto it away from the
light, so it stands off a surface of its own colour. Plastic palette (default near black); the index line follows
the collection rule.

Both Chicken-Head models outline only the body's silhouette: the tail,
pointer and hub are overlapping shapes, so the outline is stroked first and the
fill covers its inner half, and no edge shows through where the shapes meet.

![Chicken-Head Skirted at minimum, centre and maximum](knob-chicken-head-skirted.png)

## Seventysix and Seventysix Skirted

[`SeventysixLookAndFeel.h`](../vst/Source/Knobs/SeventysixLookAndFeel.h) holds
both models (shared base `SeventysixKnobLookAndFeel`). A flat brushed metal
insert sits in a plastic ring with a lit lip; a small spherical dimple near the
insert's edge is the pointer, shaded as a hollow like Dimple's.
`SeventysixSkirtedLookAndFeel` puts the ring on a wide sloped plastic skirt
(ring 0.71, insert 0.665 of the skirt radius) that the ring shades away from
the light, with an inlaid pointer line on the skirt lined up with the dimple.
`SeventysixLookAndFeel` is the ring and insert alone (insert 0.88 of the knob
radius). Two palettes: the plastic palette colours ring and skirt (default
Black), `setMetalFinish` / HISE `knobMetal` the insert (default aluminium). The
pointer line follows the collection rule.

![Seventysix Skirted at minimum, centre and maximum](knob-seventysix-skirted.png)

![Seventysix at minimum, centre and maximum](knob-seventysix.png)

## Encoder

[`EncoderLookAndFeel.h`](../vst/Source/Knobs/EncoderLookAndFeel.h) is a black
knob with 36 tight, flat-topped crenellations on the edge of its cap and a
shallow dished top, sitting in a dark well inside a matte black bezel. The
bezel carries 11 round LEDs spread over the knob's travel, each in a socket.
They light one after another as the value rises: the first is lit at the
minimum, all are lit at the maximum, and the next LED fades in between steps,
with a glow spilling onto the bezel. There is no pointer; the LED ring is the
indicator. The palette colours the LEDs (default White); the Black finish
lights them warm white (#FFF8E8). The body is always black.

The LED ring stays on the panel and reads the value, so Encoder returns true
from `KnobLookAndFeel::handlesOwnRotation()`. HISE's `RotatingLookAndFeel`
(and KnobShot's `rot:` wrapper) then pass the real value through without
turning the drawing, and Encoder turns only its cap. Every other model keeps
the default (false) and is drawn exactly as before.

![Encoder at minimum, centre and maximum](knob-encoder.png)

![Encoder LEDs in Black (warm white), Modern Red, Blue, Green, Orange and Vintage Cream](knob-encoder-colours.png)

## Fader

**Fader** (`FaderLookAndFeel`) draws linear sliders, `LinearVertical` and
`LinearHorizontal`; other styles fall back to JUCE's default. First pass.

- **Cap:** a rounded plastic block, about 1.55 times as long as it is wide
  (half the slider's width), with a shallow concave top (the half that slopes
  toward the light is brighter), five grip ridges either side of the centre
  (fewer on small caps), a lit rim toward the light and the plastic grain. The
  inked centre line reads the value and follows the pointer rule: warm white,
  charcoal on White and Cream.
- **Track:** a dark slot (7.5 % of the slider width, 3 to 12 px) with an inner
  shadow on the wall nearest the light and a lit lip on the far side, running
  the full travel plus a little overhang. Eleven ticks either side, major at
  both ends and the middle (`setShowTicks (false)`, HISE `faderTicks` off,
  hides them; the track and travel stay the same).
- **Travel:** `getSliderThumbRadius` returns half the cap length, so the cap
  centre covers exactly the value range and the cap never leaves the slider.
  The cap is drawn at whole-pixel positions with its grain anchored to its
  corner, so it is pixel-identical wherever it sits: grain, ridges, LED and
  brushing move with it and nothing shimmers during a drag.
- **Palette:** plastic finishes (`setPlasticFinish`, HISE `knobFinish`),
  default Black. No metal.
- **HISE:** set `knobModel` to `Fader` (or `Fader Metal`, `Classic Fader`,
  `Classic Fader Metal`, `Crest Fader`, `Crest Fader Metal`, `LED Fader`, `Round Fader`,
  `Round Fader Metal`, `Round Fader LED`, `Dimple Fader`, `Dimple Fader Metal`,
  `Dimple Fader LED`, `Bevel Fader`, `Bevel Fader Metal`, `Bevel Fader LED`).
  Two more slider properties apply to every fader model (knobs ignore them):
  `faderTicks` (on by default) shows or hides the ticks, and `faderSize`
  (`Regular` or `Slim`) picks the cap size (`setSlim`). The older `Slim ...`
  model names still load, as that model at Slim size. The slider keeps its `Style`:
  `Horizontal` gives a horizontal fader; `Vertical`, `Knob` or anything else a
  vertical one. The rotation wrapper passes linear sliders through unrotated.

![Fader in every finish, light panel](fader-palette.png)

![Fader in every finish, dark panel](fader-palette-dark.png)

### Fader family: Classic and Metal

Sixteen models share the track and differ in the cap, each in Regular or
Slim size (HISE `faderSize`)
(`FaderLookAndFeel (FaderProfile, bool metalCap, bool ledStrip)`):

| Model | Cap profile | Material |
|---|---|---|
| Fader | ridged | plastic (`knobFinish`, default Black) |
| Fader Metal | ridged | metal (`knobMetal`, default aluminium) |
| Classic Fader | classic | plastic |
| Classic Fader Metal | classic | metal |
| Crest Fader | crest | plastic |
| Crest Fader Metal | crest | metal |
| LED Fader | crest | black plastic, LED strip (`knobFinish` colours the LED) |
| Round Fader | round | plastic |
| Round Fader Metal | round | metal (turned) |
| Round Fader LED | round | black plastic, LED strip |
| Dimple Fader | dimple | plastic |
| Dimple Fader Metal | dimple | metal (turned) |
| Dimple Fader LED | dimple | black plastic, LED ring |
| Bevel Fader | bevel | plastic |
| Bevel Fader Metal | bevel | metal (brushed) |
| Bevel Fader LED | bevel | black plastic, LED strip |

- **Classic profile:** the mixing-desk mountain-valley top. From each end the
  surface climbs to a crest at 56 % of the half-length, then falls into a
  rounded central valley that holds the value line. The shading comes from the
  slope of that height profile against the light: a slope rising away from the
  light is lit, one falling away is shaded, so on a vertical fader the top end
  and the lower valley wall are bright and the upper valley wall is dark. Each
  crest gets a bright edge and a soft shadow just past it; the outer slopes
  carry three fine grip ribs (dropped on small caps).
- **Crest profile:** the inverse of Classic. The value line sits on a narrow
  rounded central ridge whose valleys are at 30 % of the half-length; beyond
  them the top is nearly flat and rolls off convexly into both ends, so the
  block reads raised, not dished (a wider, inverted-classic crest read as
  concave). On a vertical fader the ridge face above the line and the top edge
  are lit, the face below the line and the bottom edge shaded. Each valley has
  a dark crease with a lit lip, and a thin highlight runs along the ridge on
  the light side of the line. No grip ribs.
- **LED Fader:** the crest cap with the body fixed to black plastic and the
  value line replaced by an LED strip: a black bezel slot across the crest, the
  lit lens (palette colour at the edges, 45 % toward white in the core), a
  glint on the edge facing the light and a glow on the cap either side. The
  palette colours the LED like Encoder's ring: default White, Black lights
  warm white `#FFF8E8`. Each colour is lifted to at least 92 % brightness (hue
  and saturation kept), so dark vintage finishes still read as lit LEDs;
  Vintage Grey lights a neutral white. Always lit; disabled dims it with the
  rest of the fader. `knobMetal` is ignored.
- **Round profile:** a domed disc, as long as it is wide (56 % of the slider
  width, at most 30 % of its length), so its travel is longer than the block
  caps'. A radial hotspot toward the light, a shoulder that darkens toward the
  rim and a sheen on the lit side; the value line stops at 80 % of the radius.
  The metal version is turned (concentric rings) instead of brushed along the
  travel. On Round Fader LED the strip spans 66 % of the radius and its glow is
  a soft disc, since a band would catch the rim.
- **Dimple profile:** the round disc with a large concave dimple (78 % of the
  cap radius) inside a thin raised rim. The dish floor is shaded on the side
  nearest the light and lit on the far side, the rim casts a soft crescent
  shadow onto the light side of the floor, the far lip catches the light and
  the rim top has a crisp highlight on the light side. The grain (or the
  turning, on metal) continues into the dish and moves with the cap. There is
  no value line: the cap's position reads the value, as on a real dimpled
  cap. Dimple Fader LED lights a ring round the dimple's edge in a black
  bezel, glowing onto the floor and the rim, with a glint on the light side.
- **Bevel profile:** a wide, short block (length 0.42 x width; width 62 % of
  the fader's cross size, at most 40 % of its length) with a flat face and a
  chamfer on all four sides, 40 % of the cap's half-length wide. Each chamfer
  is lit or shaded by how it faces the light, the folds where they meet the
  face are crisp (lit on the light side, dark on the far side), and the face
  has a faint sheen toward the light. The value line (or the LED strip on
  Bevel Fader LED) spans the flat face. Slim Bevel: width 10 % of the slider
  length, about half the normal cap.
- **Slim:** every block cap (ridged, classic, crest, metal and LED) has a
  Slim version, `setSlim (true)`, model names prefixed `Slim`: a smaller cap
  against the track in both directions. It keeps the normal cap's proportions
  (length 1.55 x width) and takes its size from the track: length 11.2 % of
  the slider length (the normal cap reaches up to 34 %), never wider than the
  normal cap. On the preview's tall fader that is about half the normal cap
  each way. Ticks move in with the narrower cap; ridge and rib counts drop
  automatically where they would crowd. Round and dimple caps have Slim
  versions too: the disc's diameter is 9 % of the slider length, about half
  the normal disc, never wider than it. Slim changes the cap only: the
  track, its ticks and the cap's travel are the regular model's, so a Slim
  fader and its regular model line up exactly. The ticks keep the same
  positions along the track but sit closer to it, just clear of the slim
  cap.

![Classic Fader and Dimple Fader beside their Slim versions: same track](fader-slim-track.png)

![Classic Fader: Regular and Slim size, each with ticks on and off](fader-options.png)

![The preview's Fader size and Fader ticks controls](fader-options-preview.png)

![Normal, first Slim attempt (narrower only), and Slim](fader-slim-compare.png)
- **Metal cap:** the metal palette with the collection's metal highlight and
  dark scales, fine brushing along the travel instead of the plastic grain,
  stronger ridge and rim highlights, and the metal pointer rule (#111111 on
  aluminium and gold, #FFF8E8 on brushed black). `knobFinish` is ignored.

![Classic Fader, Classic Fader Metal and Fader Metal caps, enlarged](fader-caps.png)

![Classic Fader in every finish](fader-classic-palette.png)

![Classic Fader, dark panel](fader-classic-palette-dark.png)

![Fader Metal in every metal finish](fader-metal-palette.png)

![Fader Metal, dark panel](fader-metal-palette-dark.png)

![Classic Fader Metal in every metal finish](fader-classic-metal-palette.png)

![Classic Fader Metal, dark panel](fader-classic-metal-palette-dark.png)

![Crest Fader, Crest Fader Metal and Classic Fader caps, enlarged](fader-crest-caps.png)

![Crest Fader in every finish](fader-crest-palette.png)

![Crest Fader, dark panel](fader-crest-palette-dark.png)

![Crest Fader Metal in every metal finish](fader-crest-metal-palette.png)

![Crest Fader Metal, dark panel](fader-crest-metal-palette-dark.png)

![LED Fader caps, enlarged: default White, and Modern Blue on a dark panel](fader-led-caps.png)

![LED Fader in every finish](fader-led-palette.png)

![LED Fader, dark panel](fader-led-palette-dark.png)

![Round Fader, Round Fader Metal and Round Fader LED caps, enlarged](fader-round-caps.png)

![Round Fader in every finish](fader-round-palette.png)

![Round Fader, dark panel](fader-round-palette-dark.png)

![Round Fader Metal in every metal finish](fader-round-metal-palette.png)

![Round Fader Metal, dark panel](fader-round-metal-palette-dark.png)

![Round Fader LED in every finish](fader-round-led-palette.png)

![Round Fader LED, dark panel](fader-round-led-palette-dark.png)

![Dimple Fader, Dimple Fader Metal and Dimple Fader LED caps, enlarged](fader-dimple-caps.png)

![Dimple Fader in White, and Dimple Fader LED in Modern Blue, enlarged](fader-dimple-white-led.png)

![Dimple Fader in every finish](fader-dimple-palette.png)

![Dimple Fader, dark panel](fader-dimple-palette-dark.png)

![Dimple Fader Metal in every metal finish](fader-dimple-metal-palette.png)

![Dimple Fader Metal, dark panel](fader-dimple-metal-palette-dark.png)

![Dimple Fader LED in every finish](fader-dimple-led-palette.png)

![Dimple Fader LED, dark panel](fader-dimple-led-palette-dark.png)

![Slim Classic Fader in the preview](fader-slim-preview.png)

![The seven Slim caps, enlarged: Fader, Fader Metal, Classic, Classic Metal, Crest, Crest Metal, LED](fader-slim-caps.png)

![Slim Fader in every finish](fader-slim-palette.png)

![Slim Classic Fader Metal in every metal finish](fader-slim-classic-metal-palette.png)

![Slim LED Fader, dark panel](fader-slim-led-palette-dark.png)

![Dimple Fader, Slim Dimple Fader and Slim Round Fader LED](fader-slim-round-compare.png)

![The six Slim round caps, enlarged: Round, Round Metal, Round LED, Dimple, Dimple Metal, Dimple LED](fader-slim-round-caps.png)

![Slim Dimple Fader in every finish](fader-slim-dimple-palette.png)

![Slim Round Fader LED, dark panel](fader-slim-round-led-palette-dark.png)

![Bevel Fader in the preview](fader-bevel-preview.png)

![Bevel Fader, Bevel Fader Metal and Bevel Fader LED (top) and their Slim versions (bottom), enlarged](fader-bevel-caps.png)

![Bevel Fader in every finish](fader-bevel-palette.png)

![Bevel Fader, dark panel](fader-bevel-palette-dark.png)

![Bevel Fader Metal in every metal finish](fader-bevel-metal-palette.png)

![Bevel Fader Metal, dark panel](fader-bevel-metal-palette-dark.png)

![Bevel Fader LED in every finish](fader-bevel-led-palette.png)

![Bevel Fader LED, dark panel](fader-bevel-led-palette-dark.png)

![Slim Bevel Fader in every finish](fader-slim-bevel-palette.png)

![Slim Bevel Fader, dark panel](fader-slim-bevel-palette-dark.png)

## Japan construction

| Part | Technique |
|---|---|
| Body | Eight-lobed contour from a two-harmonic radius function, with a radius and lobe depth selected by the model |
| Skirt | Only on Japan Skirted: gloss gradient, layered contact shadow, rolled outer lip and broad lower-left sheen |
| Cap | Spun aluminium: concentric brush rings, sunburst wedges, radial grain, key reflection, crescent and machined chamfer |
| Position | High-contrast dot on the skirt (Japan Skirted) or on the black top ring (Japan); white on dark plastic, charcoal on light plastic |
| Disabled | Whole knob at 52% opacity |

Japan Skirted nests the fluted body inside the wide flange; Japan uses the fluted
body itself as the outer diameter. Both render axially (flat rack/plugin panel
view); the three-quarter presentation was removed in favour of one consistent
axial set.

![Reference photograph and Japan Skirted at the same skirt diameter](knob-look-and-feel.png)

## Palettes

Black and White are common to both groups. The palettes live in
[`KnobColours.h`](../vst/Source/Knobs/KnobColours.h) as `KnobFinish` values and
are rendered with the same plastic shading.

![Modern palette](palette-modern.png)

![Vintage palette](palette-vintage.png)

- **Modern:** Red `#D94A45`, Blue `#2F7AC8`, Green `#33A466`, Purple
  `#7E5BCB`, Yellow `#E2B12C`, Orange `#E57932`.
- **Vintage:** Oxblood `#5B262B`, Royal Blue `#2C3F73`, Sage Green `#8B9A7E`,
  Grey `#777A78`, Cream `#D9C9A5`.
- **Neutral:** Black `#202020`, White `#E9E7E0`.

Apply a finish directly:

```cpp
laf.setPlasticFinish (KnobFinish::modernBlue);
// or any juce::Colour:
laf.setPlasticColour (juce::Colour (0xff2f7ac8));
```

The renderer derives highlight and shadow shades from the base colour, reduces
the shadow contrast on light finishes, and switches the indicator dot from
off-white to charcoal when the plastic is light enough to need it. The metal cap
has its own finish set, described below.

For a selector UI, enumerate the groups directly:

```cpp
for (auto finish : getKnobPaletteFinishes (KnobPalette::modern))
    addSwatch (getKnobFinishName (finish), getKnobFinishColour (finish));

for (auto finish : getKnobPaletteFinishes (KnobPalette::vintage))
    addSwatch (getKnobFinishName (finish), getKnobFinishColour (finish));

for (auto finish : getCommonKnobFinishes())
    addSwatch (getKnobFinishName (finish), getKnobFinishColour (finish));
```

## Plastic texture

Every plastic surface carries a fine matte grain, like moulded knob plastic:
bodies, skirts, caps, inserts and the black plastic of Encoder, Vaporwave's
bezel and Locket. Metal parts, LEDs and pointers stay smooth. The grain is a
tiled, low-contrast speckle of light and dark specks, scaled with the knob so it
reads the same at every size, clipped to each plastic part and drawn under the
gloss highlights. It turns with the knob, as a moulded surface does. A part
that slides instead of turning (a fader cap) passes its own corner as the
grain anchor, so the grain travels with the part rather than the part sliding
through a fixed grain.

The strength is `KnobLookAndFeel::setPlasticTexture (0..1)`, default 0.4
(`defaultPlasticTexture`); 0 restores the smooth finish. 1 is the intended
ceiling and starts to look like sandpaper on flat faces.

![Plastic grain at 1:1 on Lancashire, Oblong and Encoder](knob-plastic-texture.png)

## Brushed metal

The cap has its own finish set: aluminium, gold and black. The concentric
brushing, sunburst and specular highlights are identical; only the metal base
colour changes.

![Brushed metal palette](metal-palette.png)

```cpp
laf.setMetalFinish (KnobMetalFinish::gold);
// or any juce::Colour:
laf.setMetalColour (juce::Colour (0xffd3a64c));
```

The metal finishes are enumerated by `getKnobMetalFinishes()` for a selector.
Lancashire has no metal part, so these settings do not apply to it.

## Use

```cpp
#include "Knobs/JapanSkirtedLookAndFeel.h"   // or JapanLookAndFeel.h / JapanKnobs.h

JapanSkirtedLookAndFeel laf;
slider.setLookAndFeel (&laf);
```

Or create a named model from the family:

```cpp
#include "Knobs/JapanKnobs.h"

auto laf = makeJapanLookAndFeel (JapanModel::japan);          // no skirt, black
auto skirted = makeJapanLookAndFeel (JapanModel::japanSkirted,
                                    KnobFinish::vintageCream,
                                    KnobMetalFinish::gold);
```

Set the LAF on the editor so all child sliders inherit it. Keep the LAF member
before the sliders and clear it with `setLookAndFeel (nullptr)` in the editor
destructor. The demo editor uses `JapanLookAndFeel`; changing its member type to
`JapanSkirtedLookAndFeel` switches the whole panel to the skirted model.

Lancashire is used the same way:

```cpp
#include "Knobs/LancashireLookAndFeel.h"

LancashireLookAndFeel neve;
neve.setPlasticFinish (KnobFinish::vintageOxblood);
slider.setLookAndFeel (&neve);
```

![Editor with Japan Skirted knobs](knob-ui.png)

## Previewing

`NamForgeKnobShot` renders three large instances and accepts the model, style,
plastic finish and metal finish:

```powershell
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\boss-red.png' japan-skirted topdown modern-red aluminium
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\boss-cream-gold.png' boss topdown vintage-cream gold
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\neve.png' lancashire topdown vintage-oxblood
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\marconi.png' marconi topdown black
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\fender.png' fender topdown black
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\domed-silver.png' domed topdown none silver
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\domed-gold.png' domed topdown none gold
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\domed-black.png' domed topdown none black
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\ssl.png' ssl topdown modern-blue
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\ssl-cren.png' oxford-crenellated topdown modern-blue
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\api.png' api topdown black
```

## QC colour checks

Every model has to be rendered in **black, white and a saturated colour**
(green is the reference swatch) before it is accepted. One finish is not a
check.

| Finish | What it proves |
|---|---|
| `black` | Silhouette, rim highlights, pointer contrast. Also the trap: on near-black the gradients are nearly indistinguishable, so a shading bug hides here. |
| `white` | Exposes inverted or misplaced gradients, bad clipping, anything drawn on the shaded side. |
| `modern-green` | Saturated mid-tone: hue shifts, washed specular, highlights that are too weak or too strong. |

Metal models use their own set: `aluminium` (light), `gold` (saturated),
`brushed black` (dark).

```powershell
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\qc-black.png' marconi topdown black none '0.25,0.5,0.75'
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\qc-white.png' marconi topdown white none '0.25,0.5,0.75'
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\qc-green.png' marconi topdown modern-green none '0.25,0.5,0.75'

# and through the HISE drawing path, which is what the designer uses
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\qc-green-eng.png' eng:marconi topdown modern-green none '0.25,0.5,0.75'
```

Checklist for each render:

- the pointer sits at the value (7:30 / 12:00 / 4:30 for min / centre / max),
- the highlight stays upper-left at every position and in every finish,
- no shadow or specular sits on the lit side,
- only the body, grain and flutes turn; the light never does.

The Marconi cap was shaded from the wrong side for several rounds and looked
plausible on black. Rendering it with `modern-yellow` showed the dark blob on
the lit side at once, which is the whole argument for the colour matrix.
The full editor render:

```powershell
& ..\build-vst\NamForgeUiShot_artefacts\Release\NamForgeUiShot.exe '..\build-vst\ui-knob.png'
```

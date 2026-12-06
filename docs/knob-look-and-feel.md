# Nam Forge knob collection

A small collection of vector JUCE LookAndFeel models. The Japan family shares
[`JapanKnobLookAndFeel.h`](../vst/Source/Knobs/JapanKnobLookAndFeel.h); named
models are thin subclasses in [`vst/Source/Knobs`](../vst/Source/Knobs).

## Pointer rule

Every pointer, dot, stripe or index indicates the knob's position: it rotates
with the knob, points to 12 o'clock at centre and 7:30/4:30 at the extremes.
Pointers follow the **body/plinth** colour: warm white `#FFF8E8` on every body
colour except White and Cream, which use charcoal `#1B1B1B`. Inserts do not
change the pointer colour (the American body is black, so its dot stays white even
with a White/Cream insert). Metal-surface pointers are black `#111111` on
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
| American | `AmericanLookAndFeel` | Black four-lobed body, one lobe larger, with a coloured insert and a Japan-style white position dot. |
| Spaceship | `SpaceshipLookAndFeel` | Brushed metal core, black knurled ring, metal skirt with a black triangular pointer. |
| Vaporwave | `VaporwaveLookAndFeel` | Flat plastic disc in a dark bevelled bezel (0.10 of the radius) with a straight bar pointer; plastic finish only. |
| Beacon | `BeaconLookAndFeel` | All-black plastic knob: beaded skirt, raised domed cap and a straight rectangular pointer. The palette colours the POINTER, not the body (default Modern Orange; warm white on Black). |
| Coin | `CoinLookAndFeel` | One-piece metal knob with a 24-bead scalloped edge, flat face and a straight bar pointer; metal finish only (aluminium, gold, brushed black), `knobFinish` is ignored. |
| Modernist | `ModernistLookAndFeel` | Flat plain plastic disc with a thin rounded edge and a square-ended bar pointer; plastic palette (default Modern Orange). |
| Locket | `LocketLookAndFeel` | Glossy black body with a short pointer tab and a white line along it, carrying a large raised cap in the plastic palette (default Modern Orange). |
| Dimple | `DimpleLookAndFeel` | Plain round brushed-metal knob whose pointer is a shallow circular dimple near the edge; metal finish only (aluminium, gold, brushed black), `knobFinish` is ignored. |
| Septo | `SeptoLookAndFeel` | Glossy seven-lobed plastic body: steep lobed flanks, a softly domed top with a gloss line along its edge, and an inlaid pointer bar from a lobe crest toward the centre; plastic palette (default Black). |
| Septo Skirted | `SeptoSkirtedLookAndFeel` | The Septo body on a round flat skirt of the same plastic. |
| Seventysix | `SeventysixLookAndFeel` | Brushed metal insert in a plastic ring; a small spherical dimple near the insert's edge is the pointer; plastic palette for the ring (default Black), metal finish for the insert (default aluminium). |
| Seventysix Skirted | `SeventysixSkirtedLookAndFeel` | The Seventysix ring and insert on a wide sloped plastic skirt, with an inlaid pointer line on the skirt lined up with the dimple. |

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

**American** — black four-lobed body with one slightly larger lobe, a coloured
insert and a Japan-style white position dot. There is no pointer line; the dot
sits on the knob's angle and provides the position reference. The palette
controls the insert; the body stays black.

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

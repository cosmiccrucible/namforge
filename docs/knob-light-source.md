# Knob light source: Photoshop 135 deg / 37 deg

Date: 2026-11-19

Status: **implemented for the whole collection.** Since 2026-12-18 the single
source is `cce-shell/modules/nf_widgets/Knobs`; `namforge/vst/Source/Knobs` and
`hise-engine/hi_tools/hi_tools/NamForgeKnobs` are generated copies written by
`cce-shell/tools/sync_widgets.py`.

- `KnobLight` in `KnobColours.h` is the single description of the light:
  Photoshop azimuth 135 deg (upper-left), altitude 37 deg.
- Every model derives its diffuse, specular, gradient and rim terms from it:
  Japan, Japan Skirted, Lancashire, Marconi, Chicken-Head, Oblong, Numbered,
  Milton, Domed, Oxford, Oxford Crenellated and American.
- `setLightSourceDegrees (azimuth, altitude)` exists on every model for a plugin
  that has to match a lit background.
- The geometry may rotate; the light does not. Parts drawn inside a rotated
  transform (Chicken-Head body and hub, Oblong pointer bar, Marconi pointer
  bar) convert the light into their local frame with
  `light.unitDirectionInRotatedSpace (angle)`.
- Hand-placed shading (Japan cap gloss, rim arcs, skirts) uses
  `light.panelPoint()`, `light.panelRect()` and the arc shift, so it does not
  rotate when a host rotates the drawing.
- The three-quarter Japan presentation was removed; both Japan models are axial.
- The VST template copy and the knob READMEs were synchronized.
- `NamForgeKnobShot` accepts a comma-separated position list, so the light can
  be checked at angles that are not multiples of 45 deg.

Evidence: [light-check.png](light-check.png) (Japan Skirted, 0 / 0.5 / 1) and
[light-check-rotating.png](light-check-rotating.png) (the three rotating-body
models at 0.12 / 0.27 / 0.41, where a moving highlight is unmistakable).

## Why this was needed

The original Japan renderer used several hardcoded light angles (roughly
lower-left):

- diffuse: `cos(a - 2.45f)`
- specular: `cos(a - 2.30f)`, `cos(a - 2.28f)`
- crest: `cos(a - 2.52f)`
- scallop: `cos(a0 - 2.40f)`
- cap spokes: `cos(a + 2.25f)`
- cap wedges: `cos(am + 2.10f)`

Those are not one light source, and they are lower-left while the panel light is
upper-left. The other models carried their own variants (`cos(a - 2.35f)` in the
American lobes, Numbered knurling and Oxford segments, `cos(a + 2.25f)` in the Milton and
Domed grain).

The rotating-body models were worse than inconsistent: their body gradients were
expressed in the body's own coordinates, so the highlight travelled around with
the knob. That is the bug that showed up as soon as the body started rotating.

## Photoshop angle convention

Photoshop measures the angle in the image plane with **0 deg = right** and
**90 deg = up**. `135 deg` is therefore **upper-left**.

Screen coordinates here have `+y` downward, so convert:

```text
Photoshop azimuth t = 135 deg
screen azimuth      = -135 deg  (or +225 deg)
light xy            = (cos(-135 deg), sin(-135 deg))
                    = (-0.707, -0.707)  // left, up in screen space
```

Altitude `phi = 37 deg` gives the 3D direction toward the light:

```text
horizontal = cos(37 deg) = 0.799
vertical   = sin(37 deg) = 0.602

L = (-0.707 * 0.799, -0.707 * 0.799, 0.602)
  = (-0.565, -0.565, 0.602)
```

## The helper

```cpp
struct KnobLight
{
    float azimuthDegrees  = 135.0f;
    float altitudeDegrees = 37.0f;

    float screenAzimuthRadians() const;   // 360 - azimuth, in radians
    float horizontal() const;             // cos(altitude)
    float vertical() const;               // sin(altitude)

    juce::Point<float> screenDirection() const;          // lit side of a face
    juce::Point<float> unitDirection() const;            // gradient extents
    juce::Point<float> litPoint    (centre, extent) const;
    juce::Point<float> shadedPoint (centre, extent) const;

    float key        (float screenAngle) const;          // diffuse
    float keySquared (float screenAngle) const;
    float spec       (float screenAngle, float offset, float exponent) const;

    juce::Point<float> directionInRotatedSpace (float rotation) const;
    juce::Point<float> unitDirectionInRotatedSpace (float rotation) const;
    float keyInRotatedSpace (float localAngle, float rotation) const;

    static float toArcAngle (float screenAngle);   // juce arcs start at 12 o'clock
};
```

## How a model uses it

Face gradient from the lit side to the shaded side:

```cpp
const auto panelLight = light.unitDirection();

juce::ColourGradient fill (plasticLit (0.12f),
                           centre.x + panelLight.x * R * 0.62f,
                           centre.y + panelLight.y * R * 0.62f,
                           plasticDark (0.80f),
                           centre.x - panelLight.x * R * 0.62f,
                           centre.y - panelLight.y * R * 0.62f,
                           false);
```

Side walls and texture lines use the screen angle of each facet:

```cpp
const float lit = light.key (a);                       // a in screen radians
const float spec = light.spec (a, 0.10f, 9.0f);
```

Arcs (rims, recess walls) need the quarter-turn, because `juce::Path` angles
start at 12 o'clock and run clockwise:

```cpp
const float arcCentre = KnobLight::toArcAngle (light.screenAzimuthRadians());
path.addCentredArc (cx, cy, r, r, 0.0f, arcCentre - halfSpan, arcCentre + halfSpan, true);
```

In a rotated body:

```cpp
const auto localLight = light.unitDirectionInRotatedSpace (angle);

juce::ColourGradient grad (plasticLit (0.16f),
                           localLight.x * R * 0.76f,
                           localLight.y * R * 0.76f,
                           plasticDark (0.78f),
                           -localLight.x * R * 0.76f,
                           -localLight.y * R * 0.76f,
                           false);
```

## Validation

Render at values that are not multiples of 45 deg:

```powershell
& ..\build-vst\NamForgeKnobShot_artefacts\Release\NamForgeKnobShot.exe '..\build-vst\light-check.png' chicken-head topdown modern-red none '0.12,0.27,0.41'
```

Check:

- upper-left body/rim is brightest;
- lower-right is darkest;
- flutes and cap grain rotate with the knob;
- the broad highlight stays in the same screen position;
- the dot moves independently.

If the highlight itself moves with the knob, the light is being rotated by the
knob angle; that is not a fixed light source. Quadrant brightness of the inner
2/3 of the render is a quick numeric check: `ul` must be the brightest quadrant
and `lr` the darkest (measured on the current renders: Chicken-Head 190 / 143,
Oblong 59 / 16).

## HISE

The `hise-engine` fork compiles these headers from
`hi_tools/hi_tools/NamForgeKnobs`. The copies were stale (they still had the
original lower-left Japan constants), which is why the HISE UI designer showed
different lighting from the VST. Since 2026-12-18 they are generated by
`cce-shell/tools/sync_widgets.py` and identical to the source; the JUCE 6/8
font difference is handled by `NfJuceCompat.h`.

The HISE side also rotates the **whole drawing**, not just the pointer:
`namforge::RotatingLookAndFeel` in `NamForgeKnobs.h` draws the inner LAF at the
rotary midpoint and rotates the graphics so the body turns with the value. That
rotation would carry the light with it, which is the "body rotates now, but the
light is wrong in the designer" symptom. The wrapper therefore tells the inner
LAF the rotation it is about to apply:

```cpp
inner->setLightPreRotation (angle - mid);
```

`KnobLight` subtracts that angle from its screen azimuth, so the highlight lands
on the panel direction after the transform.

A model with parts that must stay on the panel and read the value (Encoder's
LED ring) returns true from `handlesOwnRotation()`. The wrapper then sets a zero
pre-rotation and draws it with the real value and no transform; the model turns
its moving parts itself. Everything else that is placed by
hand rather than by the light uses the same compensation:

- gradients: `light.panelPoint (centre, dx, dy)` for both ends;
- translated ellipses and shadows: `light.panelRect (rect, dx, dy)`;
- juce arcs: shifted back by the rotation, because arcs start at 12 o'clock.

With a zero pre-rotation all of these return their arguments unchanged, so the
VST output is identical (verified by a byte-identical render). Japan, whose cap
gloss and rim arcs are hand-placed rather than derived, uses a local `grad()` /
`arc()` pair built on those helpers.

![All models through the HISE rotating wrapper at 0 and 1](light-check-hise.png)

That sheet is the engine copies drawn through `namforge::createLookAndFeel`, i.e.
the designer path, at both extremes. The body texture (flutes, lobes, numbers) is
what rotates; the light, the gloss and the shadows stay put.

The three-quarter ("perspective") Japan presentation was removed with this change:
it was a whole separate renderer, it orbited the component centre under the HISE
wrapper because its geometry is off-centre, and one axial set is easier to keep
consistent. `Japan`, `Japan Skirted` and the other ten models all render axially.

The maintainer rebuilds HISE; this repository cannot. After the rebuild, set a
`ScriptSlider` to any `knobModel` and check that the highlight sits upper-left in
the designer at several `defaultValue` positions.

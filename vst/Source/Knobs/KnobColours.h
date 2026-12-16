#pragma once

#include <cmath>

#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

/** One fixed key light for the whole knob collection.

    This is the Photoshop layer-style convention: the azimuth is measured in the
    panel plane with 0 deg = right and 90 deg = up, and the altitude is the
    elevation above the panel. The default 135 deg / 37 deg puts the key light
    upper-left, which is what the VST panel and the HISE UI designer expect.

    Screen space here has +y downward, so the azimuth is flipped when converting
    to a screen angle, and the horizontal part of the direction is scaled by
    cos (altitude). Every renderer derives its diffuse, specular and gradient
    terms from this one object, so no model invents its own angle.

    A knob's geometry may rotate with the control. The light must not: parts
    drawn inside a rotated transform have to ask for `directionInRotatedSpace`
    or add the knob angle before calling `key`.
*/
struct KnobLight
{
    static constexpr float defaultAzimuthDegrees  = 135.0f;
    static constexpr float defaultAltitudeDegrees = 37.0f;

    float azimuthDegrees  = defaultAzimuthDegrees;
    float altitudeDegrees = defaultAltitudeDegrees;

    /** Rotation that the host applies to the finished drawing, if any.

        A host that rotates the whole component (HISE's rotating slider wrapper
        does) would rotate the light with it. This is the angle to subtract so
        the light lands back on the panel direction after the host transform.
        Zero for renderers that draw their own rotation, such as the VST.
    */
    float preRotationRadians = 0.0f;

    /** Shading tuning shared by every model.

        `shadowDepth` scales every dark-side term of plastic and painted faces:
        the `plasticDark` / black-alpha amounts of body, hub and face
        gradients. 1.0 is the original, full-strength shading; the default 0.65
        makes the shaded half about a third shallower while the lit side stays
        where it was. Contact shadows, outlines and pointer colours are not
        scaled.

        `metalBrightness` scales the specular highlights and key reflections of
        every KnobMetalFinish surface (default 1.30, i.e. +30 percent) and
        `metalContrast` scales the dark reflection bands of the same surfaces
        (default 1.12), so the contrast between the bright and the dark bands
        widens. Metal is deliberately NOT softened by `shadowDepth`: it reads as
        metal through crisp highlights against darker bands. The base metal
        colours in getKnobMetalColour are not touched.
    */
    static constexpr float defaultShadowDepth     = 0.65f;
    static constexpr float defaultMetalBrightness = 1.30f;
    static constexpr float defaultMetalContrast   = 1.12f;

    float shadowDepth     = defaultShadowDepth;
    float metalBrightness = defaultMetalBrightness;
    float metalContrast   = defaultMetalContrast;

    /** Dark-side amount (plasticDark t, black alpha) after the shadow tuning. */
    float shade (float amount) const noexcept { return amount * shadowDepth; }

    /** For faces that are drawn from fixed colours rather than from the plastic
        colour: moves `dark` back toward `reference` (a colour from the lit or
        middle part of the same gradient) by the shadow tuning. At
        shadowDepth 1 the result is `dark` itself. */
    juce::Colour shadeToward (juce::Colour reference, juce::Colour dark) const noexcept
    {
        return reference.interpolatedWith (dark, shadowDepth);
    }

    /** Specular / key reflection amount on metal, lifted by metalBrightness
        but not past 0.90, so a lifted highlight stays a bright metal colour
        and never becomes a pure white blob. Amounts already above 0.90 are
        left as they are. */
    float metalHighlight (float amount) const noexcept
    {
        return juce::jmin (juce::jmax (amount, 0.90f), amount * metalBrightness);
    }

    /** Dark reflection band amount on metal, clamped to 0..1. */
    float metalDark (float amount) const noexcept
    {
        return juce::jmin (1.0f, amount * metalContrast);
    }

    float screenAzimuthRadians() const noexcept
    {
        return juce::degreesToRadians (360.0f - azimuthDegrees) - preRotationRadians;
    }

    float altitudeRadians() const noexcept
    {
        return juce::degreesToRadians (altitudeDegrees);
    }

    float horizontal() const noexcept { return std::cos (altitudeRadians()); }
    float vertical()   const noexcept { return std::sin (altitudeRadians()); }

    /** Direction toward the light in screen space, unit length in xy. */
    juce::Point<float> screenDirection() const noexcept
    {
        const float az = screenAzimuthRadians();
        return { std::cos (az) * horizontal(), std::sin (az) * horizontal() };
    }

    /** Diffuse key for a vertical side wall whose normal is at `screenAngle`. */
    float key (float screenAngle) const noexcept
    {
        return juce::jmax (0.0f, std::cos (screenAngle - screenAzimuthRadians()))
             * horizontal();
    }

    float keySquared (float screenAngle) const noexcept
    {
        const float k = key (screenAngle);
        return k * k;
    }

    /** Sharp specular lobe, offset from the key and scaled by the altitude. */
    float spec (float screenAngle, float offset, float exponent) const noexcept
    {
        return std::pow (juce::jmax (0.0f,
                                     std::cos (screenAngle - screenAzimuthRadians()
                                               - offset)),
                         exponent)
             * (0.55f + 0.45f * vertical());
    }

    /** Point on the lit side of `centre`, for the start of a face gradient. */
    juce::Point<float> litPoint (juce::Point<float> centre, float extent) const noexcept
    {
        return centre + screenDirection() * extent;
    }

    /** Point on the shaded side of `centre`, for the end of a face gradient. */
    juce::Point<float> shadedPoint (juce::Point<float> centre, float extent) const noexcept
    {
        return centre - screenDirection() * extent;
    }

    /** The light direction expressed in a part rotated by `rotation`. */
    juce::Point<float> directionInRotatedSpace (float rotation) const noexcept
    {
        const auto d = screenDirection();
        const float c = std::cos (rotation);
        const float s = std::sin (rotation);
        return { c * d.x + s * d.y, -s * d.x + c * d.y };
    }

    /** Unit direction in the panel plane, for gradient extents. */
    juce::Point<float> unitDirection() const noexcept
    {
        const float az = screenAzimuthRadians();
        return { std::cos (az), std::sin (az) };
    }

    /** Unit direction inside a part that has been rotated by `rotation`. */
    juce::Point<float> unitDirectionInRotatedSpace (float rotation) const noexcept
    {
        const auto d = unitDirection();
        const float c = std::cos (rotation);
        const float s = std::sin (rotation);
        return { c * d.x + s * d.y, -s * d.x + c * d.y };
    }

    /** Key light for a point given in a part rotated by `rotation`. */
    float keyInRotatedSpace (float localAngle, float rotation) const noexcept
    {
        return key (localAngle + rotation);
    }

    /** juce arcs start at 12 o'clock and run clockwise; screen angles start at
        the 3 o'clock position and run clockwise with +y down. */
    static float toArcAngle (float screenAngle) noexcept
    {
        return screenAngle + juce::MathConstants<float>::halfPi;
    }

    /** Maps a panel-space offset into this renderer's frame.

        Contact shadows and other light-driven offsets must stay put on the
        panel. When the host rotates the finished drawing by
        `preRotationRadians`, draw them at minus that rotation instead.
    */
    juce::Point<float> panelOffset (float dx, float dy) const noexcept
    {
        if (preRotationRadians == 0.0f)
            return { dx, dy };

        const float c = std::cos (preRotationRadians);
        const float s = std::sin (preRotationRadians);
        return { c * dx + s * dy, -s * dx + c * dy };
    }

    /** panelOffset applied to a rectangle. */
    juce::Rectangle<float> panelRect (juce::Rectangle<float> r,
                                      float dx, float dy) const noexcept
    {
        const auto o = panelOffset (dx, dy);
        return r.translated (o.x, o.y);
    }

    /** panelOffset applied to a point. */
    juce::Point<float> panelPoint (juce::Point<float> p,
                                   float dx, float dy) const noexcept
    {
        const auto o = panelOffset (dx, dy);
        return p.translated (o.x, o.y);
    }
};

/** Dims a knob that belongs to a disabled slider.

    `Graphics::setOpacity` is lost the moment a model calls `setColour` or
    `setGradientFill`, so the whole drawing is wrapped in one transparency layer
    instead. The layer is ended in the destructor, so it stays balanced on every
    return path. Declare it after the `ScopedSaveState`.
*/
class KnobDisabledLayer
{
public:
    KnobDisabledLayer (juce::Graphics& graphics, const juce::Component& c,
                       float opacity = 0.52f)
        : g (graphics), active (! c.isEnabled())
    {
        if (active)
            g.beginTransparencyLayer (opacity);
    }

    ~KnobDisabledLayer()
    {
        if (active)
            g.endTransparencyLayer();
    }

    KnobDisabledLayer (const KnobDisabledLayer&) = delete;
    KnobDisabledLayer& operator= (const KnobDisabledLayer&) = delete;

private:
    juce::Graphics& g;
    bool active;
};

/** Common base for every Nam Forge knob look-and-feel.

    It owns the single KnobLight, so a host can set the light or compensate for
    its own rotation without knowing the concrete model.
*/
class KnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    /** Sets the fixed light using Photoshop's layer-style convention:
        0 deg = right, 90 deg = up; altitude is the elevation above the surface.
        Defaults: 135 deg upper-left, 37 deg altitude.
    */
    void setLightSourceDegrees (float photoshopAzimuth, float altitude) noexcept
    {
        light.azimuthDegrees  = photoshopAzimuth;
        light.altitudeDegrees = altitude;
    }

    float getLightAzimuthDegrees() const noexcept  { return light.azimuthDegrees; }
    float getLightAltitudeDegrees() const noexcept { return light.altitudeDegrees; }

    /** Compensates a host that rotates the finished drawing by this angle. */
    void setLightPreRotation (float rotationRadians) noexcept
    {
        light.preRotationRadians = rotationRadians;
    }

    float getLightPreRotation() const noexcept { return light.preRotationRadians; }

    /** True for a model with parts that must stay on the panel and read the
        value (Encoder's LED ring). A host that turns the finished drawing to
        the value (HISE's RotatingLookAndFeel) then passes the real value
        through untransformed and the model rotates its moving parts itself. */
    virtual bool handlesOwnRotation() const noexcept { return false; }

    /** Dark-side shading scale, 1 = original strength (default 0.65). */
    void setShadowDepth (float depth) noexcept { light.shadowDepth = depth; }
    float getShadowDepth() const noexcept      { return light.shadowDepth; }

    /** Metal highlight and dark-band scales (defaults 1.30 and 1.12). */
    void setMetalLighting (float brightness, float contrast) noexcept
    {
        light.metalBrightness = brightness;
        light.metalContrast   = contrast;
    }

    /** Fine matte grain on plastic surfaces: 0 = smooth, 1 = the strongest
        intended amount. Default 0.4 (chosen by eye, 2026-12-12). */
    static constexpr float defaultPlasticTexture = 0.4f;

    void setPlasticTexture (float amount) noexcept { plasticTexture = juce::jlimit (0.0f, 1.0f, amount); }
    float getPlasticTexture() const noexcept       { return plasticTexture; }

protected:
    /** Lays the plastic grain over `area` (call after the plastic fill and
        before highlights). The grain is a tiled, low-contrast speckle whose
        size follows the knob, so it reads the same at every knob size. It is
        drawn in the knob's own frame, so it turns with a rotating knob, as a
        moulded surface does.

        `anchor` pins the grain tile to a point that moves with the part. A
        knob leaves it at the origin (the host's rotation carries the grain);
        a part that slides, such as a fader cap, passes its own corner so the
        grain travels with it instead of the part sliding through a fixed
        grain. The anchor is rounded to whole pixels to keep the grain crisp. */
    void texturePlastic (juce::Graphics& g, const juce::Path& area, float side,
                         juce::Point<float> anchor = {}) const
    {
        if (plasticTexture <= 0.0f || area.isEmpty())
            return;

        static const juce::Image grain = makePlasticGrain();

        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (area, {});

        const float scale = juce::jmax (1.0f, side / 360.0f);
        g.setFillType (juce::FillType (grain, juce::AffineTransform::scale (scale)
                                                  .translated (std::round (anchor.x), std::round (anchor.y))));
        g.setOpacity (plasticTexture);
        g.fillPath (area);
    }

    /** texturePlastic over an ellipse inscribed in `ellipse`. */
    void texturePlastic (juce::Graphics& g, juce::Rectangle<float> ellipse, float side) const
    {
        juce::Path p;
        p.addEllipse (ellipse);
        texturePlastic (g, p, side);
    }

    KnobLight light;
    float plasticTexture = defaultPlasticTexture;

private:
    /** 128 px tileable speckle: fine per-pixel noise plus a softer 2 px
        component, as light and dark specks of at most about 9 % alpha. */
    static juce::Image makePlasticGrain()
    {
        constexpr int size = 128;
        juce::Image img (juce::Image::ARGB, size, size, true);
        juce::Random rng (0x5eed);

        std::vector<float> coarse ((size / 2) * (size / 2));
        for (auto& c : coarse)
            c = rng.nextFloat() * 2.0f - 1.0f;

        for (int y = 0; y < size; ++y)
        {
            for (int x = 0; x < size; ++x)
            {
                const float fine = rng.nextFloat() * 2.0f - 1.0f;
                const float v    = 0.65f * fine + 0.35f * coarse[(size_t) ((y / 2) * (size / 2) + x / 2)];
                const auto  base = v > 0.0f ? juce::Colours::white : juce::Colours::black;
                img.setPixelAt (x, y, base.withAlpha (juce::jmin (1.0f, std::abs (v)) * 0.09f));
            }
        }

        return img;
    }
};

/** Named plastic finishes for the knob library.

    Each palette is a curated set of moulded-plastic colours. Black and white
    are common to both, so a selector usually presents them as a separate
    neutral row above the palette groups.
*/
enum class KnobPalette
{
    modern,
    vintage
};

/** Brushed finishes for the metal cap. */
enum class KnobMetalFinish
{
    aluminium,
    gold,
    black
};

enum class KnobFinish
{
    black,
    white,

    modernRed,
    modernBlue,
    modernGreen,
    modernPurple,
    modernYellow,
    modernOrange,

    vintageOxblood,
    vintageRoyalBlue,
    vintageSageGreen,
    vintageGrey,
    vintageCream
};

inline juce::Colour getKnobFinishColour (KnobFinish finish) noexcept
{
    switch (finish)
    {
        case KnobFinish::black:            return juce::Colour (0xff202020);
        case KnobFinish::white:            return juce::Colour (0xffe9e7e0);

        // Modern: higher chroma, slightly cooler, more saturated.
        case KnobFinish::modernRed:        return juce::Colour (0xffd94a45);
        case KnobFinish::modernBlue:       return juce::Colour (0xff2f7ac8);
        case KnobFinish::modernGreen:      return juce::Colour (0xff33a466);
        case KnobFinish::modernPurple:     return juce::Colour (0xff7e5bcb);
        case KnobFinish::modernYellow:     return juce::Colour (0xffe2b12c);
        case KnobFinish::modernOrange:     return juce::Colour (0xffe57932);

        // Vintage: lower chroma, warmer and dustier.
        case KnobFinish::vintageOxblood:   return juce::Colour (0xff5b262b);
        case KnobFinish::vintageRoyalBlue: return juce::Colour (0xff2c3f73);
        case KnobFinish::vintageSageGreen: return juce::Colour (0xff8b9a7e);
        case KnobFinish::vintageGrey:      return juce::Colour (0xff777a78);
        case KnobFinish::vintageCream:     return juce::Colour (0xffd9c9a5);
    }

    return juce::Colours::black;
}

inline juce::String getKnobFinishName (KnobFinish finish)
{
    switch (finish)
    {
        case KnobFinish::black:            return "Black";
        case KnobFinish::white:            return "White";

        case KnobFinish::modernRed:        return "Modern Red";
        case KnobFinish::modernBlue:       return "Modern Blue";
        case KnobFinish::modernGreen:      return "Modern Green";
        case KnobFinish::modernPurple:     return "Modern Purple";
        case KnobFinish::modernYellow:     return "Modern Yellow";
        case KnobFinish::modernOrange:     return "Modern Orange";

        case KnobFinish::vintageOxblood:   return "Vintage Oxblood";
        case KnobFinish::vintageRoyalBlue: return "Vintage Royal Blue";
        case KnobFinish::vintageSageGreen: return "Vintage Sage Green";
        case KnobFinish::vintageGrey:      return "Vintage Grey";
        case KnobFinish::vintageCream:     return "Vintage Cream";
    }

    return {};
}

inline juce::Array<KnobFinish> getKnobPaletteFinishes (KnobPalette palette)
{
    if (palette == KnobPalette::modern)
        return { KnobFinish::modernRed,
                 KnobFinish::modernBlue,
                 KnobFinish::modernGreen,
                 KnobFinish::modernPurple,
                 KnobFinish::modernYellow,
                 KnobFinish::modernOrange };

    return { KnobFinish::vintageOxblood,
             KnobFinish::vintageRoyalBlue,
             KnobFinish::vintageSageGreen,
             KnobFinish::vintageGrey,
             KnobFinish::vintageCream };
}

inline juce::Array<KnobFinish> getCommonKnobFinishes()
{
    return { KnobFinish::black, KnobFinish::white };
}

inline juce::Colour getKnobMetalColour (KnobMetalFinish finish) noexcept
{
    switch (finish)
    {
        case KnobMetalFinish::aluminium: return juce::Colour (0xffc8c3b7);
        case KnobMetalFinish::gold:      return juce::Colour (0xffd3a64c);
        case KnobMetalFinish::black:     return juce::Colour (0xff383838);
    }

    return juce::Colour (0xffc8c3b7);
}

inline juce::String getKnobMetalName (KnobMetalFinish finish)
{
    switch (finish)
    {
        case KnobMetalFinish::aluminium: return "Brushed Aluminium";
        case KnobMetalFinish::gold:      return "Brushed Gold";
        case KnobMetalFinish::black:     return "Brushed Black";
    }

    return {};
}

inline juce::Array<KnobMetalFinish> getKnobMetalFinishes()
{
    return { KnobMetalFinish::aluminium,
             KnobMetalFinish::gold,
             KnobMetalFinish::black };
}

inline KnobMetalFinish getKnobMetalFinishByName (juce::String name, bool& found) noexcept
{
    name = name.toLowerCase().removeCharacters (" -_");

    if (name == "aluminium" || name == "aluminum" || name == "silver")
    {
        found = true;
        return KnobMetalFinish::aluminium;
    }

    if (name == "gold" || name == "brushedgold")
    {
        found = true;
        return KnobMetalFinish::gold;
    }

    if (name == "black" || name == "blackmetal" || name == "brushedblack")
    {
        found = true;
        return KnobMetalFinish::black;
    }

    found = false;
    return KnobMetalFinish::aluminium;
}

/** Light plastics need a dark dot; dark plastics keep the white dot. */
inline bool isKnobPointerLightColour (juce::Colour plastic) noexcept
{
    const auto white = getKnobFinishColour (KnobFinish::white);
    const auto cream = getKnobFinishColour (KnobFinish::vintageCream);

    return plastic.getARGB() == white.getARGB()
        || plastic.getARGB() == cream.getARGB();
}

inline juce::Colour getKnobIndicatorColour (juce::Colour plastic) noexcept
{
    return isKnobPointerLightColour (plastic)
               ? juce::Colour (0xff1b1b1b)
               : juce::Colour (0xfffff8e8);
}

inline bool isKnobFinishLight (KnobFinish finish) noexcept
{
    return getKnobFinishColour (finish).getPerceivedBrightness() > 0.55f;
}

/** Parses a display name, enum-style key or short colour name. */
inline KnobFinish getKnobFinishByName (juce::String name, bool& found) noexcept
{
    name = name.toLowerCase().removeCharacters (" -_");

    struct Entry { const char* key; KnobFinish finish; };
    static constexpr Entry entries[] = {
        { "black",         KnobFinish::black },
        { "white",         KnobFinish::white },
        { "modernred",     KnobFinish::modernRed },
        { "red",           KnobFinish::modernRed },
        { "modernblue",    KnobFinish::modernBlue },
        { "blue",          KnobFinish::modernBlue },
        { "moderngreen",   KnobFinish::modernGreen },
        { "green",         KnobFinish::modernGreen },
        { "modernpurple",  KnobFinish::modernPurple },
        { "purple",        KnobFinish::modernPurple },
        { "modernyellow",  KnobFinish::modernYellow },
        { "yellow",        KnobFinish::modernYellow },
        { "modernorange",  KnobFinish::modernOrange },
        { "orange",        KnobFinish::modernOrange },
        { "vintageoxblood",KnobFinish::vintageOxblood },
        { "oxblood",       KnobFinish::vintageOxblood },
        { "vintageroyalblue", KnobFinish::vintageRoyalBlue },
        { "royalblue",     KnobFinish::vintageRoyalBlue },
        { "vintagesagegreen", KnobFinish::vintageSageGreen },
        { "vintagesage",   KnobFinish::vintageSageGreen },
        { "sagegreen",     KnobFinish::vintageSageGreen },
        { "sage",          KnobFinish::vintageSageGreen },
        { "vintagegrey",   KnobFinish::vintageGrey },
        { "vintagegray",   KnobFinish::vintageGrey },
        { "grey",          KnobFinish::vintageGrey },
        { "gray",          KnobFinish::vintageGrey },
        { "vintagecream",  KnobFinish::vintageCream },
        { "cream",         KnobFinish::vintageCream }
    };

    for (const auto& entry : entries)
    {
        if (name == entry.key)
        {
            found = true;
            return entry.finish;
        }
    }

    found = false;
    return KnobFinish::black;
}

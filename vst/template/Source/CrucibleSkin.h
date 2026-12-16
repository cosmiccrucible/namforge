#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <functional>
#include <initializer_list>
#include <map>

#include "BinaryData.h"
#include "CrucibleFont.h"
#include "Meters/Meters.h"

// The look of the CompLens capture wizard (compressionanalysis/wizard/Source/Skin.*)
// for the Nam Forge test plugins: brushed-aluminium background, wood frame with
// engraved lettering, bevel buttons, recessed screens with amber accents, and the
// segmented LED level meter from Meters/ in a small Component.
//
// Header-only (every function is inline), so it adds no source file to the
// targets that compile PluginEditor.cpp. It needs the NamForgeFontData binary
// data (Crucible Display and the frame images frame_rgb.jpg / frame_alpha.png,
// see the CMake file) and CrucibleFont.h.
//
// The skinned look derives from crucibleFont::CrucibleLookAndFeel, so every
// juce::Font still resolves to Crucible Bold / Regular. Editors call
// crucibleSkin::install() instead of crucibleFont::install(). Knob look and
// feels are set on the sliders themselves (Slider::setLookAndFeel) so the
// buttons and labels inherit this default.
//
// vst/Source/CrucibleSkin.h and vst/template/Source/CrucibleSkin.h are kept
// byte-identical.
namespace crucibleSkin
{
    // ---- Palette (the wizard's)
    inline const juce::Colour accent       { 0xffffb347 };   // amber
    inline const juce::Colour selection    { 0xff5c3d14 };
    inline const juce::Colour screen       { 0xff0b0b0b };   // recessed panel fill
    inline const juce::Colour bodyText     { 0xffe0dcd6 };
    inline const juce::Colour labelText    { 0xffd8d2cc };
    inline const juce::Colour dimText      { 0xff6a6a6a };
    inline const juce::Colour disabledText { 0xff4a4a4a };

    // ---- Frame metrics. The frame is 40 px at the sides, a 44 px engraved title bar on top, a 44 px
    // engraved bar at the bottom, and horizontal wooden bands (the wizard's divider bar, 44 px) between
    // the rows of controls. Everything between the title bar and the bottom bar is transparent except
    // the side rails and the bands.
    constexpr int frameSide = 40, frameTitle = 44, frameFoot = 44, frameBand = 44;

    // ---- Fonts
    namespace detail
    {
        inline juce::Typeface::Ptr displayTypeface (bool bold)
        {
            // JUCE gives memory-loaded typefaces no synthetic bold, so Bold is its own file.
            static juce::Typeface::Ptr regular = juce::Typeface::createSystemTypefaceFor (
                NamForgeFontData::CrucibleDisplay_ttf, (size_t) NamForgeFontData::CrucibleDisplay_ttfSize);
            static juce::Typeface::Ptr heavy = juce::Typeface::createSystemTypefaceFor (
                NamForgeFontData::CrucibleDisplayBold_ttf, (size_t) NamForgeFontData::CrucibleDisplayBold_ttfSize);
            return bold ? heavy : regular;
        }
    }

    /** Crucible Display at `height`, Regular or Bold. */
    inline juce::Font display (float height, bool bold = false)
    {
        // JUCE's font height is ascent + descent. The face has a deeper descent (900 / -250) than the
        // v1.000 the layouts were tuned for (900 / -200); this keeps the capitals the same size.
        constexpr float metricScale = 1150.0f / 1100.0f;
        return juce::Font (juce::FontOptions (detail::displayTypeface (bold)).withHeight (height * metricScale));
    }

    /** `display` at nominalHeight fitted to maxWidth: squeezed sideways (to 78%), then made smaller (to 65%). */
    inline juce::Font fitDisplay (const juce::String& text, float nominalHeight, float maxWidth)
    {
        auto f = display (nominalHeight);
        const float need = juce::GlyphArrangement::getStringWidth (f, text);
        if (need <= maxWidth || need <= 0.0f || maxWidth <= 0.0f)
            return f;
        const float ratio = maxWidth / need;
        constexpr float minSqueeze = 0.78f, minShrink = 0.65f;
        if (ratio >= minSqueeze)
            return f.withHorizontalScale (ratio);
        const float shrink = juce::jmax (minShrink, ratio / minSqueeze);
        return display (nominalHeight * shrink).withHorizontalScale (minSqueeze);
    }

    // ---- Images and engraving
    namespace detail
    {
        // Colour from the JPEG, alpha from the grey channel of the PNG.
        inline const juce::Image& frameImage()
        {
            static juce::Image img = []
            {
                auto rgb = juce::ImageFileFormat::loadFrom (NamForgeFontData::frame_rgb_jpg,
                                                            (size_t) NamForgeFontData::frame_rgb_jpgSize);
                auto alpha = juce::ImageFileFormat::loadFrom (NamForgeFontData::frame_alpha_png,
                                                              (size_t) NamForgeFontData::frame_alpha_pngSize);
                const int w = rgb.getWidth(), h = rgb.getHeight();
                juce::Image out (juce::Image::ARGB, juce::jmax (1, w), juce::jmax (1, h), true);
                if (w <= 0 || h <= 0 || alpha.getWidth() != w || alpha.getHeight() != h)
                    return out;
                juce::Image::BitmapData dst (out, juce::Image::BitmapData::writeOnly);
                juce::Image::BitmapData sc (rgb, juce::Image::BitmapData::readOnly);
                juce::Image::BitmapData sa (alpha, juce::Image::BitmapData::readOnly);
                for (int y = 0; y < h; ++y)
                    for (int x = 0; x < w; ++x)
                    {
                        const auto c = sc.getPixelColour (x, y);
                        const auto a = sa.getPixelColour (x, y);
                        const auto grey = (juce::uint8) juce::roundToInt ((a.getRed() + a.getGreen() + a.getBlue()) / 3.0f);
                        dst.setPixelColour (x, y, juce::Colour (c.getRed(), c.getGreen(), c.getBlue(), grey));
                    }
                return out;
            }();
            return img;
        }

        // Text cut into the wood: a light lip below, then a bold dark body shaded darker at the top (the
        // recess's upper wall is in shadow). The glyph outline is stroked to thicken the thin face. The text
        // is centred in the bar [barY, barY + barH) and shrunk to fit barW - 2 * sideMargin.
        inline void engravedText (juce::Graphics& g, const juce::String& text, int x, int barY, int barW, int barH,
                                  float sideMargin)
        {
            constexpr float kTextHeight = 40.0f, kTextStroke = 0.6f;

            static std::map<juce::String, juce::Path> cache;   // outline laid out once per text
            auto it = cache.find (text);
            if (it == cache.end())
            {
                juce::GlyphArrangement ga;
                ga.addLineOfText (display (kTextHeight), text, 0.0f, 0.0f);
                juce::Path laid;
                ga.createPath (laid);
                it = cache.emplace (text, laid).first;
            }
            juce::Path p (it->second);
            auto pb = p.getBounds();
            const float room = (float) barW - 2.0f * sideMargin;
            if (pb.getWidth() > room && room > 0.0f)
            {
                p.applyTransform (juce::AffineTransform::scale (room / pb.getWidth(), room / pb.getWidth()));
                pb = p.getBounds();
            }
            p.applyTransform (juce::AffineTransform::translation ((float) x + ((float) barW - pb.getWidth()) * 0.5f - pb.getX(),
                                                                  (float) barY + ((float) barH - pb.getHeight()) * 0.5f - pb.getY()));
            const juce::PathStrokeType stroke (kTextStroke, juce::PathStrokeType::mitered);
            const auto lip = juce::AffineTransform::translation (0.0f, 1.2f);
            g.setColour (juce::Colour (0xffd8b48c).withAlpha (0.45f));
            g.fillPath (p, lip);
            g.strokePath (p, stroke, lip);
            const auto r = p.getBounds();
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a1105), 0.0f, r.getY(),
                                                     juce::Colour (0xff4c2410), 0.0f, r.getBottom(), false));
            g.fillPath (p);
            g.strokePath (p, stroke);
            // the floor of the cut catches a little light below the shadowed upper wall
            juce::Graphics::ScopedSaveState save (g);
            g.reduceClipRegion (p);
            g.setColour (juce::Colour (0xff6e4226).withAlpha (0.55f));
            g.fillPath (p, juce::AffineTransform::translation (0.0f, 2.0f));
        }

        inline const juce::Image& streakTexture()
        {
            static juce::Image img = []
            {
                constexpr int n = 512;
                juce::Image out (juce::Image::ARGB, n, n, true);
                juce::Image::BitmapData d (out, juce::Image::BitmapData::writeOnly);
                juce::Random rnd (0x5eed1234);
                const float twoPi = juce::MathConstants<float>::twoPi;
                for (int y = 0; y < n; ++y)
                {
                    const float base = rnd.nextFloat() * 2.0f - 1.0f;
                    // a few sines with whole periods over 512 px, so the row tiles in x
                    float phase[3], amp[3];
                    int cyc[3];
                    for (int k = 0; k < 3; ++k)
                    {
                        cyc[k] = 2 + rnd.nextInt (9);
                        phase[k] = rnd.nextFloat() * twoPi;
                        amp[k] = 0.3f + rnd.nextFloat() * 0.4f;
                    }
                    for (int x = 0; x < n; ++x)
                    {
                        float v = base;
                        for (int k = 0; k < 3; ++k)
                            v += amp[k] * std::sin (twoPi * (float) cyc[k] * (float) x / (float) n + phase[k]);
                        v = juce::jlimit (-1.0f, 1.0f, v * 0.6f);
                        const auto a = (juce::uint8) juce::roundToInt (std::abs (v) * 10.0f);
                        d.setPixelColour (x, y, (v >= 0 ? juce::Colours::white : juce::Colours::black).withAlpha (a));
                    }
                }
                return out;
            }();
            return img;
        }

        inline void insetEdge (juce::Graphics& g, juce::Rectangle<int> b, bool focused)
        {
            if (focused)
            {
                g.setColour (accent.withAlpha (0.7f));
                g.drawRect (b, 1);
                return;
            }
            g.setColour (juce::Colours::black);
            g.fillRect (b.getX(), b.getY(), b.getWidth(), 1);
            g.fillRect (b.getX(), b.getY(), 1, b.getHeight());
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            g.fillRect (b.getX(), b.getBottom() - 1, b.getWidth(), 1);
            g.fillRect (b.getRight() - 1, b.getY(), 1, b.getHeight());
        }
    }

    /** Recessed screen: near-black fill with a black top/left edge and a faint light bottom/right edge. */
    inline void insetPanel (juce::Graphics& g, juce::Rectangle<int> b, bool focused = false)
    {
        g.setColour (screen);
        g.fillRect (b);
        detail::insetEdge (g, b, focused);
    }

    /** Wood frame with the engraved texts and one wooden band at each y in `bandYs` (top edge of the 44 px band,
        in `b`'s coordinates). The side rails run continuously along the bands. Paint it over the children. */
    inline void drawFrame (juce::Graphics& g, juce::Rectangle<int> b, const juce::String& topText,
                           const juce::String& bottomText, std::initializer_list<int> bandYs)
    {
        const auto& img = detail::frameImage();
        const int w = b.getWidth(), h = b.getHeight();
        // source slices: columns left rail / stretchable middle / right rail; rows title, divider band, rail body, footer
        const int sx[4] = { 0, 40, 1216, 1256 };
        const int dx[4] = { 0, 40, w - 40, w };

        const juce::Graphics::ScopedSaveState state (g);
        g.addTransform (juce::AffineTransform::translation ((float) b.getX(), (float) b.getY()));
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

        auto slice = [&] (int c, int dy0, int dy1, int sy0, int sy1)
        {
            g.drawImage (img, dx[c], dy0, dx[c + 1] - dx[c], dy1 - dy0, sx[c], sy0, sx[c + 1] - sx[c], sy1 - sy0);
        };

        // The bands (middle slice only) first, then the plain side rails (source rows 140..878) over their
        // ends, so the rails run unbroken past each band and the band meets the rail's inner bevel.
        for (int y : bandYs)
            slice (1, y, y + frameBand, 96, 140);
        slice (0, frameTitle, h - frameFoot, 140, 878);
        slice (2, frameTitle, h - frameFoot, 140, 878);
        for (int c = 0; c < 3; ++c)
        {
            slice (c, 0, frameTitle, 0, 44);                     // title bar
            slice (c, h - frameFoot, h, 878, 922);               // footer bar
        }

        detail::engravedText (g, topText, 0, 0, w, 42, 60.0f);
        detail::engravedText (g, bottomText, 0, h - 42, w, 42, 60.0f);
    }

    inline void drawBrushedMetal (juce::Graphics& g, juce::Rectangle<int> b)
    {
        static const struct { float at; juce::uint8 r, g, b; } stops[] = {
            { 0.00f, 29, 27, 26 }, { 0.08f, 33, 30, 28 }, { 0.16f, 37, 34, 32 }, { 0.24f, 39, 36, 34 },
            { 0.32f, 41, 38, 36 }, { 0.40f, 45, 41, 39 }, { 0.48f, 50, 45, 43 }, { 0.56f, 46, 42, 40 },
            { 0.64f, 44, 39, 37 }, { 0.72f, 41, 38, 36 }, { 0.80f, 35, 33, 31 }, { 0.88f, 33, 31, 29 },
            { 1.00f, 29, 28, 27 } };
        const auto fb = b.toFloat();
        juce::ColourGradient grad (juce::Colour (stops[0].r, stops[0].g, stops[0].b), fb.getX(), 0.0f,
                                   juce::Colour (stops[12].r, stops[12].g, stops[12].b), fb.getRight(), 0.0f, false);
        for (int i = 1; i < 12; ++i)
            grad.addColour (stops[i].at, juce::Colour (stops[i].r, stops[i].g, stops[i].b));
        g.setGradientFill (grad);
        g.fillRect (b);

        g.setFillType (juce::FillType (detail::streakTexture(),
                                       juce::AffineTransform::translation ((float) b.getX(), (float) b.getY())));
        g.fillRect (b);
    }

    /** Film-strip bevel button body: raised, or pressed (dark band on top, light lip below). */
    inline void drawBevel (juce::Graphics& g, juce::Rectangle<float> bounds, bool pressed)
    {
        const float w = bounds.getWidth(), h = bounds.getHeight();
        const juce::Graphics::ScopedSaveState save (g);
        g.addTransform (juce::AffineTransform::translation (bounds.getX(), bounds.getY()));
        const float band = juce::jmax (3.0f, h * 6.0f / 52.0f);
        const float wall = juce::jmax (3.0f, w * 6.0f / 147.0f);
        const auto grey = [] (int v) { return juce::Colour ((juce::uint8) v, (juce::uint8) v, (juce::uint8) v); };

        g.setColour (grey (13));
        g.fillRect (0.0f, 0.0f, w, h);
        g.setGradientFill (juce::ColourGradient (grey (7), 0.0f, 0.0f, grey (13), wall, 0.0f, false));
        g.fillRect (0.0f, 0.0f, wall, h);
        g.setGradientFill (juce::ColourGradient (grey (7), w, 0.0f, grey (13), w - wall, 0.0f, false));
        g.fillRect (w - wall, 0.0f, wall, h);

        g.setColour (grey (6));
        g.fillRect (0.0f, pressed ? 0.0f : h - band, w, band);

        static const int prof[6] = { 114, 116, 119, 124, 132, 119 };
        const float y0 = pressed ? h : 0.0f;                  // outer edge of the light lip
        const float y1 = pressed ? h - band : band;           // inner edge
        juce::ColourGradient lip (grey (prof[0]), 0.0f, y0, grey (prof[5]), 0.0f, y1, false);
        for (int i = 1; i < 5; ++i)
            lip.addColour ((i + 0.5) / 6.0, grey (prof[i]));
        juce::Path lipPath;
        lipPath.addRoundedRectangle (0.0f, juce::jmin (y0, y1), w, band, band * 0.9f);
        g.setGradientFill (lip);
        g.fillPath (lipPath);
        g.setGradientFill (juce::ColourGradient (grey (13).withAlpha (0.0f), wall, 0.0f, grey (7).withAlpha (0.85f), 0.0f, 0.0f, false));
        g.fillRect (0.0f, juce::jmin (y0, y1), wall, band);
        g.setGradientFill (juce::ColourGradient (grey (13).withAlpha (0.0f), w - wall, 0.0f, grey (7).withAlpha (0.85f), w, 0.0f, false));
        g.fillRect (w - wall, juce::jmin (y0, y1), wall, band);
    }

    /** A stage panel: the brushed metal of the background (no fill) with an engraved groove round it
        (dark line, light line just inside) and a small bold amber title. */
    inline void drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawRect (r, 1);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawRect (r.reduced (1), 1);
        g.setColour (accent.withAlpha (0.85f));
        g.setFont (display (10.0f, true));
        g.drawText (title, r.removeFromTop (16).reduced (8, 0), juce::Justification::centredLeft);
    }

    // ---- Look and feel: the wizard's widgets on top of the Crucible font look.
    // Not drawn (the test plugins have no progress bars, tables or alert boxes): drawProgressBar,
    // drawTableHeaderBackground, drawAlertBox.
    class CrucibleSkinLook : public crucibleFont::CrucibleLookAndFeel
    {
    public:
        CrucibleSkinLook()
        {
            auto s = juce::LookAndFeel_V4::getDarkColourScheme();
            using CS = juce::LookAndFeel_V4::ColourScheme;
            s.setUIColour (CS::windowBackground, juce::Colour (0xff1a1816));
            s.setUIColour (CS::widgetBackground, screen);
            s.setUIColour (CS::menuBackground, juce::Colour (0xff141312));
            s.setUIColour (CS::outline, juce::Colour (0xff000000));
            s.setUIColour (CS::defaultText, bodyText);
            s.setUIColour (CS::highlightedFill, selection);
            s.setUIColour (CS::defaultFill, accent);
            s.setUIColour (CS::highlightedText, juce::Colours::white);
            s.setUIColour (CS::menuText, bodyText);
            setColourScheme (s);

            setColour (juce::Label::textColourId, labelText);
            setColour (juce::TextEditor::backgroundColourId, screen);
            setColour (juce::TextEditor::textColourId, bodyText);
            setColour (juce::TextEditor::highlightColourId, selection);
            setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff000000));
            setColour (juce::TextEditor::focusedOutlineColourId, accent.withAlpha (0.7f));
            setColour (juce::ComboBox::backgroundColourId, screen);
            setColour (juce::ComboBox::textColourId, bodyText);
            setColour (juce::ComboBox::arrowColourId, accent);
            setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff000000));
            setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff141312));
            setColour (juce::PopupMenu::highlightedBackgroundColourId, selection);
            setColour (juce::ScrollBar::thumbColourId, juce::Colour (0xff3a3836));
            setColour (juce::ToggleButton::textColourId, labelText);
            setColour (juce::ToggleButton::tickColourId, accent);
            setColour (juce::TextButton::textColourOnId, accent);
            setColour (juce::TextButton::textColourOffId, bodyText);
            setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xff1a1816));
        }

        void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
        {
            const auto r = b.getLocalBounds().toFloat();
            crucibleSkin::drawBevel (g, r, down || b.getToggleState());
            if (over && b.isEnabled())
            {
                g.setColour (juce::Colours::white.withAlpha (0.03f));
                g.fillRect (r);
            }
        }

        void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down) override
        {
            drawBevelLabel (g, b, down || b.getToggleState());
        }

        // A ToggleButton is a switch here (MONO, BYPASS, 2X): the same bevel as a TextButton, pressed and amber when on.
        void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool down) override
        {
            drawButtonBackground (g, b, juce::Colour(), over, down);
            drawBevelLabel (g, b, down || b.getToggleState());
        }

        void fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor&) override
        {
            g.setColour (screen);
            g.fillRect (0, 0, w, h);
        }

        void drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& e) override
        {
            detail::insetEdge (g, { 0, 0, w, h }, e.hasKeyboardFocus (true) && ! e.isReadOnly());
        }

        void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
        {
            insetPanel (g, { 0, 0, w, h }, box.hasKeyboardFocus (true));
            const float cx = (float) w - 12.0f, cy = (float) h * 0.5f;
            juce::Path p;
            p.startNewSubPath (cx - 4.0f, cy - 2.0f);
            p.lineTo (cx, cy + 2.0f);
            p.lineTo (cx + 4.0f, cy - 2.0f);
            g.setColour (accent.withAlpha (box.isEnabled() ? 1.0f : 0.3f));
            g.strokePath (p, juce::PathStrokeType (1.8f));
        }

        void drawTickBox (juce::Graphics& g, juce::Component& c, float x, float y, float w, float h,
                          bool ticked, bool enabled, bool, bool) override
        {
            const float size = 16.0f;
            const juce::Rectangle<int> box (juce::roundToInt (x + (w - size) * 0.5f), juce::roundToInt (y + (h - size) * 0.5f),
                                            (int) size, (int) size);
            insetPanel (g, box);
            if (ticked)
            {
                juce::Path tick;
                const auto bf = box.toFloat();
                tick.startNewSubPath (bf.getX() + 3.5f, bf.getY() + 8.5f);
                tick.lineTo (bf.getX() + 6.5f, bf.getY() + 11.5f);
                tick.lineTo (bf.getX() + 12.5f, bf.getY() + 4.5f);
                g.setColour (c.findColour (juce::ToggleButton::tickColourId).withMultipliedAlpha (enabled ? 1.0f : 0.35f));
                g.strokePath (tick, juce::PathStrokeType (2.0f));
            }
        }

        void drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical,
                            int thumbStart, int thumbSize, bool over, bool down) override
        {
            if (thumbSize <= 0)
                return;
            auto thumb = vertical ? juce::Rectangle<int> (x, y + thumbStart, w, thumbSize)
                                  : juce::Rectangle<int> (x + thumbStart, y, thumbSize, h);
            thumb = thumb.reduced (2);
            g.setColour (over || down ? juce::Colour (0xff55524e) : juce::Colour (0xff3a3836));
            g.fillRoundedRectangle (thumb.toFloat(), (float) juce::jmin (thumb.getWidth(), thumb.getHeight()) * 0.5f);
        }

        void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
        {
            g.fillAll (juce::Colour (0xff141312));
            g.setColour (juce::Colours::black);
            g.drawRect (0, 0, w, h, 1);
        }

    private:
        static void drawBevelLabel (juce::Graphics& g, juce::Button& b, bool pressed)
        {
            const float h = (float) b.getHeight();
            const auto area = b.getLocalBounds().reduced (6, 0).translated (0, pressed ? 1 : 0);
            const auto label = b.getButtonText().toUpperCase();
            g.setFont (fitDisplay (label, 0.5f * h, (float) area.getWidth()));
            g.setColour (! b.isEnabled() ? disabledText : b.getToggleState() ? accent : bodyText);
            g.drawFittedText (label, area, juce::Justification::centred, 1, 1.0f);
        }
    };

    /** Installs the skinned look (Crucible fonts included) as the JUCE default. Safe to call repeatedly. */
    inline void install()
    {
        // Touch the Desktop first so it is created (and so destroyed) after us.
        auto& current = juce::LookAndFeel::getDefaultLookAndFeel();

        auto*& laf = crucibleFont::CrucibleLookAndFeel::instance();

        if (laf == nullptr)
            laf = new CrucibleSkinLook();   // owned by DeletedAtShutdown

        if (&current != laf)
        {
            juce::LookAndFeel::setDefaultLookAndFeel (laf);
            juce::Typeface::clearTypefaceCache();
        }
    }

    // ---- Level meter: the library's Segmented LED bars with the dual scale around them.

    /**
        Horizontal peak meter: 24 rectangular LED segments, -60..0 dBFS (namforge::MeterStyle::Segmented
        from Meters/), instant attack, 20 dB per 300 ms release, 1 s peak hold. The library draws ticks
        without numbers, so this component draws the scale itself: dBu on top, dBFS underneath,
        0 dBFS = +12 dBu, the 0 dBu tick (-12 dBFS) highlighted. The input and output meters are the same
        class and options, so they are identical by construction.
    */
    class LevelMeter : public juce::Component,
                       private juce::Timer
    {
    public:
        static constexpr float kMinDb = -60.0f, kMaxDb = 0.0f;
        static constexpr float kDbFsToDbuOffset = 12.0f;   // 0 dBFS reads as +12 dBu

        /** peakSource returns the linear peak since the last call (1.0 = 0 dBFS). */
        explicit LevelMeter (std::function<float()> peakSource)
            : source (std::move (peakSource))
        {
            options.style = namforge::MeterStyle::Segmented;
            options.mode = namforge::MeterMode::Gain;
            options.orientation = namforge::MeterOrientation::Horizontal;
            options.segments = 24;
            options.rangeMinDb = kMinDb;
            options.rangeMaxDb = kMaxDb;
            options.releaseDbPerSecond = 20.0f / 0.3f;
            options.peakHold = true;
            options.trackVisible = true;
            options.track = screen;
            options.led3D = true;
            options.showScale = false;   // the scale is drawn here, with numbers
            options.spacing = 0.22f;

            setInterceptsMouseClicks (false, false);
            startTimerHz (60);
        }

        ~LevelMeter() override { stopTimer(); }

        /** Dims the meter to silence while bypassed. */
        void setActive (bool shouldBeActive) { active = shouldBeActive; }

        void paint (juce::Graphics& g) override
        {
            auto bounds = getLocalBounds();
            const bool withScale = bounds.getHeight() >= 42;
            juce::Rectangle<int> topBand, bottomBand;

            if (withScale)
            {
                constexpr int bandH = 12;
                topBand = bounds.removeFromTop (bandH);
                bottomBand = bounds.removeFromBottom (bandH);
            }

            const auto bar = bounds.toFloat();
            namforge::drawMeter (g, bar, state, options);

            if (withScale)
                drawScale (g, topBand, bottomBand, segmentRow (bar));
        }

    private:
        // The row the library lays the cells out in (same arithmetic as drawMeter, led3D, no scale band),
        // so the scale spans exactly the lit range (-60..0 dBFS). Ticks fall at dB values, not segment edges.
        juce::Rectangle<float> segmentRow (juce::Rectangle<float> area) const
        {
            auto row = area.reduced (1.0f).reduced (1.5f);
            const auto first = namforge::meter_detail::segmentCell (row, 0, options.getNumSegments(),
                                                                    options.getSpacing(), false);
            const float reach = namforge::meter_detail::ledGlowReach (first);
            const float pad = juce::jmax (0.0f, juce::jmin (reach, juce::jmin (row.getWidth(), row.getHeight()) * 0.2f) - 2.5f);
            return row.reduced (pad);
        }

        void drawScale (juce::Graphics& g, juce::Rectangle<int> topBand, juce::Rectangle<int> bottomBand,
                        juce::Rectangle<float> row) const
        {
            static const int ticks[] = { 0, -6, -12, -24, -36, -48 };

            g.setFont (display (9.0f));
            g.setColour (dimText);
            g.drawText ("dBu", topBand.withWidth (28), juce::Justification::centredLeft);
            g.drawText ("dBFS", bottomBand.withWidth (30), juce::Justification::centredLeft);

            for (int db : ticks)
            {
                const float t = ((float) db - kMinDb) / (kMaxDb - kMinDb);
                const int x = juce::roundToInt (row.getX() + t * row.getWidth());

                // 0 dBu is the same point as -12 dBFS: highlight it.
                g.setColour ((db == -12) ? accent : juce::Colour (0xff8a8a8a));
                g.drawVerticalLine (x, (float) topBand.getBottom() - 3.0f, (float) topBand.getBottom());
                g.drawVerticalLine (x, (float) bottomBand.getY(), (float) bottomBand.getY() + 3.0f);

                auto place = [&g, x] (juce::Rectangle<int> band, const juce::String& text)
                {
                    auto r = juce::Rectangle<int> (x - 13, band.getY(), 27, band.getHeight());
                    r.setX (juce::jlimit (band.getX(), juce::jmax (band.getX(), band.getRight() - 27), r.getX()));
                    g.drawText (text, r, juce::Justification::centred);
                };

                const int dbu = (int) ((float) db + kDbFsToDbuOffset);
                // Labels sit clear of the 3 px ticks next to the bar.
                place (topBand.withTrimmedBottom (4), (dbu > 0 ? "+" : "") + juce::String (dbu));
                place (bottomBand.withTrimmedTop (4), juce::String (db));
            }
        }

        void timerCallback() override
        {
            const float lin = source ? source() : 0.0f;
            const float db = active ? juce::Decibels::gainToDecibels (lin, -100.0f) : -100.0f;
            state.push (options.toNormalised (db), options, juce::Time::getMillisecondCounterHiRes());
            repaint();
        }

        std::function<float()> source;
        namforge::MeterOptions options;
        namforge::MeterState state;
        bool active = true;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LevelMeter)
    };
}

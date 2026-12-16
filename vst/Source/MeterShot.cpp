// Renders the Nam Forge meter collection without a DAW, so the styles can be
// reviewed before they are wired into HISE.
//
// Usage: NamForgeMeterShot.exe [--flat] [output.png]   --flat forces led3D off everywhere
//        NamForgeMeterShot.exe --led3d-review prefix   Segmented / Diodes / Arc review sheets
//        NamForgeMeterShot.exe --led3d-measure         lens saturation / hue against the flat colour
//        NamForgeMeterShot.exe --ballistics        Vintage needle step response check
//        NamForgeMeterShot.exe --compare ref.png out.png   Vintage face beside a reference
//        NamForgeMeterShot.exe --compare-backlit ref.png out.png   Backlit GR face beside a reference
//        NamForgeMeterShot.exe --diff a.png b.png [yEnd [yStart [xStart [xEnd]]]]  count differing pixels in the common area / region
//
// The sheet has one row per style and one column per mode. The lower block
// covers the geometry options: orientation, arc sweep and needle sizes.

#include "Meters/Meters.h"
#include "CrucibleFont.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
    bool gForceFlat = false;   // --flat: led3D off for every cell, to diff against the old look

    constexpr int kCellWidth = 300;
    constexpr int kCellHeight = 104;
    constexpr int kCellGap = 14;
    constexpr int kRowLabelWidth = 96;
    constexpr int kMargin = 24;
    constexpr int kHeaderHeight = 30;

    void paintCellBackground (juce::Graphics& g, juce::Rectangle<int> cell)
    {
        g.setColour (juce::Colour (0xff1b1b1b));
        g.fillRoundedRectangle (cell.toFloat(), 4.0f);

        g.setColour (juce::Colour (0xff2a2a2a));
        g.drawRoundedRectangle (cell.toFloat(), 4.0f, 1.0f);
    }

    void paintCell (juce::Graphics& g,
                    juce::Rectangle<int> cell,
                    const namforge::MeterOptions& options,
                    float value,
                    const juce::String& caption)
    {
        paintCellBackground (g, cell);

        auto area = cell.reduced (10).toFloat();

        namforge::MeterState state;
        state.value = value;
        state.peak = juce::jmin (1.0f, value + 0.12f);
        state.started = true;

        auto drawn = options;
        drawn.led3D = options.led3D && !gForceFlat;

        namforge::drawMeter (g, area, state, drawn);

        if (caption.isNotEmpty())
        {
            g.setColour (juce::Colour (0xff7a7a7a));
            g.setFont (11.0f);
            g.drawText (caption, cell.withTrimmedTop (cell.getHeight() - 16).reduced (8, 0),
                        juce::Justification::centredLeft, false);
        }
    }

    constexpr int kVintageCellWidth = 300;
    constexpr int kVintageCellHeight = 150;

    // Sheet height before the Backlit block was added; the new block starts below it,
    // so every earlier cell stays at the same pixels and can be diffed.
    constexpr int kLegacySheetHeight = kMargin * 2 + kHeaderHeight + 5 * (kCellHeight + kCellGap)
                                       + 34 + 4 * (kCellHeight + kCellGap) + 70
                                       + 26 + 5 * (kVintageCellHeight + kCellGap) + 32;

    namespace
    {
        float vintageGainPosition (float vu) { return namforge::vuToPosition (vu); }
        float vintageGrPosition (float reductionDb) { return namforge::vuToPosition (-reductionDb); }
    }

    /** Returns the height used. Rows: Gain, Gain inverted, GR, GR inverted, small sizes, extras. */
    int paintVintageBlock (juce::Graphics& g, int top)
    {
        const int x0 = kMargin + kRowLabelWidth;
        const int rowStep = kVintageCellHeight + kCellGap;

        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.setFont (14.0f);
        g.drawText ("Vintage (rest, -7 VU, 0 VU, +3 VU; GR 0, 3, 10, 20 dB)", kMargin, top - 20, 600, 18,
                    juce::Justification::centredLeft, false);

        auto label = [&g] (const juce::String& text, int y, int h)
        {
            g.setColour (juce::Colours::white.withAlpha (0.8f));
            g.setFont (12.0f);
            g.drawText (text, kMargin, y + h / 2 - 8, kRowLabelWidth - 8, 20,
                        juce::Justification::centredLeft, false);
        };

        const float gainVu[4] = { -99.0f, -7.0f, 0.0f, 3.0f };
        const float grDb[4] = { 0.0f, 3.0f, 10.0f, 20.0f };
        int row = 0;

        for (int pass = 0; pass < 4; ++pass)
        {
            namforge::MeterOptions options;
            options.style = namforge::MeterStyle::Vintage;
            options.mode = (pass < 2) ? namforge::MeterMode::Gain : namforge::MeterMode::GainReduction;
            options.reverse = (pass % 2) == 1;

            const int y = top + row * rowStep;
            label (juce::String (pass < 2 ? "Gain" : "GR") + (options.reverse ? " inv" : ""),
                   y, kVintageCellHeight);

            for (int c = 0; c < 4; ++c)
            {
                const float pos = pass < 2 ? (c == 0 ? 0.0f : vintageGainPosition (gainVu[c]))
                                           : vintageGrPosition (grDb[c]);

                paintCell (g, { x0 + c * (kVintageCellWidth + kCellGap), y, kVintageCellWidth,
                                kVintageCellHeight }, options, pos, juce::String());
            }

            ++row;
        }

        // Small sizes: face area 160 x 90.
        {
            const int y = top + row * rowStep;
            const int w = 180, h = 110;
            label ("160 x 90", y, h);

            namforge::MeterOptions options;
            options.style = namforge::MeterStyle::Vintage;

            paintCell (g, { x0, y, w, h }, options, vintageGainPosition (-7.0f), juce::String());
            options.reverse = true;
            paintCell (g, { x0 + (w + kCellGap), y, w, h }, options, vintageGainPosition (0.0f), juce::String());

            options = {};
            options.style = namforge::MeterStyle::Vintage;
            options.mode = namforge::MeterMode::GainReduction;
            paintCell (g, { x0 + 2 * (w + kCellGap), y, w, h }, options, vintageGrPosition (6.0f), juce::String());
            options.reverse = true;
            paintCell (g, { x0 + 3 * (w + kCellGap), y, w, h }, options, vintageGrPosition (6.0f), juce::String());

            row += 1;
        }

        // Extras: no printed numbers, a very small face, Custom mode.
        {
            const int y = top + row * rowStep - (kVintageCellHeight - 110);
            const int h = kVintageCellHeight;
            label ("extras", y, h);

            namforge::MeterOptions options;
            options.style = namforge::MeterStyle::Vintage;
            options.showScale = false;
            paintCell (g, { x0, y, kVintageCellWidth, h }, options, vintageGainPosition (0.0f), juce::String());

            options = {};
            options.style = namforge::MeterStyle::Vintage;
            options.mode = namforge::MeterMode::Custom;
            paintCell (g, { x0 + kVintageCellWidth + kCellGap, y, kVintageCellWidth, h }, options, 0.5f,
                       juce::String());

            options = {};
            options.style = namforge::MeterStyle::Vintage;
            paintCell (g, { x0 + 2 * (kVintageCellWidth + kCellGap), y, 120, 80 }, options,
                       vintageGainPosition (-3.0f), juce::String());   // 100 x 60 face

            paintCell (g, { x0 + 2 * (kVintageCellWidth + kCellGap) + 134, y, 150, h }, options,
                       vintageGainPosition (-3.0f), juce::String());   // 130 x 130 face
        }

        return 0;
    }

    /** Backlit face block: same values as the Cream block, then the GR span checks. */
    void paintBacklitBlock (juce::Graphics& g, int top)
    {
        const int x0 = kMargin + kRowLabelWidth;
        const int rowStep = kVintageCellHeight + kCellGap;

        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.setFont (14.0f);
        g.drawText ("Vintage, meterFace Backlit (rest, -7 VU, 0 VU, +3 VU; GR 0, 3, 10, 20 dB of 20)",
                    kMargin, top - 20, 700, 18, juce::Justification::centredLeft, false);

        auto label = [&g] (const juce::String& text, int y, int h)
        {
            g.setColour (juce::Colours::white.withAlpha (0.8f));
            g.setFont (12.0f);
            g.drawText (text, kMargin, y + h / 2 - 8, kRowLabelWidth - 8, 20,
                        juce::Justification::centredLeft, false);
        };

        auto grOptions = [] (float span, bool inverted)
        {
            namforge::MeterOptions o;
            o.style = namforge::MeterStyle::Vintage;
            o.face = namforge::MeterFace::Backlit;
            o.mode = namforge::MeterMode::GainReduction;
            o.rangeMinDb = 0.0f;
            o.rangeMaxDb = span;
            o.reverse = inverted;
            return o;
        };

        const float gainVu[4] = { -99.0f, -7.0f, 0.0f, 3.0f };
        const float grDb[4] = { 0.0f, 3.0f, 10.0f, 20.0f };
        int row = 0;

        for (int pass = 0; pass < 4; ++pass)
        {
            namforge::MeterOptions options = grOptions (20.0f, (pass % 2) == 1);

            if (pass < 2)
                options.mode = namforge::MeterMode::Gain;

            const int y = top + row * rowStep;
            label (juce::String (pass < 2 ? "Gain" : "GR") + (options.reverse ? " inv" : ""),
                   y, kVintageCellHeight);

            for (int c = 0; c < 4; ++c)
            {
                const float pos = pass < 2 ? (c == 0 ? 0.0f : vintageGainPosition (gainVu[c]))
                                           : grDb[c] / 20.0f;

                paintCell (g, { x0 + c * (kVintageCellWidth + kCellGap), y, kVintageCellWidth,
                                kVintageCellHeight }, options, pos, juce::String());
            }

            ++row;
        }

        // Small sizes: face area 160 x 90.
        {
            const int y = top + row * rowStep;
            const int w = 180, h = 110;
            label ("160 x 90", y, h);

            namforge::MeterOptions options = grOptions (20.0f, false);
            options.mode = namforge::MeterMode::Gain;

            paintCell (g, { x0, y, w, h }, options, vintageGainPosition (-7.0f), juce::String());
            options.reverse = true;
            paintCell (g, { x0 + (w + kCellGap), y, w, h }, options, vintageGainPosition (0.0f), juce::String());

            options = grOptions (20.0f, false);
            paintCell (g, { x0 + 2 * (w + kCellGap), y, w, h }, options, 6.0f / 20.0f, juce::String());
            options.reverse = true;
            paintCell (g, { x0 + 3 * (w + kCellGap), y, w, h }, options, 6.0f / 20.0f, juce::String());

            ++row;
        }

        // GR spans: label step check (span 10 -> 2, span 30 -> 5), then Custom.
        {
            const int y = top + row * rowStep - (kVintageCellHeight - 110);
            const int h = kVintageCellHeight;
            label ("span 10, 30", y, h);

            paintCell (g, { x0, y, kVintageCellWidth, h }, grOptions (10.0f, false), 0.4f, juce::String());
            paintCell (g, { x0 + kVintageCellWidth + kCellGap, y, kVintageCellWidth, h },
                       grOptions (30.0f, false), 12.0f / 30.0f, juce::String());

            auto custom = grOptions (20.0f, false);
            custom.mode = namforge::MeterMode::Custom;
            paintCell (g, { x0 + 2 * (kVintageCellWidth + kCellGap), y, kVintageCellWidth, h },
                       custom, 0.5f, juce::String());

            auto noScale = grOptions (20.0f, false);
            noScale.showScale = false;
            paintCell (g, { x0 + 3 * (kVintageCellWidth + kCellGap), y, kVintageCellWidth, h },
                       noScale, 0.4f, juce::String());
        }
    }

    /** Small flat-versus-3D comparison for Segmented and Diodes. */
    void paintLedBlock (juce::Graphics& g, int top)
    {
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.setFont (14.0f);
        g.drawText ("LED look: meterLed3D off (flat) and on (3D, default), Segmented / Diodes / Arc", kMargin, top - 20, 600, 18,
                    juce::Justification::centredLeft, false);

        const int x0 = kMargin + kRowLabelWidth;

        for (int i = 0; i < 4; ++i)
        {
            namforge::MeterOptions options;
            options.style = i < 2 ? namforge::MeterStyle::Segmented : namforge::MeterStyle::Diodes;
            options.segments = i < 2 ? 24 : 12;
            options.led3D = (i % 2) == 1;

            paintCell (g, { x0 + i * (kCellWidth + kCellGap), top, kCellWidth, kCellHeight }, options, 0.72f,
                       juce::String (i < 2 ? "Segmented" : "Diodes") + (options.led3D ? ", 3D" : ", flat"));
        }

        // Arc: dots (12) and thin chord segments (36).
        for (int i = 0; i < 4; ++i)
        {
            namforge::MeterOptions options;
            options.style = namforge::MeterStyle::Arc;
            options.segments = i < 2 ? 12 : 36;
            options.led3D = (i % 2) == 1;

            paintCell (g, { x0 + i * (kCellWidth + kCellGap), top + kCellHeight + kCellGap, kCellWidth, kCellHeight },
                       options, 0.72f,
                       juce::String ("Arc ") + juce::String (options.segments) + (options.led3D ? ", 3D" : ", flat"));
        }
    }

    constexpr int kLedBlockHeight = 20 + 20 + 2 * (kCellHeight + kCellGap);

    /** The Graphics context must be destroyed before the image is encoded. */
    void renderSheet (juce::Image& image)
    {
        const juce::StringArray styleNames = namforge::getMeterStyleNames();
        const juce::StringArray modeNames = namforge::getMeterModeNames();

        const int rows = 5;
        const int cols = 4;

        juce::Graphics g (image);
        g.fillAll (juce::Colour (0xff242424));

        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.setFont (16.0f);
        g.drawText ("Nam Forge meters", kMargin, kMargin - 4, 400, 22,
                    juce::Justification::centredLeft, false);

        // Column headers, one per mode.
        for (int c = 0; c < cols; ++c)
        {
            const int x = kMargin + kRowLabelWidth + c * (kCellWidth + kCellGap);

            g.setColour (juce::Colours::white.withAlpha (0.65f));
            g.setFont (12.0f);
            g.drawText (modeNames[c], x, kMargin + 8, kCellWidth, 20,
                        juce::Justification::centredLeft, false);
        }

        const float values[cols] = { 0.72f, 0.38f, 0.55f, 0.86f };

        for (int r = 0; r < rows; ++r)
        {
            const auto style = (namforge::MeterStyle) (r + 1);
            const int y = kMargin + kHeaderHeight + r * (kCellHeight + kCellGap);

            g.setColour (juce::Colours::white.withAlpha (0.8f));
            g.setFont (13.0f);
            g.drawText (styleNames[r + 1], kMargin, y + kCellHeight / 2 - 8, kRowLabelWidth - 8, 20,
                        juce::Justification::centredLeft, false);

            for (int c = 0; c < cols; ++c)
            {
                const int x = kMargin + kRowLabelWidth + c * (kCellWidth + kCellGap);

                namforge::MeterOptions options;
                options.style = style;
                options.mode = (namforge::MeterMode) c;
                options.segments = 30;
                options.spacing = 0.28f;

                paintCell (g, { x, y, kCellWidth, kCellHeight }, options, values[c], juce::String());
            }
        }

        // Lower block: geometry options.
        int y = kMargin + kHeaderHeight + rows * (kCellHeight + kCellGap) + 26;

        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.setFont (14.0f);
        g.drawText ("Orientation and sweep", kMargin, y - 20, 420, 18,
                    juce::Justification::centredLeft, false);

        namforge::MeterOptions options;

        options.style = namforge::MeterStyle::Segmented;
        options.orientation = namforge::MeterOrientation::Vertical;
        options.segments = 20;
        paintCell (g, { kMargin + kRowLabelWidth, y, 150, kCellHeight }, options, 0.62f,
                   "vertical segmented");

        options = {};
        options.style = namforge::MeterStyle::Diodes;
        options.orientation = namforge::MeterOrientation::Vertical;
        options.segments = 12;
        paintCell (g, { kMargin + kRowLabelWidth + 164, y, 150, kCellHeight }, options, 0.55f,
                   "vertical diodes");

        options = {};
        options.style = namforge::MeterStyle::Bar;
        options.orientation = namforge::MeterOrientation::Vertical;
        paintCell (g, { kMargin + kRowLabelWidth + 328, y, 150, kCellHeight }, options, 0.48f,
                   "vertical bar");

        y += kCellHeight + kCellGap;

        for (int i = 0; i < 3; ++i)
        {
            options = {};
            options.style = namforge::MeterStyle::Arc;
            options.segments = 24;
            options.arcDegrees = 90.0f + 105.0f * (float) i;

            paintCell (g, { kMargin + kRowLabelWidth + i * 314, y, kCellWidth, kCellHeight },
                       options, 0.6f, juce::String ((int) options.arcDegrees) + " deg arc");
        }

        y += kCellHeight + kCellGap;

        options = {};
        options.style = namforge::MeterStyle::Needle;
        options.arcDegrees = 240.0f;
        paintCell (g, { kMargin + kRowLabelWidth, y, 380, kCellHeight }, options, 0.55f,
                   "needle, 240 deg");

        options = {};
        options.style = namforge::MeterStyle::Needle;
        options.arcDegrees = 120.0f;
        paintCell (g, { kMargin + kRowLabelWidth + 394, y, 240, kCellHeight }, options, 0.55f,
                   "needle, 120 deg");

        y += kCellHeight + kCellGap;

        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.setFont (14.0f);
        g.drawText ("Segment series", kMargin, y - 20, 420, 18,
                    juce::Justification::centredLeft, false);

        // 30 segments with equal dB steps: the classic LED meter.
        options = {};
        options.style = namforge::MeterStyle::Segmented;
        options.segments = 30;
        paintCell (g, { kMargin + kRowLabelWidth, y, 300, kCellHeight }, options, 0.62f,
                   "30 linear, 2 dB steps");

        // Ten segments, steps shrinking towards 0 dB.
        options = {};
        options.style = namforge::MeterStyle::Segmented;
        options.segments = 10;
        options.scale = namforge::MeterScale::Log;
        paintCell (g, { kMargin + kRowLabelWidth + 314, y, 300, kCellHeight }, options, 0.62f,
                   "10, Log series");

        // An explicit series: the number of values is the number of segments.
        options = {};
        options.style = namforge::MeterStyle::Segmented;
        options.numThresholds = namforge::parseMeterThresholds (
            "-60,-48,-36,-24,-18,-12,-9,-6,-3,0",
            options.thresholdsDb, namforge::maxMeterSegments);
        paintCell (g, { kMargin + kRowLabelWidth + 628, y, 300, kCellHeight }, options, 0.62f,
                   "explicit dB array");

        y += kCellHeight + kCellGap + 26;
        paintVintageBlock (g, y);

        paintBacklitBlock (g, kLegacySheetHeight + 26);
        paintLedBlock (g, kLegacySheetHeight + 26 + 6 * (kVintageCellHeight + kCellGap) + 32 + 20);
    }
}

namespace
{
    bool writePng (const juce::Image& image, const juce::String& path)
    {
        juce::FileOutputStream os (juce::File::getCurrentWorkingDirectory().getChildFile (path));

        if (!os.openedOk())
            return false;

        os.setPosition (0);
        os.truncate();
        juce::PNGImageFormat png;
        png.writeImageToStream (image, os);
        std::printf ("wrote %s (%dx%d)\n", path.toRawUTF8(), image.getWidth(), image.getHeight());
        return true;
    }

    /** bg 0: dark plate (track on) on a dark panel; 1: no plate on light grey; 2: no plate on dark. */
    void paintReviewCell (juce::Graphics& g, juce::Rectangle<int> cell, namforge::MeterOptions options,
                          float value, int bg, int pad = 10)
    {
        g.setColour (bg == 1 ? juce::Colour (0xffc8c8c8) : juce::Colour (0xff242424));
        g.fillRect (cell);

        options.trackVisible = bg == 0;
        options.led3D = options.led3D && !gForceFlat;

        namforge::MeterState state;
        state.value = value;
        state.peak = juce::jmin (1.0f, value + 0.12f);
        state.started = true;

        namforge::drawMeter (g, cell.reduced (pad).toFloat(), state, options);
    }

    int runLedReview (const juce::String& prefix)
    {
        const float values[4] = { 0.72f, 0.38f, 0.55f, 0.86f };
        const char* modes[4] = { "Gain", "GainReduction", "Gate", "Custom" };
        const char* bgNames[3] = { "plate", "light", "dark" };
        const namforge::MeterStyle styles[2] = { namforge::MeterStyle::Segmented, namforge::MeterStyle::Diodes };

        auto make = [] (namforge::MeterStyle style, int mode, bool vertical)
        {
            namforge::MeterOptions o;
            o.style = style;
            o.mode = (namforge::MeterMode) mode;
            o.segments = style == namforge::MeterStyle::Segmented ? 24 : 12;
            o.orientation = vertical ? namforge::MeterOrientation::Vertical : namforge::MeterOrientation::Horizontal;
            o.showScale = false;
            return o;
        };

        // Horizontal: rows are style x background, columns are modes.
        {
            const int cw = 300, ch = 56;
            juce::Image image (juce::Image::ARGB, 4 * cw + 8, 6 * ch + 8, true, juce::SoftwareImageType());
            {
                juce::Graphics g (image);
                g.fillAll (juce::Colour (0xff808080));

                for (int s = 0; s < 2; ++s)
                    for (int b = 0; b < 3; ++b)
                        for (int m = 0; m < 4; ++m)
                            paintReviewCell (g, { 4 + m * cw, 4 + (s * 3 + b) * ch, cw, ch },
                                             make (styles[s], m, false), values[m], b);
            }
            writePng (image, prefix + "-horizontal.png");
        }

        // Vertical: one row per style, columns are mode x background.
        {
            const int cw = 70, ch = 170;
            juce::Image image (juce::Image::ARGB, 12 * cw + 8, 2 * ch + 8, true, juce::SoftwareImageType());
            {
                juce::Graphics g (image);
                g.fillAll (juce::Colour (0xff808080));

                for (int s = 0; s < 2; ++s)
                    for (int m = 0; m < 4; ++m)
                        for (int b = 0; b < 3; ++b)
                            paintReviewCell (g, { 4 + (m * 3 + b) * cw, 4 + s * ch, cw, ch },
                                             make (styles[s], m, true), values[m], b);
            }
            writePng (image, prefix + "-vertical.png");
        }

        // Close-ups 600 x 120 (12 segments / 10 diodes) and small 100 x 16 cells.
        {
            juce::Image image (juce::Image::ARGB, 620, 4 * 120 + 8 + 2 * 20 + 2 * 28 + 10, true, juce::SoftwareImageType());
            {
                juce::Graphics g (image);
                g.fillAll (juce::Colour (0xff808080));

                int y = 4;

                for (int s = 0; s < 2; ++s)
                {
                    for (int b : { 0, 1 })
                    {
                        auto o = make (styles[s], b == 0 ? 0 : 1, false);
                        o.segments = s == 0 ? 12 : 10;
                        paintReviewCell (g, { 4, y, 600, 120 }, o, b == 0 ? 0.72f : 0.55f, b, 8);
                        y += 120;
                    }
                }

                y += 8;

                for (int s = 0; s < 2; ++s)
                {
                    for (int b = 0; b < 2; ++b)
                    {
                        for (int m = 0; m < 2; ++m)
                        {
                            auto o = make (styles[s], m, false);
                            o.segments = s == 0 ? 20 : 10;
                            paintReviewCell (g, { 4 + (b * 2 + m) * 110, y + s * 28, 100, 16 }, o,
                                             m == 0 ? 0.72f : 0.55f, b == 0 ? 0 : 1, 0);
                        }
                    }
                }
            }
            writePng (image, prefix + "-closeup.png");
        }

        // Arc: 300 x 300 close-up with 12 LEDs, then the 90 / 195 / 300 degree sweeps.
        {
            const int cw = 300;
            juce::Image image (juce::Image::ARGB, 2 * cw + 8, cw + 2 * 150 + 8, true, juce::SoftwareImageType());
            {
                juce::Graphics g (image);
                g.fillAll (juce::Colour (0xff808080));

                for (int b = 0; b < 2; ++b)
                {
                    namforge::MeterOptions o;
                    o.style = namforge::MeterStyle::Arc;
                    o.segments = 12;
                    o.showScale = false;
                    paintReviewCell (g, { 4 + b * cw, 4, cw, cw }, o, 0.62f, b == 0 ? 0 : 1, 10);
                }

                const float sweeps[3] = { 90.0f, 195.0f, 300.0f };

                for (int b = 0; b < 2; ++b)
                {
                    for (int k = 0; k < 3; ++k)
                    {
                        namforge::MeterOptions o;
                        o.style = namforge::MeterStyle::Arc;
                        o.segments = k == 0 ? 16 : 24;
                        o.arcDegrees = sweeps[k];
                        o.mode = k == 1 ? namforge::MeterMode::GainReduction : namforge::MeterMode::Gain;
                        paintReviewCell (g, { 4 + b * cw + k * 100, 4 + cw + 0, 100, 150 }, o, 0.6f, b == 0 ? 0 : 1, 4);
                        paintReviewCell (g, { 4 + b * cw + k * 100, 4 + cw + 150, 100, 150 }, o, 0.3f, b == 0 ? 0 : 1, 4);
                    }
                }
            }
            writePng (image, prefix + "-arc.png");
        }

        (void) modes; (void) bgNames;
        return 0;
    }

    /** Lit lens of one large LED, 3D against flat: mean saturation, hue and the share of washed-out pixels. */
    int runLedMeasure()
    {
        const juce::uint32 colours[3] = { 0xff35d06a, 0xffe8c84a, 0xffe85a4a };

        for (auto style : { namforge::MeterStyle::Segmented, namforge::MeterStyle::Diodes })
        {
            for (auto c : colours)
            {
                const juce::Colour flat (c);
                float fh, fs, fb;
                flat.getHSB (fh, fs, fb);

                namforge::MeterOptions o;
                o.style = style;
                o.numThresholds = 1;
                o.thresholdsDb[0] = 0.0f;
                o.low = o.mid = o.hot = flat;
                o.showScale = false;
                o.peakHold = false;
                o.led3D = true;

                namforge::MeterState state;
                state.value = 1.0f;
                state.peak = 1.0f;

                const juce::Rectangle<float> area (0.0f, 0.0f, 120.0f, 200.0f);
                juce::Image image (juce::Image::ARGB, 120, 200, true, juce::SoftwareImageType());
                {
                    juce::Graphics g (image);
                    g.fillAll (juce::Colour (0xff242424));
                    namforge::drawMeter (g, area, state, o);
                }

                // The same layout as drawMeter.
                auto row = area.reduced (1.0f).reduced (1.5f);
                const auto first = namforge::meter_detail::segmentCell (row, 0, 1, o.getSpacing(), false);
                const float pad = juce::jmax (0.0f, juce::jmin (namforge::meter_detail::ledGlowReach (first),
                                                                juce::jmin (row.getWidth(), row.getHeight()) * 0.2f) - 2.5f);
                auto cell = namforge::meter_detail::segmentCell (row.reduced (pad), 0, 1, o.getSpacing(), false);

                if (style == namforge::MeterStyle::Diodes)
                {
                    const float d = juce::jmin (cell.getWidth(), cell.getHeight());
                    cell = cell.withSizeKeepingCentre (d, d);
                }

                double sumS = 0.0, sumHueErr = 0.0, sumB = 0.0;
                int n = 0, washed = 0;

                for (int y = (int) cell.getY(); y < (int) cell.getBottom(); ++y)
                {
                    for (int x = (int) cell.getX(); x < (int) cell.getRight(); ++x)
                    {
                        const float px = (float) x + 0.5f, py = (float) y + 0.5f;

                        if (style == namforge::MeterStyle::Diodes)
                        {
                            const float dx = px - cell.getCentreX(), dy = py - cell.getCentreY();

                            if (dx * dx + dy * dy > cell.getWidth() * cell.getWidth() * 0.25f * 0.8f)
                                continue;   // keep the inner 90 % radius, skip the edge
                        }
                        else if (! cell.reduced (1.0f).contains (px, py))
                            continue;

                        float h, sat, b;
                        image.getPixelAt (x, y).getHSB (h, sat, b);
                        float dh = std::abs (h - fh);
                        dh = juce::jmin (dh, 1.0f - dh);

                        sumS += sat; sumHueErr += dh * 360.0f; sumB += b;
                        washed += sat < fs * 0.6f ? 1 : 0;
                        ++n;
                    }
                }

                std::printf ("%-9s flat #%06x: mean S %.3f (flat %.3f, %+.1f %%), hue err %.1f deg, mean B %.3f (flat %.3f), washed (S<0.6 flat) %.1f %% of %d px\n",
                             style == namforge::MeterStyle::Segmented ? "Segmented" : "Diodes", (unsigned) (c & 0xffffff),
                             sumS / n, fs, 100.0 * (sumS / n - fs) / fs, sumHueErr / n, sumB / n, fb,
                             100.0 * washed / n, n);
            }
        }

        return 0;
    }

    /** Step response and settling of the Vintage needle, printed as numbers. */
    int runBallistics()
    {
        using namforge::MeterState;
        using namforge::MeterOptions;

        MeterOptions options;
        options.style = namforge::MeterStyle::Vintage;
        options.mode = namforge::MeterMode::Gain;
        options.vuReferenceDb = -18.0f;

        int failures = 0;
        auto check = [&failures] (bool ok, const juce::String& text)
        {
            std::printf ("  [%s] %s\n", ok ? "PASS" : "FAIL", text.toRawUTF8());
            failures += ok ? 0 : 1;
        };

        // Mapping: -18 dBFS reads 0 VU, which is 70.8 % of the sweep.
        {
            const float n0 = options.toNormalised (-18.0f);
            const float n3 = options.toNormalised (-15.0f);
            const float nm20 = options.toNormalised (-38.0f);
            std::printf ("mapping (range -60..0, reference -18):\n");
            std::printf ("  -38 dBFS = -20 VU -> %.4f, -18 dBFS = 0 VU -> %.4f, -15 dBFS = +3 VU -> %.4f\n",
                         options.toVintagePosition (nm20), options.toVintagePosition (n0),
                         options.toVintagePosition (n3));
            check (std::abs (options.toVintagePosition (n0) - 0.7079f) < 0.001f, "0 VU at 70.8 % of the sweep");
            check (std::abs (options.toVintagePosition (n3) - 1.0f) < 0.001f, "+3 VU at full deflection");
            check (std::abs (options.toVintagePosition (nm20) - 0.0708f) < 0.001f, "-20 VU at 7.1 %");

            MeterOptions gr = options;
            gr.mode = namforge::MeterMode::GainReduction;
            gr.rangeMinDb = 0.0f;
            gr.rangeMaxDb = 20.0f;
            check (std::abs (gr.toVintagePosition (0.0f) - 0.7079f) < 0.001f, "GR 0 dB rests at the 0 mark");
            check (std::abs (gr.toVintagePosition (1.0f) - 0.0708f) < 0.001f, "GR 20 dB reads -20");
        }

        const float target = options.toVintagePosition (options.toNormalised (-18.0f));
        const float normTarget = options.toNormalised (-18.0f);

        // Reference trajectory: fixed 1 ms pushes.
        auto runUniform = [&] (double dt, double duration, double* t99, double* overshootPercent)
        {
            MeterState s;
            double t = 0.0;
            s.push (0.0f, options, t);

            double prevT = 0.0;
            float prev = s.value;
            *t99 = -1.0;
            float peak = 0.0f;

            while (t < duration)
            {
                t += dt;
                s.push (normTarget, options, t * 1000.0);
                peak = juce::jmax (peak, s.value);

                if (*t99 < 0.0 && s.value >= 0.99f * target)
                    *t99 = prevT + (t - prevT) * (0.99f * target - prev) / (s.value - prev);

                prevT = t;
                prev = s.value;
            }

            *overshootPercent = 100.0 * (peak - target) / target;
        };

        double t99 = 0.0, over = 0.0;

        std::printf ("step response, 0 -> 0 VU:\n");

        for (double dt : { 0.001, 1.0 / 60.0, 1.0 / 30.0, 0.1 })
        {
            runUniform (dt, 2.0, &t99, &over);
            std::printf ("  dt = %.4f s: 99 %% at %.1f ms, overshoot %.2f %%\n", dt, t99 * 1000.0, over);

            if (dt <= 1.0 / 30.0 + 1.0e-9)
            {
                check (t99 > 0.285 && t99 < 0.315, "99 % within 285..315 ms (target 300 ms)");
                check (over > 1.0 && over < 1.5, "overshoot within 1..1.5 %");
            }
        }

        // Irregular pushes against the 1 ms reference.
        {
            MeterState ref;
            double rt = 0.0;
            ref.push (0.0f, options, 0.0);
            std::vector<float> refValue;
            refValue.push_back (0.0f);

            for (int i = 0; i < 4000; ++i)
            {
                rt += 0.001;
                ref.push (normTarget, options, rt * 1000.0);
                refValue.push_back (ref.value);
            }

            juce::Random rng (1234);
            MeterState s;
            double t = 0.0;
            s.push (0.0f, options, 0.0);
            float worst = 0.0f;
            int pushes = 0;

            while (t < 3.5)
            {
                // 1..250 ms gaps, some very short (script timers + repaint bursts).
                const double gap = 0.001 + rng.nextDouble() * (rng.nextInt (4) == 0 ? 0.249 : 0.05);
                t += gap;
                s.push (normTarget, options, t * 1000.0);

                const int index = juce::jlimit (0, 3999, (int) std::lround (t * 1000.0));
                worst = juce::jmax (worst, std::abs (s.value - refValue[(size_t) index]));
                ++pushes;
            }

            std::printf ("irregular dt (1..250 ms, %d pushes): worst deviation from 1 ms run = %.5f (%.2f %% of step)\n",
                         pushes, worst, 100.0 * worst / target);
            check (worst / target < 0.01f, "irregular pushes stay within 1 % of the step of the 1 ms run");
        }

        // Settling with no new values: the host keeps repainting (same target).
        {
            MeterState s;
            s.push (0.0f, options, 0.0);
            double t = 0.0;
            s.push (normTarget, options, t);   // value changes: target jumps, no time passed
            int paints = 0;

            while (s.isNeedleMoving() && paints < 1000)
            {
                t += 1000.0 / 30.0;
                s.push (normTarget, options, t);
                ++paints;
            }

            std::printf ("settle with repaints only: stopped after %d paints (%.2f s), value %.5f target %.5f, moving=%d\n",
                         paints, paints / 30.0, s.value, target, (int) s.isNeedleMoving());
            check (! s.isNeedleMoving() && paints < 200, "needle settles and reports not moving (repaint can stop)");
            check (std::abs (s.value - target) < 0.001f, "settled on the target");

            // A needle at rest on its target must not ask for repaints.
            MeterState rest;
            rest.push (0.0f, options, 0.0);
            rest.push (0.0f, options, 33.0);
            check (! rest.isNeedleMoving(), "a needle at rest is not moving");
        }

        // A single very long gap and a pin at the stops.
        {
            MeterState s;
            s.push (0.0f, options, 0.0);
            s.push (1.0f, options, 5000.0);
            check (s.value <= 1.0f && s.value > 0.99f, "5 s gap: pinned near full scale, finite");
            s.push (0.0f, options, 10000.0);
            check (s.value >= 0.0f && s.value < 0.01f, "5 s gap back to rest: finite, not below 0");
        }

        // The Backlit gain reduction face is linear: position = reduction / span.
        {
            MeterOptions gr = options;
            gr.mode = namforge::MeterMode::GainReduction;
            gr.face = namforge::MeterFace::Backlit;
            gr.rangeMinDb = 0.0f;
            gr.rangeMaxDb = 20.0f;
            check (std::abs (gr.toVintagePosition (0.0f)) < 1.0e-6f, "Backlit GR 0 dB rests at position 0");
            check (std::abs (gr.toVintagePosition (0.4f) - 0.4f) < 1.0e-6f, "Backlit GR 8 of 20 dB at position 0.4");
            check (std::abs (gr.toVintagePosition (1.0f) - 1.0f) < 1.0e-6f, "Backlit GR 20 of 20 dB at full deflection");
            check (namforge::meter_detail::pickReductionStep (20.0f) == 4.0f
                   && namforge::meter_detail::pickReductionStep (10.0f) == 2.0f
                   && namforge::meter_detail::pickReductionStep (30.0f) == 5.0f,
                   "Backlit GR label steps: span 20 -> 4, 10 -> 2, 30 -> 5");
        }

        // Other styles keep their own ballistics (instant attack, linear release).
        {
            MeterOptions seg;
            seg.style = namforge::MeterStyle::Segmented;
            MeterState s;
            s.push (0.9f, seg, 0.0);
            s.push (0.0f, seg, 100.0);
            std::printf ("segmented release after 100 ms from 0.9: %.4f (20 dB/s over 60 dB = 0.3333/s -> 0.8667)\n",
                         s.value);
            check (std::abs (s.value - 0.8667f) < 0.001f, "segmented release unchanged");
        }

        std::printf (failures == 0 ? "ballistics: all checks passed\n" : "ballistics: %d FAILED\n", failures);
        return failures == 0 ? 0 : 1;
    }

    int runDiff (const juce::String& aPath, const juce::String& bPath, int maxRows, int y0 = 0, int x0 = 0, int x1 = 1000000)
    {
        auto a = juce::ImageFileFormat::loadFrom (juce::File::getCurrentWorkingDirectory().getChildFile (aPath));
        auto b = juce::ImageFileFormat::loadFrom (juce::File::getCurrentWorkingDirectory().getChildFile (bPath));

        if (!a.isValid() || !b.isValid())
        {
            std::printf ("cannot load images\n");
            return 2;
        }

        const int w = juce::jmin (a.getWidth(), b.getWidth());
        const int h = juce::jmin (juce::jmin (a.getHeight(), b.getHeight()), maxRows);
        long long different = 0;
        int firstX = -1, firstY = -1;

        for (int y = y0; y < h; ++y)
        {
            for (int x = x0; x < w; ++x)
            {
                if (a.getPixelAt (x, y) != b.getPixelAt (x, y))
                {
                    if (different == 0) { firstX = x; firstY = y; }
                    ++different;
                }
            }
        }

        std::printf ("a %dx%d, b %dx%d, compared %dx%d: %lld differing pixels", a.getWidth(), a.getHeight(),
                     b.getWidth(), b.getHeight(), w, h, different);

        if (different > 0)
            std::printf (" (first at %d,%d)", firstX, firstY);

        std::printf ("\n");
        return different == 0 ? 0 : 1;
    }

    /** Default Vintage face next to the reference picture, scaled to the same height. */
    int runCompare (const juce::String& refPath, const juce::String& outPath)
    {
        auto ref = juce::ImageFileFormat::loadFrom (juce::File::getCurrentWorkingDirectory().getChildFile (refPath));

        if (!ref.isValid())
        {
            std::printf ("cannot load %s\n", refPath.toRawUTF8());
            return 2;
        }

        const int scale = 2;
        const int w = ref.getWidth() * scale;
        const int h = ref.getHeight() * scale;
        juce::Image image (juce::Image::ARGB, w * 2 + 30, h + 20, true, juce::SoftwareImageType());

        {
            juce::Graphics g (image);
            g.fillAll (juce::Colour (0xff242424));
            g.drawImage (ref, 10, 10, w, h, 0, 0, ref.getWidth(), ref.getHeight());

            namforge::MeterOptions options;
            options.style = namforge::MeterStyle::Vintage;
            namforge::MeterState state;
            state.value = namforge::vuToPosition (-7.0f);
            namforge::drawMeter (g, juce::Rectangle<float> (20.0f + (float) w, 10.0f, (float) w, (float) h),
                                 state, options);
        }

        juce::FileOutputStream os (juce::File::getCurrentWorkingDirectory().getChildFile (outPath));

        if (!os.openedOk())
            return 1;

        os.setPosition (0);
        os.truncate();
        juce::PNGImageFormat png;
        png.writeImageToStream (image, os);
        std::printf ("wrote %s\n", outPath.toRawUTF8());
        return 0;
    }

    /** Backlit GR face (span 20) next to the reference: needle near 0 and near 8 dB. */
    int runCompareBacklit (const juce::String& refPath, const juce::String& outPath)
    {
        auto ref = juce::ImageFileFormat::loadFrom (juce::File::getCurrentWorkingDirectory().getChildFile (refPath));

        if (!ref.isValid())
        {
            std::printf ("cannot load %s\n", refPath.toRawUTF8());
            return 2;
        }

        const int scale = 2;
        const int w = ref.getWidth() * scale;
        const int h = ref.getHeight() * scale;
        juce::Image image (juce::Image::ARGB, w * 2 + 30, h * 2 + 30, true, juce::SoftwareImageType());

        {
            juce::Graphics g (image);
            g.fillAll (juce::Colour (0xff242424));
            g.drawImage (ref, 10, 10, w, h, 0, 0, ref.getWidth(), ref.getHeight());

            namforge::MeterOptions options;
            options.style = namforge::MeterStyle::Vintage;
            options.face = namforge::MeterFace::Backlit;
            options.mode = namforge::MeterMode::GainReduction;
            options.rangeMinDb = 0.0f;
            options.rangeMaxDb = 20.0f;

            namforge::MeterState state;
            state.value = 0.5f / 20.0f;
            namforge::drawMeter (g, juce::Rectangle<float> (20.0f + (float) w, 10.0f, (float) w, (float) h),
                                 state, options);

            state.value = 8.0f / 20.0f;
            namforge::drawMeter (g, juce::Rectangle<float> (10.0f, 20.0f + (float) h, (float) w, (float) h),
                                 state, options);

            options.reverse = true;
            namforge::drawMeter (g, juce::Rectangle<float> (20.0f + (float) w, 20.0f + (float) h, (float) w, (float) h),
                                 state, options);
        }

        juce::FileOutputStream os (juce::File::getCurrentWorkingDirectory().getChildFile (outPath));

        if (!os.openedOk())
            return 1;

        os.setPosition (0);
        os.truncate();
        juce::PNGImageFormat png;
        png.writeImageToStream (image, os);
        std::printf ("wrote %s\n", outPath.toRawUTF8());
        return 0;
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    crucibleFont::install();

    if (argc > 1 && juce::String (argv[1]) == "--ballistics")
        return runBallistics();

    if (argc > 1 && juce::String (argv[1]) == "--led3d-measure")
        return runLedMeasure();

    if (argc > 2 && juce::String (argv[1]) == "--led3d-review")
        return runLedReview (argv[2]);

    if (argc > 1 && juce::String (argv[1]) == "--flat")
    {
        gForceFlat = true;
        --argc;
        ++argv;
        argv[0] = (char*) "";
    }

    if (argc > 3 && juce::String (argv[1]) == "--diff")
    {
        auto arg = [argc, argv] (int i, int fallback) { return argc > i ? juce::String (argv[i]).getIntValue() : fallback; };
        return runDiff (argv[2], argv[3], arg (4, 100000), arg (5, 0), arg (6, 0), arg (7, 1000000));
    }

    if (argc > 3 && juce::String (argv[1]) == "--compare-backlit")
        return runCompareBacklit (argv[2], argv[3]);

    if (argc > 3 && juce::String (argv[1]) == "--compare")
        return runCompare (argv[2], argv[3]);

    const int rows = 5;
    const int cols = 4;
    const int sheetWidth = kMargin * 2 + kRowLabelWidth + cols * (kCellWidth + kCellGap) - kCellGap;
    const int sheetHeight = kLegacySheetHeight + 26 + 6 * (kVintageCellHeight + kCellGap) + 32 + kLedBlockHeight;

    // SoftwareImageType: a console app has no window, and the native image type
    // is a GPU surface that cannot be read back here.
    juce::Image image (juce::Image::ARGB, sheetWidth, sheetHeight, true,
                       juce::SoftwareImageType());

    renderSheet (image);

    const juce::String outName = argc > 1 ? juce::String (argv[1])
                                          : juce::String ("meter-styles.png");
    const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (outName);

    juce::FileOutputStream os (out);
    if (! os.openedOk())
    {
        std::printf ("cannot write %s\n", out.getFullPathName().toRawUTF8());
        return 1;
    }

    // FileOutputStream appends to an existing file: start from an empty one.
    os.setPosition (0);
    os.truncate();

    juce::PNGImageFormat png;
    png.writeImageToStream (image, os);
    std::printf ("wrote %s (%dx%d)\n", out.getFullPathName().toRawUTF8(),
                 image.getWidth(), image.getHeight());

    return 0;
}

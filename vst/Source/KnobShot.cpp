// Renders the Nam Forge knob collection at large size, without a DAW.
// Usage: NamForgeKnobShot.exe [output.png] [model] [topdown] [finish] [metal]
//                              [comma-separated positions, e.g. 0.12,0.27,0.41]
//                              [disabled]
// A 7th argument of `disabled` (or `1`) renders the knobs with the slider
// disabled, to check the dimmed look.
// The positions default to 0, 0.5 and 1. Use non-45-degree positions to check
// that the fixed light does not rotate with the body.

#include "Knobs/Knobs.h"
#include "CrucibleFont.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <cstdio>
#include <memory>
#include <vector>

namespace
{
    void paintBackground (juce::Graphics& g, juce::Rectangle<int> area, bool dark)
    {
        if (dark)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff333333),
                                                     0.0f, 0.0f,
                                                     juce::Colour (0xff141414),
                                                     0.0f, (float) area.getBottom(),
                                                     false));
        }
        else
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffcfcfa),
                                                     0.0f, 0.0f,
                                                     juce::Colour (0xffe6e4df),
                                                     0.0f, (float) area.getBottom(),
                                                     false));
        }

        g.fillRect (area);
    }

    /** Mirrors HISE's namforge::RotatingLookAndFeel: rotate the finished drawing
        by the distance from the rotary midpoint, tell the model about that
        rotation, and draw it at 0.5. Used by the `rot:` prefix so the lighting
        can be checked the way the designer draws it.
    */
    class RotatingWrap : public juce::LookAndFeel_V4
    {
    public:
        explicit RotatingWrap (std::unique_ptr<juce::LookAndFeel> inner_)
            : inner (std::move (inner_)),
              raw (dynamic_cast<KnobLookAndFeel*> (inner.get()))
        {
        }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float rotaryStartAngle,
                               float rotaryEndAngle, juce::Slider& slider) override
        {
            // Same rule as HISE's RotatingLookAndFeel: a model with fixed
            // parts draws its own rotation from the real value.
            if (raw != nullptr && raw->handlesOwnRotation())
            {
                raw->setLightPreRotation (0.0f);
                inner->drawRotarySlider (g, x, y, width, height, sliderPos,
                                         rotaryStartAngle, rotaryEndAngle, slider);
                return;
            }

            const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
            const float mid = (rotaryStartAngle + rotaryEndAngle) * 0.5f;
            const float angle = rotaryStartAngle
                              + sliderPos * (rotaryEndAngle - rotaryStartAngle);

            juce::Graphics::ScopedSaveState state (g);
            g.addTransform (juce::AffineTransform::rotation (angle - mid,
                                                             bounds.getCentreX(),
                                                             bounds.getCentreY()));

            if (raw != nullptr)
                raw->setLightPreRotation (angle - mid);

            inner->drawRotarySlider (g, x, y, width, height, 0.5f,
                                     rotaryStartAngle, rotaryEndAngle, slider);
        }

    private:
        std::unique_ptr<juce::LookAndFeel> inner;
        KnobLookAndFeel* raw = nullptr;
    };

    void renderKnob (juce::Graphics& g,
                     juce::Rectangle<int> area,
                     float value,
                     juce::LookAndFeel& laf,
                     bool dark,
                     bool disabled)
    {
        g.saveState();
        g.reduceClipRegion (area);
        paintBackground (g, area, dark);

        juce::Slider slider;
        slider.setLookAndFeel (&laf);
        slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                    juce::MathConstants<float>::pi * 2.8f,
                                    true);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRange (0.0, 1.0);
        slider.setValue (value, juce::dontSendNotification);
        slider.setEnabled (! disabled);
        slider.setBounds (0, 0, area.getWidth(), area.getHeight());

        g.saveState();
        g.addTransform (juce::AffineTransform::translation ((float) area.getX(),
                                                            (float) area.getY()));
        slider.paintEntireComponent (g, true);
        g.restoreState();

        g.restoreState();
    }
}


// Renders through the namforge::createLookAndFeel factory, the same one HISE uses (see EngineKnobBridge.cpp).
juce::LookAndFeel* createEngineKnobLookAndFeel (const juce::String& model,
                                               const juce::String& finish,
                                               const juce::String& metal);
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    crucibleFont::install();

    const int knobSize = 560;
    const int gap      = 24;
    const int margin   = 28;

    // Positions to render. A list may be supplied as the last argument so the
    // fixed light can be checked at angles that are not multiples of 45 degrees.
    std::vector<float> values { 0.0f, 0.5f, 1.0f };

    if (argc > 6)
    {
        values.clear();

        for (const auto& token : juce::StringArray::fromTokens (argv[6], ",", ""))
        {
            const float v = token.getFloatValue();

            if (v >= 0.0f && v <= 1.0f)
                values.push_back (v);
        }

        if (values.empty())
            values = { 0.0f, 0.5f, 1.0f };
    }

    const int cells = (int) values.size();

    const bool disabled = argc > 7
                       && (juce::String (argv[7]).equalsIgnoreCase ("disabled")
                           || juce::String (argv[7]) == "1");

    juce::Image image (juce::Image::ARGB,
                       knobSize * cells + gap * (cells - 1) + margin * 2,
                       knobSize + margin * 2, true);

    {
        juce::Graphics g (image);
        g.fillAll (juce::Colour (0xff252525));

        juce::String model = argc > 2 ? juce::String (argv[2]).toLowerCase()
                                      : juce::String ("japan-skirted");
        juce::String mode  = argc > 3 ? juce::String (argv[3]).toLowerCase()
                                      : juce::String();

        // A `rot:` prefix draws the knob the way HISE does: the whole finished
        // drawing is rotated by the distance from the midpoint and the model is
        // told about that rotation so its light can stay on the panel.
        const bool rotating = model.startsWith ("rot:");
        const bool engineCopy = model.startsWith ("eng:");

        if (engineCopy)
            model = model.fromFirstOccurrenceOf (":", false, false);

        if (rotating)
            model = model.fromFirstOccurrenceOf (":", false, false);

        // The third argument used to select topdown/perspective. The Japan
        // models are axial only now, so it is accepted and ignored.
        if (model == "topdown" || model == "perspective")
        {
            mode = model;
            model = "japan-skirted";
        }

        if (mode == "perspective")
            std::printf ("perspective was removed; rendering the axial view\n");

        const bool isLancashire = (model == "lancashire" || model == "neve-basic" || model == "neve");
        const bool isMarconi   = (model == "marconi" || model == "neve-marconi");
        const bool isChicken   = (model == "chicken-head" || model == "chickenhead");
        const bool isChickenSkirted = (model == "chicken-head-skirted" || model == "chickenhead-skirted");
        const bool isOblong    = (model == "oblong" || model == "davies");
        const bool isNumbered    = (model == "numbered" || model == "fender");
        const bool isMilton  = (model == "milton" || model == "marshall");
        const bool isDomed = (model == "domed" || model == "rectifier");
        const bool isOxford       = (model == "oxford" || model == "ssl" || model == "ssl-4000");
        const bool isOxfordCren   = (model == "oxford-crenellated" || model == "ssl-crenulated" || model == "ssl-crenellated"
                                  || model == "ssl-cren");
        const bool isAmerican       = (model == "american" || model == "api" || model == "api-500");
    const bool isSpaceship = (model == "spaceship");
        const bool isVaporwave = (model == "vaporwave");
        const bool isBeacon    = (model == "beacon");
        const bool isCoin      = (model == "coin");
        const bool isModernist = (model == "modernist");
        const bool isLocket    = (model == "locket");
        const bool isDimple    = (model == "dimple");
        const bool isSepto     = (model == "septo" || model == "septo-skirted");
        const bool isChunky    = (model == "chunky");
        const bool isSeventysix = (model == "seventysix" || model == "seventysix-skirted");
        const bool isEncoder    = (model == "encoder");

        const juce::String finishName = argc > 4 ? juce::String (argv[4])
                                                 : juce::String();
        const juce::String metalName  = argc > 5 ? juce::String (argv[5])
                                                 : juce::String();

        bool foundFinish = false;
        const auto finish = getKnobFinishByName (finishName, foundFinish);

        bool foundMetal = false;
        const auto metal = getKnobMetalFinishByName (metalName, foundMetal);

        std::unique_ptr<juce::LookAndFeel> laf;

        auto applyFinish = [&] (auto& knob)
        {
            if (finishName.isEmpty())
                return;

            if (foundFinish)
                knob.setPlasticFinish (finish);
            else if (finishName.startsWith ("#") && finishName.length() == 7)
                knob.setPlasticColour (juce::Colour::fromString (finishName));
            else
                std::printf ("unknown finish '%s', using default\n",
                             finishName.toRawUTF8());
        };

        if (isMarconi)
        {
            auto marconi = std::make_unique<MarconiLookAndFeel>();
            applyFinish (*marconi);
            laf = std::move (marconi);
        }
        else if (isLancashire)
        {
            auto knob = std::make_unique<LancashireLookAndFeel>();
            applyFinish (*knob);
            laf = std::move (knob);
        }
        else if (isChickenSkirted)
        {
            auto knob = std::make_unique<ChickenHeadSkirtedLookAndFeel>();
            applyFinish (*knob);
            laf = std::move (knob);
        }
        else if (isChicken)
        {
            auto knob = std::make_unique<ChickenHeadLookAndFeel>();
            applyFinish (*knob);
            laf = std::move (knob);
        }
        else if (isOblong)
        {
            auto knob = std::make_unique<OblongLookAndFeel>();
            applyFinish (*knob);
            laf = std::move (knob);
        }
        else if (isNumbered)
        {
            auto knob = std::make_unique<NumberedLookAndFeel>();
            applyFinish (*knob);
            laf = std::move (knob);
        }
        else if (isMilton)
        {
            auto knob = std::make_unique<MiltonLookAndFeel>();
            applyFinish (*knob);
            if (metalName.isNotEmpty() && foundMetal)
                knob->setMetalFinish (metal);
            laf = std::move (knob);
        }
        else if (isDomed)
        {
            auto knob = std::make_unique<DomedLookAndFeel>();

            if (metalName.isNotEmpty())
            {
                if (foundMetal)
                    knob->setMetalFinish (metal);
                else
                    std::printf ("unknown metal '%s', using aluminium\n",
                                 metalName.toRawUTF8());
            }

            if (finishName.isNotEmpty())
                std::printf ("domed uses metal finishes; ignoring plastic finish '%s'\n",
                             finishName.toRawUTF8());

            laf = std::move (knob);
        }
        else if (isOxfordCren)
        {
            auto knob = std::make_unique<OxfordCrenellatedLookAndFeel>();
            applyFinish (*knob);
            laf = std::move (knob);
        }
        else if (isOxford)
        {
            auto knob = std::make_unique<OxfordLookAndFeel>();
            applyFinish (*knob);
            laf = std::move (knob);
        }
        else if (isAmerican)
        {
            auto knob = std::make_unique<AmericanLookAndFeel>();
            applyFinish (*knob);

            if (metalName.isNotEmpty() && foundMetal)
                knob->setMetalFinish (metal);
            laf = std::move (knob);
        }
        else if (isSpaceship)
        {
            auto knob = std::make_unique<SpaceshipLookAndFeel>();
            applyFinish (*knob);

            if (metalName.isNotEmpty() && foundMetal)
                knob->setMetalFinish (metal);

            laf = std::move (knob);
        }
        else if (isVaporwave)
        {
            auto knob = std::make_unique<VaporwaveLookAndFeel>();
            applyFinish (*knob);
            laf = std::move (knob);
        }
        else if (isBeacon)
        {
            auto knob = std::make_unique<BeaconLookAndFeel>();
            applyFinish (*knob);
            laf = std::move (knob);
        }
        else if (isChunky)
        {
            auto knob = std::make_unique<ChunkyLookAndFeel>();
            applyFinish (*knob);
            laf = std::move (knob);
        }
        else if (isSepto)
        {
            std::unique_ptr<SeptoKnobLookAndFeel> knob;

            if (model == "septo")
                knob = std::make_unique<SeptoLookAndFeel>();
            else
                knob = std::make_unique<SeptoSkirtedLookAndFeel>();

            applyFinish (*knob);
            laf = std::move (knob);
        }
        else if (isEncoder)
        {
            auto knob = std::make_unique<EncoderLookAndFeel>();
            applyFinish (*knob);
            laf = std::move (knob);
        }
        else if (isSeventysix)
        {
            std::unique_ptr<SeventysixKnobLookAndFeel> knob;

            if (model == "seventysix")
                knob = std::make_unique<SeventysixLookAndFeel>();
            else
                knob = std::make_unique<SeventysixSkirtedLookAndFeel>();

            applyFinish (*knob);

            if (metalName.isNotEmpty() && foundMetal)
                knob->setMetalFinish (metal);

            laf = std::move (knob);
        }
        else if (isDimple)
        {
            auto knob = std::make_unique<DimpleLookAndFeel>();

            if (metalName.isNotEmpty() && foundMetal)
                knob->setMetalFinish (metal);

            laf = std::move (knob);
        }
        else if (isLocket)
        {
            auto knob = std::make_unique<LocketLookAndFeel>();
            applyFinish (*knob);
            laf = std::move (knob);
        }
        else if (isModernist)
        {
            auto knob = std::make_unique<ModernistLookAndFeel>();
            applyFinish (*knob);
            laf = std::move (knob);
        }
        else if (isCoin)
        {
            auto knob = std::make_unique<CoinLookAndFeel>();

            if (metalName.isNotEmpty() && foundMetal)
                knob->setMetalFinish (metal);

            laf = std::move (knob);
        }
        else
        {
            auto japan = makeJapanLookAndFeel ((model == "boss" || model == "japan")
                                                 ? JapanModel::japan
                                                 : JapanModel::japanSkirted);

            if (finishName.isNotEmpty())
            {
                if (foundFinish)
                    japan->setPlasticFinish (finish);
                else if (finishName.startsWith ("#") && finishName.length() == 7)
                    japan->setPlasticColour (juce::Colour::fromString (finishName));
                else
                    std::printf ("unknown finish '%s', using black\n",
                                 finishName.toRawUTF8());
            }

            if (metalName.isNotEmpty())
            {
                if (foundMetal)
                    japan->setMetalFinish (metal);
                else
                    std::printf ("unknown metal '%s', using aluminium\n",
                                 metalName.toRawUTF8());
            }

            laf = std::move (japan);
        }

        // Plastic grain trial: NAMFORGE_PLASTIC_TEXTURE=0..1 (direct renders).
        {
            const auto tex = juce::SystemStats::getEnvironmentVariable ("NAMFORGE_PLASTIC_TEXTURE", {});

            if (tex.isNotEmpty())
                if (auto* k = dynamic_cast<KnobLookAndFeel*> (laf.get()))
                    k->setPlasticTexture (tex.getFloatValue());
        }

        if (engineCopy)
            laf.reset (createEngineKnobLookAndFeel (model, finishName, metalName));

        if (rotating && laf != nullptr)
            laf = std::make_unique<RotatingWrap> (std::move (laf));

        for (int i = 0; i < cells; ++i)
        {
            const juce::Rectangle<int> cell (margin + i * (knobSize + gap), margin,
                                             knobSize, knobSize);
            renderKnob (g, cell, values[(size_t) i], *laf, i % 2 == 1, disabled);
        }
    }

    const juce::String outName = argc > 1 ? juce::String (argv[1])
                                          : juce::String ("knob-preview.png");
    const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (outName);

    // FileOutputStream appends to an existing file; delete it first so a
    // re-render never leaves the old image at the start of the file.
    out.deleteFile();

    juce::FileOutputStream os (out);
    if (! os.openedOk())
    {
        std::printf ("cannot write %s\n", out.getFullPathName().toRawUTF8());
        return 1;
    }

    juce::PNGImageFormat png;
    png.writeImageToStream (image, os);
    std::printf ("wrote %s (%dx%d)\n", out.getFullPathName().toRawUTF8(),
                 image.getWidth(), image.getHeight());
    return 0;
}

#include "PluginEditor.h"
#include "CrucibleSkin.h"
#include "PluginProcessor.h"

namespace
{
    // title 44 + 8 + input row 100 + 8 + band 44 + 8 + panels 3 x 116 + 2 x 8 + status strip 18
    // + band 44 + 8 + output row 100 + 8 + footer 44
    constexpr int kWindowHeight = 798;
}

NamForgeKrakenDemoAudioProcessorEditor::NamForgeKrakenDemoAudioProcessorEditor (
    NamForgeKrakenDemoAudioProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p)
{
    // Japan, non-skirted and axial for a flat rack/plugin panel. The skirted
    // model is JapanSkirtedLookAndFeel; call
    // knobLaf.setPlasticFinish (KnobFinish::modernBlue) to recolour the plastic.
    // Crucible Display as the default sans typeface, with the wizard skin's buttons and screens. The knob
    // look and feel is set on the sliders only (configureKnob), so buttons and labels inherit the skin.
    crucibleSkin::install();

    configureKnob (inputSlider,      inputLabel,      "INPUT");
    configureKnob (outputSlider,     outputLabel,     "OUTPUT");
    configureKnob (krakenGainSlider, krakenGainLabel, "GAIN");
    configureKnob (stageSlider,      stageLabel,      "STAGE");
    configureKnob (resSlider,        resLabel,        "RESONANCE");
    configureKnob (presSlider,       presLabel,       "PRESENCE");

    static const char* const eqNames[FiveBandEq::kNumBands] = {
        "BASS", "LOW MID", "MID", "HIGH MID", "TREBLE" };

    for (int b = 0; b < FiveBandEq::kNumBands; ++b)
        configureKnob (eqSlider[b], eqLabel[b], eqNames[b]);

    addAndMakeVisible (monoButton);
    addAndMakeVisible (oversamplingButton);
    addAndMakeVisible (bypassButton);

    krakenQualityButton.setClickingTogglesState (true);
    peaveyQualityButton.setClickingTogglesState (true);
    addAndMakeVisible (krakenQualityButton);
    addAndMakeVisible (peaveyQualityButton);

    addAndMakeVisible (inputMeter);
    addAndMakeVisible (outputMeter);

    statusLabel.setJustificationType (juce::Justification::centredRight);
    statusLabel.setColour (juce::Label::textColourId, crucibleSkin::accent);
    addAndMakeVisible (statusLabel);

    auto& state = proc.apvts;

    inputAtt      = std::make_unique<SliderAtt> (state, "input",           inputSlider);
    outputAtt     = std::make_unique<SliderAtt> (state, "output",          outputSlider);
    krakenGainAtt = std::make_unique<SliderAtt> (state, "krakenGain",      krakenGainSlider);
    stageAtt      = std::make_unique<SliderAtt> (state, "stageLevel",      stageSlider);
    resAtt        = std::make_unique<SliderAtt> (state, "peaveyResonance", resSlider);
    presAtt       = std::make_unique<SliderAtt> (state, "peaveyPresence",  presSlider);

    static const char* const eqIds[FiveBandEq::kNumBands] = {
        "eqBass", "eqLowMid", "eqMid", "eqHighMid", "eqTreble" };

    for (int b = 0; b < FiveBandEq::kNumBands; ++b)
        eqAtt[b] = std::make_unique<SliderAtt> (state, eqIds[b], eqSlider[b]);

    monoAtt          = std::make_unique<ButtonAtt> (state, "mono",           monoButton);
    oversamplingAtt  = std::make_unique<ButtonAtt> (state, "oversampling2x",  oversamplingButton);
    bypassAtt        = std::make_unique<ButtonAtt> (state, "bypass",         bypassButton);
    krakenQualityAtt = std::make_unique<ButtonAtt> (state, "krakenQuality", krakenQualityButton);
    peaveyQualityAtt = std::make_unique<ButtonAtt> (state, "peaveyQuality", peaveyQualityButton);

    // The 560-wide control rows sit between the wood rails; the height is the title bar, the input row, a wooden
    // band, three 116 px panels with the status strip, a second band, the output row and the footer bar.
    setSize (560 + 2 * crucibleSkin::frameSide, kWindowHeight);
    startTimerHz (10);
}

NamForgeKrakenDemoAudioProcessorEditor::~NamForgeKrakenDemoAudioProcessorEditor()
{
    for (auto* c : getChildren())
        if (auto* s = dynamic_cast<juce::Slider*> (c))
            s->setLookAndFeel (nullptr);
}

void NamForgeKrakenDemoAudioProcessorEditor::configureKnob (juce::Slider& slider,
                                                            juce::Label& label,
                                                            const juce::String& text)
{
    slider.setLookAndFeel (&knobLaf);
    slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    // 7:30 to 4:30, matching the physical knob's dot travel.
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                juce::MathConstants<float>::pi * 2.8f,
                                true);
    // No value readout: keeps the horizontal budget for the meters.
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setName (text + " knob");
    addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, crucibleSkin::labelText);
    label.setFont (juce::Font (juce::FontOptions (10.0f)));
    addAndMakeVisible (label);
}

void NamForgeKrakenDemoAudioProcessorEditor::timerCallback()
{
    const bool bypassed = proc.apvts.getRawParameterValue ("bypass")->load() > 0.5f;

    inputMeter.setActive (! bypassed);
    outputMeter.setActive (! bypassed);

    // Show the engine actually heard. "ECO (CPU)": Standard is requested but this CPU cannot carry it.
    auto qualityText = [] (bool requestedStd, int heard, bool locked) -> juce::String
    {
        if (requestedStd && locked)
            return "ECO (CPU)";
        if (heard < 0)
            return requestedStd ? "STD" : "ECO";
        return heard > 0 ? "STD" : "ECO";
    };

    krakenQualityButton.setButtonText (qualityText (
        proc.apvts.getRawParameterValue ("krakenQuality")->load() > 0.5f,
        proc.krakenHeardQuality(), proc.krakenFullLocked()));
    peaveyQualityButton.setButtonText (qualityText (
        proc.apvts.getRawParameterValue ("peaveyQuality")->load() > 0.5f,
        proc.peaveyHeardQuality(), proc.peaveyFullLocked()));

    juce::String status;
    if (proc.isSampleRateUnsupported())
        status = "48, 96 or 192 kHz required - processing disabled";
    else if (proc.isEngineUnavailable())
        status = "Engine unavailable at this rate - processing disabled";

    statusLabel.setText (status, juce::dontSendNotification);
}

void NamForgeKrakenDemoAudioProcessorEditor::paint (juce::Graphics& g)
{
    crucibleSkin::drawBrushedMetal (g, getLocalBounds());

    auto drawPanel = [&g] (juce::Rectangle<int> r, const juce::String& title)
    {
        crucibleSkin::drawPanel (g, r, title);
    };

    drawPanel (krakenArea, "KRAKEN");
    drawPanel (eqArea, "EQ");
    drawPanel (peaveyArea, "PEAVEY");
}

void NamForgeKrakenDemoAudioProcessorEditor::paintOverChildren (juce::Graphics& g)
{
    crucibleSkin::drawFrame (g, getLocalBounds(), proc.getName().toUpperCase(), "COSMIC CRUCIBLE ENGINEERING",
                             { bandY[0], bandY[1] });
}

void NamForgeKrakenDemoAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (crucibleSkin::frameSide + 10, 0);
    area.removeFromTop (crucibleSkin::frameTitle + 8);
    area.removeFromBottom (crucibleSkin::frameFoot + 8);

    auto layoutKnob = [] (juce::Label& l, juce::Slider& s, juce::Rectangle<int> r)
    {
        l.setBounds (r.removeFromTop (13));
        const int d = juce::jmin (r.getWidth(), r.getHeight());
        s.setBounds (r.withSizeKeepingCentre (d, d));
    };

    // ---- top row: input knob | meter | mono
    {
        auto top = area.removeFromTop (100);

        layoutKnob (inputLabel, inputSlider, top.removeFromLeft (84));

        auto modeCol = top.removeFromRight (78);
        monoButton.setBounds (modeCol.removeFromTop (50).withSizeKeepingCentre (78, 26));
        oversamplingButton.setBounds (modeCol.withSizeKeepingCentre (78, 26));

        inputMeter.setBounds (top.reduced (10, 10));
    }

    area.removeFromTop (8);
    bandY[0] = area.getY();                           // wooden band below the input row
    area.removeFromTop (crucibleSkin::frameBand + 8);

    // ---- Kraken: Gain, quality
    krakenArea = area.removeFromTop (116);
    {
        auto inner = krakenArea.reduced (8);
        inner.removeFromTop (16);

        auto qualCol = inner.removeFromRight (66);
        krakenQualityButton.setBounds (qualCol.withSizeKeepingCentre (62, 26));

        layoutKnob (krakenGainLabel, krakenGainSlider, inner.removeFromLeft (84));
    }

    area.removeFromTop (8);

    // ---- EQ insert: five bands, then the stage level at the end of the chain
    {
        auto eqRow = area.removeFromTop (116);

        auto stageCol = eqRow.removeFromRight (76);
        layoutKnob (stageLabel, stageSlider, stageCol);

        eqRow.removeFromRight (10);   // breathing room between panel and Stage
        eqArea = eqRow;

        auto inner = eqArea.reduced (8, 6);
        inner.removeFromTop (16);

        const int cell = inner.getWidth() / FiveBandEq::kNumBands;
        for (int b = 0; b < FiveBandEq::kNumBands; ++b)
            layoutKnob (eqLabel[b], eqSlider[b], inner.removeFromLeft (cell));
    }

    area.removeFromTop (8);

    // ---- Peavey: Resonance, Presence, quality
    peaveyArea = area.removeFromTop (116);
    {
        auto inner = peaveyArea.reduced (8);
        inner.removeFromTop (16);

        layoutKnob (resLabel,  resSlider,  inner.removeFromLeft (84));
        layoutKnob (presLabel, presSlider, inner.removeFromLeft (84));

        auto qualCol = inner.removeFromRight (66);
        peaveyQualityButton.setBounds (qualCol.withSizeKeepingCentre (62, 26));
    }

    statusLabel.setBounds (area.removeFromTop (18));   // status strip under the last panel; empty text draws nothing
    bandY[1] = area.getY();                           // wooden band above the output row
    area.removeFromTop (crucibleSkin::frameBand + 8);

    // ---- bottom row: output knob | meter | bypass
    {
        auto bottom = area.removeFromTop (100);

        layoutKnob (outputLabel, outputSlider, bottom.removeFromLeft (84));

        auto modeCol = bottom.removeFromRight (78);
        bypassButton.setBounds (modeCol.withSizeKeepingCentre (78, 26));

        outputMeter.setBounds (bottom.reduced (10, 10));
    }

}

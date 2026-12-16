#include "PluginEditor.h"
#include "CrucibleSkin.h"

namespace
{
    // title 44 + 8 + input row 100 + 8 + band 44 + 8 + panels 3 x 116 + 2 x 8 + status strip 18
    // + band 44 + 8 + output row 100 + 8 + footer 44
    constexpr int kWindowHeight = 798;
}

NamForgeTestPluginAudioProcessorEditor::NamForgeTestPluginAudioProcessorEditor (
    NamForgeTestPluginAudioProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p)
{
    // Japan, non-skirted. The skirted model is JapanSkirtedLookAndFeel; any
    // model in Knobs/Knobs.h can be swapped in here. Call
    // knobLaf.setPlasticFinish (KnobFinish::modernBlue) to recolour the plastic.
    // Crucible Display as the default sans typeface, with the wizard skin's buttons and screens. The knob
    // look and feel is set on the sliders only (configureKnob), so buttons and labels inherit the skin.
    crucibleSkin::install();

    configureKnob (inputSlider,      inputLabel,      "INPUT");
    configureKnob (outputSlider,     outputLabel,     "OUTPUT");
    configureKnob (stageDriveSlider[0], stageDriveLabel[0], "DRIVE");
    configureKnob (stageDriveSlider[1], stageDriveLabel[1], "DRIVE");
    configureKnob (stageLevelSlider, stageLevelLabel, "STAGE");

    static const char* const eqNames[FiveBandEq::kNumBands] = {
        "BASS", "LOW MID", "MID", "HIGH MID", "TREBLE" };

    for (int b = 0; b < FiveBandEq::kNumBands; ++b)
        configureKnob (eqSlider[b], eqLabel[b], eqNames[b]);

    addAndMakeVisible (monoButton);
    addAndMakeVisible (bypassButton);

    for (auto& b : stageQualityButton)
    {
        b.setButtonText ("STD");
        b.setClickingTogglesState (true);
        addAndMakeVisible (b);
    }

    addAndMakeVisible (inputMeter);
    addAndMakeVisible (outputMeter);

    statusLabel.setJustificationType (juce::Justification::centredRight);
    statusLabel.setColour (juce::Label::textColourId, crucibleSkin::accent);
    addAndMakeVisible (statusLabel);

    auto& state = proc.apvts;

    inputAtt      = std::make_unique<SliderAtt> (state, "input",      inputSlider);
    outputAtt     = std::make_unique<SliderAtt> (state, "output",     outputSlider);
    stageLevelAtt = std::make_unique<SliderAtt> (state, "stageLevel", stageLevelSlider);

    stageDriveAtt[0] = std::make_unique<SliderAtt> (state, "stage1Drive", stageDriveSlider[0]);
    stageDriveAtt[1] = std::make_unique<SliderAtt> (state, "stage2Drive", stageDriveSlider[1]);

    static const char* const eqIds[FiveBandEq::kNumBands] = {
        "eqBass", "eqLowMid", "eqMid", "eqHighMid", "eqTreble" };

    for (int b = 0; b < FiveBandEq::kNumBands; ++b)
        eqAtt[b] = std::make_unique<SliderAtt> (state, eqIds[b], eqSlider[b]);

    monoAtt         = std::make_unique<ButtonAtt> (state, "mono",          monoButton);
    bypassAtt       = std::make_unique<ButtonAtt> (state, "bypass",        bypassButton);
    stageQualityAtt[0] = std::make_unique<ButtonAtt> (state, "stage1Quality", stageQualityButton[0]);
    stageQualityAtt[1] = std::make_unique<ButtonAtt> (state, "stage2Quality", stageQualityButton[1]);

    // The 560-wide control rows sit between the wood rails; the height is the title bar, the input row, a wooden
    // band, three 116 px panels with the status strip, a second band, the output row and the footer bar.
    setSize (560 + 2 * crucibleSkin::frameSide, kWindowHeight);
    startTimerHz (10);
}

NamForgeTestPluginAudioProcessorEditor::~NamForgeTestPluginAudioProcessorEditor()
{
    for (auto* c : getChildren())
        if (auto* s = dynamic_cast<juce::Slider*> (c))
            s->setLookAndFeel (nullptr);
}

void NamForgeTestPluginAudioProcessorEditor::configureKnob (juce::Slider& slider,
                                                            juce::Label& label,
                                                            const juce::String& text)
{
    slider.setLookAndFeel (&knobLaf);
    slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                juce::MathConstants<float>::pi * 2.8f,
                                true);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setName (text + " knob");
    addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, crucibleSkin::labelText);
    label.setFont (juce::Font (juce::FontOptions (10.0f)));
    addAndMakeVisible (label);
}

void NamForgeTestPluginAudioProcessorEditor::timerCallback()
{
    const bool bypassed = proc.apvts.getRawParameterValue ("bypass")->load() > 0.5f;

    inputMeter.setActive (! bypassed);
    outputMeter.setActive (! bypassed);

    stageQualityButton[0].setButtonText (
        proc.apvts.getRawParameterValue ("stage1Quality")->load() > 0.5f ? "STD" : "ECO");
    stageQualityButton[1].setButtonText (
        proc.apvts.getRawParameterValue ("stage2Quality")->load() > 0.5f ? "STD" : "ECO");

    statusLabel.setText (proc.isSampleRateUnsupported()
                             ? "48 kHz required - processing disabled"
                             : juce::String(),
                         juce::dontSendNotification);
}

void NamForgeTestPluginAudioProcessorEditor::paint (juce::Graphics& g)
{
    crucibleSkin::drawBrushedMetal (g, getLocalBounds());

    auto drawPanel = [&g] (juce::Rectangle<int> r, const juce::String& title)
    {
        crucibleSkin::drawPanel (g, r, title);
    };

    drawPanel (stageArea[0], "STAGE 1");
    drawPanel (eqArea, "EQ");
    drawPanel (stageArea[1], "STAGE 2");
}

void NamForgeTestPluginAudioProcessorEditor::paintOverChildren (juce::Graphics& g)
{
    crucibleSkin::drawFrame (g, getLocalBounds(), proc.getName().toUpperCase(), "COSMIC CRUCIBLE ENGINEERING",
                             { bandY[0], bandY[1] });
}

void NamForgeTestPluginAudioProcessorEditor::resized()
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
        monoButton.setBounds (modeCol.withSizeKeepingCentre (78, 26));

        inputMeter.setBounds (top.reduced (10, 10));
    }

    area.removeFromTop (8);
    bandY[0] = area.getY();                           // wooden band below the input row
    area.removeFromTop (crucibleSkin::frameBand + 8);

    // ---- stage 1: drive, quality
    stageArea[0] = area.removeFromTop (116);
    {
        auto inner = stageArea[0].reduced (8);
        inner.removeFromTop (16);

        auto qualCol = inner.removeFromRight (66);
        stageQualityButton[0].setBounds (qualCol.withSizeKeepingCentre (62, 26));

        layoutKnob (stageDriveLabel[0], stageDriveSlider[0], inner.removeFromLeft (84));
    }

    area.removeFromTop (8);

    // ---- EQ insert: five bands, then the stage level at the end of the chain
    {
        auto eqRow = area.removeFromTop (116);

        auto stageCol = eqRow.removeFromRight (76);
        layoutKnob (stageLevelLabel, stageLevelSlider, stageCol);

        eqRow.removeFromRight (10);   // breathing room between panel and Stage
        eqArea = eqRow;

        auto inner = eqArea.reduced (8, 6);
        inner.removeFromTop (16);

        const int cell = inner.getWidth() / FiveBandEq::kNumBands;
        for (int b = 0; b < FiveBandEq::kNumBands; ++b)
            layoutKnob (eqLabel[b], eqSlider[b], inner.removeFromLeft (cell));
    }

    area.removeFromTop (8);

    // ---- stage 2: drive, quality
    stageArea[1] = area.removeFromTop (116);
    {
        auto inner = stageArea[1].reduced (8);
        inner.removeFromTop (16);

        layoutKnob (stageDriveLabel[1], stageDriveSlider[1], inner.removeFromLeft (84));

        auto qualCol = inner.removeFromRight (66);
        stageQualityButton[1].setBounds (qualCol.withSizeKeepingCentre (62, 26));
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

/*  ===========================================================================

    NamForgeKnobPreview: a live, draggable preview of the knob collection.

    Draws through the namforge::createLookAndFeel factory of the knob library
    (Source/Knobs, generated from cce-shell/modules/nf_widgets, the same code
    HISE uses), wrapper included, so a knob moves and lights exactly as it will
    in the HISE designer. The model, finish and metal
    lists come from the same factory, so they always match the designer's
    knobModel / knobFinish / knobMetal choices.

    Drag a knob (or use the mouse wheel); double-click resets it to the middle.
    One large knob and three small ones share one value.

    ===========================================================================
*/

#include <juce_gui_basics/juce_gui_basics.h>

#include "Knobs/NamForgeKnobs.h"

namespace
{
    const juce::Colour lightPanel { 0xfff3f2ee };
    const juce::Colour darkPanel  { 0xff262626 };

    class PreviewComponent : public juce::Component
    {
    public:
        PreviewComponent()
        {
            addRow (modelBox,  modelLabel,  "Model",  namforge::getModelNames());
            addRow (finishBox, finishLabel, "Finish", namforge::getFinishNames());
            addRow (metalBox,  metalLabel,  "Metal",  namforge::getMetalNames());
            addRow (sizeBox,   sizeLabel,   "Fader size", namforge::getFaderSizeNames());

            modelBox.setText ("Encoder", juce::dontSendNotification);

            for (auto* b : { &enabledToggle, &darkToggle, &ticksToggle })
            {
                addAndMakeVisible (*b);
                b->onClick = [this] { refresh(); };
            }

            enabledToggle.setButtonText ("Enabled");
            enabledToggle.setToggleState (true, juce::dontSendNotification);
            darkToggle.setButtonText ("Dark panel");
            ticksToggle.setButtonText ("Fader ticks");
            ticksToggle.setToggleState (true, juce::dontSendNotification);

            textureLabel.setText ("Plastic texture", juce::dontSendNotification);
            addAndMakeVisible (textureLabel);
            texture.setSliderStyle (juce::Slider::LinearHorizontal);
            texture.setTextBoxStyle (juce::Slider::TextBoxRight, false, 44, 20);
            texture.setRange (0.0, 1.0, 0.05);
            texture.setValue (KnobLookAndFeel::defaultPlasticTexture, juce::dontSendNotification);
            texture.onValueChange = [this] { refresh(); };
            addAndMakeVisible (texture);

            valueLabel.setJustificationType (juce::Justification::centredLeft);
            addAndMakeVisible (valueLabel);

            hint.setText ("Drag or scroll a control. Double-click resets to the middle.",
                          juce::dontSendNotification);
            hint.setJustificationType (juce::Justification::centredLeft);
            addAndMakeVisible (hint);

            for (auto* s : allKnobs())
            {
                s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
                s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
                s->setRange (0.0, 1.0, 0.0);
                s->setDoubleClickReturnValue (true, 0.5);
                s->setValue (0.5, juce::dontSendNotification);
                s->onValueChange = [this, s] { syncFrom (*s); };
                addAndMakeVisible (*s);
            }

            setSize (760, 560);
            refresh();
        }

        ~PreviewComponent() override
        {
            for (auto* s : allKnobs())
                s->setLookAndFeel (nullptr);
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (juce::Colour (0xff1b1b1b));

            const auto panel = darkToggle.getToggleState() ? darkPanel : lightPanel;
            g.setColour (panel);
            g.fillRoundedRectangle (stage.toFloat(), 6.0f);
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced (14);

            auto controls = area.removeFromRight (220);
            area.removeFromRight (14);
            stage = area;

            auto row = [&controls] (int h)
            {
                auto r = controls.removeFromTop (h);
                controls.removeFromTop (8);
                return r;
            };

            for (auto* pair : { &modelRow, &finishRow, &metalRow, &sizeRow })
            {
                auto r = row (48);
                pair->first->setBounds (r.removeFromTop (20));
                pair->second->setBounds (r);
            }

            enabledToggle.setBounds (row (26));
            darkToggle.setBounds (row (26));
            ticksToggle.setBounds (row (26));
            {
                auto r = row (46);
                textureLabel.setBounds (r.removeFromTop (20));
                texture.setBounds (r);
            }
            valueLabel.setBounds (row (24));
            hint.setBounds (controls.removeFromBottom (60));

            auto inner = stage.reduced (16);

            if (linear)
            {
                // Faders: a tall vertical one, a long horizontal one, and a
                // small vertical and horizontal pair.
                big.setBounds (inner.removeFromLeft (juce::jmin (150, inner.getWidth() / 3)));
                inner.removeFromLeft (20);
                small[0].setBounds (inner.removeFromTop (80).withSizeKeepingCentre (juce::jmin (inner.getWidth(), 340), 80));
                inner.removeFromTop (20);
                small[1].setBounds (inner.removeFromLeft (60).withSizeKeepingCentre (60, juce::jmin (inner.getHeight(), 220)));
                inner.removeFromLeft (20);
                small[2].setBounds (inner.withSizeKeepingCentre (juce::jmin (inner.getWidth(), 200), 44));
                return;
            }

            auto smallRow = inner.removeFromBottom (110);
            big.setBounds (inner.withSizeKeepingCentre (juce::jmin (inner.getWidth(), inner.getHeight()),
                                                        juce::jmin (inner.getWidth(), inner.getHeight())));

            const int sizes[] = { 48, 72, 100 };
            const int total = 48 + 72 + 100 + 2 * 40;
            int x = smallRow.getCentreX() - total / 2;

            for (int i = 0; i < 3; ++i)
            {
                small[i].setBounds (x, smallRow.getCentreY() - sizes[i] / 2, sizes[i], sizes[i]);
                x += sizes[i] + 40;
            }
        }

        /** Selects a model and value (used by --shot). */
        void showModel (const juce::String& model, double value)
        {
            selectModel (model);
            big.setValue (value, juce::dontSendNotification);
            refresh();
        }

        /** Fader ticks on / off (used by --shot --no-ticks). */
        void setTicks (bool on)
        {
            ticksToggle.setToggleState (on, juce::dontSendNotification);
            refresh();
        }

        /** Selects a model by name. An older "Slim ..." name selects the
            model without the prefix and sets Fader size to Slim, as HISE
            does. */
        void selectModel (juce::String model)
        {
            if (namforge::isLinearModel (model) && model.trim().startsWithIgnoreCase ("slim "))
            {
                model = model.trim().substring (5);
                sizeBox.setText ("Slim", juce::dontSendNotification);
            }

            modelBox.setText (model, juce::dontSendNotification);
            refresh();
        }

    private:
        using Row = std::pair<juce::Label*, juce::ComboBox*>;

        void addRow (juce::ComboBox& box, juce::Label& label, const juce::String& name,
                     const juce::StringArray& items)
        {
            label.setText (name, juce::dontSendNotification);
            addAndMakeVisible (label);

            box.addItemList (items, 1);
            box.setSelectedItemIndex (0, juce::dontSendNotification);
            box.onChange = [this] { refresh(); };
            addAndMakeVisible (box);
        }

        std::array<juce::Slider*, 4> allKnobs()
        {
            return { &big, &small[0], &small[1], &small[2] };
        }

        void syncFrom (juce::Slider& source)
        {
            for (auto* s : allKnobs())
                if (s != &source)
                    s->setValue (source.getValue(), juce::dontSendNotification);

            valueLabel.setText ("Value: " + juce::String (source.getValue(), 3),
                                juce::dontSendNotification);
        }

        void applyStyles()
        {
            using S = juce::Slider;
            const S::SliderStyle styles[] = { S::LinearVertical, S::LinearHorizontal, S::LinearVertical, S::LinearHorizontal };
            int i = 0;

            for (auto* s : allKnobs())
                s->setSliderStyle (linear ? styles[i++] : S::RotaryHorizontalVerticalDrag);
        }

        void refresh()
        {
            if (const bool nowLinear = namforge::isLinearModel (modelBox.getText()); nowLinear != linear)
            {
                linear = nowLinear;
                applyStyles();
                resized();
            }

            // Same as namforge::createLookAndFeel, with the plastic texture
            // set on the model before it is wrapped.
            std::unique_ptr<juce::LookAndFeel> next;

            if (auto raw = namforge::createRawLookAndFeel (modelBox.getText(),
                                                           finishBox.getText(),
                                                           metalBox.getText(),
                                                           { ticksToggle.getToggleState(),
                                                             sizeBox.getText() == "Slim" }))
            {
                raw->setPlasticTexture ((float) texture.getValue());
                next = std::make_unique<namforge::RotatingLookAndFeel> (std::move (raw));
            }

            for (auto* s : allKnobs())
            {
                s->setLookAndFeel (next.get());   // nullptr = HISE's "None"
                s->setEnabled (enabledToggle.getToggleState());
            }

            // Fader size and ticks only apply to the faders.
            sizeBox.setEnabled (linear);
            sizeLabel.setEnabled (linear);
            ticksToggle.setEnabled (linear);

            laf = std::move (next);
            syncFrom (big);
            repaint();
        }

        juce::Label modelLabel, finishLabel, metalLabel, sizeLabel, valueLabel, hint, textureLabel;
        juce::Slider texture;
        juce::ComboBox modelBox, finishBox, metalBox, sizeBox;
        Row modelRow  { &modelLabel,  &modelBox };
        Row finishRow { &finishLabel, &finishBox };
        Row metalRow  { &metalLabel,  &metalBox };
        Row sizeRow   { &sizeLabel,   &sizeBox };

        juce::ToggleButton enabledToggle, darkToggle, ticksToggle;
        juce::Slider big, small[3];
        juce::Rectangle<int> stage;
        bool linear = false;

        std::unique_ptr<juce::LookAndFeel> laf;
    };

    /** Contact sheet of one model in every plastic finish: for a linear model
        a row of vertical faders and a column of horizontal ones, for a knob a
        grid of knobs. Drawn through namforge::createLookAndFeel (HISE path). */
    juce::Image renderPalette (const juce::String& model, bool dark, double value)
    {
        // Metal models show the metal finishes, the rest the plastic ones.
        const bool metalModel = namforge::normalise (model).endsWith ("metal");
        auto finishes = metalModel ? namforge::getMetalNames() : namforge::getFinishNames();
        finishes.removeString ("Default");

        const bool linear = namforge::isLinearModel (model);
        const int n = finishes.size();
        const int label = 18, pad = 14;
        const int vw = 96, vh = 300;          // vertical fader cell
        const int hw = 330, hh = 70;          // horizontal fader cell
        const int kc = 150;                   // knob cell
        const int perRow = juce::jmin (7, n);

        const int rowsV = (n + perRow - 1) / perRow;
        const int width  = linear ? pad + perRow * (vw + pad) : pad + perRow * (kc + pad);
        const int heightV = linear ? rowsV * (vh + label + pad) : rowsV * (kc + label + pad);
        const int rowsH = (n + 1) / 2;
        const int height = pad + heightV + (linear ? rowsH * (hh + label + pad) : 0);

        juce::Image sheet (juce::Image::ARGB, juce::jmax (width, linear ? pad + juce::jmin (2, n) * (hw + pad) : 0), height, true);
        juce::Graphics g (sheet);
        g.fillAll (dark ? darkPanel : lightPanel);
        g.setFont (13.0f);

        auto drawOne = [&] (const juce::String& finish, juce::Slider::SliderStyle style,
                            juce::Rectangle<int> cell)
        {
            auto laf = metalModel ? namforge::createLookAndFeel (model, "Default", finish)
                                  : namforge::createLookAndFeel (model, finish, "Default");
            juce::Slider s;
            s.setSliderStyle (style);
            s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            s.setRange (0.0, 1.0, 0.0);
            s.setValue (value, juce::dontSendNotification);
            s.setLookAndFeel (laf.get());
            s.setBounds (cell.withZeroOrigin().withTrimmedTop (label));

            g.setColour (dark ? juce::Colours::white.withAlpha (0.8f) : juce::Colours::black.withAlpha (0.75f));
            g.drawText (finish, cell.removeFromTop (label), juce::Justification::centred, true);

            {
                juce::Graphics::ScopedSaveState state (g);
                g.setOrigin (cell.getPosition());
                g.reduceClipRegion (s.getLocalBounds());
                s.paintEntireComponent (g, false);
            }
            s.setLookAndFeel (nullptr);
        };

        for (int i = 0; i < n; ++i)
        {
            const int col = i % perRow, row = i / perRow;

            if (linear)
                drawOne (finishes[i], juce::Slider::LinearVertical,
                         { pad + col * (vw + pad), pad + row * (vh + label + pad), vw, vh + label });
            else
                drawOne (finishes[i], juce::Slider::RotaryHorizontalVerticalDrag,
                         { pad + col * (kc + pad), pad + row * (kc + label + pad), kc, kc + label });
        }

        if (linear)
            for (int i = 0; i < n; ++i)
                drawOne (finishes[i], juce::Slider::LinearHorizontal,
                         { pad + (i % 2) * (hw + pad), pad + heightV + (i / 2) * (hh + label + pad), hw, hh + label });

        return sheet;
    }

    void writePng (const juce::Image& image, const juce::String& path)
    {
        juce::File file (juce::File::getCurrentWorkingDirectory().getChildFile (path));
        file.deleteFile();

        if (auto out = file.createOutputStream())
        {
            juce::PNGImageFormat png;
            png.writeImageToStream (image, *out);
        }
    }

    class PreviewWindow : public juce::DocumentWindow
    {
    public:
        explicit PreviewWindow (const juce::String& startModel)
            : juce::DocumentWindow ("NAM Forge knob preview", juce::Colour (0xff1b1b1b),
                                    juce::DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);

            auto* content = new PreviewComponent();

            if (startModel.isNotEmpty())
                content->showModel (startModel, 0.5);

            setContentOwned (content, true);
            setResizable (true, true);
            setResizeLimits (560, 420, 2400, 1600);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }

        void closeButtonPressed() override
        {
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }
    };

    class PreviewApp : public juce::JUCEApplication
    {
    public:
        const juce::String getApplicationName() override    { return "NamForgeKnobPreview"; }
        const juce::String getApplicationVersion() override { return "1.0"; }

        void initialise (const juce::String& commandLine) override
        {
            // --shot <file.png> [model] [value] [--no-ticks]: render the window content to a
            // PNG and quit (a check that needs no screen capture).
            auto args = juce::StringArray::fromTokens (commandLine, true);
            args.trim();
            args.removeEmptyStrings();

            // --palette <file.png> <model> [light|dark] [value]: every plastic
            // finish of one model on one sheet.
            if (args.size() >= 3 && args[0] == "--palette")
            {
                writePng (renderPalette (args[2].unquoted(),
                                         args.size() >= 4 && args[3] == "dark",
                                         args.size() >= 5 ? args[4].getDoubleValue() : 0.7),
                          args[1].unquoted());
                quit();
                return;
            }

            if (args.size() >= 2 && args[0] == "--shot")
            {
                PreviewComponent preview;

                if (args.size() >= 3)
                    preview.showModel (args[2].unquoted(), args.size() >= 4 ? args[3].getDoubleValue() : 0.5);

                    if (args.contains ("--no-ticks"))
                        preview.setTicks (false);

                const auto image = preview.createComponentSnapshot (preview.getLocalBounds());
                juce::File file (juce::File::getCurrentWorkingDirectory().getChildFile (args[1].unquoted()));
                file.deleteFile();

                if (auto out = file.createOutputStream())
                {
                    juce::PNGImageFormat png;
                    png.writeImageToStream (image, *out);
                }

                quit();
                return;
            }

            // --model <name>: open on that model (a designer knobModel name).
            const int m = args.indexOf ("--model");
            window = std::make_unique<PreviewWindow> (m >= 0 && m + 1 < args.size() ? args[m + 1].unquoted()
                                                                                   : juce::String());
        }
        void shutdown() override                       { window = nullptr; }

    private:
        std::unique_ptr<PreviewWindow> window;
    };
}

START_JUCE_APPLICATION (PreviewApp)

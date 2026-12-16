#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "BinaryData.h"

// Makes Crucible Display the default sans-serif typeface for every juce::Font
// in this module, in two weights: Regular, and Bold for fonts that are bold
// (Font::boldened(), FontOptions::withStyle ("Bold")). JUCE resolves every Font
// through the default LookAndFeel's getTypefaceForFont, and a typeface loaded
// from memory gets no synthetic bold, so a small LookAndFeel_V4 subclass picks
// the face. Fonts with an explicit typeface name are left to JUCE. See
// docs/test-plugin-style-guide.md, Font section.
//
// Call from every editor constructor (message thread). Safe to call
// repeatedly: it installs the look and feel once and re-installs it only if
// the Desktop default has since been replaced or reset. Per-component look and
// feels (the knob LookAndFeels) are not replaced, but their text still resolves
// through this default, so it uses Crucible Display too. The look and feel is
// DeletedAtShutdown, so JUCE destroys it before the Desktop singleton that
// holds the default pointer, and it clears its own static pointer.
//
// CrucibleLookAndFeel is not final: CrucibleSkin.h derives the skinned look
// (bevel buttons, recessed screens) from it, and installs that one instead.
namespace crucibleFont
{
    class CrucibleLookAndFeel : public juce::LookAndFeel_V4,
                                private juce::DeletedAtShutdown
    {
    public:
        static CrucibleLookAndFeel*& instance() noexcept
        {
            static CrucibleLookAndFeel* p = nullptr;
            return p;
        }

        CrucibleLookAndFeel()
            : regular (juce::Typeface::createSystemTypefaceFor (
                  NamForgeFontData::CrucibleDisplay_ttf,
                  (size_t) NamForgeFontData::CrucibleDisplay_ttfSize)),
              bold (juce::Typeface::createSystemTypefaceFor (
                  NamForgeFontData::CrucibleDisplayBold_ttf,
                  (size_t) NamForgeFontData::CrucibleDisplayBold_ttfSize))
        {
            instance() = this;
        }

        ~CrucibleLookAndFeel() override
        {
            if (instance() == this)
                instance() = nullptr;
        }

        juce::Typeface::Ptr getTypefaceForFont (const juce::Font& font) override
        {
            if (font.getTypefaceName() == juce::Font::getDefaultSansSerifFontName())
            {
                if (font.isBold() && bold != nullptr)
                    return bold;

                if (regular != nullptr)
                    return regular;
            }

            return juce::LookAndFeel_V4::getTypefaceForFont (font);
        }

    protected:
        juce::Typeface::Ptr regular, bold;
    };

    inline void install()
    {
        // Touch the Desktop first so it is created (and so destroyed) after us.
        auto& current = juce::LookAndFeel::getDefaultLookAndFeel();

        auto*& laf = CrucibleLookAndFeel::instance();

        if (laf == nullptr)
            laf = new CrucibleLookAndFeel();   // owned by DeletedAtShutdown

        if (&current != laf)
        {
            juce::LookAndFeel::setDefaultLookAndFeel (laf);
            juce::Typeface::clearTypefaceCache();
        }
    }
}

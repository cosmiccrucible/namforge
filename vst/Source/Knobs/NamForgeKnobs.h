/*  ===========================================================================
*
*   Nam Forge knob look-and-feels for HISE script sliders.
*
*   This is a thin registry around the vector JUCE LookAndFeel models in
*   NamForgeKnobs/. The HISE ScriptSlider exposes the model, plastic finish and
*   metal finish as properties; SliderWrapper creates the matching LAF when the
*   property changes.
*
*   ===========================================================================
*/

#pragma once

#include "Knobs.h"

#include <memory>

namespace namforge
{
	/**
		Rotates the complete knob drawing by the distance from the rotary
		midpoint. The inner LAF draws the body and pointer at the midpoint, so
		body and pointer turn together like a real knob.

		The panel light must not turn with it. The inner LAF is told about the
		rotation it is about to be drawn under, so it can compensate and keep the
		highlight upper-left at every position.
	*/
	class RotatingLookAndFeel final : public juce::LookAndFeel_V4
	{
	public:
		explicit RotatingLookAndFeel (std::unique_ptr<KnobLookAndFeel> inner_)
			: inner (std::move (inner_))
		{
		}

		void drawRotarySlider (juce::Graphics& g,
			int x, int y, int width, int height,
			float sliderPos,
			float rotaryStartAngle, float rotaryEndAngle,
			juce::Slider& slider) override
		{
			if (inner == nullptr)
				return;

			// A model with fixed parts (Encoder's LED ring) draws its own
			// rotation from the real value.
			if (inner->handlesOwnRotation())
			{
				inner->setLightPreRotation (0.0f);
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

			// Midpoint drawing has the pointer at 12 o'clock and the body in
			// its reference orientation; the transform above moves both. The
			// light is compensated for the same transform so it stays fixed on
			// the panel instead of orbiting the knob.
			inner->setLightPreRotation (angle - mid);

			inner->drawRotarySlider (g, x, y, width, height, 0.5f,
				rotaryStartAngle, rotaryEndAngle, slider);
		}

		// Linear sliders are not rotated: the inner LAF draws them as they
		// are (the Fader model; other models fall back to LookAndFeel_V4).
		void drawLinearSlider (juce::Graphics& g,
			int x, int y, int width, int height,
			float sliderPos, float minSliderPos, float maxSliderPos,
			juce::Slider::SliderStyle style,
			juce::Slider& slider) override
		{
			if (inner == nullptr)
			{
				juce::LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos,
					minSliderPos, maxSliderPos, style, slider);
				return;
			}

			inner->setLightPreRotation (0.0f);
			inner->drawLinearSlider (g, x, y, width, height, sliderPos,
				minSliderPos, maxSliderPos, style, slider);
		}

		int getSliderThumbRadius (juce::Slider& slider) override
		{
			return inner != nullptr ? inner->getSliderThumbRadius (slider)
				: juce::LookAndFeel_V4::getSliderThumbRadius (slider);
		}

	private:
		std::unique_ptr<KnobLookAndFeel> inner;

		JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RotatingLookAndFeel)
	};

	inline juce::StringArray getModelNames()
	{
		return {
			"None",
			"American",
			"Beacon",
			"Bevel Fader",
			"Bevel Fader LED",
			"Bevel Fader Metal",
			"Chicken Head",
			"Chicken Head Skirted",
			"Chunky",
			"Classic Fader",
			"Classic Fader Metal",
			"Coin",
			"Crest Fader",
			"Crest Fader Metal",
			"Dimple",
			"Dimple Fader",
			"Dimple Fader LED",
			"Dimple Fader Metal",
			"Domed",
			"Encoder",
			"Fader",
			"Fader Metal",
			"Japan",
			"Japan Skirted",
			"Lancashire",
			"LED Fader",
			"Locket",
			"Marconi",
			"Milton",
			"Modernist",
			"Numbered",
			"Oblong",
			"Oxford",
			"Oxford Crenellated",
			"Round Fader",
			"Round Fader LED",
			"Round Fader Metal",
			"Septo",
			"Septo Skirted",
			"Seventysix",
			"Seventysix Skirted",
			"Spaceship",
			"Vaporwave"
		};
	}

	inline juce::StringArray getFinishNames()
	{
		return {
			"Default",
			"Black",
			"White",
			"Modern Red",
			"Modern Blue",
			"Modern Green",
			"Modern Purple",
			"Modern Yellow",
			"Modern Orange",
			"Vintage Oxblood",
			"Vintage Royal Blue",
			"Vintage Sage Green",
			"Vintage Grey",
			"Vintage Cream"
		};
	}

	inline juce::StringArray getMetalNames()
	{
		return { "Default", "Aluminium", "Gold", "Brushed Black" };
	}

	inline juce::String normalise (juce::String name)
	{
		return name.toLowerCase().removeCharacters (" -_()");
	}

	/** True for a model drawn on a linear slider (the Fader family): the host
		keeps the slider's Horizontal / Vertical style instead of making it a
		knob. */
	inline bool isLinearModel (const juce::String& modelName)
	{
		const auto model = normalise (modelName);
		return model.contains ("fader") || model == "slider";
	}

	template <typename LAF>
	inline void applyPlastic (LAF& laf, const juce::String& finish)
	{
		if (finish.isEmpty() || finish == "Default")
			return;

		bool found = false;
		const auto f = getKnobFinishByName (finish, found);

		if (found)
			laf.setPlasticFinish (f);
	}

	template <typename LAF>
	inline void applyMetal (LAF& laf, const juce::String& metal)
	{
		if (metal.isEmpty() || metal == "Default")
			return;

		bool found = false;
		const auto m = getKnobMetalFinishByName (metal, found);

		if (found)
			laf.setMetalFinish (m);
	}

	// Model names are generic (no trade marks). The older model names
	// (listed below) are still accepted so saved projects load.
	/** Fader options (ignored by the knobs): the scale ticks beside the track,
		and the Slim cap. HISE: the faderTicks and faderSize properties. */
	struct FaderOptions
	{
		bool ticks = true;
		bool slim  = false;
	};

	/** faderSize values: "Regular" (default) or "Slim". */
	inline juce::StringArray getFaderSizeNames() { return { "Regular", "Slim" }; }

	inline std::unique_ptr<KnobLookAndFeel> createRawLookAndFeel (const juce::String& modelName,
																 const juce::String& finish,
																 const juce::String& metal,
																 FaderOptions fader = {})
	{
		const auto model = normalise (modelName);

		if (model.isEmpty() || model == "none")
			return {};

		if (model == "japan" || model == "japanskirted"
			|| model == "boss" || model == "bossskirted")
		{
			auto japan = makeJapanLookAndFeel (model.endsWith ("skirted")
												 ? JapanModel::japanSkirted
												 : JapanModel::japan);

			applyPlastic (*japan, finish);
			applyMetal (*japan, metal);
			return japan;
		}

		if (model == "lancashire" || model == "nevebasic" || model == "neve")
		{
			auto laf = std::make_unique<LancashireLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "marconi" || model == "nevemarconi")
		{
			auto laf = std::make_unique<MarconiLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "chickenheadskirted")
		{
			auto laf = std::make_unique<ChickenHeadSkirtedLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "chickenhead")
		{
			auto laf = std::make_unique<ChickenHeadLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "oblong" || model == "davies")
		{
			auto laf = std::make_unique<OblongLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "numbered" || model == "fender")
		{
			auto laf = std::make_unique<NumberedLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "milton" || model == "marshall")
		{
			auto laf = std::make_unique<MiltonLookAndFeel>();
			applyPlastic (*laf, finish);
			applyMetal (*laf, metal);
			return laf;
		}

		if (model == "domed" || model == "rectifier")
		{
			auto laf = std::make_unique<DomedLookAndFeel>();
			applyMetal (*laf, metal);
			return laf;
		}

		if (model == "oxford" || model == "ssl" || model == "ssl4000")
		{
			auto laf = std::make_unique<OxfordLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "oxfordcrenellated" || model == "oxfordcrenulated"
			|| model == "sslcrenulated" || model == "sslcranulated")
		{
			auto laf = std::make_unique<OxfordCrenellatedLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "spaceship")
		{
			auto laf = std::make_unique<SpaceshipLookAndFeel>();
			applyPlastic (*laf, finish);
			applyMetal (*laf, metal);
			return laf;
		}

		if (model == "vaporwave")
		{
			auto laf = std::make_unique<VaporwaveLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "beacon")
		{
			auto laf = std::make_unique<BeaconLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "chunky")
		{
			auto laf = std::make_unique<ChunkyLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "septo")
		{
			auto laf = std::make_unique<SeptoLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "septoskirted")
		{
			auto laf = std::make_unique<SeptoSkirtedLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "encoder")
		{
			auto laf = std::make_unique<EncoderLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		// Fader, Classic Fader, Crest Fader, each with a Metal version; LED
		// Fader; the Round, Dimple and Bevel Faders. Size and ticks come from
		// FaderOptions; the older "Slim ..." model names still load as Slim.
		if (isLinearModel (model))
		{
			const bool slimName = model.startsWith ("slim");
			const auto name = slimName ? model.substring (4) : model;

			// LED Fader: the crest cap, black, with an LED strip.
			const bool ledStrip = name.startsWith ("led") || name.endsWith ("led");
			const auto profile = name.startsWith ("bevel")   ? FaderProfile::bevel
							   : name.startsWith ("dimple")  ? FaderProfile::dimple
							   : name.startsWith ("round")   ? FaderProfile::round
							   : name.startsWith ("classic") ? FaderProfile::classic
							   : (name.startsWith ("crest") || ledStrip) ? FaderProfile::crest
															 : FaderProfile::ridged;
			auto laf = std::make_unique<FaderLookAndFeel> (profile, name.endsWith ("metal"), ledStrip);
			laf->setSlim (slimName || fader.slim);
			laf->setShowTicks (fader.ticks);
			applyPlastic (*laf, finish);
			applyMetal (*laf, metal);
			return laf;
		}

		if (model == "seventysix")
		{
			auto laf = std::make_unique<SeventysixLookAndFeel>();
			applyPlastic (*laf, finish);
			applyMetal (*laf, metal);
			return laf;
		}

		if (model == "seventysixskirted")
		{
			auto laf = std::make_unique<SeventysixSkirtedLookAndFeel>();
			applyPlastic (*laf, finish);
			applyMetal (*laf, metal);
			return laf;
		}

		if (model == "dimple")
		{
			auto laf = std::make_unique<DimpleLookAndFeel>();
			applyMetal (*laf, metal);
			return laf;
		}

		if (model == "locket")
		{
			auto laf = std::make_unique<LocketLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "modernist")
		{
			auto laf = std::make_unique<ModernistLookAndFeel>();
			applyPlastic (*laf, finish);
			return laf;
		}

		if (model == "coin")
		{
			auto laf = std::make_unique<CoinLookAndFeel>();
			applyMetal (*laf, metal);
			return laf;
		}

		if (model == "american" || model == "api" || model == "api500")
		{
			auto laf = std::make_unique<AmericanLookAndFeel>();
			applyPlastic (*laf, finish);
			applyMetal (*laf, metal);
			return laf;
		}

		return {};
	}

	inline std::unique_ptr<juce::LookAndFeel> createLookAndFeel (const juce::String& modelName,
		const juce::String& finish,
		const juce::String& metal,
		FaderOptions fader = {})
	{
		auto raw = createRawLookAndFeel (modelName, finish, metal, fader);

		if (raw == nullptr)
			return {};

		return std::make_unique<RotatingLookAndFeel> (std::move (raw));
	}
}

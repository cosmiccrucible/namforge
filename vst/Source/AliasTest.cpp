// Offline alias-rejection measurement for the demo chain.
//
// This is a measurement tool, not a pass/fail self-test. It renders a
// bin-centred sine through the full Kraken -> EQ -> Peavey chain at 48 kHz,
// then reports the energy that lands outside the fundamental and its harmonics
// for 2x Off and On. A lower non-harmonic floor is better.
//
// The absolute number is not a standardised alias metric: the amp models also
// generate legitimate intermodulation/noise. The useful result is the
// off-vs-on reduction measured on the same chain and input.

#include "PluginProcessor.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace
{
#if defined(NAM_OFFLINE_4X) && NAM_OFFLINE_4X
constexpr const char* kOsName = "4x";
#else
constexpr const char* kOsName = "2x";
#endif
constexpr double kSampleRate = 48000.0;
constexpr int    kBlockSize  = 512;
constexpr int    kFftOrder   = 15;
constexpr int    kFftSize    = 1 << kFftOrder;
constexpr int    kDefaultFundBin = 5000; // 7324.2 Hz; exact FFT bin
constexpr int    kHarmonicGuardBins = 32;

void setParam (NamForgeKrakenDemoAudioProcessor& p, const char* id, float realValue)
{
    if (auto* rp = p.apvts.getParameter (id))
        rp->setValueNotifyingHost (rp->convertTo0to1 (realValue));
}

struct Spectrum
{
    std::vector<float> power; // one-sided, kFftSize / 2
    float fundamental = 0.0f;
    float alias = 0.0f;
    float peakAlias = 0.0f;
    int   peakAliasBin = 0;
    int   aliasBins = 0;

    float meanAliasDb() const
    {
        const float mean = alias / (float) juce::jmax (1, aliasBins);
        return 20.0f * std::log10 (juce::jmax (1.0e-20f, mean)
                                 / juce::jmax (1.0e-20f, fundamental));
    }

    float peakAliasDb() const
    {
        return 20.0f * std::log10 (juce::jmax (1.0e-20f, peakAlias)
                                 / juce::jmax (1.0e-20f, fundamental));
    }
};

Spectrum capture (bool use2x, double f0)
{
    const int expectedFundBin = (int) std::lround (f0 * (double) kFftSize / kSampleRate);

    NamForgeKrakenDemoAudioProcessor proc;
    proc.setPlayConfigDetails (2, 2, kSampleRate, kBlockSize);
    setParam (proc, "mono", 0.0f);
    setParam (proc, "input", 0.0f);
    setParam (proc, "output", 0.0f);
    setParam (proc, "krakenGain", 5.0f);
    setParam (proc, "stageLevel", 0.0f);
    setParam (proc, "oversampling2x", use2x ? 1.0f : 0.0f);
    proc.prepareToPlay (kSampleRate, kBlockSize);

    juce::AudioBuffer<float> buffer (2, kBlockSize);
    juce::MidiBuffer midi;

    const double twoPi = 2.0 * juce::MathConstants<double>::pi;
    const double w = twoPi * f0 / kSampleRate;
    double phase = 0.0;

    // Let the models, oversampler and DC blockers settle before capturing.
    const int warmupBlocks = 64;
    const int captureBlocks = (kFftSize + kBlockSize - 1) / kBlockSize;

    std::vector<float> captured;
    captured.reserve ((size_t) kFftSize);

    for (int b = 0; b < warmupBlocks + captureBlocks; ++b)
    {
        for (int i = 0; i < kBlockSize; ++i)
        {
            const float s = 0.05f * (float) std::sin (phase);
            phase = std::fmod (phase + w, twoPi);
            buffer.setSample (0, i, s);
            buffer.setSample (1, i, s);
        }

        proc.processBlock (buffer, midi);

        if (b >= warmupBlocks)
        {
            for (int i = 0; i < kBlockSize && (int) captured.size() < kFftSize; ++i)
                captured.push_back (buffer.getSample (0, i));
        }
    }

    Spectrum result;
    result.power.assign ((size_t) kFftSize / 2, 0.0f);

    if ((int) captured.size() < kFftSize)
        return result;

    std::vector<float> fftData ((size_t) kFftSize * 2, 0.0f);

    for (int i = 0; i < kFftSize; ++i)
    {
        // Hann window: the tone is bin-centred, but the amp is not periodic.
        const float window = (float) (0.5 - 0.5 * std::cos (twoPi * (double) i
                                                            / (double) (kFftSize - 1)));
        fftData[(size_t) i] = captured[(size_t) i] * window;
    }

    juce::dsp::FFT fft (kFftOrder);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    const float binScale = 1.0f / (float) kFftSize;
    for (int bin = 0; bin < kFftSize / 2; ++bin)
        result.power[(size_t) bin] = fftData[(size_t) bin] * binScale;

    // Fundamental is the strongest bin near the expected tone.
    int fund = expectedFundBin;
    float best = 0.0f;
    for (int bin = juce::jmax (1, expectedFundBin - 4);
         bin <= juce::jmin (kFftSize / 2 - 1, expectedFundBin + 4); ++bin)
    {
        if (result.power[(size_t) bin] > best)
        {
            best = result.power[(size_t) bin];
            fund = bin;
        }
    }

    result.fundamental = result.power[(size_t) fund];

    // Harmonic bins: f0, 2f0, 3f0 ... Guard each with a few bins so window
    // skirts and model modulation are not counted as alias.
    std::vector<bool> isHarmonic ((size_t) kFftSize / 2, false);
    for (int h = 1; h * fund < kFftSize / 2; ++h)
    {
        const int centre = h * fund;
        for (int d = -kHarmonicGuardBins; d <= kHarmonicGuardBins; ++d)
        {
            const int bin = centre + d;
            if (bin >= 1 && bin < kFftSize / 2)
                isHarmonic[(size_t) bin] = true;
        }
    }

    // Ignore DC/rumble and the fundamental/harmonic regions.
    for (int bin = 1; bin < kFftSize / 2; ++bin)
    {
        if (! isHarmonic[(size_t) bin])
        {
            const float p = result.power[(size_t) bin];
            result.alias += p;
            if (p > result.peakAlias)
            {
                result.peakAlias = p;
                result.peakAliasBin = bin;
            }
            ++result.aliasBins;
        }
    }

    return result;
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    const bool sweep = argc > 1 && juce::String (argv[1]) == "--sweep";

    std::printf ("NamForge alias-rejection measurement\n");
    std::printf ("  sample rate: %.0f Hz, FFT: %d\n\n", kSampleRate, kFftSize);

    if (sweep)
    {
        const std::vector<double> tones { 7000.0, 7500.0, 8500.0, 9000.0,
                                          9500.0, 10000.0, 10500.0, 11000.0 };
        double sumMean = 0.0, sumPeak = 0.0;
        int valid = 0;

        std::printf ("  %10s %12s %12s %12s %12s\n",
                     "tone Hz", "off mean", "on mean", "mean red.", "peak red.");
        for (double f : tones)
        {
            const Spectrum off = capture (false, f);
            const Spectrum on  = capture (true, f);

            if (off.fundamental <= 0.0f || on.fundamental <= 0.0f)
                continue;

            const float meanReduction = off.meanAliasDb() - on.meanAliasDb();
            const float peakReduction = off.peakAliasDb() - on.peakAliasDb();
            std::printf ("  %10.1f %12.2f %12.2f %12.2f %12.2f\n",
                         f, off.meanAliasDb(), on.meanAliasDb(),
                         meanReduction, peakReduction);
            sumMean += meanReduction;
            sumPeak += peakReduction;
            ++valid;
        }

        if (valid > 0)
            std::printf ("\n  average over %d tones: mean %.2f dB, peak %.2f dB\n",
                         valid, sumMean / valid, sumPeak / valid);

        return valid > 0 ? 0 : 1;
    }

    double f0 = (double) kDefaultFundBin * kSampleRate / (double) kFftSize;

    if (argc > 1)
        f0 = std::atof (argv[1]);

    std::printf ("  tone: %.3f Hz\n\n", f0);

    const Spectrum off = capture (false, f0);
    const Spectrum on  = capture (true, f0);

    const juce::String offLabel = juce::String (kOsName) + " off";
    const juce::String onLabel  = juce::String (kOsName) + " on";

    std::printf ("  %-10s %10s %12s %12s %12s\n",
                 "mode", "fund dB", "mean alias", "peak alias", "alias bins");
    std::printf ("  %-10s %10.2f %12.2f %12.2f %12d\n", offLabel.toRawUTF8(),
                 juce::Decibels::gainToDecibels (off.fundamental, -200.0f),
                 off.meanAliasDb(), off.peakAliasDb(), off.aliasBins);
    std::printf ("  %-10s %10.2f %12.2f %12.2f %12d\n", onLabel.toRawUTF8(),
                 juce::Decibels::gainToDecibels (on.fundamental, -200.0f),
                 on.meanAliasDb(), on.peakAliasDb(), on.aliasBins);

    const float meanReduction = off.meanAliasDb() - on.meanAliasDb();
    const float peakReduction = off.peakAliasDb() - on.peakAliasDb();
    const auto binHz = [] (int bin) { return (double) bin * kSampleRate / (double) kFftSize; };
    std::printf ("\n  peak alias bins: off %d (%.1f Hz), on %d (%.1f Hz)\n",
                 off.peakAliasBin, binHz (off.peakAliasBin),
                 on.peakAliasBin, binHz (on.peakAliasBin));
    std::printf ("  mean alias reduction: %.2f dB\n", meanReduction);
    std::printf ("  peak alias reduction: %.2f dB\n", peakReduction);

    if (off.fundamental <= 0.0f || on.fundamental <= 0.0f)
    {
        std::printf ("  ERROR: no audio captured\n");
        return 1;
    }

    return 0;
}

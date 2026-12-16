#pragma once

#include <atomic>
#include <cmath>
#include <memory>
#include <optional>
#include <vector>

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "nam/NamEngine.h"
#include "FiveBandEq.h"
#include "SafetyFilters.h"

/**
    Two parametric models in series with white-box DSP.

    Oversampling is a single 2x stage around the whole chain, not one per model:

        input -> Input gain -> DC block -> [2x up] -> KRAKEN -> EQ -> Stage
              -> PEAVY -> [2x down] -> 19 kHz LPF -> DC block -> Output gain

    so the reported PDC is one resampler's latency instead of two. The direct
    path is delayed by the same amount, so PDC stays constant when 2x is toggled.

    Model dilations scale with the processing rate (scale = rate / 48 kHz), never
    hardcoded, per docs/oversampling-demo-vst-handover.md.
*/
class NamForgeKrakenDemoAudioProcessor : public juce::AudioProcessor
{
public:
    NamForgeKrakenDemoAudioProcessor();
    ~NamForgeKrakenDemoAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "NamForge Kraken Demo"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;

    /** Consume the peak accumulated since the last call (post input gain). */
    float readInputPeak() noexcept  { return inPeak.exchange (0.0f); }
    /** Consume the peak accumulated since the last call (post output gain). */
    float readOutputPeak() noexcept { return outPeak.exchange (0.0f); }

    bool isSampleRateUnsupported() const noexcept { return sampleRateUnsupported.load(); }

    /** A model failed to load or prepare (not a rate problem): the plugin outputs silence. */
    bool isEngineUnavailable() const noexcept { return engineFailed.load(); }

    /** The engine actually heard (0 Eco, 1 Standard), published from the audio thread; -1 until known.
        It lags the parameter by about 0.15 s after a switch, and stays 0 while Standard is locked. */
    int krakenHeardQuality() const noexcept { return krakenHeard.load(); }
    int peaveyHeardQuality() const noexcept { return peaveyHeard.load(); }

    /** Standard is not allowed on this CPU at the current processing rate (the engine plays Eco). */
    bool krakenFullLocked() const noexcept { return krakenLocked.load(); }
    bool peaveyFullLocked() const noexcept { return peaveyLocked.load(); }

#ifdef NAMFORGE_ENGINE_TEST_HOOKS
    /** Tests only: pretend the CPU tier is `t`; call before prepareToPlay. */
    void testForceCpuTier (std::optional<namforge::CpuTier> t) { testTier = t; }
#endif

    /** Latency of the single chain oversampler, in base-rate samples. */
    int reportedLatencySamples() const noexcept { return oversamplerLatency; }

private:
    void processBuffer (juce::AudioBuffer<float>& buffer, bool monoMode, int rateIndex,
                        float& peakIn, float& peakOut);
    void processChunk (juce::AudioBuffer<float>& buffer, int offset, int numSamples,
                       bool monoMode, int rateIndex, float& peakIn, float& peakOut);
    void setSmootherRate (double rate);
    void applyDirectPathDelay (juce::AudioBuffer<float>& buffer);

    // [rateIndex][channel]: 0 = host rate direct, 1 = host rate * 2 when 2x is
    // engaged. Model dilation scales are derived from the host multiple.
    namforge::NamEngine kraken[2][2];
    namforge::NamEngine peavey[2][2];

    // Inter-stage insert: Kraken -> EQ -> stage level -> Peavey.
    FiveBandEq eq[2];
    juce::SmoothedValue<float> eqGainSm[FiveBandEq::kNumBands];

    // Fixed safety filters, no parameters and no UI.
    DcBlocker dcBlockerIn[2];
    UltrasonicLowPass ultrasonicLpf[2];
    DcBlocker dcBlockerOut[2];

    // One resampler for the whole chain.
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> osBuffer;
    std::vector<float> directDelay;          // per channel, 2 * latency
    int directDelayPos = 0;
    int oversamplerLatency = 0;
    bool lastUse2x = false;

    juce::AudioBuffer<float> monoScratch, chainScratch;

    juce::SmoothedValue<float> inputGainSm, outputGainSm, krakenGainSm, stageLevelSm, resSm, presSm;

    int maxBlockSize = 512;
    int lastKrakenQuality = -1;
    int lastPeaveyQuality = -1;
    double currentSampleRate = 48000.0;

    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f };
    std::atomic<bool> sampleRateUnsupported { false };
    std::atomic<bool> engineFailed { false };
    std::atomic<int>  krakenHeard { -1 }, peaveyHeard { -1 };
    std::atomic<bool> krakenLocked { false }, peaveyLocked { false };
    void publishEngineState (int rateIndex) noexcept;
#ifdef NAMFORGE_ENGINE_TEST_HOOKS
    std::optional<namforge::CpuTier> testTier;
#endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NamForgeKrakenDemoAudioProcessor)
};

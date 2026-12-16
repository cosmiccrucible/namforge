// Minimal smoke test for the offline-only 4x build. It verifies that the
// compile-time 4x variant prepares, reports latency and produces finite audio.

#include "PluginProcessor.h"

#include <chrono>
#include <cmath>
#include <cstdio>

namespace
{
constexpr double kSampleRate = 48000.0;
constexpr int    kBlockSize  = 512;

void setParam (NamForgeKrakenDemoAudioProcessor& p, const char* id, float realValue)
{
    if (auto* rp = p.apvts.getParameter (id))
        rp->setValueNotifyingHost (rp->convertTo0to1 (realValue));
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    NamForgeKrakenDemoAudioProcessor proc;
    proc.setPlayConfigDetails (2, 2, kSampleRate, kBlockSize);
    setParam (proc, "oversampling2x", 1.0f);
    proc.prepareToPlay (kSampleRate, kBlockSize);

    juce::AudioBuffer<float> buffer (2, kBlockSize);
    juce::MidiBuffer midi;

    const double twoPi = 2.0 * juce::MathConstants<double>::pi;
    const double w = twoPi * 1000.0 / kSampleRate;
    double phase = 0.0, sum = 0.0;
    long long count = 0;

    for (int b = 0; b < 80; ++b)
    {
        for (int i = 0; i < kBlockSize; ++i)
        {
            const float s = 0.1f * (float) std::sin (phase);
            phase = std::fmod (phase + w, twoPi);
            buffer.setSample (0, i, s);
            buffer.setSample (1, i, s);
        }

        proc.processBlock (buffer, midi);

        if (b >= 40)
        {
            for (int i = 0; i < kBlockSize; ++i)
            {
                const double v = buffer.getSample (0, i);
                sum += v * v;
                ++count;
            }
        }
    }

    const float rms = count > 0 ? (float) std::sqrt (sum / (double) count) : 0.0f;
    const int latency = proc.getLatencySamples();

    // Coarse offline wall-time ratio. This is not a DAW CPU measurement, but
    // it catches a 4x path that is accidentally doing only direct-rate work.
    auto timed = [&] (bool on)
    {
        setParam (proc, "oversampling2x", on ? 1.0f : 0.0f);
        auto t0 = std::chrono::high_resolution_clock::now();
        for (int b = 0; b < 300; ++b)
            proc.processBlock (buffer, midi);
        return std::chrono::duration<double> (
            std::chrono::high_resolution_clock::now() - t0).count();
    };

    const double offTime = timed (false);
    const double onTime  = timed (true);

    std::printf ("NamForge offline 4x smoke test\n");
    std::printf ("  latency: %d samples\n", latency);
    std::printf ("  rms: %.6f\n", rms);
    std::printf ("  4x/off wall ratio: %.2f\n", onTime / juce::jmax (1.0e-9, offTime));

    const bool ok = latency > 0 && rms > 1.0e-4f && std::isfinite (rms);
    std::printf ("  %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}

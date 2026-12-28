#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "DSP/AmbientReverb.h"
#include "DSP/AmpCabSim.h"
#include "DSP/Compressor.h"
#include "DSP/Modulation.h"
#include "DSP/NoiseGate.h"
#include "DSP/Octave.h"
#include "DSP/Overdrive.h"
#include "DSP/StereoDelay.h"
#include "DSP/Tuner.h"

namespace
{
constexpr double kSR = 48000.0;
int gFailures = 0;

void check (bool cond, const std::string& name, const std::string& detail = {})
{
    if (cond)
    {
        std::cout << "[PASS] " << name << (detail.empty() ? "" : " (" + detail + ")") << "\n";
    }
    else
    {
        std::cout << "[FAIL] " << name << (detail.empty() ? "" : " (" + detail + ")") << "\n";
        ++gFailures;
    }
}

void testTunerAccuracy()
{
    // Standard guitar tuning frequencies (E2, A2, D3, G3, B3, E4)
    struct StringRef { const char* name; int octave; float freq; };
    const StringRef strings[] = {
        { "E", 2, 82.4069f },
        { "A", 2, 110.0000f },
        { "D", 3, 146.8324f },
        { "G", 3, 195.9977f },
        { "B", 3, 246.9417f },
        { "E", 4, 329.6276f }
    };

    for (const auto& s : strings)
    {
        lumina::dsp::Tuner tuner;
        tuner.prepare (kSR);

        double phase = 0.0;
        for (int i = 0; i < 6000; ++i)
        {
            // Guitar-like signal with 2nd & 3rd harmonics
            float sample = 0.4f * static_cast<float> (std::sin (phase))
                         + 0.16f * static_cast<float> (std::sin (phase * 2.0))
                         + 0.08f * static_cast<float> (std::sin (phase * 3.0));
            tuner.pushSample (sample);
            phase += lumina::dsp::kTwoPi * s.freq / kSR;
        }

        const auto r = tuner.analyze();
        const float errCents = std::abs (r.cents);
        const bool ok = r.hasSignal && std::string (r.noteName) == s.name && r.octave == s.octave && errCents < 4.0f;
        check (ok, std::string ("Tuner detects ") + s.name + std::to_string (s.octave),
               "got " + std::string (r.noteName) + std::to_string (r.octave) + " @ " + std::to_string (r.frequencyHz) + " Hz, err=" + std::to_string (errCents) + " ct");
    }
}

void testNoiseGate()
{
    lumina::dsp::NoiseGate gate;
    gate.prepare (kSR);
    gate.setParameters (-40.0f, 80.0f);

    // Push very quiet hum below threshold (-66 dBFS)
    float peakAfter = 0.0f;
    for (int i = 0; i < 12000; ++i)
    {
        float L = 0.0005f * static_cast<float> (std::sin (i * 0.05));
        float R = L;
        gate.processStereo (L, R, false);
        if (i > 9000)
            peakAfter = std::max (peakAfter, std::abs (L));
    }
    check (peakAfter < 0.0001f, "NoiseGate attenuates sub-threshold signal", "peak=" + std::to_string (peakAfter));

    // Now push loud guitar pick transient (-6 dBFS)
    float openPeak = 0.0f;
    for (int i = 0; i < 3000; ++i)
    {
        float L = 0.5f * static_cast<float> (std::sin (i * 0.05));
        float R = L;
        gate.processStereo (L, R, false);
        if (i > 1000)
            openPeak = std::max (openPeak, std::abs (L));
    }
    check (openPeak > 0.4f, "NoiseGate opens cleanly for loud transient", "peak=" + std::to_string (openPeak));
}

void testCompressor()
{
    lumina::dsp::Compressor comp;
    comp.prepare (kSR);
    comp.setParameters (-24.0f, 6.0f, 5.0f, 120.0f, 0.0f, 1.0f);

    float outPeak = 0.0f;
    for (int i = 0; i < 6000; ++i)
    {
        float L = 0.7f * static_cast<float> (std::sin (i * 0.04));
        float R = L;
        comp.processStereo (L, R, false);
        if (i > 4000)
            outPeak = std::max (outPeak, std::abs (L));
    }
    const float gr = comp.getGainReductionDb();
    check (gr > 6.0f && outPeak < 0.5f, "Compressor reduces peaks and reports GR",
           "GR=" + std::to_string (gr) + " dB, outPeak=" + std::to_string (outPeak));
}

void testOverdriveAndAmpCab()
{
    lumina::dsp::Overdrive od;
    od.prepare (kSR);

    lumina::dsp::AmpCabSim amp;
    amp.prepare (kSR);

    for (int odMode = 0; odMode < 3; ++odMode)
    {
        for (int ampMode = 0; ampMode < 3; ++ampMode)
        {
            od.reset();
            amp.reset();
            od.setParameters (odMode, 0.6f, 0.6f, 0.6f);
            amp.setAmpParameters (ampMode, 0.55f, 0.5f, 0.5f, 0.6f, 0.55f, 0.65f);
            amp.setCabParameters (ampMode, false);

            bool finite = true;
            float rms = 0.0f;
            const int N = 4096;
            for (int i = 0; i < N; ++i)
            {
                float L = 0.25f * static_cast<float> (std::sin (lumina::dsp::kTwoPi * 220.0 * i / kSR));
                float R = L;
                od.processStereo (L, R, false);
                amp.processAmpStereo (L, R, false);
                amp.processBuiltInCabStereo (L, R);
                if (! std::isfinite (L) || ! std::isfinite (R))
                    finite = false;
                rms += L * L;
            }
            rms = std::sqrt (rms / static_cast<float> (N));
            check (finite && rms > 0.01f && rms < 3.0f,
                   "OD(" + std::to_string (odMode) + ") + Amp/Cab(" + std::to_string (ampMode) + ") stable",
                   "rms=" + std::to_string (rms));
        }
    }
}

void testOctaveSub()
{
    lumina::dsp::Octave oct;
    oct.prepare (kSR);
    oct.setParameters (0.65f, 0.55f, 0.0f, 0.65f, false); // wet-only so we verify generated octaves

    bool finite = true;
    float wetRms = 0.0f;
    for (int i = 0; i < 12000; ++i)
    {
        float L = 0.35f * static_cast<float> (std::sin (lumina::dsp::kTwoPi * 220.0 * i / kSR));
        float R = L;
        oct.processStereo (L, R, false);
        if (! std::isfinite (L) || ! std::isfinite (R))
            finite = false;
        if (i > 4000)
            wetRms += L * L;
    }
    wetRms = std::sqrt (wetRms / 8000.0f);
    check (finite && wetRms > 0.08f && wetRms < 1.5f,
           "Octave Sub -1 / Oct +1 generates clean wet output",
           "wetRms=" + std::to_string (wetRms));
}

void testModulation()
{
    static constexpr const char* kModNames[3] = { "DimensionChorus", "AmbientPhaser", "HarmonicTrem" };
    for (int mode = 0; mode < 3; ++mode)
    {
        lumina::dsp::Modulation mod;
        mod.prepare (kSR);
        mod.setParameters (mode, 0.65f, 0.68f, 0.7f);

        bool finite = true;
        float stereoDiff = 0.0f;
        for (int i = 0; i < 8000; ++i)
        {
            float L = 0.3f * static_cast<float> (std::sin (lumina::dsp::kTwoPi * 330.0 * i / kSR));
            float R = L;
            mod.processStereo (L, R, false);
            if (! std::isfinite (L) || ! std::isfinite (R))
                finite = false;
            if (i > 1500)
                stereoDiff += std::abs (L - R);
        }
        check (finite && stereoDiff > 1.0f,
               std::string ("Modulation mode ") + kModNames[mode] + " produces wide stereo output",
               "diffSum=" + std::to_string (stereoDiff));
    }
}

void testDottedEighthDelayAndTrails()
{
    const float ms120Dotted8 = lumina::dsp::StereoDelay::divisionToMs (120.0, 1);
    check (std::abs (ms120Dotted8 - 375.0f) < 0.01f, "Dotted-8th @ 120 BPM equals 375 ms",
           "got=" + std::to_string (ms120Dotted8));

    lumina::dsp::StereoDelay dly;
    dly.prepare (kSR);
    // Use short 100ms manual delay ping-pong to verify echo timing & trails spillover
    dly.setParameters (1, false, 1, 120.0, 100.0f, 0.55f, 0.0f, 0.8f, 0.6f, true, false);

    // Pre-settle time smoother
    for (int i = 0; i < 16000; ++i)
    {
        float L = 0.0f, R = 0.0f;
        dly.processStereo (L, R);
    }

    // Feed short impulse
    float echoEnergyL = 0.0f, echoEnergyR = 0.0f;
    for (int i = 0; i < 20000; ++i)
    {
        float L = (i < 10) ? 0.8f : 0.0f;
        float R = L;
        // Bypass at i = 6000 with Trails ON -> repeats must continue!
        if (i == 6000)
            dly.setParameters (1, false, 1, 120.0, 100.0f, 0.55f, 0.0f, 0.8f, 0.6f, true, true);
        dly.processStereo (L, R);
        if (i >= 4500 && i <= 5200)
            echoEnergyL += std::abs (L);
        if (i >= 9200 && i <= 10200)
            echoEnergyR += std::abs (R);
    }
    check (echoEnergyL > 0.2f && echoEnergyR > 0.1f,
           "Ping-Pong Delay echoes on L then R and preserves trails after bypass",
           "L=" + std::to_string (echoEnergyL) + ", R=" + std::to_string (echoEnergyR));
}

void testAmbientReverbAndFreeze()
{
    for (int mode = 0; mode < 3; ++mode)
    {
        lumina::dsp::AmbientReverb rev;
        rev.prepare (kSR);
        rev.setParameters (mode, 0.82f, 20.0f, 0.35f, 0.45f, 0.5f, false, true, false);

        bool finite = true;
        float tailEnergy = 0.0f;
        for (int i = 0; i < 36000; ++i)
        {
            float L = (i < 1200) ? (0.4f * static_cast<float> (std::sin (lumina::dsp::kTwoPi * 329.6 * i / kSR))) : 0.0f;
            float R = L;
            rev.processStereo (L, R);
            if (! std::isfinite (L) || ! std::isfinite (R))
                finite = false;
            if (i > 12000 && i < 26000)
                tailEnergy += std::abs (L) + std::abs (R);
        }
        check (finite && tailEnergy > 5.0f,
               "Reverb mode " + std::to_string (mode) + " produces lush stable tail",
               "tailSum=" + std::to_string (tailEnergy));
    }

    // Freeze test: feed chord, engage Freeze, verify energy sustains long after input stops
    lumina::dsp::AmbientReverb rev;
    rev.prepare (kSR);
    rev.setParameters (0, 0.85f, 10.0f, 0.35f, 0.4f, 0.8f, false, true, false);
    for (int i = 0; i < 8000; ++i)
    {
        float L = 0.3f * static_cast<float> (std::sin (lumina::dsp::kTwoPi * 220.0 * i / kSR));
        float R = 0.3f * static_cast<float> (std::sin (lumina::dsp::kTwoPi * 329.6 * i / kSR));
        rev.processStereo (L, R);
    }
    rev.setParameters (0, 0.85f, 10.0f, 0.35f, 0.3f, 0.8f, true, true, false);

    float earlyRms = 0.0f, lateRms = 0.0f;
    for (int i = 0; i < 96000; ++i) // 2 full seconds of zero input!
    {
        float L = 0.0f, R = 0.0f;
        rev.processStereo (L, R);
        if (i >= 4000 && i < 8000) earlyRms += L * L + R * R;
        if (i >= 88000 && i < 92000) lateRms += L * L + R * R;
    }
    earlyRms = std::sqrt (earlyRms / 8000.0f);
    lateRms = std::sqrt (lateRms / 8000.0f);
    check (earlyRms > 0.02f && lateRms > earlyRms * 0.4f && std::isfinite (lateRms),
           "Shimmer Reverb Freeze sustains infinite ambient pad",
           "early=" + std::to_string (earlyRms) + ", late(2s)=" + std::to_string (lateRms));
}

} // namespace

int main()
{
    std::cout << "=== Lumina Worship DSP Test Suite (48 kHz) ===\n";
    testTunerAccuracy();
    testNoiseGate();
    testCompressor();
    testOctaveSub();
    testOverdriveAndAmpCab();
    testModulation();
    testDottedEighthDelayAndTrails();
    testAmbientReverbAndFreeze();

    std::cout << "\nResult: " << (gFailures == 0 ? "ALL PASSED" : (std::to_string (gFailures) + " FAILED")) << "\n";
    return gFailures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

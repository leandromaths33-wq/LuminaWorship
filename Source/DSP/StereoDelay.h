#pragma once

#include "DspUtils.h"

namespace lumina::dsp
{
/**
 * Worship Stereo Tape & Ping-Pong Delay with BPM sync (including iconic Dotted-8th!),
 * tape flutter modulation, warm feedback tone filtering, soft tape saturation, and Trails.
 */
class StereoDelay
{
public:
    enum class Mode
    {
        StereoTape = 0,
        PingPong = 1
    };

    enum class Division
    {
        Quarter = 0,    // 1/4
        Dotted8th = 1,  // 1/8D (classic worship!)
        Eighth = 2,     // 1/8
        QuarterTrip = 3,// 1/4T
        Sixteenth = 4   // 1/16
    };

    void prepare (double sampleRate)
    {
        sr = std::max (sampleRate, 8000.0);
        const size_t maxSamples = static_cast<size_t> (sr * 2.5) + 32;
        delayL.prepare (maxSamples);
        delayR.prepare (maxSamples);
        lpfL.prepare (sr);
        lpfR.prepare (sr);
        hpfL.prepare (sr);
        hpfR.prepare (sr);
        lpfL.setLowpass (3600.0f);
        lpfR.setLowpass (3600.0f);
        hpfL.setLowpass (120.0f);
        hpfR.setLowpass (120.0f);

        timeLSmooth.prepare (sr, 55.0f, 375.0f);
        timeRSmooth.prepare (sr, 55.0f, 375.0f);
        fbSmooth.prepare (sr, 25.0f, 0.42f);
        mixSmooth.prepare (sr, 18.0f, 0.30f);
        modSmooth.prepare (sr, 25.0f, 0.25f);
        inputGateSmooth.prepare (sr, 15.0f, 1.0f);
        reset();
    }

    void reset() noexcept
    {
        delayL.reset();
        delayR.reset();
        lpfL.reset();
        lpfR.reset();
        hpfL.reset();
        hpfR.reset();
        modPhase = 0.0;
    }

    static float divisionToMs (double bpm, int divIdx) noexcept
    {
        const double safeBpm = std::clamp (bpm, 40.0, 260.0);
        const double beatMs = 60000.0 / safeBpm;
        switch (static_cast<Division> (std::clamp (divIdx, 0, 4)))
        {
            case Division::Quarter:     return static_cast<float> (beatMs);
            case Division::Dotted8th:   return static_cast<float> (beatMs * 0.75);
            case Division::Eighth:      return static_cast<float> (beatMs * 0.5);
            case Division::QuarterTrip: return static_cast<float> (beatMs * (2.0 / 3.0));
            case Division::Sixteenth:   return static_cast<float> (beatMs * 0.25);
        }
        return static_cast<float> (beatMs * 0.75);
    }

    void setParameters (int modeIdx, bool syncEnabled, int divIdx, double hostBpm,
                        float timeMs, float feedback01, float mod01, float tone01,
                        float mix01, bool trailsEnabled, bool bypassed) noexcept
    {
        mode = static_cast<Mode> (std::clamp (modeIdx, 0, 1));
        trails = trailsEnabled;
        isBypassed = bypassed;

        float baseMs = syncEnabled ? divisionToMs (hostBpm, divIdx) : timeMs;
        baseMs = std::clamp (baseMs, 20.0f, 2000.0f);

        // Slight stereo offset in StereoTape mode for wide analog feel
        const float targetL = baseMs;
        const float targetR = (mode == Mode::StereoTape) ? std::clamp (baseMs * 1.014f, 20.0f, 2000.0f) : baseMs;

        timeLSmooth.setTarget (targetL);
        timeRSmooth.setTarget (targetR);
        fbSmooth.setTarget (std::clamp (feedback01, 0.0f, 0.94f));
        modSmooth.setTarget (std::clamp (mod01, 0.0f, 1.0f));
        mixSmooth.setTarget (bypassed ? (trailsEnabled ? std::clamp (mix01, 0.0f, 1.0f) : 0.0f)
                                      : std::clamp (mix01, 0.0f, 1.0f));
        inputGateSmooth.setTarget (bypassed ? 0.0f : 1.0f);

        if (std::abs (tone01 - lastTone) > 0.005f)
        {
            lastTone = tone01;
            const float cutoff = 900.0f * std::pow (9500.0f / 900.0f, std::clamp (tone01, 0.0f, 1.0f));
            lpfL.setLowpass (cutoff);
            lpfR.setLowpass (cutoff);
        }
    }

    void processStereo (float& left, float& right) noexcept
    {
        const float tLMs = timeLSmooth.getNext();
        const float tRMs = timeRSmooth.getNext();
        const float fb = fbSmooth.getNext();
        const float mod = modSmooth.getNext();
        const float mix = mixSmooth.getNext();
        const float inGate = inputGateSmooth.getNext();

        // When bypassed without trails and mix faded out, skip heavy work
        if (isBypassed && ! trails && mix < 0.0005f)
            return;

        // Tape flutter/wow LFO
        modPhase += kTwoPi * 0.65 / sr;
        if (modPhase >= kTwoPi)
            modPhase -= kTwoPi;

        const float flutterMs = mod * 2.8f;
        const float modSampL = static_cast<float> (std::sin (modPhase)) * flutterMs * static_cast<float> (sr * 0.001);
        const float modSampR = static_cast<float> (std::cos (modPhase * 0.87)) * flutterMs * static_cast<float> (sr * 0.001);

        const float msToSamp = static_cast<float> (sr * 0.001);
        const float tapL = delayL.readCubic (std::max (4.0f, tLMs * msToSamp + modSampL));
        const float tapR = delayR.readCubic (std::max (4.0f, tRMs * msToSamp + modSampR));

        // Warm analog feedback filtering + subtle tape saturation
        float fbL = lpfL.processLowpass (hpfL.processHighpass (tapL));
        float fbR = lpfR.processLowpass (hpfR.processHighpass (tapR));
        fbL = std::tanh (fbL * 1.15f) * (1.0f / 1.15f);
        fbR = std::tanh (fbR * 1.15f) * (1.0f / 1.15f);

        const float inL = left * inGate;
        const float inR = right * inGate;

        if (mode == Mode::PingPong)
        {
            // Sum input to mono into Left tap, then ping-pong across L <-> R
            const float monoIn = 0.5f * (inL + inR);
            delayL.push (sanitize (monoIn + fbR * fb));
            delayR.push (sanitize (fbL * fb));
        }
        else
        {
            delayL.push (sanitize (inL + fbL * fb));
            delayR.push (sanitize (inR + fbR * fb));
        }

        left = sanitize (left + tapL * mix);
        right = sanitize (right + tapR * mix);
    }

    float getCurrentDelayMs() const noexcept { return timeLSmooth.getCurrent(); }

private:
    double sr = 44100.0;
    Mode mode = Mode::PingPong;
    bool trails = true;
    bool isBypassed = false;
    float lastTone = -1.0f;
    double modPhase = 0.0;

    FractionalDelayLine delayL, delayR;
    OnePoleFilter lpfL, lpfR, hpfL, hpfR;
    OnePoleSmoother timeLSmooth, timeRSmooth, fbSmooth, mixSmooth, modSmooth, inputGateSmooth;
};

} // namespace lumina::dsp

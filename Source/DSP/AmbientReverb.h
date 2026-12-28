#pragma once

#include "DspUtils.h"
#include <array>

namespace lumina::dsp
{
/**
 * Lush Ambient / Worship Stereo Reverb with 3 modes:
 *   0 = Shimmer      (8-line Hadamard FDN + smooth octave-up (+12st) dual-tap pitch shifter in feedback!)
 *   1 = Ambient Hall (spacious cathedral/hall FDN with silky modulation and up to 14s decay)
 *   2 = Spring       (bouncy vintage tank with dispersive all-pass cascade)
 *
 * Includes Pre-Delay, Damping (Tone LPF), Shimmer blend, Freeze (infinite worship pad!), and Trails.
 */
class AmbientReverb
{
public:
    enum class Mode
    {
        Shimmer = 0,
        AmbientHall = 1,
        Spring = 2
    };

    static constexpr int kNumLines = 8;

    void prepare (double sampleRate)
    {
        sr = std::max (sampleRate, 8000.0);
        const double srScale = sr / 44100.0;

        preDelayL.prepare (static_cast<size_t> (sr * 0.35) + 16);
        preDelayR.prepare (static_cast<size_t> (sr * 0.35) + 16);

        // Input diffusers (prime-spaced lengths for smooth wash)
        static constexpr int kDiffL[4] = { 142, 107, 379, 277 };
        static constexpr int kDiffR[4] = { 157, 113, 401, 293 };
        for (int i = 0; i < 4; ++i)
        {
            inDiffL[i].prepare (static_cast<size_t> (kDiffL[i] * srScale));
            inDiffR[i].prepare (static_cast<size_t> (kDiffR[i] * srScale));
        }

        // 8 prime-spaced FDN delay lines (around 29ms..79ms at 44.1kHz)
        static constexpr int kFdnLengths[kNumLines] = { 1283, 1523, 1789, 2111, 2417, 2749, 3121, 3491 };
        for (int i = 0; i < kNumLines; ++i)
        {
            fdnBaseSamples[i] = static_cast<float> (kFdnLengths[i] * srScale);
            fdnLines[i].prepare (static_cast<size_t> (fdnBaseSamples[i]) + static_cast<size_t> (sr * 0.015) + 16);
            dampFilters[i].prepare (sr);
            dampFilters[i].setLowpass (4200.0f);
            hpFilters[i].prepare (sr);
            hpFilters[i].setLowpass (110.0f);
        }

        // Dual-tap granular octave-up pitch shifter buffer (~90ms)
        const size_t pitchCap = static_cast<size_t> (sr * 0.14) + 32;
        shimmerBufL.prepare (pitchCap);
        shimmerBufR.prepare (pitchCap);
        shimmerHPF[0].prepare (sr);
        shimmerHPF[1].prepare (sr);
        shimmerHPF[0].setLowpass (380.0f);
        shimmerHPF[1].setLowpass (380.0f);
        shimmerLPF[0].prepare (sr);
        shimmerLPF[1].prepare (sr);
        shimmerLPF[0].setLowpass (4800.0f);
        shimmerLPF[1].setLowpass (4800.0f);
        shimmerWindowSamples = static_cast<float> (sr * 0.078); // 78ms smooth Hann window

        // Spring tank dispersive allpass chain
        for (auto& ap : springAP[0])
            ap.prepare (static_cast<size_t> (211 * srScale));
        for (auto& ap : springAP[1])
            ap.prepare (static_cast<size_t> (227 * srScale));
        springTank[0].prepare (static_cast<size_t> (sr * 0.085) + 16);
        springTank[1].prepare (static_cast<size_t> (sr * 0.095) + 16);
        springDamp[0].prepare (sr);
        springDamp[1].prepare (sr);
        springDamp[0].setLowpass (3400.0f);
        springDamp[1].setLowpass (3400.0f);
        springBaseSamples[0] = static_cast<float> (0.041 * sr);
        springBaseSamples[1] = static_cast<float> (0.047 * sr);

        decaySmooth.prepare (sr, 35.0f, 0.78f);
        preDelaySmooth.prepare (sr, 25.0f, 32.0f);
        shimmerSmooth.prepare (sr, 30.0f, 0.35f);
        mixSmooth.prepare (sr, 22.0f, 0.38f);
        inGateSmooth.prepare (sr, 18.0f, 1.0f);
        reset();
    }

    void reset() noexcept
    {
        preDelayL.reset();
        preDelayR.reset();
        for (int i = 0; i < 4; ++i)
        {
            inDiffL[i].reset();
            inDiffR[i].reset();
        }
        for (int i = 0; i < kNumLines; ++i)
        {
            fdnLines[i].reset();
            dampFilters[i].reset();
            hpFilters[i].reset();
        }
        shimmerBufL.reset();
        shimmerBufR.reset();
        shimmerHPF[0].reset();
        shimmerHPF[1].reset();
        shimmerLPF[0].reset();
        shimmerLPF[1].reset();
        for (int ch = 0; ch < 2; ++ch)
        {
            for (auto& ap : springAP[ch])
                ap.reset();
            springTank[ch].reset();
            springDamp[ch].reset();
        }
        modPhase = 0.0;
        shimmerPhase = 0.0f;
    }

    void setParameters (int modeIdx, float decay01, float preDelayMs, float damping01,
                        float shimmer01, float mix01, bool freezeOn, bool trailsOn,
                        bool bypassed) noexcept
    {
        mode = static_cast<Mode> (std::clamp (modeIdx, 0, 2));
        freeze = freezeOn;
        trails = trailsOn;
        isBypassed = bypassed;

        // Map decay01 -> musical RT60 feedback gain (0.50 up to 0.985 in ambient/shimmer; 1.0005 with soft limit when Frozen)
        const float targetDecay = freezeOn ? 1.001f : (0.50f + std::pow (std::clamp (decay01, 0.0f, 1.0f), 0.7f) * 0.485f);
        decaySmooth.setTarget (targetDecay);
        preDelaySmooth.setTarget (std::clamp (preDelayMs, 0.0f, 250.0f));
        shimmerSmooth.setTarget (std::clamp (shimmer01, 0.0f, 1.0f));
        mixSmooth.setTarget (bypassed ? (trailsOn ? std::clamp (mix01, 0.0f, 1.0f) : 0.0f)
                                      : std::clamp (mix01, 0.0f, 1.0f));
        inGateSmooth.setTarget ((bypassed || freezeOn) ? 0.0f : 1.0f);

        if (std::abs (damping01 - lastDamp) > 0.006f)
        {
            lastDamp = damping01;
            const float dampFreq = 1100.0f * std::pow (10500.0f / 1100.0f, std::clamp (1.0f - damping01, 0.0f, 1.0f));
            for (int i = 0; i < kNumLines; ++i)
                dampFilters[i].setLowpass (dampFreq);
            springDamp[0].setLowpass (std::min (dampFreq, 4200.0f));
            springDamp[1].setLowpass (std::min (dampFreq, 4200.0f));
        }
    }

    void processStereo (float& left, float& right) noexcept
    {
        const float fbGain = decaySmooth.getNext();
        const float preMs = preDelaySmooth.getNext();
        const float shimAmt = shimmerSmooth.getNext();
        const float mix = mixSmooth.getNext();
        const float inGate = inGateSmooth.getNext();

        if (isBypassed && ! trails && mix < 0.0005f)
            return;

        const float dryL = left;
        const float dryR = right;

        // Pre-delay
        preDelayL.push (dryL * inGate);
        preDelayR.push (dryR * inGate);
        const float preSamp = std::max (1.0f, preMs * static_cast<float> (sr * 0.001));
        float inL = preDelayL.readLinear (preSamp);
        float inR = preDelayR.readLinear (preSamp);

        // Input diffusion for silky onset (especially worship swells)
        for (int i = 0; i < 4; ++i)
        {
            inL = inDiffL[i].process (inL, 0.60f);
            inR = inDiffR[i].process (inR, 0.60f);
        }

        // Gentle chorus modulation inside tank prevents metallic ringing
        modPhase += kTwoPi * 0.24 / sr;
        if (modPhase >= kTwoPi)
            modPhase -= kTwoPi;

        float wetL = 0.0f;
        float wetR = 0.0f;

        if (mode == Mode::Spring)
        {
            // Bouncy vintage spring tank: dispersive all-pass cascade + short cross-coupled tanks
            float sL = inL;
            float sR = inR;
            for (int i = 0; i < 6; ++i)
            {
                sL = springAP[0][i].process (sL, 0.58f);
                sR = springAP[1][i].process (sR, 0.58f);
            }

            const float wobble = static_cast<float> (std::sin (modPhase * 2.1)) * 0.8f;
            const float tL = springTank[0].readCubic (springBaseSamples[0] + wobble);
            const float tR = springTank[1].readCubic (springBaseSamples[1] - wobble);

            const float sprFb = freeze ? 0.999f : std::min (fbGain * 0.84f, 0.94f);
            const float fbL = freeze ? (tL * 0.85f + tR * 0.15f) : springDamp[0].processLowpass (tL * 0.85f + tR * 0.15f);
            const float fbR = freeze ? (tR * 0.85f + tL * 0.15f) : springDamp[1].processLowpass (tR * 0.85f + tL * 0.15f);
            springTank[0].push (sanitize (std::tanh (sL + fbL * sprFb)));
            springTank[1].push (sanitize (std::tanh (sR + fbR * sprFb)));

            wetL = tL * 1.05f;
            wetR = tR * 1.05f;
        }
        else // Ambient Hall & Shimmer (8-line Hadamard FDN)
        {
            std::array<float, kNumLines> readVals {};
            for (int i = 0; i < kNumLines; ++i)
            {
                const float lfo = static_cast<float> (std::sin (modPhase + i * 0.785398f));
                const float modOffset = lfo * static_cast<float> (sr * 0.0012);
                const float d = fdnBaseSamples[i] + modOffset;
                readVals[i] = fdnLines[i].readCubic (d);
            }

            // Fast orthonormal 8x8 Walsh-Hadamard mixing (zero cost, lush density!)
            std::array<float, kNumLines> mixed = readVals;
            for (int step = 1; step < kNumLines; step <<= 1)
            {
                for (int i = 0; i < kNumLines; i += step * 2)
                {
                    for (int j = i; j < i + step; ++j)
                    {
                        const float a = mixed[j];
                        const float b = mixed[j + step];
                        mixed[j] = a + b;
                        mixed[j + step] = a - b;
                    }
                }
            }
            constexpr float kHadamardScale = 0.35355339f; // 1 / sqrt(8)
            for (int i = 0; i < kNumLines; ++i)
                mixed[i] *= kHadamardScale;

            // Shimmer octave-up (+12st) dual-tap pitch shifter in feedback path
            float shimFeedL = 0.0f;
            float shimFeedR = 0.0f;
            if (mode == Mode::Shimmer && shimAmt > 0.001f && ! freeze)
            {
                const float tapSrcL = (readVals[0] + readVals[2] + readVals[4] + readVals[6]) * 0.25f;
                const float tapSrcR = (readVals[1] + readVals[3] + readVals[5] + readVals[7]) * 0.25f;

                shimmerBufL.push (tapSrcL);
                shimmerBufR.push (tapSrcR);

                // +12 semitones => read speed = 2.0x => delay decreases at 1.0 sample per sample
                shimmerPhase += 1.0f / shimmerWindowSamples;
                if (shimmerPhase >= 1.0f)
                    shimmerPhase -= 1.0f;

                const float p1 = shimmerPhase;
                const float p2 = (shimmerPhase >= 0.5f) ? (shimmerPhase - 0.5f) : (shimmerPhase + 0.5f);

                const float d1 = 4.0f + (1.0f - p1) * shimmerWindowSamples;
                const float d2 = 4.0f + (1.0f - p2) * shimmerWindowSamples;

                // Raised-cosine Hann crossfade envelopes sum cleanly to 1.0
                const float w1 = 0.5f - 0.5f * std::cos (static_cast<float> (kTwoPi) * p1);
                const float w2 = 0.5f - 0.5f * std::cos (static_cast<float> (kTwoPi) * p2);

                float octL = shimmerBufL.readCubic (d1) * w1 + shimmerBufL.readCubic (d2) * w2;
                float octR = shimmerBufR.readCubic (d1) * w1 + shimmerBufR.readCubic (d2) * w2;

                // Smooth bandpass keeps shimmer angelic and airy, never harsh
                octL = shimmerLPF[0].processLowpass (shimmerHPF[0].processHighpass (octL));
                octR = shimmerLPF[1].processLowpass (shimmerHPF[1].processHighpass (octR));

                const float shimmerGain = shimAmt * 0.42f;
                shimFeedL = octL * shimmerGain;
                shimFeedR = octR * shimmerGain;
            }

            // Write back to FDN lines with damping + HPF (bypassed during Freeze for true infinite sustain!)
            const float inputScale = 0.45f;
            for (int i = 0; i < kNumLines; ++i)
            {
                const float isRight = (i & 1) ? 1.0f : 0.0f;
                const float dryFeed = ((1.0f - isRight) * inL + isRight * inR) * inputScale;
                const float shFeed = (1.0f - isRight) * shimFeedL + isRight * shimFeedR;

                float fbSample = mixed[i];
                if (! freeze)
                {
                    fbSample = dampFilters[i].processLowpass (fbSample);
                    fbSample = hpFilters[i].processHighpass (fbSample);
                }
                fbSample *= fbGain;

                // Soft safety ceiling keeps frozen pad warm & stable without clipping
                const float nextVal = std::tanh (dryFeed + fbSample + shFeed);
                fdnLines[i].push (sanitize (nextVal));
            }

            // Stereo output taps
            wetL = (readVals[0] + readVals[2] - readVals[4] + readVals[6]) * 0.52f;
            wetR = (readVals[1] - readVals[3] + readVals[5] + readVals[7]) * 0.52f;
        }

        // Musical equal-power-ish mix (dry stays strong up to ~60%, then dips gracefully for 100% ambient swells!)
        const float dryGain = (mix <= 0.5f) ? 1.0f : (1.0f - (mix - 0.5f) * 2.0f);
        const float wetGain = std::sin (mix * static_cast<float> (kPi * 0.5));

        left = sanitize (dryL * dryGain + wetL * wetGain);
        right = sanitize (dryR * dryGain + wetR * wetGain);
    }

private:
    double sr = 44100.0;
    Mode mode = Mode::Shimmer;
    bool freeze = false;
    bool trails = true;
    bool isBypassed = false;
    float lastDamp = -1.0f;
    double modPhase = 0.0;

    FractionalDelayLine preDelayL, preDelayR;
    std::array<AllpassDelay, 4> inDiffL, inDiffR;

    std::array<FractionalDelayLine, kNumLines> fdnLines;
    std::array<float, kNumLines> fdnBaseSamples {};
    std::array<OnePoleFilter, kNumLines> dampFilters;
    std::array<OnePoleFilter, kNumLines> hpFilters;

    FractionalDelayLine shimmerBufL, shimmerBufR;
    std::array<OnePoleFilter, 2> shimmerHPF, shimmerLPF;
    float shimmerWindowSamples = 3400.0f;
    float shimmerPhase = 0.0f;

    std::array<std::array<AllpassDelay, 6>, 2> springAP;
    std::array<FractionalDelayLine, 2> springTank;
    std::array<OnePoleFilter, 2> springDamp;
    std::array<float, 2> springBaseSamples {};

    OnePoleSmoother decaySmooth, preDelaySmooth, shimmerSmooth, mixSmooth, inGateSmooth;
};

} // namespace lumina::dsp

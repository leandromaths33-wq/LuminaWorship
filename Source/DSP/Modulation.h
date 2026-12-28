#pragma once

#include "DspUtils.h"

namespace lumina::dsp
{
/**
 * Stereo Worship Modulation unit:
 *   0 = Dimension Chorus (wide lush quadrature tri/quad-voice chorus)
 *   1 = Ambient Phaser   (4-stage stereo all-pass phaser with dreamy feedback)
 *   2 = Harmonic Trem    (vintage Brownface-style split-band stereo harmonic tremolo)
 */
class Modulation
{
public:
    enum class Mode
    {
        DimensionChorus = 0,
        AmbientPhaser = 1,
        HarmonicTrem = 2
    };

    void prepare (double sampleRate)
    {
        sr = std::max (sampleRate, 8000.0);
        const size_t maxDelay = static_cast<size_t> (sr * 0.05) + 16;
        chorusDelay[0].prepare (maxDelay);
        chorusDelay[1].prepare (maxDelay);

        tremSplit[0].prepare (sr);
        tremSplit[1].prepare (sr);
        tremSplit[0].setLowpass (480.0f);
        tremSplit[1].setLowpass (480.0f);

        rateSmooth.prepare (sr, 25.0f, 0.45f);
        depthSmooth.prepare (sr, 20.0f, 0.5f);
        mixSmooth.prepare (sr, 18.0f, 0.45f);
        reset();
    }

    void reset() noexcept
    {
        chorusDelay[0].reset();
        chorusDelay[1].reset();
        for (size_t ch = 0; ch < 2; ++ch)
        {
            for (auto& ap : phaserAP[ch])
                ap.reset();
            phaserFbState[ch] = 0.0f;
            tremSplit[ch].reset();
        }
        lfoPhase = 0.0;
    }

    void setParameters (int modeIdx, float rateHz, float depth01, float mix01) noexcept
    {
        mode = static_cast<Mode> (std::clamp (modeIdx, 0, 2));
        rateSmooth.setTarget (std::clamp (rateHz, 0.05f, 8.0f));
        depthSmooth.setTarget (std::clamp (depth01, 0.0f, 1.0f));
        mixSmooth.setTarget (std::clamp (mix01, 0.0f, 1.0f));
    }

    void processStereo (float& left, float& right, bool bypassed) noexcept
    {
        const float rate = rateSmooth.getNext();
        const float depth = depthSmooth.getNext();
        const float mix = mixSmooth.getNext();

        // Harmonic tremolo shines cleanly at ~2x rate range relative to slow chorus
        const float effectiveRate = (mode == Mode::HarmonicTrem) ? std::clamp (rate * 2.0f, 0.25f, 10.0f) : rate;
        lfoPhase += kTwoPi * effectiveRate / sr;
        if (lfoPhase >= kTwoPi)
            lfoPhase -= kTwoPi;

        if (bypassed || mix <= 0.0005f)
            return;

        const float dryL = left;
        const float dryR = right;

        if (mode == Mode::DimensionChorus)
        {
            chorusDelay[0].push (dryL);
            chorusDelay[1].push (dryR);

            // Quadrature 4-tap Dimension-style stereo chorus (lush, minimal pitch wobble)
            const float s0 = static_cast<float> (std::sin (lfoPhase));
            const float s1 = static_cast<float> (std::cos (lfoPhase));
            const float s2 = -s0;
            const float s3 = -s1;

            const float baseMs = 9.0f;
            const float sweepMs = 0.6f + depth * 5.2f;
            const float msToSamp = static_cast<float> (sr * 0.001);

            const float wL1 = chorusDelay[0].readCubic ((baseMs + sweepMs * s0) * msToSamp);
            const float wL2 = chorusDelay[1].readCubic ((baseMs + 2.7f + sweepMs * s2) * msToSamp);
            const float wR1 = chorusDelay[1].readCubic ((baseMs + sweepMs * s1) * msToSamp);
            const float wR2 = chorusDelay[0].readCubic ((baseMs + 2.7f + sweepMs * s3) * msToSamp);

            const float wetL = 0.65f * wL1 + 0.35f * wL2;
            const float wetR = 0.65f * wR1 + 0.35f * wR2;

            left = sanitize (dryL * (1.0f - mix * 0.5f) + wetL * mix * 0.72f);
            right = sanitize (dryR * (1.0f - mix * 0.5f) + wetR * mix * 0.72f);
        }
        else if (mode == Mode::AmbientPhaser)
        {
            const float modL = 0.5f + 0.5f * static_cast<float> (std::sin (lfoPhase));
            const float modR = 0.5f + 0.5f * static_cast<float> (std::cos (lfoPhase));

            const float minFreq = 260.0f;
            const float maxFreq = 260.0f + depth * 3200.0f;

            const float fL = minFreq * std::pow (maxFreq / minFreq, modL);
            const float fR = minFreq * std::pow (maxFreq / minFreq, modR);

            auto freqToAllpassCoeff = [this] (float f) noexcept {
                const float tanW = std::tan (static_cast<float> (kPi) * std::clamp (f, 40.0f, static_cast<float> (sr * 0.42)) / static_cast<float> (sr));
                return (1.0f - tanW) / (1.0f + tanW);
            };

            const float cL = freqToAllpassCoeff (fL);
            const float cR = freqToAllpassCoeff (fR);
            const float fb = 0.32f + depth * 0.38f;

            float sL = dryL + phaserFbState[0] * fb;
            float sR = dryR + phaserFbState[1] * fb;

            for (size_t i = 0; i < 4; ++i)
            {
                phaserAP[0][i].setCoeff (cL);
                phaserAP[1][i].setCoeff (cR);
                sL = phaserAP[0][i].process (sL);
                sR = phaserAP[1][i].process (sR);
            }

            phaserFbState[0] = sanitize (std::tanh (sL));
            phaserFbState[1] = sanitize (std::tanh (sR));

            const float wetL = 0.5f * (dryL + sL);
            const float wetR = 0.5f * (dryR + sR);

            left = sanitize (dryL * (1.0f - mix) + wetL * mix);
            right = sanitize (dryR * (1.0f - mix) + wetR * mix);
        }
        else // Harmonic Tremolo (split-band alternating LFO with lush stereo phase spread)
        {
            const float lfoL = static_cast<float> (std::sin (lfoPhase));
            const float lfoR = static_cast<float> (std::sin (lfoPhase + 0.95)); // gentle stereo swirl

            // Anti-phase modulation between low & high bands creates classic brownface shimmer
            const float lowGainL  = 1.0f - depth * (0.5f + 0.5f * lfoL);
            const float highGainL = 1.0f - depth * (0.5f - 0.5f * lfoL);
            const float lowGainR  = 1.0f - depth * (0.5f + 0.5f * lfoR);
            const float highGainR = 1.0f - depth * (0.5f - 0.5f * lfoR);

            const float lowL = tremSplit[0].processLowpass (dryL);
            const float highL = dryL - lowL;
            const float lowR = tremSplit[1].processLowpass (dryR);
            const float highR = dryR - lowR;

            const float wetL = (lowL * lowGainL + highL * highGainL) * 1.18f;
            const float wetR = (lowR * lowGainR + highR * highGainR) * 1.18f;

            left = sanitize (dryL * (1.0f - mix) + wetL * mix);
            right = sanitize (dryR * (1.0f - mix) + wetR * mix);
        }
    }

private:
    double sr = 44100.0;
    Mode mode = Mode::DimensionChorus;
    double lfoPhase = 0.0;

    std::array<FractionalDelayLine, 2> chorusDelay;
    std::array<std::array<FirstOrderAllpass, 4>, 2> phaserAP;
    std::array<float, 2> phaserFbState {};
    std::array<OnePoleFilter, 2> tremSplit;

    OnePoleSmoother rateSmooth, depthSmooth, mixSmooth;
};

} // namespace lumina::dsp

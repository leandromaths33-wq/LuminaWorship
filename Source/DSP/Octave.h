#pragma once

#include "DspUtils.h"
#include <array>

namespace lumina::dsp
{
/**
 * Polyphonic-friendly Worship Octave / Sub-Bass Generator (POG / Luminary inspired).
 * Placed cleanly after Compressor and before Overdrive for rock-solid tracking:
 *   - Sub (-12st): warm dual-tap Hann-windowed 0.5x pitch shifter
 *   - Oct (+12st): airy dual-tap Hann-windowed 2.0x pitch shifter
 *   - Dry blend + Tone LPF shaping both octave voices
 * Real-time safe: zero heap allocations inside processStereo().
 */
class Octave
{
public:
    void prepare (double sampleRate)
    {
        sr = std::max (sampleRate, 8000.0);

        // ~92ms window gives smooth low-E2 tracking for Sub -1 and silky Oct +1
        subWindow = static_cast<float> (sr * 0.092);
        octWindow = static_cast<float> (sr * 0.068);
        const size_t cap = static_cast<size_t> (sr * 0.14) + 32;

        for (int ch = 0; ch < 2; ++ch)
        {
            buf[ch].prepare (cap);
            subLPF[ch].prepare (sr);
            subLPF[ch].setLowpass (1450.0f);
            octHPF[ch].prepare (sr);
            octHPF[ch].setLowpass (260.0f);
            octLPF[ch].prepare (sr);
            octLPF[ch].setLowpass (5200.0f);
            toneLPF[ch].prepare (sr);
            toneLPF[ch].setLowpass (4200.0f);
        }

        subSmooth.prepare (sr, 18.0f, 0.45f);
        octSmooth.prepare (sr, 18.0f, 0.35f);
        drySmooth.prepare (sr, 15.0f, 1.0f);
        mixGateSmooth.prepare (sr, 15.0f, 0.0f);
        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            buf[ch].reset();
            subLPF[ch].reset();
            octHPF[ch].reset();
            octLPF[ch].reset();
            toneLPF[ch].reset();
        }
        subPhase = 0.0f;
        octPhase = 0.0f;
    }

    void setParameters (float sub01, float oct01, float dry01, float tone01, bool bypassed) noexcept
    {
        subSmooth.setTarget (std::clamp (sub01, 0.0f, 1.0f));
        octSmooth.setTarget (std::clamp (oct01, 0.0f, 1.0f));
        drySmooth.setTarget (std::clamp (dry01, 0.0f, 1.0f));
        mixGateSmooth.setTarget (bypassed ? 0.0f : 1.0f);

        if (std::abs (tone01 - lastTone) > 0.005f)
        {
            lastTone = tone01;
            const float cutoff = 900.0f * std::pow (8500.0f / 900.0f, std::clamp (tone01, 0.0f, 1.0f));
            toneLPF[0].setLowpass (cutoff);
            toneLPF[1].setLowpass (cutoff);
        }
    }

    void processStereo (float& left, float& right, bool bypassed) noexcept
    {
        const float subAmt = subSmooth.getNext();
        const float octAmt = octSmooth.getNext();
        const float dryAmt = drySmooth.getNext();
        const float active = mixGateSmooth.getNext();

        // Keep delay buffers warm subtly only when active or ramping out
        if (bypassed && active < 0.0005f)
            return;

        buf[0].push (left);
        buf[1].push (right);

        // -12 semitones => read speed = 0.5x => delay grows at +0.5 sample/sample
        subPhase += 0.5f / subWindow;
        if (subPhase >= 1.0f)
            subPhase -= 1.0f;

        const float sp1 = subPhase;
        const float sp2 = (subPhase >= 0.5f) ? (subPhase - 0.5f) : (subPhase + 0.5f);
        const float sd1 = 8.0f + sp1 * subWindow;
        const float sd2 = 8.0f + sp2 * subWindow;
        const float sw1 = 0.5f - 0.5f * std::cos (static_cast<float> (kTwoPi) * sp1);
        const float sw2 = 0.5f - 0.5f * std::cos (static_cast<float> (kTwoPi) * sp2);

        // +12 semitones => read speed = 2.0x => delay shrinks at -1.0 sample/sample
        octPhase += 1.0f / octWindow;
        if (octPhase >= 1.0f)
            octPhase -= 1.0f;

        const float op1 = octPhase;
        const float op2 = (octPhase >= 0.5f) ? (octPhase - 0.5f) : (octPhase + 0.5f);
        const float od1 = 8.0f + (1.0f - op1) * octWindow;
        const float od2 = 8.0f + (1.0f - op2) * octWindow;
        const float ow1 = 0.5f - 0.5f * std::cos (static_cast<float> (kTwoPi) * op1);
        const float ow2 = 0.5f - 0.5f * std::cos (static_cast<float> (kTwoPi) * op2);

        float* chPtr[2] = { &left, &right };
        for (size_t ch = 0; ch < 2; ++ch)
        {
            const float dry = *chPtr[ch];

            float subVoice = buf[ch].readCubic (sd1) * sw1 + buf[ch].readCubic (sd2) * sw2;
            subVoice = subLPF[ch].processLowpass (subVoice) * 1.15f;

            float octVoice = buf[ch].readCubic (od1) * ow1 + buf[ch].readCubic (od2) * ow2;
            octVoice = octLPF[ch].processLowpass (octHPF[ch].processHighpass (octVoice)) * 0.92f;

            const float voices = toneLPF[ch].processLowpass (subVoice * subAmt + octVoice * octAmt);
            const float blended = dry * dryAmt + voices;

            *chPtr[ch] = sanitize (dry * (1.0f - active) + blended * active);
        }
    }

private:
    double sr = 44100.0;
    float subWindow = 4000.0f;
    float octWindow = 3000.0f;
    float subPhase = 0.0f;
    float octPhase = 0.0f;
    float lastTone = -1.0f;

    std::array<FractionalDelayLine, 2> buf;
    std::array<OnePoleFilter, 2> subLPF, octHPF, octLPF, toneLPF;
    OnePoleSmoother subSmooth, octSmooth, drySmooth, mixGateSmooth;
};

} // namespace lumina::dsp

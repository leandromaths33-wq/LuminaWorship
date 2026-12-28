#pragma once

#include "DspUtils.h"

namespace lumina::dsp
{
/**
 * 3-Mode Worship / Ambient Overdrive & Fuzz pedal with 2x oversampling:
 *   0 = Transparent (Bluesbreaker / Morning Glory style: open, chimey, touch-sensitive)
 *   1 = Mid-Hump    (Tube Screamer style: focused 720 Hz mids, smooth symmetrical soft clip)
 *   2 = Velvet Fuzz (warm vintage silicon/germanium inspired fuzz with thick sustain)
 */
class Overdrive
{
public:
    enum class Mode
    {
        Transparent = 0,
        MidHump = 1,
        VelvetFuzz = 2
    };

    void prepare (double sampleRate) noexcept
    {
        sr = std::max (sampleRate, 8000.0);
        preHPF[0].prepare (sr);
        preHPF[1].prepare (sr);
        midPeak[0].prepare (sr);
        midPeak[1].prepare (sr);
        toneLPF[0].prepare (sr);
        toneLPF[1].prepare (sr);
        dcBlock[0].prepare (sr);
        dcBlock[1].prepare (sr);

        driveSmooth.prepare (sr, 12.0f, 0.35f);
        toneSmooth.prepare (sr, 12.0f, 0.55f);
        levelSmooth.prepare (sr, 12.0f, 0.65f);
        reset();
    }

    void reset() noexcept
    {
        for (size_t ch = 0; ch < 2; ++ch)
        {
            preHPF[ch].reset();
            midPeak[ch].reset();
            toneLPF[ch].reset();
            dcBlock[ch].reset();
            os[ch].reset();
        }
        updateFilters (0.55f, currentMode);
    }

    void setParameters (int modeIdx, float drive01, float tone01, float level01) noexcept
    {
        const auto newMode = static_cast<Mode> (std::clamp (modeIdx, 0, 2));
        currentMode = newMode;
        driveSmooth.setTarget (std::clamp (drive01, 0.0f, 1.0f));
        toneSmooth.setTarget (std::clamp (tone01, 0.0f, 1.0f));
        levelSmooth.setTarget (std::clamp (level01, 0.0f, 1.0f));
    }

    void processStereo (float& left, float& right, bool bypassed) noexcept
    {
        const float drive = driveSmooth.getNext();
        const float tone = toneSmooth.getNext();
        const float level = levelSmooth.getNext();

        if (bypassed)
            return;

        if (std::abs (tone - lastTone) > 0.004f || currentMode != lastMode)
        {
            updateFilters (tone, currentMode);
            lastTone = tone;
            lastMode = currentMode;
        }

        // Musical exponential drive taper for finer low-gain control
        const float dCurve = std::pow (drive, 1.35f);

        float* chPtr[2] = { &left, &right };
        for (size_t ch = 0; ch < 2; ++ch)
        {
            float x = *chPtr[ch];
            x = preHPF[ch].process (x);
            x = midPeak[ch].process (x);

            float driven = 0.0f;
            switch (currentMode)
            {
                case Mode::Transparent:
                {
                    // Bluesbreaker / Morning Glory inspired: sparkles cleanly at low drive, sings smoothly pushed
                    const float gain = 1.0f + dCurve * 12.5f;
                    driven = os[ch].processSample (x * gain, [] (float s) noexcept {
                        return 0.68f * asymmetricClip (s * 0.78f, 0.07f) + 0.32f * std::tanh (s * 0.48f);
                    });
                    // Subtle clean blend keeps pick attack glassy
                    driven = driven * 0.82f + std::tanh (x * 1.15f) * 0.22f;
                    break;
                }

                case Mode::MidHump:
                {
                    // Smooth TS-style asymmetrical warmth (gentle compression, zero brittle fizz)
                    const float gain = 1.6f + dCurve * 24.0f;
                    driven = os[ch].processSample (x * gain, [] (float s) noexcept {
                        return 0.80f * std::tanh (s * 0.98f) + 0.20f * asymmetricClip (s * 0.90f, 0.05f);
                    });
                    driven *= 0.72f;
                    break;
                }

                case Mode::VelvetFuzz:
                {
                    // Thick warm fuzz balanced for worship shoegaze walls
                    const float gain = 3.2f + dCurve * 44.0f;
                    driven = os[ch].processSample (x * gain, [] (float s) noexcept {
                        const float shaped = asymmetricClip (s * 1.25f, 0.18f);
                        return std::tanh (shaped * 1.45f);
                    });
                    driven *= 0.62f;
                    break;
                }
            }

            driven = dcBlock[ch].process (driven);
            driven = toneLPF[ch].process (driven);

            // Musical level taper (unity around 0.55)
            const float outGain = level * 2.15f;
            *chPtr[ch] = sanitize (driven * outGain);
        }
    }

private:
    void updateFilters (float tone, Mode mode) noexcept
    {
        float hpfFreq = 90.0f;
        float midFreq = 720.0f;
        float midGain = 0.0f;
        float lpfMin = 1600.0f;
        float lpfMax = 7200.0f;

        switch (mode)
        {
            case Mode::Transparent:
                hpfFreq = 105.0f;
                midFreq = 1450.0f;
                midGain = 1.8f;
                lpfMin = 2400.0f;
                lpfMax = 8800.0f;
                break;

            case Mode::MidHump:
                hpfFreq = 310.0f; // classic TS bass tightening
                midFreq = 780.0f;
                midGain = 5.2f;
                lpfMin = 1450.0f;
                lpfMax = 4700.0f;
                break;

            case Mode::VelvetFuzz:
                hpfFreq = 95.0f;
                midFreq = 520.0f;
                midGain = 2.4f;
                lpfMin = 1050.0f;
                lpfMax = 3900.0f;
                break;
        }

        const float lpfFreq = lpfMin * std::pow (lpfMax / lpfMin, std::clamp (tone, 0.0f, 1.0f));
        for (size_t ch = 0; ch < 2; ++ch)
        {
            preHPF[ch].setCoefficients (Biquad::Type::Highpass, hpfFreq, 0.707f);
            midPeak[ch].setCoefficients (Biquad::Type::Peak, midFreq, 1.0f, midGain);
            toneLPF[ch].setCoefficients (Biquad::Type::Lowpass, lpfFreq, 0.707f);
        }
    }

    double sr = 44100.0;
    Mode currentMode = Mode::Transparent;
    Mode lastMode = Mode::Transparent;
    float lastTone = -1.0f;

    std::array<Biquad, 2> preHPF;
    std::array<Biquad, 2> midPeak;
    std::array<Biquad, 2> toneLPF;
    std::array<DCBlocker, 2> dcBlock;
    std::array<Oversampler2x, 2> os;

    OnePoleSmoother driveSmooth;
    OnePoleSmoother toneSmooth;
    OnePoleSmoother levelSmooth;
};

} // namespace lumina::dsp

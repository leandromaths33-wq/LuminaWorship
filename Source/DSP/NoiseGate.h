#pragma once

#include "DspUtils.h"

namespace lumina::dsp
{
/**
 * Smooth hysteresis noise gate designed for clean & ambient guitar.
 * Gentle downward expansion avoids abruptly chopping quiet volume swells.
 */
class NoiseGate
{
public:
    void prepare (double sampleRate) noexcept
    {
        sr = std::max (sampleRate, 8000.0);
        thresholdDb = -62.0f;
        releaseMs = 180.0f;
        attackCoeff = static_cast<float> (1.0 - std::exp (-1.0 / (0.0025 * sr)));
        updateRelease();
        detectorCoeff = static_cast<float> (1.0 - std::exp (-1.0 / (0.004 * sr)));
        reset();
    }

    void reset() noexcept
    {
        envelope = 0.0f;
        gateGain = 1.0f;
        isOpen = false;
        holdCounter = 0;
    }

    void setParameters (float threshDb, float relMs) noexcept
    {
        thresholdDb = std::clamp (threshDb, -90.0f, -20.0f);
        releaseMs = std::clamp (relMs, 20.0f, 1000.0f);
        updateRelease();
    }

    void processStereo (float& left, float& right, bool bypassed) noexcept
    {
        if (bypassed)
        {
            gateGain += 0.01f * (1.0f - gateGain);
            return;
        }

        const float peak = std::max (std::abs (left), std::abs (right));
        envelope += detectorCoeff * (peak - envelope);

        const float openThresh = dbToGain (thresholdDb);
        const float closeThresh = dbToGain (thresholdDb - 5.5f); // hysteresis prevents chatter

        if (envelope >= openThresh)
        {
            isOpen = true;
            holdCounter = static_cast<int> (sr * 0.025); // 25ms hold
        }
        else if (envelope < closeThresh)
        {
            if (holdCounter > 0)
                --holdCounter;
            else
                isOpen = false;
        }

        const float targetGain = isOpen ? 1.0f : 0.0f;
        const float coeff = (targetGain > gateGain) ? attackCoeff : releaseCoeff;
        gateGain += coeff * (targetGain - gateGain);
        gateGain = std::clamp (gateGain, 0.0f, 1.0f);

        // Smooth musical curve (square root keeps gentle sustain tail)
        const float g = gateGain * gateGain;
        left = sanitize (left * g);
        right = sanitize (right * g);
    }

    float getGainReductionDb() const noexcept
    {
        return gainToDb (std::max (gateGain * gateGain, 1.0e-4f));
    }

private:
    void updateRelease() noexcept
    {
        const double tau = std::max (0.005, releaseMs * 0.001 / 3.0);
        releaseCoeff = static_cast<float> (1.0 - std::exp (-1.0 / (tau * sr)));
    }

    double sr = 44100.0;
    float thresholdDb = -62.0f;
    float releaseMs = 180.0f;
    float detectorCoeff = 0.01f;
    float attackCoeff = 0.05f;
    float releaseCoeff = 0.001f;
    float envelope = 0.0f;
    float gateGain = 1.0f;
    int holdCounter = 0;
    bool isOpen = false;
};

} // namespace lumina::dsp

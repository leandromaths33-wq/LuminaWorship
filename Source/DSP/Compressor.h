#pragma once

#include "DspUtils.h"
#include <atomic>

namespace lumina::dsp
{
/**
 * Smooth optical/studio-style guitar compressor with parallel Blend control.
 * Great for evening out fingerpicking, clean chords, and sustaining worship swells.
 */
class Compressor
{
public:
    void prepare (double sampleRate) noexcept
    {
        sr = std::max (sampleRate, 8000.0);
        levelSmooth.prepare (sr, 12.0f, 1.0f);
        blendSmooth.prepare (sr, 12.0f, 1.0f);
        reset();
    }

    void reset() noexcept
    {
        envelopeDb = -96.0f;
        gainReductionDb.store (0.0f, std::memory_order_relaxed);
    }

    void setParameters (float threshDb, float ratioVal, float attackMs, float releaseMs,
                        float makeupDb, float blend01) noexcept
    {
        thresholdDb = std::clamp (threshDb, -48.0f, 0.0f);
        ratio = std::clamp (ratioVal, 1.0f, 12.0f);
        const float atkSec = std::clamp (attackMs, 1.0f, 120.0f) * 0.001f;
        const float relSec = std::clamp (releaseMs, 20.0f, 1200.0f) * 0.001f;
        attackCoeff = static_cast<float> (std::exp (-1.0 / (atkSec * sr)));
        releaseCoeff = static_cast<float> (std::exp (-1.0 / (relSec * sr)));
        levelSmooth.setTarget (dbToGain (std::clamp (makeupDb, -12.0f, 24.0f)));
        blendSmooth.setTarget (std::clamp (blend01, 0.0f, 1.0f));
    }

    void processStereo (float& left, float& right, bool bypassed) noexcept
    {
        const float makeup = levelSmooth.getNext();
        const float blend = blendSmooth.getNext();

        if (bypassed)
        {
            gainReductionDb.store (0.0f, std::memory_order_relaxed);
            return;
        }

        const float dryL = left;
        const float dryR = right;

        // Linked stereo detector (prevents image shifting)
        const float detector = std::max (std::abs (left), std::abs (right));
        const float detectorDb = gainToDb (detector);

        // Soft knee width (6 dB for transparent optical feel)
        constexpr float kneeDb = 6.0f;
        const float over = detectorDb - thresholdDb;
        float targetGrDb = 0.0f;

        if (over > -kneeDb * 0.5f && over < kneeDb * 0.5f)
        {
            const float x = over + kneeDb * 0.5f;
            targetGrDb = ((1.0f / ratio) - 1.0f) * (x * x) / (2.0f * kneeDb);
        }
        else if (over >= kneeDb * 0.5f)
        {
            targetGrDb = (1.0f / ratio - 1.0f) * over;
        }

        // Smooth gain reduction envelope (attack when GR deepens, release when recovering)
        const float coeff = (targetGrDb < envelopeDb) ? attackCoeff : releaseCoeff;
        envelopeDb = coeff * envelopeDb + (1.0f - coeff) * targetGrDb;
        envelopeDb = std::clamp (envelopeDb, -40.0f, 0.0f);

        const float compGain = dbToGain (envelopeDb) * makeup;
        const float wetL = left * compGain;
        const float wetR = right * compGain;

        left = sanitize (dryL * (1.0f - blend) + wetL * blend);
        right = sanitize (dryR * (1.0f - blend) + wetR * blend);

        gainReductionDb.store (-envelopeDb, std::memory_order_relaxed);
    }

    float getGainReductionDb() const noexcept
    {
        return gainReductionDb.load (std::memory_order_relaxed);
    }

private:
    double sr = 44100.0;
    float thresholdDb = -20.0f;
    float ratio = 3.5f;
    float attackCoeff = 0.99f;
    float releaseCoeff = 0.999f;
    float envelopeDb = 0.0f;
    OnePoleSmoother levelSmooth;
    OnePoleSmoother blendSmooth;
    std::atomic<float> gainReductionDb { 0.0f };
};

} // namespace lumina::dsp

#pragma once

#include "DspUtils.h"
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace lumina::dsp
{
struct TunerResult
{
    bool hasSignal = false;
    float frequencyHz = 0.0f;
    float cents = 0.0f;
    int midiNote = -1;
    float confidence = 0.0f;
    const char* noteName = "--";
    int octave = 0;
};

/**
 * Real-time safe guitar tuner using a lock-free SPSC ring buffer and YIN pitch detection.
 * Audio thread only calls pushSample() (O(1), lock-free, zero alloc).
 * UI thread calls analyze() at ~25-30 Hz.
 */
class Tuner
{
public:
    static constexpr size_t kRingCapacity = 16384;
    static constexpr size_t kMask = kRingCapacity - 1;

    void prepare (double sampleRate)
    {
        sr = std::max (sampleRate, 8000.0);
        // Analysis window needs >= 2 periods of low E2 (82.4 Hz) -> ~24.3ms * 2 = 49ms
        // Choose ~2048 at 44.1/48k, scaled gently with sample rate (capped at 4096)
        analysisSize = std::clamp<size_t> (static_cast<size_t> (sr * 0.055), 1024, 4096);
        diffBuffer.assign (analysisSize / 2, 0.0f);
        cmndBuffer.assign (analysisSize / 2, 0.0f);
        frameBuffer.assign (analysisSize, 0.0f);
        reset();
    }

    void reset() noexcept
    {
        ring.fill (0.0f);
        writeIndex.store (0, std::memory_order_release);
        smoothedFreq = 0.0f;
    }

    /** Audio-thread safe: push mono sample. */
    void pushSample (float x) noexcept
    {
        const size_t w = writeIndex.load (std::memory_order_relaxed);
        ring[w & kMask] = sanitize (x);
        writeIndex.store (w + 1, std::memory_order_release);
    }

    /** Message-thread / test safe: run YIN pitch estimation on most recent window. */
    TunerResult analyze()
    {
        TunerResult res;
        if (analysisSize < 512)
            return res;

        const size_t w = writeIndex.load (std::memory_order_acquire);
        if (w < analysisSize)
            return res;

        // Copy most recent window (benign overwrite is acceptable for tuner visual readout)
        float sumSq = 0.0f;
        const size_t start = w - analysisSize;
        for (size_t i = 0; i < analysisSize; ++i)
        {
            const float s = ring[(start + i) & kMask];
            frameBuffer[i] = s;
            sumSq += s * s;
        }

        const float rms = std::sqrt (sumSq / static_cast<float> (analysisSize));
        if (rms < 0.0025f) // ~ -52 dBFS threshold
        {
            smoothedFreq = 0.0f;
            return res;
        }

        // Guitar range: Drop B / low C (~60 Hz) up to ~1400 Hz (high frets)
        const size_t minLag = std::max<size_t> (2, static_cast<size_t> (sr / 1400.0));
        const size_t maxLag = std::min<size_t> (analysisSize / 2 - 2, static_cast<size_t> (sr / 55.0));
        if (maxLag <= minLag + 2)
            return res;

        // YIN Step 1: Difference function d(tau)
        const size_t halfN = analysisSize / 2;
        std::fill (diffBuffer.begin(), diffBuffer.end(), 0.0f);
        for (size_t tau = 1; tau <= maxLag + 1; ++tau)
        {
            float sum = 0.0f;
            for (size_t j = 0; j < halfN; ++j)
            {
                const float delta = frameBuffer[j] - frameBuffer[j + tau];
                sum += delta * delta;
            }
            diffBuffer[tau] = sum;
        }

        // YIN Step 2: Cumulative mean normalized difference function (CMND)
        cmndBuffer[0] = 1.0f;
        float runningSum = 0.0f;
        for (size_t tau = 1; tau <= maxLag + 1; ++tau)
        {
            runningSum += diffBuffer[tau];
            cmndBuffer[tau] = (runningSum > 1.0e-12f)
                                  ? diffBuffer[tau] * static_cast<float> (tau) / runningSum
                                  : 1.0f;
        }

        // YIN Step 3: Absolute threshold
        constexpr float kThreshold = 0.16f;
        size_t tauEstimate = 0;
        for (size_t tau = minLag; tau <= maxLag; ++tau)
        {
            if (cmndBuffer[tau] < kThreshold)
            {
                while (tau + 1 <= maxLag && cmndBuffer[tau + 1] < cmndBuffer[tau])
                    ++tau;
                tauEstimate = tau;
                break;
            }
        }

        // Fallback to global minimum if slightly above threshold (helps low wound strings / high gain)
        if (tauEstimate == 0)
        {
            float bestVal = 1.0f;
            for (size_t tau = minLag; tau <= maxLag; ++tau)
            {
                if (cmndBuffer[tau] < bestVal)
                {
                    bestVal = cmndBuffer[tau];
                    tauEstimate = tau;
                }
            }
            if (bestVal > 0.35f)
                return res;
        }

        // YIN Step 4: Parabolic interpolation around tauEstimate
        float betterTau = static_cast<float> (tauEstimate);
        if (tauEstimate > 1 && tauEstimate + 1 < cmndBuffer.size())
        {
            const float s0 = cmndBuffer[tauEstimate - 1];
            const float s1 = cmndBuffer[tauEstimate];
            const float s2 = cmndBuffer[tauEstimate + 1];
            const float denom = 2.0f * (2.0f * s1 - s2 - s0);
            if (std::abs (denom) > 1.0e-7f)
                betterTau += (s2 - s0) / denom;
        }

        const float rawFreq = static_cast<float> (sr / std::max (betterTau, 1.0f));
        if (rawFreq < 50.0f || rawFreq > 1500.0f)
            return res;

        // Gentle exponential smoothing for rock-steady needle readout
        if (smoothedFreq > 0.0f && std::abs (rawFreq - smoothedFreq) / smoothedFreq < 0.04f)
            smoothedFreq = 0.65f * smoothedFreq + 0.35f * rawFreq;
        else
            smoothedFreq = rawFreq;

        const float midiFloat = 69.0f + 12.0f * std::log2 (smoothedFreq / 440.0f);
        const int midiNearest = static_cast<int> (std::lround (midiFloat));
        const float cents = (midiFloat - static_cast<float> (midiNearest)) * 100.0f;

        static constexpr const char* kNoteNames[12] = {
            "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
        };
        const int noteIdx = ((midiNearest % 12) + 12) % 12;

        res.hasSignal = true;
        res.frequencyHz = smoothedFreq;
        res.midiNote = midiNearest;
        res.cents = std::clamp (cents, -50.0f, 50.0f);
        res.confidence = std::clamp (1.0f - cmndBuffer[tauEstimate], 0.0f, 1.0f);
        res.noteName = kNoteNames[noteIdx];
        res.octave = (midiNearest / 12) - 1;
        return res;
    }

private:
    double sr = 44100.0;
    size_t analysisSize = 2400;
    std::array<float, kRingCapacity> ring {};
    std::atomic<size_t> writeIndex { 0 };
    std::vector<float> frameBuffer;
    std::vector<float> diffBuffer;
    std::vector<float> cmndBuffer;
    float smoothedFreq = 0.0f;
};

} // namespace lumina::dsp

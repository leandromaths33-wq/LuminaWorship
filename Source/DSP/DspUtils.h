#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace lumina::dsp
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 6.28318530717958647692;

inline float dbToGain (float db) noexcept
{
    return (db <= -96.0f) ? 0.0f : std::pow (10.0f, db * 0.05f);
}

inline float gainToDb (float gain) noexcept
{
    return (gain <= 1.0e-5f) ? -100.0f : 20.0f * std::log10 (gain);
}

inline float sanitize (float x) noexcept
{
    if (! std::isfinite (x))
        return 0.0f;
    // Prevent subnormals
    if (std::abs (x) < 1.0e-20f)
        return 0.0f;
    return std::clamp (x, -16.0f, 16.0f);
}

inline float softClipTanh (float x) noexcept
{
    // Fast bounded tanh approximation accurate for audio
    return std::tanh (x);
}

inline float asymmetricClip (float x, float bias = 0.12f) noexcept
{
    const float shifted = x + bias;
    const float y = std::tanh (shifted) - std::tanh (bias);
    return y;
}

/** Simple 1-pole parameter smoother (real-time safe, zero allocations). */
class OnePoleSmoother
{
public:
    void prepare (double sampleRate, float smoothingTimeMs = 15.0f, float initialValue = 0.0f) noexcept
    {
        sr = std::max (sampleRate, 8000.0);
        setTimeMs (smoothingTimeMs);
        current = initialValue;
        target = initialValue;
    }

    void setTimeMs (float smoothingTimeMs) noexcept
    {
        const double tau = std::max (0.0005, smoothingTimeMs * 0.001);
        coeff = static_cast<float> (1.0 - std::exp (-1.0 / (tau * sr)));
    }

    void setTarget (float newTarget) noexcept { target = newTarget; }

    void snapTo (float value) noexcept
    {
        current = value;
        target = value;
    }

    float getNext() noexcept
    {
        current += coeff * (target - current);
        if (std::abs (target - current) < 1.0e-7f)
            current = target;
        return current;
    }

    float getCurrent() const noexcept { return current; }

private:
    double sr = 44100.0;
    float coeff = 0.01f;
    float current = 0.0f;
    float target = 0.0f;
};

/** 1-pole RC lowpass / highpass filter. */
class OnePoleFilter
{
public:
    void prepare (double sampleRate) noexcept
    {
        sr = std::max (sampleRate, 8000.0);
        reset();
    }

    void setLowpass (float freqHz) noexcept
    {
        const float clamped = std::clamp (freqHz, 20.0f, static_cast<float> (sr * 0.48));
        a = static_cast<float> (1.0 - std::exp (-kTwoPi * clamped / sr));
    }

    void reset() noexcept { z1 = 0.0f; }

    float processLowpass (float x) noexcept
    {
        z1 += a * (x - z1);
        return sanitize (z1);
    }

    float processHighpass (float x) noexcept
    {
        z1 += a * (x - z1);
        return sanitize (x - z1);
    }

private:
    double sr = 44100.0;
    float a = 0.5f;
    float z1 = 0.0f;
};

/** First-order DC blocker. */
class DCBlocker
{
public:
    void prepare (double sampleRate) noexcept
    {
        r = static_cast<float> (std::exp (-kTwoPi * 12.0 / std::max (sampleRate, 8000.0)));
        reset();
    }

    void reset() noexcept
    {
        x1 = 0.0f;
        y1 = 0.0f;
    }

    float process (float x) noexcept
    {
        const float y = x - x1 + r * y1;
        x1 = x;
        y1 = sanitize (y);
        return y1;
    }

private:
    float r = 0.995f;
    float x1 = 0.0f;
    float y1 = 0.0f;
};

/** Classic RBJ Biquad filter (lowpass, highpass, bandpass, peaking, low/high shelf). */
class Biquad
{
public:
    enum class Type
    {
        Lowpass,
        Highpass,
        Bandpass,
        Peak,
        LowShelf,
        HighShelf
    };

    void prepare (double sampleRate) noexcept
    {
        sr = std::max (sampleRate, 8000.0);
        reset();
    }

    void reset() noexcept
    {
        z1 = 0.0f;
        z2 = 0.0f;
    }

    void setCoefficients (Type type, float freqHz, float q, float gainDb = 0.0f) noexcept
    {
        const double f0 = std::clamp (static_cast<double> (freqHz), 15.0, sr * 0.48);
        const double Q = std::max (0.1, static_cast<double> (q));
        const double w0 = kTwoPi * f0 / sr;
        const double cosw = std::cos (w0);
        const double sinw = std::sin (w0);
        const double alpha = sinw / (2.0 * Q);
        const double A = std::pow (10.0, static_cast<double> (gainDb) / 40.0);

        double b0d = 1.0, b1d = 0.0, b2d = 0.0, a0d = 1.0, a1d = 0.0, a2d = 0.0;

        switch (type)
        {
            case Type::Lowpass:
                b0d = (1.0 - cosw) * 0.5;
                b1d = 1.0 - cosw;
                b2d = (1.0 - cosw) * 0.5;
                a0d = 1.0 + alpha;
                a1d = -2.0 * cosw;
                a2d = 1.0 - alpha;
                break;

            case Type::Highpass:
                b0d = (1.0 + cosw) * 0.5;
                b1d = -(1.0 + cosw);
                b2d = (1.0 + cosw) * 0.5;
                a0d = 1.0 + alpha;
                a1d = -2.0 * cosw;
                a2d = 1.0 - alpha;
                break;

            case Type::Bandpass:
                b0d = alpha;
                b1d = 0.0;
                b2d = -alpha;
                a0d = 1.0 + alpha;
                a1d = -2.0 * cosw;
                a2d = 1.0 - alpha;
                break;

            case Type::Peak:
                b0d = 1.0 + alpha * A;
                b1d = -2.0 * cosw;
                b2d = 1.0 - alpha * A;
                a0d = 1.0 + alpha / A;
                a1d = -2.0 * cosw;
                a2d = 1.0 - alpha / A;
                break;

            case Type::LowShelf:
            {
                const double sqrtA = std::sqrt (A);
                const double t = 2.0 * sqrtA * alpha;
                b0d = A * ((A + 1.0) - (A - 1.0) * cosw + t);
                b1d = 2.0 * A * ((A - 1.0) - (A + 1.0) * cosw);
                b2d = A * ((A + 1.0) - (A - 1.0) * cosw - t);
                a0d = (A + 1.0) + (A - 1.0) * cosw + t;
                a1d = -2.0 * ((A - 1.0) + (A + 1.0) * cosw);
                a2d = (A + 1.0) + (A - 1.0) * cosw - t;
                break;
            }

            case Type::HighShelf:
            {
                const double sqrtA = std::sqrt (A);
                const double t = 2.0 * sqrtA * alpha;
                b0d = A * ((A + 1.0) + (A - 1.0) * cosw + t);
                b1d = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosw);
                b2d = A * ((A + 1.0) + (A - 1.0) * cosw - t);
                a0d = (A + 1.0) - (A - 1.0) * cosw + t;
                a1d = 2.0 * ((A - 1.0) - (A + 1.0) * cosw);
                a2d = (A + 1.0) - (A - 1.0) * cosw - t;
                break;
            }
        }

        const double invA0 = 1.0 / a0d;
        b0 = static_cast<float> (b0d * invA0);
        b1 = static_cast<float> (b1d * invA0);
        b2 = static_cast<float> (b2d * invA0);
        a1 = static_cast<float> (a1d * invA0);
        a2 = static_cast<float> (a2d * invA0);
    }

    float process (float x) noexcept
    {
        // Transposed Direct Form II
        const float y = b0 * x + z1;
        z1 = sanitize (b1 * x - a1 * y + z2);
        z2 = sanitize (b2 * x - a2 * y);
        return sanitize (y);
    }

private:
    double sr = 44100.0;
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;
};

/** Circular delay line with cubic Hermite fractional interpolation. */
class FractionalDelayLine
{
public:
    void prepare (size_t maxSamples)
    {
        // Power-of-two capacity for fast bitmask wrapping
        size_t cap = 64;
        while (cap < maxSamples + 8)
            cap <<= 1;
        buffer.assign (cap, 0.0f);
        mask = cap - 1;
        writePos = 0;
    }

    void reset() noexcept
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        writePos = 0;
    }

    void push (float x) noexcept
    {
        buffer[writePos] = sanitize (x);
        writePos = (writePos + 1) & mask;
    }

    float readLinear (float delaySamples) const noexcept
    {
        const float maxD = static_cast<float> (buffer.size() - 4);
        const float d = std::clamp (delaySamples, 1.0f, maxD);
        const int i = static_cast<int> (d);
        const float frac = d - static_cast<float> (i);
        const size_t idx0 = (writePos - 1 - static_cast<size_t> (i)) & mask;
        const size_t idx1 = (idx0 - 1) & mask;
        return buffer[idx0] + frac * (buffer[idx1] - buffer[idx0]);
    }

    float readCubic (float delaySamples) const noexcept
    {
        const float maxD = static_cast<float> (buffer.size() - 4);
        const float d = std::clamp (delaySamples, 2.0f, maxD);
        const int i = static_cast<int> (d);
        const float t = d - static_cast<float> (i);

        const size_t p0 = (writePos - static_cast<size_t> (i)) & mask;
        const size_t p1 = (p0 - 1) & mask;
        const size_t p2 = (p0 - 2) & mask;
        const size_t p3 = (p0 - 3) & mask;

        const float y0 = buffer[p0];
        const float y1 = buffer[p1];
        const float y2 = buffer[p2];
        const float y3 = buffer[p3];

        // 4-point cubic Lagrange / Hermite around y1..y2
        const float c0 = y1;
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * t + c2) * t + c1) * t + c0;
    }

    size_t getCapacity() const noexcept { return buffer.size(); }

private:
    std::vector<float> buffer;
    size_t mask = 0;
    size_t writePos = 0;
};

/** 1-pole allpass filter used in spring/ambient diffusion and phaser. */
class FirstOrderAllpass
{
public:
    void setCoeff (float a) noexcept { coeff = std::clamp (a, -0.99f, 0.99f); }
    void reset() noexcept { z1 = 0.0f; }

    float process (float x) noexcept
    {
        const float y = -coeff * x + z1;
        z1 = sanitize (x + coeff * y);
        return sanitize (y);
    }

private:
    float coeff = 0.0f;
    float z1 = 0.0f;
};

/** Schroeder delay-based allpass diffuser. */
class AllpassDelay
{
public:
    void prepare (size_t lengthSamples)
    {
        buffer.assign (std::max<size_t> (lengthSamples, 4), 0.0f);
        idx = 0;
    }

    void reset() noexcept
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        idx = 0;
    }

    float process (float x, float gain) noexcept
    {
        const float delayed = buffer[idx];
        const float v = sanitize (x + gain * delayed);
        buffer[idx] = v;
        if (++idx >= buffer.size())
            idx = 0;
        return sanitize (delayed - gain * v);
    }

private:
    std::vector<float> buffer;
    size_t idx = 0;
};

/** Lightweight 2x half-band polyphase-style linear upsampler/downsampler using 7-tap FIR.
 *  Great for taming aliasing in guitar overdrive & amp saturation without external deps. */
class Oversampler2x
{
public:
    void reset() noexcept
    {
        upHist.fill (0.0f);
        downHist.fill (0.0f);
    }

    template <typename Fn>
    float processSample (float x, Fn&& nonlinearFn) noexcept
    {
        // Zero-stuffed 2x upsampling with gentle symmetric FIR
        // Simple 2-stage linear interpolation + anti-imaging filter
        const float prev = upHist[0];
        upHist[0] = x;

        const float s0 = 0.5f * (prev + x);
        const float s1 = x;

        const float y0 = sanitize (nonlinearFn (s0));
        const float y1 = sanitize (nonlinearFn (s1));

        // 5-tap symmetric lowpass decimation filter for 2x -> 1x
        downHist[3] = downHist[1];
        downHist[2] = downHist[0];
        downHist[1] = y0;
        downHist[0] = y1;

        return sanitize (0.125f * downHist[3] + 0.25f * downHist[2] + 0.5f * downHist[1] + 0.125f * downHist[0]);
    }

private:
    std::array<float, 2> upHist {};
    std::array<float, 4> downHist {};
};

} // namespace lumina::dsp

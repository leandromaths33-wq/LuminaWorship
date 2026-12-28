#pragma once

#include "DspUtils.h"

namespace lumina::dsp
{
/**
 * Worship & Ambient Guitar Amp + Cabinet Simulator.
 * Amp Models:
 *   0 = Chime 30   (Vox AC30 Top Boost inspired — sparkling chime, warm harmonic breakup)
 *   1 = Twin Clean (Fender Twin Reverb inspired — high headroom, crystalline lows/highs, mid scoop)
 *   2 = Boutique   (Dumble/Matchless inspired — lush midrange bloom, silky edge-of-breakup)
 *
 * Built-in Cabinet Voicings (used when not replaced by a Custom WAV/AIFF IR in PluginProcessor):
 *   0 = 2x12 Alnico Blue (chimey, woody, iconic worship voicing)
 *   1 = 2x12 Jensen Clean (open, airy, crystalline clean)
 *   2 = 4x12 Warm (full low-end, smooth rolled highs)
 *   3 = Custom IR (bypass built-in curve so external Convolution IR runs cleanly)
 */
class AmpCabSim
{
public:
    enum class AmpModel
    {
        Chime30 = 0,
        TwinClean = 1,
        Boutique = 2
    };

    enum class CabModel
    {
        Alnico2x12 = 0,
        Jensen2x12 = 1,
        Warm4x12 = 2,
        CustomIR = 3
    };

    void prepare (double sampleRate) noexcept
    {
        sr = std::max (sampleRate, 8000.0);
        for (int ch = 0; ch < 2; ++ch)
        {
            preHPF[ch].prepare (sr);
            brightPeak[ch].prepare (sr);
            bassFilter[ch].prepare (sr);
            midFilter[ch].prepare (sr);
            trebleFilter[ch].prepare (sr);
            presenceFilter[ch].prepare (sr);
            dcBlock[ch].prepare (sr);

            // Built-in cab filter chain (HPF + low resonance + mid voice + speaker LPF + mic notch)
            cabHPF[ch].prepare (sr);
            cabResPeak[ch].prepare (sr);
            cabMidVoice[ch].prepare (sr);
            cabLPF1[ch].prepare (sr);
            cabLPF2[ch].prepare (sr);
            cabNotch[ch].prepare (sr);

            os[ch].reset();
            sagEnv[ch] = 0.0f;
        }

        gainSmooth.prepare (sr, 12.0f, 0.35f);
        bassSmooth.prepare (sr, 15.0f, 0.5f);
        midSmooth.prepare (sr, 15.0f, 0.5f);
        trebleSmooth.prepare (sr, 15.0f, 0.55f);
        presenceSmooth.prepare (sr, 15.0f, 0.5f);
        masterSmooth.prepare (sr, 12.0f, 0.65f);

        sagAtk = static_cast<float> (1.0 - std::exp (-1.0 / (0.015 * sr)));
        sagRel = static_cast<float> (1.0 - std::exp (-1.0 / (0.140 * sr)));

        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            preHPF[ch].reset();
            brightPeak[ch].reset();
            bassFilter[ch].reset();
            midFilter[ch].reset();
            trebleFilter[ch].reset();
            presenceFilter[ch].reset();
            dcBlock[ch].reset();
            cabHPF[ch].reset();
            cabResPeak[ch].reset();
            cabMidVoice[ch].reset();
            cabLPF1[ch].reset();
            cabLPF2[ch].reset();
            cabNotch[ch].reset();
            os[ch].reset();
            sagEnv[ch] = 0.0f;
        }
        updateAmpVoicing();
        updateCabVoicing();
    }

    void setAmpParameters (int modelIdx, float gain01, float bass01, float mid01,
                           float treble01, float presence01, float master01) noexcept
    {
        ampModel = static_cast<AmpModel> (std::clamp (modelIdx, 0, 2));
        gainSmooth.setTarget (std::clamp (gain01, 0.0f, 1.0f));
        bassSmooth.setTarget (std::clamp (bass01, 0.0f, 1.0f));
        midSmooth.setTarget (std::clamp (mid01, 0.0f, 1.0f));
        trebleSmooth.setTarget (std::clamp (treble01, 0.0f, 1.0f));
        presenceSmooth.setTarget (std::clamp (presence01, 0.0f, 1.0f));
        masterSmooth.setTarget (std::clamp (master01, 0.0f, 1.0f));
    }

    void setCabParameters (int cabIdx, bool bypassed) noexcept
    {
        cabModel = static_cast<CabModel> (std::clamp (cabIdx, 0, 3));
        cabBypassed = bypassed;
    }

    void processAmpStereo (float& left, float& right, bool ampBypassed) noexcept
    {
        const float gain = gainSmooth.getNext();
        const float bass = bassSmooth.getNext();
        const float mid = midSmooth.getNext();
        const float treble = trebleSmooth.getNext();
        const float pres = presenceSmooth.getNext();
        const float master = masterSmooth.getNext();

        if (ampBypassed)
            return;

        if (ampModel != lastAmpModel ||
            std::abs (bass - lastBass) > 0.004f ||
            std::abs (mid - lastMid) > 0.004f ||
            std::abs (treble - lastTreble) > 0.004f ||
            std::abs (pres - lastPres) > 0.004f)
        {
            lastAmpModel = ampModel;
            lastBass = bass;
            lastMid = mid;
            lastTreble = treble;
            lastPres = pres;
            updateAmpVoicing();
        }

        float preampDrive = 1.0f;
        float tubeBias = 0.08f;
        float powerDrive = 1.0f;
        float outputComp = 0.65f;

        switch (ampModel)
        {
            case AmpModel::Chime30:
                preampDrive = 0.85f + gain * 9.5f;
                tubeBias = 0.14f; // EL84 chimey even harmonics
                powerDrive = 1.05f + gain * 1.3f;
                outputComp = 0.72f;
                break;

            case AmpModel::TwinClean:
                preampDrive = 0.65f + gain * 5.2f;
                tubeBias = 0.05f; // 6L6 high clean headroom
                powerDrive = 0.80f + gain * 0.65f;
                outputComp = 0.88f;
                break;

            case AmpModel::Boutique:
                preampDrive = 1.0f + gain * 12.5f;
                tubeBias = 0.10f; // smooth cascading saturation
                powerDrive = 1.15f + gain * 1.55f;
                outputComp = 0.66f;
                break;
        }

        float* chPtr[2] = { &left, &right };
        for (int ch = 0; ch < 2; ++ch)
        {
            float x = *chPtr[ch];
            x = preHPF[ch].process (x);
            x = brightPeak[ch].process (x);

            // Power supply sag simulation (gentle dynamic touch response)
            const float absX = std::abs (x);
            const float sCoeff = (absX > sagEnv[ch]) ? sagAtk : sagRel;
            sagEnv[ch] += sCoeff * (absX - sagEnv[ch]);
            const float sagMod = 1.0f - std::clamp (sagEnv[ch] * 0.18f, 0.0f, 0.22f);

            // 2x oversampled dual-stage tube preamp + power stage
            float y = os[ch].processSample (x * preampDrive * sagMod, [tubeBias, powerDrive] (float s) noexcept {
                // Stage 1: Class-A/B preamp grid conduction
                const float stage1 = asymmetricClip (s, tubeBias);
                // Stage 2: Smooth power tube saturation
                return std::tanh (stage1 * powerDrive);
            });

            y = dcBlock[ch].process (y);

            // 3-band tone stack + presence
            y = bassFilter[ch].process (y);
            y = midFilter[ch].process (y);
            y = trebleFilter[ch].process (y);
            y = presenceFilter[ch].process (y);

            // Master volume (unity around 0.6)
            const float masterGain = master * 1.85f * outputComp;
            *chPtr[ch] = sanitize (y * masterGain);
        }
    }

    void processBuiltInCabStereo (float& left, float& right) noexcept
    {
        if (cabBypassed || cabModel == CabModel::CustomIR)
            return;

        if (cabModel != lastCabModel)
        {
            lastCabModel = cabModel;
            updateCabVoicing();
        }

        float* chPtr[2] = { &left, &right };
        for (int ch = 0; ch < 2; ++ch)
        {
            float x = *chPtr[ch];
            x = cabHPF[ch].process (x);
            x = cabResPeak[ch].process (x);
            x = cabMidVoice[ch].process (x);
            x = cabNotch[ch].process (x);
            x = cabLPF1[ch].process (x);
            x = cabLPF2[ch].process (x);
            *chPtr[ch] = sanitize (x * 1.15f);
        }
    }

private:
    void updateAmpVoicing() noexcept
    {
        float hpf = 75.0f;
        float brightF = 2900.0f, brightG = 2.0f;
        float bassF = 115.0f, bassBase = 0.0f;
        float midF = 680.0f, midBase = 0.0f;
        float trebF = 2800.0f, trebBase = 0.0f;
        float presF = 4800.0f;

        switch (ampModel)
        {
            case AmpModel::Chime30:
                hpf = 92.0f;
                brightF = 2950.0f;
                brightG = 2.8f;
                bassF = 128.0f;
                bassBase = -0.5f;
                midF = 800.0f;
                midBase = 1.6f;
                trebF = 2750.0f;
                trebBase = 1.4f;
                presF = 4400.0f;
                break;

            case AmpModel::TwinClean:
                hpf = 58.0f;
                brightF = 3650.0f;
                brightG = 2.4f;
                bassF = 102.0f;
                bassBase = 2.0f;
                midF = 510.0f;
                midBase = -2.6f; // classic Fender mid scoop
                trebF = 3150.0f;
                trebBase = 1.2f;
                presF = 5000.0f;
                break;

            case AmpModel::Boutique:
                hpf = 76.0f;
                brightF = 2350.0f;
                brightG = 1.6f;
                bassF = 118.0f;
                bassBase = 1.0f;
                midF = 740.0f;
                midBase = 2.8f; // velvety boutique bloom
                trebF = 2650.0f;
                trebBase = 0.6f;
                presF = 4100.0f;
                break;
        }

        const float bassDb = bassBase + (lastBass < 0.0f ? 0.0f : (lastBass - 0.5f) * 18.0f);
        const float midDb = midBase + (lastMid < 0.0f ? 0.0f : (lastMid - 0.5f) * 16.0f);
        const float trebDb = trebBase + (lastTreble < 0.0f ? 0.0f : (lastTreble - 0.5f) * 18.0f);
        const float presDb = (lastPres < 0.0f ? 0.0f : (lastPres - 0.5f) * 12.0f);

        for (size_t ch = 0; ch < 2; ++ch)
        {
            preHPF[ch].setCoefficients (Biquad::Type::Highpass, hpf, 0.707f);
            brightPeak[ch].setCoefficients (Biquad::Type::Peak, brightF, 0.9f, brightG);
            bassFilter[ch].setCoefficients (Biquad::Type::LowShelf, bassF, 0.7f, bassDb);
            midFilter[ch].setCoefficients (Biquad::Type::Peak, midF, 0.85f, midDb);
            trebleFilter[ch].setCoefficients (Biquad::Type::HighShelf, trebF, 0.7f, trebDb);
            presenceFilter[ch].setCoefficients (Biquad::Type::HighShelf, presF, 0.8f, presDb);
        }
    }

    void updateCabVoicing() noexcept
    {
        float hpf = 85.0f;
        float resF = 110.0f, resG = 3.5f;
        float midF = 1800.0f, midG = 2.0f;
        float notchF = 420.0f, notchG = -2.5f;
        float lpf = 5000.0f;

        switch (cabModel)
        {
            case CabModel::Alnico2x12: // Celestion Alnico Blue inspired
                hpf = 88.0f;
                resF = 122.0f; resG = 3.6f;
                midF = 2350.0f; midG = 3.2f;
                notchF = 500.0f; notchG = -3.0f;
                lpf = 5400.0f;
                break;

            case CabModel::Jensen2x12: // Open-back crystalline clean
                hpf = 70.0f;
                resF = 108.0f; resG = 4.0f;
                midF = 1900.0f; midG = 1.8f;
                notchF = 400.0f; notchG = -3.5f;
                lpf = 6100.0f;
                break;

            case CabModel::Warm4x12: // Closed-back smooth warmth
                hpf = 66.0f;
                resF = 96.0f; resG = 4.8f;
                midF = 1350.0f; midG = 2.4f;
                notchF = 380.0f; notchG = -2.4f;
                lpf = 4250.0f;
                break;

            case CabModel::CustomIR:
                return;
        }

        for (size_t ch = 0; ch < 2; ++ch)
        {
            cabHPF[ch].setCoefficients (Biquad::Type::Highpass, hpf, 0.78f);
            cabResPeak[ch].setCoefficients (Biquad::Type::Peak, resF, 1.8f, resG);
            cabMidVoice[ch].setCoefficients (Biquad::Type::Peak, midF, 1.1f, midG);
            cabNotch[ch].setCoefficients (Biquad::Type::Peak, notchF, 1.5f, notchG);
            cabLPF1[ch].setCoefficients (Biquad::Type::Lowpass, lpf, 0.85f);
            cabLPF2[ch].setCoefficients (Biquad::Type::Lowpass, lpf * 1.15f, 0.65f);
        }
    }

    double sr = 44100.0;
    AmpModel ampModel = AmpModel::Chime30;
    AmpModel lastAmpModel = AmpModel::Chime30;
    CabModel cabModel = CabModel::Alnico2x12;
    CabModel lastCabModel = CabModel::Alnico2x12;
    bool cabBypassed = false;

    float lastBass = -1.0f, lastMid = -1.0f, lastTreble = -1.0f, lastPres = -1.0f;

    std::array<Biquad, 2> preHPF, brightPeak, bassFilter, midFilter, trebleFilter, presenceFilter;
    std::array<Biquad, 2> cabHPF, cabResPeak, cabMidVoice, cabNotch, cabLPF1, cabLPF2;
    std::array<DCBlocker, 2> dcBlock;
    std::array<Oversampler2x, 2> os;
    std::array<float, 2> sagEnv {};
    float sagAtk = 0.005f, sagRel = 0.0005f;

    OnePoleSmoother gainSmooth, bassSmooth, midSmooth, trebleSmooth, presenceSmooth, masterSmooth;
};

} // namespace lumina::dsp

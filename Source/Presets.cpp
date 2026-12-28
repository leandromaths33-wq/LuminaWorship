#include "Presets.h"
#include "Parameters.h"

namespace lumina::presets
{
using namespace lumina::params;

const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> kPresets = {
        {
            "Sunday Shimmer",
            "Chime 30 + Transparent Drive + Dotted-8th Ping-Pong + Silky Shimmer",
            {
                { gateBypass, 0.0f }, { gateThresh, -66.0f }, { gateRelease, 220.0f },
                { compBypass, 0.0f }, { compThresh, -22.0f }, { compRatio, 3.5f }, { compAttack, 18.0f }, { compRelease, 210.0f }, { compMakeup, 4.0f }, { compBlend, 75.0f },
                { octBypass, 1.0f }, { octSub, 30.0f }, { octUp, 28.0f }, { octDry, 100.0f }, { octTone, 58.0f },
                { odBypass, 0.0f }, { odMode, 0.0f }, { odDrive, 26.0f }, { odTone, 64.0f }, { odLevel, 58.0f },
                { ampBypass, 0.0f }, { ampModel, 0.0f }, { ampGain, 36.0f }, { ampBass, 46.0f }, { ampMid, 52.0f }, { ampTreble, 62.0f }, { ampPresence, 56.0f }, { ampMaster, 65.0f },
                { cabBypass, 0.0f }, { cabModel, 0.0f },
                { modBypass, 1.0f }, { modMode, 0.0f }, { modRate, 0.35f }, { modDepth, 48.0f }, { modMix, 38.0f },
                { dlyBypass, 0.0f }, { dlyMode, 1.0f }, { dlySync, 1.0f }, { dlyDivision, 1.0f }, { dlyTimeMs, 375.0f }, { dlyFeedback, 46.0f }, { dlyMod, 28.0f }, { dlyTone, 52.0f }, { dlyMix, 34.0f }, { dlyTrails, 1.0f },
                { revBypass, 0.0f }, { revMode, 0.0f }, { revDecay, 80.0f }, { revPreDelay, 38.0f }, { revDamping, 42.0f }, { revShimmer, 40.0f }, { revMix, 44.0f }, { revFreeze, 0.0f }, { revTrails, 1.0f }
            }
        },
        {
            "Crystal Clean",
            "Twin Clean + Studio Comp + Dimension Chorus + Spacious Hall",
            {
                { gateBypass, 0.0f }, { gateThresh, -70.0f }, { gateRelease, 260.0f },
                { compBypass, 0.0f }, { compThresh, -20.0f }, { compRatio, 3.0f }, { compAttack, 24.0f }, { compRelease, 180.0f }, { compMakeup, 3.5f }, { compBlend, 80.0f },
                { octBypass, 1.0f }, { octSub, 25.0f }, { octUp, 20.0f }, { octDry, 100.0f }, { octTone, 62.0f },
                { odBypass, 1.0f }, { odMode, 0.0f }, { odDrive, 15.0f }, { odTone, 60.0f }, { odLevel, 55.0f },
                { ampBypass, 0.0f }, { ampModel, 1.0f }, { ampGain, 28.0f }, { ampBass, 56.0f }, { ampMid, 44.0f }, { ampTreble, 66.0f }, { ampPresence, 60.0f }, { ampMaster, 68.0f },
                { cabBypass, 0.0f }, { cabModel, 1.0f },
                { modBypass, 0.0f }, { modMode, 0.0f }, { modRate, 0.32f }, { modDepth, 58.0f }, { modMix, 44.0f },
                { dlyBypass, 0.0f }, { dlyMode, 0.0f }, { dlySync, 1.0f }, { dlyDivision, 0.0f }, { dlyTimeMs, 500.0f }, { dlyFeedback, 28.0f }, { dlyMod, 18.0f }, { dlyTone, 60.0f }, { dlyMix, 20.0f }, { dlyTrails, 1.0f },
                { revBypass, 0.0f }, { revMode, 1.0f }, { revDecay, 64.0f }, { revPreDelay, 28.0f }, { revDamping, 36.0f }, { revShimmer, 0.0f }, { revMix, 34.0f }, { revFreeze, 0.0f }, { revTrails, 1.0f }
            }
        },
        {
            "Cathedral Organ",
            "POG-style Sub -1 & Oct +1 Swells + Boutique + Massive Shimmer",
            {
                { gateBypass, 1.0f }, { gateThresh, -80.0f }, { gateRelease, 380.0f },
                { compBypass, 0.0f }, { compThresh, -26.0f }, { compRatio, 4.5f }, { compAttack, 12.0f }, { compRelease, 380.0f }, { compMakeup, 5.5f }, { compBlend, 88.0f },
                { octBypass, 0.0f }, { octSub, 58.0f }, { octUp, 52.0f }, { octDry, 82.0f }, { octTone, 48.0f },
                { odBypass, 1.0f }, { odMode, 0.0f }, { odDrive, 18.0f }, { odTone, 50.0f }, { odLevel, 55.0f },
                { ampBypass, 0.0f }, { ampModel, 2.0f }, { ampGain, 28.0f }, { ampBass, 56.0f }, { ampMid, 52.0f }, { ampTreble, 50.0f }, { ampPresence, 48.0f }, { ampMaster, 64.0f },
                { cabBypass, 0.0f }, { cabModel, 2.0f },
                { modBypass, 0.0f }, { modMode, 0.0f }, { modRate, 0.22f }, { modDepth, 64.0f }, { modMix, 48.0f },
                { dlyBypass, 0.0f }, { dlyMode, 1.0f }, { dlySync, 1.0f }, { dlyDivision, 1.0f }, { dlyTimeMs, 420.0f }, { dlyFeedback, 64.0f }, { dlyMod, 42.0f }, { dlyTone, 42.0f }, { dlyMix, 46.0f }, { dlyTrails, 1.0f },
                { revBypass, 0.0f }, { revMode, 0.0f }, { revDecay, 92.0f }, { revPreDelay, 62.0f }, { revDamping, 48.0f }, { revShimmer, 60.0f }, { revMix, 70.0f }, { revFreeze, 0.0f }, { revTrails, 1.0f }
            }
        },
        {
            "Vintage Tremolo",
            "Chime 30 + Stereo Harmonic Tremolo + Bouncy Spring Tank",
            {
                { gateBypass, 0.0f }, { gateThresh, -64.0f }, { gateRelease, 210.0f },
                { compBypass, 0.0f }, { compThresh, -20.0f }, { compRatio, 3.0f }, { compAttack, 26.0f }, { compRelease, 190.0f }, { compMakeup, 3.0f }, { compBlend, 68.0f },
                { octBypass, 1.0f }, { octSub, 25.0f }, { octUp, 15.0f }, { octDry, 100.0f }, { octTone, 55.0f },
                { odBypass, 0.0f }, { odMode, 0.0f }, { odDrive, 30.0f }, { odTone, 58.0f }, { odLevel, 58.0f },
                { ampBypass, 0.0f }, { ampModel, 0.0f }, { ampGain, 44.0f }, { ampBass, 50.0f }, { ampMid, 54.0f }, { ampTreble, 60.0f }, { ampPresence, 52.0f }, { ampMaster, 64.0f },
                { cabBypass, 0.0f }, { cabModel, 0.0f },
                { modBypass, 0.0f }, { modMode, 2.0f }, { modRate, 1.75f }, { modDepth, 72.0f }, { modMix, 82.0f },
                { dlyBypass, 0.0f }, { dlyMode, 0.0f }, { dlySync, 1.0f }, { dlyDivision, 1.0f }, { dlyTimeMs, 360.0f }, { dlyFeedback, 34.0f }, { dlyMod, 26.0f }, { dlyTone, 46.0f }, { dlyMix, 24.0f }, { dlyTrails, 1.0f },
                { revBypass, 0.0f }, { revMode, 2.0f }, { revDecay, 68.0f }, { revPreDelay, 14.0f }, { revDamping, 40.0f }, { revShimmer, 0.0f }, { revMix, 42.0f }, { revFreeze, 0.0f }, { revTrails, 1.0f }
            }
        },
        {
            "Ambient Swells",
            "Lush Volume-Swell Pad: Boutique + Wide Chorus + Huge Shimmer",
            {
                { gateBypass, 1.0f }, { gateThresh, -80.0f }, { gateRelease, 400.0f },
                { compBypass, 0.0f }, { compThresh, -28.0f }, { compRatio, 5.0f }, { compAttack, 12.0f }, { compRelease, 420.0f }, { compMakeup, 6.0f }, { compBlend, 90.0f },
                { octBypass, 0.0f }, { octSub, 34.0f }, { octUp, 26.0f }, { octDry, 95.0f }, { octTone, 50.0f },
                { odBypass, 0.0f }, { odMode, 0.0f }, { odDrive, 20.0f }, { odTone, 48.0f }, { odLevel, 55.0f },
                { ampBypass, 0.0f }, { ampModel, 2.0f }, { ampGain, 30.0f }, { ampBass, 54.0f }, { ampMid, 50.0f }, { ampTreble, 50.0f }, { ampPresence, 46.0f }, { ampMaster, 64.0f },
                { cabBypass, 0.0f }, { cabModel, 2.0f },
                { modBypass, 0.0f }, { modMode, 0.0f }, { modRate, 0.24f }, { modDepth, 68.0f }, { modMix, 54.0f },
                { dlyBypass, 0.0f }, { dlyMode, 1.0f }, { dlySync, 1.0f }, { dlyDivision, 1.0f }, { dlyTimeMs, 420.0f }, { dlyFeedback, 68.0f }, { dlyMod, 48.0f }, { dlyTone, 40.0f }, { dlyMix, 52.0f }, { dlyTrails, 1.0f },
                { revBypass, 0.0f }, { revMode, 0.0f }, { revDecay, 92.0f }, { revPreDelay, 65.0f }, { revDamping, 48.0f }, { revShimmer, 64.0f }, { revMix, 72.0f }, { revFreeze, 0.0f }, { revTrails, 1.0f }
            }
        },
        {
            "Edge of Breakup",
            "Chime 30 pushed by Mid-Hump TS + Vintage Spring Reverb",
            {
                { gateBypass, 0.0f }, { gateThresh, -62.0f }, { gateRelease, 180.0f },
                { compBypass, 0.0f }, { compThresh, -18.0f }, { compRatio, 2.5f }, { compAttack, 28.0f }, { compRelease, 150.0f }, { compMakeup, 2.5f }, { compBlend, 60.0f },
                { octBypass, 1.0f }, { octSub, 25.0f }, { octUp, 15.0f }, { octDry, 100.0f }, { octTone, 55.0f },
                { odBypass, 0.0f }, { odMode, 1.0f }, { odDrive, 38.0f }, { odTone, 58.0f }, { odLevel, 62.0f },
                { ampBypass, 0.0f }, { ampModel, 0.0f }, { ampGain, 54.0f }, { ampBass, 48.0f }, { ampMid, 58.0f }, { ampTreble, 60.0f }, { ampPresence, 54.0f }, { ampMaster, 62.0f },
                { cabBypass, 0.0f }, { cabModel, 0.0f },
                { modBypass, 1.0f }, { modMode, 0.0f }, { modRate, 0.5f }, { modDepth, 40.0f }, { modMix, 30.0f },
                { dlyBypass, 0.0f }, { dlyMode, 0.0f }, { dlySync, 1.0f }, { dlyDivision, 1.0f }, { dlyTimeMs, 360.0f }, { dlyFeedback, 32.0f }, { dlyMod, 22.0f }, { dlyTone, 46.0f }, { dlyMix, 24.0f }, { dlyTrails, 1.0f },
                { revBypass, 0.0f }, { revMode, 2.0f }, { revDecay, 56.0f }, { revPreDelay, 12.0f }, { revDamping, 42.0f }, { revShimmer, 0.0f }, { revMix, 34.0f }, { revFreeze, 0.0f }, { revTrails, 1.0f }
            }
        },
        {
            "Atmospheric Phaser",
            "Dreamy Twin Clean + Slow Stereo Phaser + Warm Tape Delay",
            {
                { gateBypass, 0.0f }, { gateThresh, -68.0f }, { gateRelease, 240.0f },
                { compBypass, 0.0f }, { compThresh, -24.0f }, { compRatio, 3.8f }, { compAttack, 16.0f }, { compRelease, 260.0f }, { compMakeup, 4.5f }, { compBlend, 78.0f },
                { octBypass, 1.0f }, { octSub, 30.0f }, { octUp, 25.0f }, { octDry, 100.0f }, { octTone, 52.0f },
                { odBypass, 1.0f }, { odMode, 0.0f }, { odDrive, 20.0f }, { odTone, 55.0f }, { odLevel, 55.0f },
                { ampBypass, 0.0f }, { ampModel, 1.0f }, { ampGain, 32.0f }, { ampBass, 52.0f }, { ampMid, 46.0f }, { ampTreble, 60.0f }, { ampPresence, 54.0f }, { ampMaster, 66.0f },
                { cabBypass, 0.0f }, { cabModel, 1.0f },
                { modBypass, 0.0f }, { modMode, 1.0f }, { modRate, 0.19f }, { modDepth, 72.0f }, { modMix, 56.0f },
                { dlyBypass, 0.0f }, { dlyMode, 0.0f }, { dlySync, 1.0f }, { dlyDivision, 1.0f }, { dlyTimeMs, 380.0f }, { dlyFeedback, 56.0f }, { dlyMod, 44.0f }, { dlyTone, 44.0f }, { dlyMix, 40.0f }, { dlyTrails, 1.0f },
                { revBypass, 0.0f }, { revMode, 1.0f }, { revDecay, 84.0f }, { revPreDelay, 50.0f }, { revDamping, 44.0f }, { revShimmer, 0.0f }, { revMix, 48.0f }, { revFreeze, 0.0f }, { revTrails, 1.0f }
            }
        },
        {
            "Worship Lead",
            "Singing Boutique Amp + TS Boost + Dotted-8th Delay + Hall",
            {
                { gateBypass, 0.0f }, { gateThresh, -58.0f }, { gateRelease, 160.0f },
                { compBypass, 0.0f }, { compThresh, -22.0f }, { compRatio, 4.0f }, { compAttack, 14.0f }, { compRelease, 220.0f }, { compMakeup, 4.0f }, { compBlend, 70.0f },
                { octBypass, 1.0f }, { octSub, 28.0f }, { octUp, 18.0f }, { octDry, 100.0f }, { octTone, 55.0f },
                { odBypass, 0.0f }, { odMode, 1.0f }, { odDrive, 56.0f }, { odTone, 62.0f }, { odLevel, 68.0f },
                { ampBypass, 0.0f }, { ampModel, 2.0f }, { ampGain, 60.0f }, { ampBass, 48.0f }, { ampMid, 64.0f }, { ampTreble, 58.0f }, { ampPresence, 56.0f }, { ampMaster, 56.0f },
                { cabBypass, 0.0f }, { cabModel, 2.0f },
                { modBypass, 1.0f }, { modMode, 0.0f }, { modRate, 0.4f }, { modDepth, 35.0f }, { modMix, 28.0f },
                { dlyBypass, 0.0f }, { dlyMode, 1.0f }, { dlySync, 1.0f }, { dlyDivision, 1.0f }, { dlyTimeMs, 375.0f }, { dlyFeedback, 48.0f }, { dlyMod, 24.0f }, { dlyTone, 48.0f }, { dlyMix, 38.0f }, { dlyTrails, 1.0f },
                { revBypass, 0.0f }, { revMode, 1.0f }, { revDecay, 72.0f }, { revPreDelay, 42.0f }, { revDamping, 46.0f }, { revShimmer, 0.0f }, { revMix, 36.0f }, { revFreeze, 0.0f }, { revTrails, 1.0f }
            }
        },
        {
            "Velvet Fuzz Pad",
            "Shoegaze / Worship Wall: Sub Octave + Warm Fuzz + Octave Shimmer",
            {
                { gateBypass, 0.0f }, { gateThresh, -56.0f }, { gateRelease, 200.0f },
                { compBypass, 0.0f }, { compThresh, -20.0f }, { compRatio, 3.0f }, { compAttack, 18.0f }, { compRelease, 200.0f }, { compMakeup, 2.0f }, { compBlend, 65.0f },
                { octBypass, 0.0f }, { octSub, 42.0f }, { octUp, 22.0f }, { octDry, 95.0f }, { octTone, 48.0f },
                { odBypass, 0.0f }, { odMode, 2.0f }, { odDrive, 62.0f }, { odTone, 46.0f }, { odLevel, 52.0f },
                { ampBypass, 0.0f }, { ampModel, 1.0f }, { ampGain, 34.0f }, { ampBass, 56.0f }, { ampMid, 52.0f }, { ampTreble, 54.0f }, { ampPresence, 48.0f }, { ampMaster, 56.0f },
                { cabBypass, 0.0f }, { cabModel, 2.0f },
                { modBypass, 0.0f }, { modMode, 0.0f }, { modRate, 0.28f }, { modDepth, 62.0f }, { modMix, 48.0f },
                { dlyBypass, 0.0f }, { dlyMode, 1.0f }, { dlySync, 1.0f }, { dlyDivision, 1.0f }, { dlyTimeMs, 375.0f }, { dlyFeedback, 62.0f }, { dlyMod, 40.0f }, { dlyTone, 42.0f }, { dlyMix, 46.0f }, { dlyTrails, 1.0f },
                { revBypass, 0.0f }, { revMode, 0.0f }, { revDecay, 88.0f }, { revPreDelay, 52.0f }, { revDamping, 52.0f }, { revShimmer, 52.0f }, { revMix, 58.0f }, { revFreeze, 0.0f }, { revTrails, 1.0f }
            }
        }
    };
    return kPresets;
}

void applyPreset (juce::AudioProcessorValueTreeState& apvts, int presetIndex)
{
    const auto& all = getFactoryPresets();
    if (all.empty())
        return;

    const int safeIdx = juce::jlimit (0, static_cast<int> (all.size()) - 1, presetIndex);
    const auto& preset = all[static_cast<size_t> (safeIdx)];

    for (const auto& s : preset.values)
    {
        if (auto* param = apvts.getParameter (s.id))
        {
            const float norm = param->convertTo0to1 (s.rawValue);
            param->beginChangeGesture();
            param->setValueNotifyingHost (norm);
            param->endChangeGesture();
        }
    }
}

} // namespace lumina::presets

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace lumina::params
{
// Master & Tuner
inline constexpr const char* inputGain   = "input_gain";
inline constexpr const char* outputGain  = "output_gain";
inline constexpr const char* tunerMute   = "tuner_mute";

// Noise Gate
inline constexpr const char* gateBypass  = "gate_bypass";
inline constexpr const char* gateThresh  = "gate_thresh";
inline constexpr const char* gateRelease = "gate_release";

// Compressor
inline constexpr const char* compBypass  = "comp_bypass";
inline constexpr const char* compThresh  = "comp_thresh";
inline constexpr const char* compRatio   = "comp_ratio";
inline constexpr const char* compAttack  = "comp_attack";
inline constexpr const char* compRelease = "comp_release";
inline constexpr const char* compMakeup  = "comp_makeup";
inline constexpr const char* compBlend   = "comp_blend";

// Octave / Sub-Bass
inline constexpr const char* octBypass   = "oct_bypass";
inline constexpr const char* octSub      = "oct_sub";
inline constexpr const char* octUp       = "oct_up";
inline constexpr const char* octDry      = "oct_dry";
inline constexpr const char* octTone     = "oct_tone";

// Overdrive / Fuzz
inline constexpr const char* odBypass    = "od_bypass";
inline constexpr const char* odMode      = "od_mode";
inline constexpr const char* odDrive     = "od_drive";
inline constexpr const char* odTone      = "od_tone";
inline constexpr const char* odLevel     = "od_level";

// Amp + Cab Sim
inline constexpr const char* ampBypass   = "amp_bypass";
inline constexpr const char* ampModel    = "amp_model";
inline constexpr const char* ampGain     = "amp_gain";
inline constexpr const char* ampBass     = "amp_bass";
inline constexpr const char* ampMid      = "amp_mid";
inline constexpr const char* ampTreble   = "amp_treble";
inline constexpr const char* ampPresence = "amp_presence";
inline constexpr const char* ampMaster   = "amp_master";
inline constexpr const char* cabBypass   = "cab_bypass";
inline constexpr const char* cabModel    = "cab_model";

// Modulation
inline constexpr const char* modBypass   = "mod_bypass";
inline constexpr const char* modMode     = "mod_mode";
inline constexpr const char* modRate     = "mod_rate";
inline constexpr const char* modDepth    = "mod_depth";
inline constexpr const char* modMix      = "mod_mix";

// Delay
inline constexpr const char* dlyBypass   = "dly_bypass";
inline constexpr const char* dlyMode     = "dly_mode";
inline constexpr const char* dlySync     = "dly_sync";
inline constexpr const char* dlyDivision = "dly_division";
inline constexpr const char* dlyTimeMs   = "dly_time_ms";
inline constexpr const char* dlyFeedback = "dly_feedback";
inline constexpr const char* dlyMod      = "dly_mod";
inline constexpr const char* dlyTone     = "dly_tone";
inline constexpr const char* dlyMix      = "dly_mix";
inline constexpr const char* dlyTrails   = "dly_trails";

// Reverb
inline constexpr const char* revBypass   = "rev_bypass";
inline constexpr const char* revMode     = "rev_mode";
inline constexpr const char* revDecay    = "rev_decay";
inline constexpr const char* revPreDelay = "rev_predelay";
inline constexpr const char* revDamping  = "rev_damping";
inline constexpr const char* revShimmer  = "rev_shimmer";
inline constexpr const char* revMix      = "rev_mix";
inline constexpr const char* revFreeze   = "rev_freeze";
inline constexpr const char* revTrails   = "rev_trails";

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using Param = juce::AudioParameterFloat;
    using BoolP = juce::AudioParameterBool;
    using ChoiceP = juce::AudioParameterChoice;
    using Range = juce::NormalisableRange<float>;

    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Master & Tuner
    layout.add (std::make_unique<Param> (juce::ParameterID { inputGain, 1 },  "Input Gain",  Range (-24.0f, 24.0f, 0.1f), 0.0f,  juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<Param> (juce::ParameterID { outputGain, 1 }, "Output Gain", Range (-24.0f, 24.0f, 0.1f), 0.0f,  juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<BoolP> (juce::ParameterID { tunerMute, 1 },  "Tuner Mute",  false));

    // Noise Gate
    layout.add (std::make_unique<BoolP> (juce::ParameterID { gateBypass, 1 },  "Gate Bypass",  false));
    layout.add (std::make_unique<Param> (juce::ParameterID { gateThresh, 1 },  "Gate Threshold", Range (-90.0f, -20.0f, 0.5f), -66.0f, juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<Param> (juce::ParameterID { gateRelease, 1 }, "Gate Release",   Range (20.0f, 1000.0f, 1.0f, 0.5f), 220.0f, juce::AudioParameterFloatAttributes().withLabel ("ms")));

    // Compressor
    layout.add (std::make_unique<BoolP> (juce::ParameterID { compBypass, 1 },  "Comp Bypass",  false));
    layout.add (std::make_unique<Param> (juce::ParameterID { compThresh, 1 },  "Comp Threshold", Range (-48.0f, 0.0f, 0.5f), -22.0f, juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<Param> (juce::ParameterID { compRatio, 1 },   "Comp Ratio",     Range (1.0f, 12.0f, 0.1f, 0.6f), 3.5f, juce::AudioParameterFloatAttributes().withLabel (":1")));
    layout.add (std::make_unique<Param> (juce::ParameterID { compAttack, 1 },  "Comp Attack",    Range (1.0f, 120.0f, 0.5f, 0.5f), 18.0f, juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<Param> (juce::ParameterID { compRelease, 1 }, "Comp Release",   Range (20.0f, 1200.0f, 1.0f, 0.5f), 210.0f, juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<Param> (juce::ParameterID { compMakeup, 1 },  "Comp Makeup",    Range (-12.0f, 24.0f, 0.1f), 4.0f, juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<Param> (juce::ParameterID { compBlend, 1 },   "Comp Blend",     Range (0.0f, 100.0f, 0.5f), 75.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));

    // Octave / Sub-Bass
    layout.add (std::make_unique<BoolP> (juce::ParameterID { octBypass, 1 }, "Octave Bypass", true));
    layout.add (std::make_unique<Param> (juce::ParameterID { octSub, 1 },    "Octave Sub -1", Range (0.0f, 100.0f, 0.5f), 42.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param> (juce::ParameterID { octUp, 1 },     "Octave Up +1",  Range (0.0f, 100.0f, 0.5f), 36.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param> (juce::ParameterID { octDry, 1 },    "Octave Dry",    Range (0.0f, 100.0f, 0.5f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param> (juce::ParameterID { octTone, 1 },   "Octave Tone",   Range (0.0f, 100.0f, 0.5f), 58.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));

    // Overdrive / Fuzz
    layout.add (std::make_unique<BoolP>   (juce::ParameterID { odBypass, 1 }, "OD Bypass", false));
    layout.add (std::make_unique<ChoiceP> (juce::ParameterID { odMode, 1 },   "OD Mode",   juce::StringArray { "Transparent", "Mid-Hump (TS)", "Velvet Fuzz" }, 0));
    layout.add (std::make_unique<Param>   (juce::ParameterID { odDrive, 1 },  "OD Drive",  Range (0.0f, 100.0f, 0.5f), 26.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { odTone, 1 },   "OD Tone",   Range (0.0f, 100.0f, 0.5f), 64.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { odLevel, 1 },  "OD Level",  Range (0.0f, 100.0f, 0.5f), 58.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));

    // Amp + Cab
    layout.add (std::make_unique<BoolP>   (juce::ParameterID { ampBypass, 1 },   "Amp Bypass", false));
    layout.add (std::make_unique<ChoiceP> (juce::ParameterID { ampModel, 1 },    "Amp Model",  juce::StringArray { "Chime 30", "Twin Clean", "Boutique" }, 0));
    layout.add (std::make_unique<Param>   (juce::ParameterID { ampGain, 1 },     "Amp Gain",     Range (0.0f, 100.0f, 0.5f), 36.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { ampBass, 1 },     "Amp Bass",     Range (0.0f, 100.0f, 0.5f), 46.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { ampMid, 1 },      "Amp Mid",      Range (0.0f, 100.0f, 0.5f), 52.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { ampTreble, 1 },   "Amp Treble",   Range (0.0f, 100.0f, 0.5f), 64.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { ampPresence, 1 }, "Amp Presence", Range (0.0f, 100.0f, 0.5f), 58.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { ampMaster, 1 },   "Amp Master",   Range (0.0f, 100.0f, 0.5f), 65.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<BoolP>   (juce::ParameterID { cabBypass, 1 },   "Cab Bypass", false));
    layout.add (std::make_unique<ChoiceP> (juce::ParameterID { cabModel, 1 },    "Cab Model",  juce::StringArray { "2x12 Alnico Blue", "2x12 Jensen Clean", "4x12 Warm", "Custom IR" }, 0));

    // Modulation
    layout.add (std::make_unique<BoolP>   (juce::ParameterID { modBypass, 1 }, "Mod Bypass", true));
    layout.add (std::make_unique<ChoiceP> (juce::ParameterID { modMode, 1 },   "Mod Mode",   juce::StringArray { "Dimension Chorus", "Ambient Phaser", "Harmonic Trem" }, 0));
    layout.add (std::make_unique<Param>   (juce::ParameterID { modRate, 1 },   "Mod Rate",   Range (0.05f, 6.0f, 0.01f, 0.45f), 0.38f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { modDepth, 1 },  "Mod Depth",  Range (0.0f, 100.0f, 0.5f), 52.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { modMix, 1 },    "Mod Mix",    Range (0.0f, 100.0f, 0.5f), 42.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));

    // Delay
    layout.add (std::make_unique<BoolP>   (juce::ParameterID { dlyBypass, 1 },   "Delay Bypass",   false));
    layout.add (std::make_unique<ChoiceP> (juce::ParameterID { dlyMode, 1 },     "Delay Mode",     juce::StringArray { "Stereo Tape", "Ping-Pong" }, 1));
    layout.add (std::make_unique<BoolP>   (juce::ParameterID { dlySync, 1 },     "Delay Sync",     true));
    layout.add (std::make_unique<ChoiceP> (juce::ParameterID { dlyDivision, 1 }, "Delay Division", juce::StringArray { "1/4", "1/8D", "1/8", "1/4T", "1/16" }, 1));
    layout.add (std::make_unique<Param>   (juce::ParameterID { dlyTimeMs, 1 },   "Delay Time",     Range (20.0f, 2000.0f, 1.0f, 0.45f), 375.0f, juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { dlyFeedback, 1 }, "Delay Feedback", Range (0.0f, 94.0f, 0.5f), 46.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { dlyMod, 1 },      "Delay Mod",      Range (0.0f, 100.0f, 0.5f), 28.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { dlyTone, 1 },     "Delay Tone",     Range (0.0f, 100.0f, 0.5f), 54.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { dlyMix, 1 },      "Delay Mix",      Range (0.0f, 100.0f, 0.5f), 34.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<BoolP>   (juce::ParameterID { dlyTrails, 1 },   "Delay Trails",   true));

    // Reverb
    layout.add (std::make_unique<BoolP>   (juce::ParameterID { revBypass, 1 },   "Reverb Bypass",    false));
    layout.add (std::make_unique<ChoiceP> (juce::ParameterID { revMode, 1 },     "Reverb Mode",      juce::StringArray { "Shimmer", "Ambient Hall", "Spring" }, 0));
    layout.add (std::make_unique<Param>   (juce::ParameterID { revDecay, 1 },    "Reverb Decay",     Range (0.0f, 100.0f, 0.5f), 78.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { revPreDelay, 1 }, "Reverb Pre-Delay", Range (0.0f, 250.0f, 1.0f, 0.6f), 38.0f, juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { revDamping, 1 },  "Reverb Damping",   Range (0.0f, 100.0f, 0.5f), 40.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { revShimmer, 1 },  "Reverb Shimmer",   Range (0.0f, 100.0f, 0.5f), 42.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Param>   (juce::ParameterID { revMix, 1 },      "Reverb Mix",       Range (0.0f, 100.0f, 0.5f), 42.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<BoolP>   (juce::ParameterID { revFreeze, 1 },   "Reverb Freeze",    false));
    layout.add (std::make_unique<BoolP>   (juce::ParameterID { revTrails, 1 },   "Reverb Trails",    true));

    return layout;
}

} // namespace lumina::params

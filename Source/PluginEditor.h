#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "UI/CustomControls.h"
#include "UI/LookAndFeel.h"

class LuminaWorshipAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                private juce::Timer
{
public:
    explicit LuminaWorshipAudioProcessorEditor (LuminaWorshipAudioProcessor&);
    ~LuminaWorshipAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupCombo (juce::ComboBox& box, const juce::StringArray& items);
    void loadPresetByIndex (int idx);
    void openIRFileChooser();
    void openSavePresetChooser();
    void openLoadPresetChooser();

    LuminaWorshipAudioProcessor& processor;
    lumina::ui::LuminaLookAndFeel lnf;

    // Header / Preset controls
    juce::TextButton prevPresetBtn { "<" };
    juce::ComboBox presetBox;
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton savePresetBtn { "Save" };
    juce::TextButton loadPresetBtn { "Load" };
    juce::TextButton tunerToggleBtn { "TUNER" };

    // Tuner drawer
    bool tunerVisible = false;
    lumina::ui::TunerPanel tunerPanel;
    juce::ToggleButton tunerMuteBtn { "MUTE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> tunerMuteAtt;

    // Pedal Cards
    lumina::ui::PedalCard gateCard { "GATE", "NOISE GATE", lumina::ui::colors::gateAccent };
    lumina::ui::PedalCard compCard { "COMPRESSOR", "OPTICAL / PARALLEL", lumina::ui::colors::compAccent };
    lumina::ui::PedalCard octCard  { "OCTAVE", "SUB -1 / OCT +1", lumina::ui::colors::octAccent };
    lumina::ui::PedalCard odCard   { "OVERDRIVE", "DRIVE / FUZZ", lumina::ui::colors::odAccent };
    lumina::ui::PedalCard ampCard  { "AMP & CAB", "WORSHIP RIG + IR", lumina::ui::colors::ampAccent };
    lumina::ui::PedalCard modCard  { "MOD / TREM", "CHORUS / PHASER / TREM", lumina::ui::colors::modAccent };
    lumina::ui::PedalCard dlyCard  { "DELAY", "TAPE / PING-PONG", lumina::ui::colors::dlyAccent };
    lumina::ui::PedalCard revCard  { "REVERB", "SHIMMER / HALL / SPRING", lumina::ui::colors::revAccent };

    // Bypass LEDs
    std::unique_ptr<lumina::ui::BypassLedButton> gateOnBtn, compOnBtn, octOnBtn, odOnBtn, ampOnBtn, cabOnBtn, modOnBtn, dlyOnBtn, revOnBtn;

    // Gate controls
    std::unique_ptr<lumina::ui::LabeledKnob> gateThreshKnob, gateReleaseKnob;

    // Comp controls
    std::unique_ptr<lumina::ui::LabeledKnob> compThreshKnob, compRatioKnob, compAtkKnob, compRelKnob, compMakeupKnob, compBlendKnob;
    lumina::ui::GainReductionMeter compGrMeter;

    // Octave / Sub controls
    std::unique_ptr<lumina::ui::LabeledKnob> octSubKnob, octUpKnob, octDryKnob, octToneKnob;

    // OD controls
    juce::ComboBox odModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> odModeAtt;
    std::unique_ptr<lumina::ui::LabeledKnob> odDriveKnob, odToneKnob, odLevelKnob;

    // Amp & Cab controls
    juce::ComboBox ampModelBox, cabModelBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ampModelAtt, cabModelAtt;
    juce::TextButton loadIrBtn { "Load IR" };
    juce::TextButton clearIrBtn { "X" };
    juce::Label irNameLabel;
    std::unique_ptr<lumina::ui::LabeledKnob> ampGainKnob, ampBassKnob, ampMidKnob, ampTrebleKnob, ampPresKnob, ampMasterKnob;

    // Mod controls
    juce::ComboBox modModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modModeAtt;
    std::unique_ptr<lumina::ui::LabeledKnob> modRateKnob, modDepthKnob, modMixKnob;

    // Delay controls
    juce::ComboBox dlyModeBox, dlyDivBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> dlyModeAtt, dlyDivAtt;
    juce::ToggleButton dlySyncBtn { "SYNC" };
    juce::ToggleButton dlyTrailsBtn { "TRAILS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> dlySyncAtt, dlyTrailsAtt;
    juce::Label dlyReadoutLabel;
    std::unique_ptr<lumina::ui::LabeledKnob> dlyTimeKnob, dlyFbKnob, dlyModKnob, dlyToneKnob, dlyMixKnob;

    // Reverb controls
    juce::ComboBox revModeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> revModeAtt;
    juce::ToggleButton revFreezeBtn { "FREEZE" };
    juce::ToggleButton revTrailsBtn { "TRAILS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> revFreezeAtt, revTrailsAtt;
    std::unique_ptr<lumina::ui::LabeledKnob> revDecayKnob, revPreDelayKnob, revDampKnob, revShimmerKnob, revMixKnob;

    // Footer Master I/O
    std::unique_ptr<lumina::ui::LabeledKnob> inputGainKnob, outputGainKnob;
    lumina::ui::StereoLevelMeter inMeter { true };
    lumina::ui::StereoLevelMeter outMeter { true };
    juce::Label statusLabel;

    // Async file chooser keeper
    std::unique_ptr<juce::FileChooser> activeFileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LuminaWorshipAudioProcessorEditor)
};

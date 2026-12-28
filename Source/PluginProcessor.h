#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "DSP/AmbientReverb.h"
#include "DSP/AmpCabSim.h"
#include "DSP/Compressor.h"
#include "DSP/Modulation.h"
#include "DSP/NoiseGate.h"
#include "DSP/Octave.h"
#include "DSP/Overdrive.h"
#include "DSP/StereoDelay.h"
#include "DSP/Tuner.h"

#include <atomic>

class LuminaWorshipAudioProcessor final : public juce::AudioProcessor
{
public:
    LuminaWorshipAudioProcessor();
    ~LuminaWorshipAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Lumina Worship"; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const juce::AudioProcessorValueTreeState& getAPVTS() const noexcept { return apvts; }

    // Custom IR loader (called from message thread)
    bool loadCustomIR (const juce::File& file);
    void clearCustomIR();
    juce::String getCustomIRName() const;
    bool hasCustomIRLoaded() const noexcept { return customIRLoaded.load (std::memory_order_acquire); }

    // UI telemetry (lock-free, message-thread safe)
    lumina::dsp::TunerResult analyzeTuner() { return tuner.analyze(); }
    float getInputPeakL() const noexcept { return inPeakL.load (std::memory_order_relaxed); }
    float getInputPeakR() const noexcept { return inPeakR.load (std::memory_order_relaxed); }
    float getOutputPeakL() const noexcept { return outPeakL.load (std::memory_order_relaxed); }
    float getOutputPeakR() const noexcept { return outPeakR.load (std::memory_order_relaxed); }
    float getCompGrDb() const noexcept { return compressor.getGainReductionDb(); }
    float getGateGrDb() const noexcept { return noiseGate.getGainReductionDb(); }
    double getLastBpm() const noexcept { return lastHostBpm.load (std::memory_order_relaxed); }
    float getActiveDelayMs() const noexcept { return activeDelayMs.load (std::memory_order_relaxed); }

    // User state preset save/load
    bool savePresetToFile (const juce::File& file);
    bool loadPresetFromFile (const juce::File& file);

private:
    juce::AudioProcessorValueTreeState apvts;

    // DSP Signal Chain
    lumina::dsp::Tuner tuner;
    lumina::dsp::NoiseGate noiseGate;
    lumina::dsp::Compressor compressor;
    lumina::dsp::Octave octave;
    lumina::dsp::Overdrive overdrive;
    lumina::dsp::AmpCabSim ampCabSim;
    lumina::dsp::Modulation modulation;
    lumina::dsp::StereoDelay stereoDelay;
    lumina::dsp::AmbientReverb ambientReverb;

    // Optional external IR convolution
    juce::dsp::Convolution customCabConvolution;
    std::atomic<bool> customIRLoaded { false };
    mutable juce::CriticalSection irPathLock;
    juce::String customIRPath;
    juce::String customIRName;

    // Input/output smoothers
    lumina::dsp::OnePoleSmoother inputGainSmooth;
    lumina::dsp::OnePoleSmoother outputGainSmooth;
    lumina::dsp::OnePoleSmoother muteSmooth;

    // Cached atomic parameter pointers (zero string lookup on audio thread)
    std::atomic<float>* pInputGain = nullptr;
    std::atomic<float>* pOutputGain = nullptr;
    std::atomic<float>* pTunerMute = nullptr;

    std::atomic<float>* pGateBypass = nullptr;
    std::atomic<float>* pGateThresh = nullptr;
    std::atomic<float>* pGateRelease = nullptr;

    std::atomic<float>* pCompBypass = nullptr;
    std::atomic<float>* pCompThresh = nullptr;
    std::atomic<float>* pCompRatio = nullptr;
    std::atomic<float>* pCompAttack = nullptr;
    std::atomic<float>* pCompRelease = nullptr;
    std::atomic<float>* pCompMakeup = nullptr;
    std::atomic<float>* pCompBlend = nullptr;

    std::atomic<float>* pOctBypass = nullptr;
    std::atomic<float>* pOctSub = nullptr;
    std::atomic<float>* pOctUp = nullptr;
    std::atomic<float>* pOctDry = nullptr;
    std::atomic<float>* pOctTone = nullptr;

    std::atomic<float>* pOdBypass = nullptr;
    std::atomic<float>* pOdMode = nullptr;
    std::atomic<float>* pOdDrive = nullptr;
    std::atomic<float>* pOdTone = nullptr;
    std::atomic<float>* pOdLevel = nullptr;

    std::atomic<float>* pAmpBypass = nullptr;
    std::atomic<float>* pAmpModel = nullptr;
    std::atomic<float>* pAmpGain = nullptr;
    std::atomic<float>* pAmpBass = nullptr;
    std::atomic<float>* pAmpMid = nullptr;
    std::atomic<float>* pAmpTreble = nullptr;
    std::atomic<float>* pAmpPresence = nullptr;
    std::atomic<float>* pAmpMaster = nullptr;
    std::atomic<float>* pCabBypass = nullptr;
    std::atomic<float>* pCabModel = nullptr;

    std::atomic<float>* pModBypass = nullptr;
    std::atomic<float>* pModMode = nullptr;
    std::atomic<float>* pModRate = nullptr;
    std::atomic<float>* pModDepth = nullptr;
    std::atomic<float>* pModMix = nullptr;

    std::atomic<float>* pDlyBypass = nullptr;
    std::atomic<float>* pDlyMode = nullptr;
    std::atomic<float>* pDlySync = nullptr;
    std::atomic<float>* pDlyDivision = nullptr;
    std::atomic<float>* pDlyTimeMs = nullptr;
    std::atomic<float>* pDlyFeedback = nullptr;
    std::atomic<float>* pDlyMod = nullptr;
    std::atomic<float>* pDlyTone = nullptr;
    std::atomic<float>* pDlyMix = nullptr;
    std::atomic<float>* pDlyTrails = nullptr;

    std::atomic<float>* pRevBypass = nullptr;
    std::atomic<float>* pRevMode = nullptr;
    std::atomic<float>* pRevDecay = nullptr;
    std::atomic<float>* pRevPreDelay = nullptr;
    std::atomic<float>* pRevDamping = nullptr;
    std::atomic<float>* pRevShimmer = nullptr;
    std::atomic<float>* pRevMix = nullptr;
    std::atomic<float>* pRevFreeze = nullptr;
    std::atomic<float>* pRevTrails = nullptr;

    // Telemetry
    std::atomic<float> inPeakL { 0.0f };
    std::atomic<float> inPeakR { 0.0f };
    std::atomic<float> outPeakL { 0.0f };
    std::atomic<float> outPeakR { 0.0f };
    std::atomic<double> lastHostBpm { 120.0 };
    std::atomic<float> activeDelayMs { 375.0f };
    int currentProgramIndex = 0;

    // Pre-allocated scratch buffer for custom IR convolution
    juce::AudioBuffer<float> irScratchBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LuminaWorshipAudioProcessor)
};

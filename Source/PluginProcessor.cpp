#include "PluginProcessor.h"
#include "Parameters.h"
#include "PluginEditor.h"
#include "Presets.h"

LuminaWorshipAudioProcessor::LuminaWorshipAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "LUMINA_STATE", lumina::params::createParameterLayout())
{
    using namespace lumina::params;
    pInputGain   = apvts.getRawParameterValue (inputGain);
    pOutputGain  = apvts.getRawParameterValue (outputGain);
    pTunerMute   = apvts.getRawParameterValue (tunerMute);

    pGateBypass  = apvts.getRawParameterValue (gateBypass);
    pGateThresh  = apvts.getRawParameterValue (gateThresh);
    pGateRelease = apvts.getRawParameterValue (gateRelease);

    pCompBypass  = apvts.getRawParameterValue (compBypass);
    pCompThresh  = apvts.getRawParameterValue (compThresh);
    pCompRatio   = apvts.getRawParameterValue (compRatio);
    pCompAttack  = apvts.getRawParameterValue (compAttack);
    pCompRelease = apvts.getRawParameterValue (compRelease);
    pCompMakeup  = apvts.getRawParameterValue (compMakeup);
    pCompBlend   = apvts.getRawParameterValue (compBlend);

    pOctBypass   = apvts.getRawParameterValue (octBypass);
    pOctSub      = apvts.getRawParameterValue (octSub);
    pOctUp       = apvts.getRawParameterValue (octUp);
    pOctDry      = apvts.getRawParameterValue (octDry);
    pOctTone     = apvts.getRawParameterValue (octTone);

    pOdBypass    = apvts.getRawParameterValue (odBypass);
    pOdMode      = apvts.getRawParameterValue (odMode);
    pOdDrive     = apvts.getRawParameterValue (odDrive);
    pOdTone      = apvts.getRawParameterValue (odTone);
    pOdLevel     = apvts.getRawParameterValue (odLevel);

    pAmpBypass   = apvts.getRawParameterValue (ampBypass);
    pAmpModel    = apvts.getRawParameterValue (ampModel);
    pAmpGain     = apvts.getRawParameterValue (ampGain);
    pAmpBass     = apvts.getRawParameterValue (ampBass);
    pAmpMid      = apvts.getRawParameterValue (ampMid);
    pAmpTreble   = apvts.getRawParameterValue (ampTreble);
    pAmpPresence = apvts.getRawParameterValue (ampPresence);
    pAmpMaster   = apvts.getRawParameterValue (ampMaster);
    pCabBypass   = apvts.getRawParameterValue (cabBypass);
    pCabModel    = apvts.getRawParameterValue (cabModel);

    pModBypass   = apvts.getRawParameterValue (modBypass);
    pModMode     = apvts.getRawParameterValue (modMode);
    pModRate     = apvts.getRawParameterValue (modRate);
    pModDepth    = apvts.getRawParameterValue (modDepth);
    pModMix      = apvts.getRawParameterValue (modMix);

    pDlyBypass   = apvts.getRawParameterValue (dlyBypass);
    pDlyMode     = apvts.getRawParameterValue (dlyMode);
    pDlySync     = apvts.getRawParameterValue (dlySync);
    pDlyDivision = apvts.getRawParameterValue (dlyDivision);
    pDlyTimeMs   = apvts.getRawParameterValue (dlyTimeMs);
    pDlyFeedback = apvts.getRawParameterValue (dlyFeedback);
    pDlyMod      = apvts.getRawParameterValue (dlyMod);
    pDlyTone     = apvts.getRawParameterValue (dlyTone);
    pDlyMix      = apvts.getRawParameterValue (dlyMix);
    pDlyTrails   = apvts.getRawParameterValue (dlyTrails);

    pRevBypass   = apvts.getRawParameterValue (revBypass);
    pRevMode     = apvts.getRawParameterValue (revMode);
    pRevDecay    = apvts.getRawParameterValue (revDecay);
    pRevPreDelay = apvts.getRawParameterValue (revPreDelay);
    pRevDamping  = apvts.getRawParameterValue (revDamping);
    pRevShimmer  = apvts.getRawParameterValue (revShimmer);
    pRevMix      = apvts.getRawParameterValue (revMix);
    pRevFreeze   = apvts.getRawParameterValue (revFreeze);
    pRevTrails   = apvts.getRawParameterValue (revTrails);
}

LuminaWorshipAudioProcessor::~LuminaWorshipAudioProcessor() = default;

void LuminaWorshipAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const double sr = std::max (sampleRate, 8000.0);
    const int maxBlock = std::max (samplesPerBlock, 64);

    tuner.prepare (sr);
    noiseGate.prepare (sr);
    compressor.prepare (sr);
    octave.prepare (sr);
    overdrive.prepare (sr);
    ampCabSim.prepare (sr);
    modulation.prepare (sr);
    stereoDelay.prepare (sr);
    ambientReverb.prepare (sr);

    inputGainSmooth.prepare (sr, 12.0f, 1.0f);
    outputGainSmooth.prepare (sr, 12.0f, 1.0f);
    muteSmooth.prepare (sr, 8.0f, 1.0f);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sr;
    spec.maximumBlockSize = static_cast<juce::uint32> (maxBlock);
    spec.numChannels = 2;
    customCabConvolution.prepare (spec);

    irScratchBuffer.setSize (2, maxBlock, false, true, true);
}

void LuminaWorshipAudioProcessor::releaseResources()
{
    customCabConvolution.reset();
}

bool LuminaWorshipAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto inSet = layouts.getMainInputChannelSet();
    const auto outSet = layouts.getMainOutputChannelSet();

    // Support Stereo->Stereo, Mono->Stereo (ideal for guitar tracks!), and Mono->Mono
    if (outSet == juce::AudioChannelSet::stereo())
        return inSet == juce::AudioChannelSet::stereo() || inSet == juce::AudioChannelSet::mono();

    if (outSet == juce::AudioChannelSet::mono())
        return inSet == juce::AudioChannelSet::mono();

    return false;
}

void LuminaWorshipAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& /*midiMessages*/)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

    const int numInCh = getTotalNumInputChannels();
    const int numOutCh = getTotalNumOutputChannels();

    for (int ch = numInCh; ch < numOutCh; ++ch)
        buffer.clear (ch, 0, numSamples);

    // Query host BPM for tempo-synced dotted-eighth delay
    double hostBpm = lastHostBpm.load (std::memory_order_relaxed);
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm())
            {
                if (*bpm >= 40.0 && *bpm <= 260.0)
                {
                    hostBpm = *bpm;
                    lastHostBpm.store (hostBpm, std::memory_order_relaxed);
                }
            }
        }
    }

    // Load parameters once per block (smoothers handle sample-accurate ramps)
    const float inGainLin = lumina::dsp::dbToGain (pInputGain->load (std::memory_order_relaxed));
    const float outGainLin = lumina::dsp::dbToGain (pOutputGain->load (std::memory_order_relaxed));
    const bool muted = pTunerMute->load (std::memory_order_relaxed) > 0.5f;

    inputGainSmooth.setTarget (inGainLin);
    outputGainSmooth.setTarget (outGainLin);
    muteSmooth.setTarget (muted ? 0.0f : 1.0f);

    const bool gateByp = pGateBypass->load (std::memory_order_relaxed) > 0.5f;
    noiseGate.setParameters (pGateThresh->load (std::memory_order_relaxed),
                             pGateRelease->load (std::memory_order_relaxed));

    const bool compByp = pCompBypass->load (std::memory_order_relaxed) > 0.5f;
    compressor.setParameters (pCompThresh->load (std::memory_order_relaxed),
                              pCompRatio->load (std::memory_order_relaxed),
                              pCompAttack->load (std::memory_order_relaxed),
                              pCompRelease->load (std::memory_order_relaxed),
                              pCompMakeup->load (std::memory_order_relaxed),
                              pCompBlend->load (std::memory_order_relaxed) * 0.01f);

    const bool octByp = pOctBypass->load (std::memory_order_relaxed) > 0.5f;
    octave.setParameters (pOctSub->load (std::memory_order_relaxed) * 0.01f,
                          pOctUp->load (std::memory_order_relaxed) * 0.01f,
                          pOctDry->load (std::memory_order_relaxed) * 0.01f,
                          pOctTone->load (std::memory_order_relaxed) * 0.01f,
                          octByp);

    const bool odByp = pOdBypass->load (std::memory_order_relaxed) > 0.5f;
    overdrive.setParameters (static_cast<int> (std::lround (pOdMode->load (std::memory_order_relaxed))),
                             pOdDrive->load (std::memory_order_relaxed) * 0.01f,
                             pOdTone->load (std::memory_order_relaxed) * 0.01f,
                             pOdLevel->load (std::memory_order_relaxed) * 0.01f);

    const bool ampByp = pAmpBypass->load (std::memory_order_relaxed) > 0.5f;
    const bool cabByp = pCabBypass->load (std::memory_order_relaxed) > 0.5f;
    const int cabModelIdx = static_cast<int> (std::lround (pCabModel->load (std::memory_order_relaxed)));

    ampCabSim.setAmpParameters (static_cast<int> (std::lround (pAmpModel->load (std::memory_order_relaxed))),
                                pAmpGain->load (std::memory_order_relaxed) * 0.01f,
                                pAmpBass->load (std::memory_order_relaxed) * 0.01f,
                                pAmpMid->load (std::memory_order_relaxed) * 0.01f,
                                pAmpTreble->load (std::memory_order_relaxed) * 0.01f,
                                pAmpPresence->load (std::memory_order_relaxed) * 0.01f,
                                pAmpMaster->load (std::memory_order_relaxed) * 0.01f);
    ampCabSim.setCabParameters (cabModelIdx, cabByp);

    const bool modByp = pModBypass->load (std::memory_order_relaxed) > 0.5f;
    modulation.setParameters (static_cast<int> (std::lround (pModMode->load (std::memory_order_relaxed))),
                              pModRate->load (std::memory_order_relaxed),
                              pModDepth->load (std::memory_order_relaxed) * 0.01f,
                              pModMix->load (std::memory_order_relaxed) * 0.01f);

    const bool dlyByp = pDlyBypass->load (std::memory_order_relaxed) > 0.5f;
    const bool dlySyncOn = pDlySync->load (std::memory_order_relaxed) > 0.5f;
    const int dlyDivIdx = static_cast<int> (std::lround (pDlyDivision->load (std::memory_order_relaxed)));
    const bool dlyTrailsOn = pDlyTrails->load (std::memory_order_relaxed) > 0.5f;
    stereoDelay.setParameters (static_cast<int> (std::lround (pDlyMode->load (std::memory_order_relaxed))),
                               dlySyncOn,
                               dlyDivIdx,
                               hostBpm,
                               pDlyTimeMs->load (std::memory_order_relaxed),
                               pDlyFeedback->load (std::memory_order_relaxed) * 0.01f,
                               pDlyMod->load (std::memory_order_relaxed) * 0.01f,
                               pDlyTone->load (std::memory_order_relaxed) * 0.01f,
                               pDlyMix->load (std::memory_order_relaxed) * 0.01f,
                               dlyTrailsOn,
                               dlyByp);

    const bool revByp = pRevBypass->load (std::memory_order_relaxed) > 0.5f;
    const bool revFreezeOn = pRevFreeze->load (std::memory_order_relaxed) > 0.5f;
    const bool revTrailsOn = pRevTrails->load (std::memory_order_relaxed) > 0.5f;
    ambientReverb.setParameters (static_cast<int> (std::lround (pRevMode->load (std::memory_order_relaxed))),
                                 pRevDecay->load (std::memory_order_relaxed) * 0.01f,
                                 pRevPreDelay->load (std::memory_order_relaxed),
                                 pRevDamping->load (std::memory_order_relaxed) * 0.01f,
                                 pRevShimmer->load (std::memory_order_relaxed) * 0.01f,
                                 pRevMix->load (std::memory_order_relaxed) * 0.01f,
                                 revFreezeOn,
                                 revTrailsOn,
                                 revByp);

    float* chL = buffer.getWritePointer (0);
    float* chR = (buffer.getNumChannels() > 1) ? buffer.getWritePointer (1) : nullptr;
    const bool monoInput = (numInCh == 1);

    float blockInPeakL = 0.0f;
    float blockInPeakR = 0.0f;

    // --- Stage 1: Input Gain -> Tuner Feed -> Gate -> Comp -> Octave -> OD -> Amp (+ built-in Cab) ---
    for (int i = 0; i < numSamples; ++i)
    {
        const float gIn = inputGainSmooth.getNext();
        float L = chL[i] * gIn;
        float R = (chR != nullptr && ! monoInput) ? (chR[i] * gIn) : L;

        blockInPeakL = std::max (blockInPeakL, std::abs (L));
        blockInPeakR = std::max (blockInPeakR, std::abs (R));

        // Feed raw clean guitar signal into tuner BEFORE distortion/delay/reverb
        tuner.pushSample (0.5f * (L + R));

        noiseGate.processStereo (L, R, gateByp);
        compressor.processStereo (L, R, compByp);
        octave.processStereo (L, R, octByp);
        overdrive.processStereo (L, R, odByp);
        ampCabSim.processAmpStereo (L, R, ampByp);
        ampCabSim.processBuiltInCabStereo (L, R);

        chL[i] = L;
        if (chR != nullptr)
            chR[i] = R;
    }

    // --- Stage 2: Optional Custom WAV/AIFF IR Convolution Cabinet ---
    const bool useCustomIR = (! cabByp) && (cabModelIdx == static_cast<int> (lumina::dsp::AmpCabSim::CabModel::CustomIR)) && customIRLoaded.load (std::memory_order_acquire);
    if (useCustomIR && irScratchBuffer.getNumSamples() >= numSamples)
    {
        irScratchBuffer.copyFrom (0, 0, chL, numSamples);
        if (chR != nullptr)
            irScratchBuffer.copyFrom (1, 0, chR, numSamples);
        else
            irScratchBuffer.copyFrom (1, 0, chL, numSamples);

        juce::dsp::AudioBlock<float> irBlock (irScratchBuffer.getArrayOfWritePointers(), 2, static_cast<size_t> (numSamples));
        juce::dsp::ProcessContextReplacing<float> irContext (irBlock);
        customCabConvolution.process (irContext);

        // Gentle level compensation for typical normalized IRs
        buffer.copyFrom (0, 0, irScratchBuffer, 0, 0, numSamples);
        if (chR != nullptr)
            buffer.copyFrom (1, 0, irScratchBuffer, 1, 0, numSamples);
    }

    // --- Stage 3: Stereo Modulation -> Delay -> Ambient/Shimmer Reverb -> Output/Mute ---
    float blockOutPeakL = 0.0f;
    float blockOutPeakR = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float L = chL[i];
        float R = (chR != nullptr) ? chR[i] : L;

        modulation.processStereo (L, R, modByp);
        stereoDelay.processStereo (L, R);
        ambientReverb.processStereo (L, R);

        const float gOut = outputGainSmooth.getNext() * muteSmooth.getNext();
        L = lumina::dsp::sanitize (L * gOut);
        R = lumina::dsp::sanitize (R * gOut);

        // Soft output safety ceiling (+1.5 dBFS-ish transparent limiting prevents hard digital clips)
        L = std::tanh (L * 0.85f) / 0.85f;
        R = std::tanh (R * 0.85f) / 0.85f;

        blockOutPeakL = std::max (blockOutPeakL, std::abs (L));
        blockOutPeakR = std::max (blockOutPeakR, std::abs (R));

        if (chR != nullptr)
        {
            chL[i] = L;
            chR[i] = R;
        }
        else
        {
            chL[i] = 0.5f * (L + R);
        }
    }

    // Smooth peak meter decay
    auto updatePeak = [] (std::atomic<float>& atom, float blockPeak) noexcept {
        const float prev = atom.load (std::memory_order_relaxed);
        const float next = (blockPeak > prev) ? blockPeak : (prev * 0.86f + blockPeak * 0.14f);
        atom.store (next, std::memory_order_relaxed);
    };

    updatePeak (inPeakL, blockInPeakL);
    updatePeak (inPeakR, blockInPeakR);
    updatePeak (outPeakL, blockOutPeakL);
    updatePeak (outPeakR, blockOutPeakR);
    activeDelayMs.store (stereoDelay.getCurrentDelayMs(), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* LuminaWorshipAudioProcessor::createEditor()
{
    return new LuminaWorshipAudioProcessorEditor (*this);
}

int LuminaWorshipAudioProcessor::getNumPrograms()
{
    return static_cast<int> (lumina::presets::getFactoryPresets().size());
}

int LuminaWorshipAudioProcessor::getCurrentProgram()
{
    return currentProgramIndex;
}

void LuminaWorshipAudioProcessor::setCurrentProgram (int index)
{
    const int n = getNumPrograms();
    if (n <= 0)
        return;
    currentProgramIndex = juce::jlimit (0, n - 1, index);
    lumina::presets::applyPreset (apvts, currentProgramIndex);
}

const juce::String LuminaWorshipAudioProcessor::getProgramName (int index)
{
    const auto& all = lumina::presets::getFactoryPresets();
    if (index >= 0 && index < static_cast<int> (all.size()))
        return all[static_cast<size_t> (index)].name;
    return {};
}

void LuminaWorshipAudioProcessor::changeProgramName (int, const juce::String&) {}

bool LuminaWorshipAudioProcessor::loadCustomIR (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    customCabConvolution.loadImpulseResponse (file,
                                              juce::dsp::Convolution::Stereo::yes,
                                              juce::dsp::Convolution::Trim::yes,
                                              0,
                                              juce::dsp::Convolution::Normalise::yes);
    {
        const juce::ScopedLock sl (irPathLock);
        customIRPath = file.getFullPathName();
        customIRName = file.getFileName();
    }
    customIRLoaded.store (true, std::memory_order_release);

    if (auto* cabParam = apvts.getParameter (lumina::params::cabModel))
    {
        cabParam->beginChangeGesture();
        cabParam->setValueNotifyingHost (cabParam->convertTo0to1 (3.0f)); // Custom IR
        cabParam->endChangeGesture();
    }
    return true;
}

void LuminaWorshipAudioProcessor::clearCustomIR()
{
    customIRLoaded.store (false, std::memory_order_release);
    customCabConvolution.reset();
    {
        const juce::ScopedLock sl (irPathLock);
        customIRPath.clear();
        customIRName.clear();
    }
    if (auto* cabParam = apvts.getParameter (lumina::params::cabModel))
    {
        if (static_cast<int> (std::lround (pCabModel->load())) == 3)
        {
            cabParam->beginChangeGesture();
            cabParam->setValueNotifyingHost (cabParam->convertTo0to1 (0.0f));
            cabParam->endChangeGesture();
        }
    }
}

juce::String LuminaWorshipAudioProcessor::getCustomIRName() const
{
    const juce::ScopedLock sl (irPathLock);
    return customIRName;
}

void LuminaWorshipAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml != nullptr)
    {
        xml->setAttribute ("presetIndex", currentProgramIndex);
        const juce::ScopedLock sl (irPathLock);
        if (customIRPath.isNotEmpty())
            xml->setAttribute ("customIRPath", customIRPath);
        copyXmlToBinary (*xml, destData);
    }
}

void LuminaWorshipAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
    {
        currentProgramIndex = xmlState->getIntAttribute ("presetIndex", 0);
        const juce::String savedIR = xmlState->getStringAttribute ("customIRPath");
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
        if (savedIR.isNotEmpty())
        {
            const juce::File f (savedIR);
            if (f.existsAsFile())
                loadCustomIR (f);
        }
    }
}

bool LuminaWorshipAudioProcessor::savePresetToFile (const juce::File& file)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml == nullptr)
        return false;
    {
        const juce::ScopedLock sl (irPathLock);
        if (customIRPath.isNotEmpty())
            xml->setAttribute ("customIRPath", customIRPath);
    }
    return xml->writeTo (file);
}

bool LuminaWorshipAudioProcessor::loadPresetFromFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;
    std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse (file));
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;
    const juce::String savedIR = xml->getStringAttribute ("customIRPath");
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    if (savedIR.isNotEmpty())
    {
        const juce::File f (savedIR);
        if (f.existsAsFile())
            loadCustomIR (f);
    }
    return true;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LuminaWorshipAudioProcessor();
}

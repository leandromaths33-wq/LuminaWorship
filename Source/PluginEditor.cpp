#include "PluginEditor.h"
#include "Parameters.h"
#include "Presets.h"

LuminaWorshipAudioProcessorEditor::LuminaWorshipAudioProcessorEditor (LuminaWorshipAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);
    setResizable (true, true);
    setResizeLimits (1060, 640, 1760, 1060);
    setSize (1280, 740);

    auto& apvts = processor.getAPVTS();
    using namespace lumina::params;
    using namespace lumina::ui;

    // --- Header preset controls ---
    prevPresetBtn.onClick = [this] { loadPresetByIndex (processor.getCurrentProgram() - 1); };
    nextPresetBtn.onClick = [this] { loadPresetByIndex (processor.getCurrentProgram() + 1); };
    savePresetBtn.onClick = [this] { openSavePresetChooser(); };
    loadPresetBtn.onClick = [this] { openLoadPresetChooser(); };

    addAndMakeVisible (prevPresetBtn);
    addAndMakeVisible (presetBox);
    addAndMakeVisible (nextPresetBtn);
    addAndMakeVisible (savePresetBtn);
    addAndMakeVisible (loadPresetBtn);

    const auto& factoryPresets = lumina::presets::getFactoryPresets();
    for (int i = 0; i < static_cast<int> (factoryPresets.size()); ++i)
        presetBox.addItem (factoryPresets[static_cast<size_t> (i)].name, i + 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
            processor.setCurrentProgram (idx);
    };

    tunerToggleBtn.setClickingTogglesState (true);
    tunerToggleBtn.setColour (juce::TextButton::buttonOnColourId, colors::dlyAccent);
    tunerToggleBtn.onClick = [this] {
        tunerVisible = tunerToggleBtn.getToggleState();
        tunerPanel.setVisible (tunerVisible);
        tunerMuteBtn.setVisible (tunerVisible);
        resized();
    };
    addAndMakeVisible (tunerToggleBtn);

    // Tuner Drawer
    tunerPanel.setVisible (false);
    addAndMakeVisible (tunerPanel);
    tunerMuteBtn.setColour (juce::ToggleButton::tickColourId, colors::dangerRed);
    tunerMuteBtn.setVisible (false);
    addAndMakeVisible (tunerMuteBtn);
    tunerMuteAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, tunerMute, tunerMuteBtn);

    // --- Cards ---
    addAndMakeVisible (gateCard);
    addAndMakeVisible (compCard);
    addAndMakeVisible (octCard);
    addAndMakeVisible (odCard);
    addAndMakeVisible (ampCard);
    addAndMakeVisible (modCard);
    addAndMakeVisible (dlyCard);
    addAndMakeVisible (revCard);

    // Helper for adding bypass LEDs inside cards
    auto makeLed = [&] (PedalCard& card, const char* id, juce::Colour col, const juce::String& text = "ON") {
        auto btn = std::make_unique<BypassLedButton> (apvts, id, col, text);
        card.addAndMakeVisible (*btn);
        return btn;
    };

    gateOnBtn = makeLed (gateCard, gateBypass, colors::gateAccent);
    compOnBtn = makeLed (compCard, compBypass, colors::compAccent);
    octOnBtn  = makeLed (octCard,  octBypass,  colors::octAccent);
    odOnBtn   = makeLed (odCard,   odBypass,   colors::odAccent);
    ampOnBtn  = makeLed (ampCard,  ampBypass,  colors::ampAccent, "AMP");
    cabOnBtn  = makeLed (ampCard,  cabBypass,  colors::goodGreen, "CAB");
    modOnBtn  = makeLed (modCard,  modBypass,  colors::modAccent);
    dlyOnBtn  = makeLed (dlyCard,  dlyBypass,  colors::dlyAccent);
    revOnBtn  = makeLed (revCard,  revBypass,  colors::revAccent);

    auto makeKnob = [&] (PedalCard& card, const char* id, const char* label, juce::Colour col, const char* suffix) {
        auto k = std::make_unique<LabeledKnob> (apvts, id, label, col, suffix);
        card.addAndMakeVisible (*k);
        return k;
    };

    // --- GATE ---
    gateThreshKnob  = makeKnob (gateCard, gateThresh,  "THRESH",  colors::gateAccent, "dB");
    gateReleaseKnob = makeKnob (gateCard, gateRelease, "RELEASE", colors::gateAccent, "ms");

    // --- COMPRESSOR ---
    compThreshKnob = makeKnob (compCard, compThresh,  "THRESH",  colors::compAccent, "dB");
    compRatioKnob  = makeKnob (compCard, compRatio,   "RATIO",   colors::compAccent, ":1");
    compAtkKnob    = makeKnob (compCard, compAttack,  "ATTACK",  colors::compAccent, "ms");
    compRelKnob    = makeKnob (compCard, compRelease, "RELEASE", colors::compAccent, "ms");
    compMakeupKnob = makeKnob (compCard, compMakeup,  "MAKEUP",  colors::compAccent, "dB");
    compBlendKnob  = makeKnob (compCard, compBlend,   "BLEND",   colors::compAccent, "%");
    compCard.addAndMakeVisible (compGrMeter);

    // --- OCTAVE / SUB ---
    octSubKnob  = makeKnob (octCard, octSub,  "SUB -1", colors::octAccent, "%");
    octUpKnob   = makeKnob (octCard, octUp,   "OCT +1", colors::octAccent, "%");
    octDryKnob  = makeKnob (octCard, octDry,  "DRY",    colors::octAccent, "%");
    octToneKnob = makeKnob (octCard, octTone, "TONE",   colors::octAccent, "%");

    // --- OVERDRIVE ---
    setupCombo (odModeBox, { "Transparent", "Mid-Hump (TS)", "Velvet Fuzz" });
    odCard.addAndMakeVisible (odModeBox);
    odModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, odMode, odModeBox);
    odDriveKnob = makeKnob (odCard, odDrive, "DRIVE", colors::odAccent, "%");
    odToneKnob  = makeKnob (odCard, odTone,  "TONE",  colors::odAccent, "%");
    odLevelKnob = makeKnob (odCard, odLevel, "LEVEL", colors::odAccent, "%");

    // --- AMP & CAB ---
    setupCombo (ampModelBox, { "Chime 30", "Twin Clean", "Boutique" });
    setupCombo (cabModelBox, { "2x12 Alnico Blue", "2x12 Jensen Clean", "4x12 Warm", "Custom IR" });
    ampCard.addAndMakeVisible (ampModelBox);
    ampCard.addAndMakeVisible (cabModelBox);
    ampModelAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, ampModel, ampModelBox);
    cabModelAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, cabModel, cabModelBox);

    loadIrBtn.onClick = [this] { openIRFileChooser(); };
    clearIrBtn.onClick = [this] { processor.clearCustomIR(); };
    ampCard.addAndMakeVisible (loadIrBtn);
    ampCard.addAndMakeVisible (clearIrBtn);

    irNameLabel.setFont (juce::FontOptions (9.5f, juce::Font::plain));
    irNameLabel.setColour (juce::Label::textColourId, colors::textDim);
    irNameLabel.setJustificationType (juce::Justification::centredLeft);
    ampCard.addAndMakeVisible (irNameLabel);

    ampGainKnob   = makeKnob (ampCard, ampGain,     "GAIN",   colors::ampAccent, "%");
    ampBassKnob   = makeKnob (ampCard, ampBass,     "BASS",   colors::ampAccent, "%");
    ampMidKnob    = makeKnob (ampCard, ampMid,      "MID",    colors::ampAccent, "%");
    ampTrebleKnob = makeKnob (ampCard, ampTreble,   "TREBLE", colors::ampAccent, "%");
    ampPresKnob   = makeKnob (ampCard, ampPresence, "PRES",   colors::ampAccent, "%");
    ampMasterKnob = makeKnob (ampCard, ampMaster,   "MASTER", colors::ampAccent, "%");

    // --- MODULATION / TREMOLO ---
    setupCombo (modModeBox, { "Dimension Chorus", "Ambient Phaser", "Harmonic Trem" });
    modCard.addAndMakeVisible (modModeBox);
    modModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, modMode, modModeBox);
    modRateKnob  = makeKnob (modCard, modRate,  "RATE",  colors::modAccent, "Hz");
    modDepthKnob = makeKnob (modCard, modDepth, "DEPTH", colors::modAccent, "%");
    modMixKnob   = makeKnob (modCard, modMix,   "MIX",   colors::modAccent, "%");

    // --- DELAY ---
    setupCombo (dlyModeBox, { "Stereo Tape", "Ping-Pong" });
    setupCombo (dlyDivBox, { "1/4", "1/8D", "1/8", "1/4T", "1/16" });
    dlyCard.addAndMakeVisible (dlyModeBox);
    dlyCard.addAndMakeVisible (dlyDivBox);
    dlyModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, dlyMode, dlyModeBox);
    dlyDivAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, dlyDivision, dlyDivBox);

    dlySyncBtn.setColour (juce::ToggleButton::tickColourId, colors::dlyAccent);
    dlyTrailsBtn.setColour (juce::ToggleButton::tickColourId, colors::dlyAccent);
    dlyCard.addAndMakeVisible (dlySyncBtn);
    dlyCard.addAndMakeVisible (dlyTrailsBtn);
    dlySyncAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, dlySync, dlySyncBtn);
    dlyTrailsAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, dlyTrails, dlyTrailsBtn);

    dlyReadoutLabel.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    dlyReadoutLabel.setColour (juce::Label::textColourId, colors::dlyAccent);
    dlyReadoutLabel.setJustificationType (juce::Justification::centredRight);
    dlyCard.addAndMakeVisible (dlyReadoutLabel);

    dlyTimeKnob = makeKnob (dlyCard, dlyTimeMs,   "TIME",  colors::dlyAccent, "ms");
    dlyFbKnob   = makeKnob (dlyCard, dlyFeedback, "FDBK",  colors::dlyAccent, "%");
    dlyModKnob  = makeKnob (dlyCard, dlyMod,      "MOD",   colors::dlyAccent, "%");
    dlyToneKnob = makeKnob (dlyCard, dlyTone,     "TONE",  colors::dlyAccent, "%");
    dlyMixKnob  = makeKnob (dlyCard, dlyMix,      "MIX",   colors::dlyAccent, "%");

    // --- REVERB ---
    setupCombo (revModeBox, { "Shimmer", "Ambient Hall", "Spring" });
    revCard.addAndMakeVisible (revModeBox);
    revModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, revMode, revModeBox);

    revFreezeBtn.setColour (juce::ToggleButton::tickColourId, colors::goodGreen);
    revTrailsBtn.setColour (juce::ToggleButton::tickColourId, colors::revAccent);
    revCard.addAndMakeVisible (revFreezeBtn);
    revCard.addAndMakeVisible (revTrailsBtn);
    revFreezeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, revFreeze, revFreezeBtn);
    revTrailsAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, revTrails, revTrailsBtn);

    revDecayKnob    = makeKnob (revCard, revDecay,    "DECAY",   colors::revAccent, "%");
    revPreDelayKnob = makeKnob (revCard, revPreDelay, "PRE-DLY", colors::revAccent, "ms");
    revDampKnob     = makeKnob (revCard, revDamping,  "DAMP",    colors::revAccent, "%");
    revShimmerKnob  = makeKnob (revCard, revShimmer,  "SHIMMER", colors::revAccent, "%");
    revMixKnob      = makeKnob (revCard, revMix,      "MIX",     colors::revAccent, "%");

    // --- FOOTER MASTER ---
    inputGainKnob  = std::make_unique<LabeledKnob> (apvts, inputGain,  "INPUT",  colors::goodGreen, "dB");
    outputGainKnob = std::make_unique<LabeledKnob> (apvts, outputGain, "OUTPUT", colors::ampAccent, "dB");
    addAndMakeVisible (*inputGainKnob);
    addAndMakeVisible (*outputGainKnob);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);

    statusLabel.setFont (juce::FontOptions (11.0f, juce::Font::plain));
    statusLabel.setColour (juce::Label::textColourId, colors::textDim);
    statusLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (statusLabel);

    startTimerHz (30);
}

LuminaWorshipAudioProcessorEditor::~LuminaWorshipAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void LuminaWorshipAudioProcessorEditor::setupCombo (juce::ComboBox& box, const juce::StringArray& items)
{
    for (int i = 0; i < items.size(); ++i)
        box.addItem (items[i], i + 1);
    box.setSelectedId (1, juce::dontSendNotification);
}

void LuminaWorshipAudioProcessorEditor::loadPresetByIndex (int idx)
{
    const int total = processor.getNumPrograms();
    if (total <= 0)
        return;
    const int wrapped = ((idx % total) + total) % total;
    processor.setCurrentProgram (wrapped);
    presetBox.setSelectedId (wrapped + 1, juce::dontSendNotification);
}

void LuminaWorshipAudioProcessorEditor::openIRFileChooser()
{
    activeFileChooser = std::make_unique<juce::FileChooser> ("Select Cabinet Impulse Response (WAV/AIFF)",
                                                             juce::File::getSpecialLocation (juce::File::userHomeDirectory),
                                                             "*.wav;*.aif;*.aiff;*.flac");
    activeFileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                    [this] (const juce::FileChooser& fc) {
                                        const auto f = fc.getResult();
                                        if (f.existsAsFile())
                                            processor.loadCustomIR (f);
                                    });
}

void LuminaWorshipAudioProcessorEditor::openSavePresetChooser()
{
    activeFileChooser = std::make_unique<juce::FileChooser> ("Save Lumina Worship Preset",
                                                             juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                                                 .getChildFile ("MyWorshipTone.lumina"),
                                                             "*.lumina;*.xml");
    activeFileChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                                    [this] (const juce::FileChooser& fc) {
                                        const auto f = fc.getResult();
                                        if (f != juce::File {})
                                            processor.savePresetToFile (f);
                                    });
}

void LuminaWorshipAudioProcessorEditor::openLoadPresetChooser()
{
    activeFileChooser = std::make_unique<juce::FileChooser> ("Load Lumina Worship Preset",
                                                             juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
                                                             "*.lumina;*.xml");
    activeFileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                    [this] (const juce::FileChooser& fc) {
                                        const auto f = fc.getResult();
                                        if (f.existsAsFile())
                                            processor.loadPresetFromFile (f);
                                    });
}

void LuminaWorshipAudioProcessorEditor::timerCallback()
{
    // Update meters & card active states
    inMeter.setLevels (processor.getInputPeakL(), processor.getInputPeakR());
    outMeter.setLevels (processor.getOutputPeakL(), processor.getOutputPeakR());
    compGrMeter.setGrDb (processor.getCompGrDb());

    gateCard.setActiveState (gateOnBtn->isActive());
    compCard.setActiveState (compOnBtn->isActive());
    octCard.setActiveState  (octOnBtn->isActive());
    odCard.setActiveState   (odOnBtn->isActive());
    ampCard.setActiveState  (ampOnBtn->isActive() || cabOnBtn->isActive());
    modCard.setActiveState  (modOnBtn->isActive());
    dlyCard.setActiveState  (dlyOnBtn->isActive());
    revCard.setActiveState  (revOnBtn->isActive());

    // Delay sync readout
    const bool synced = dlySyncBtn.getToggleState();
    dlyTimeKnob->setControlEnabled (! synced);
    dlyDivBox.setEnabled (synced);
    dlyReadoutLabel.setText (juce::String (std::lround (processor.getActiveDelayMs())) + " ms  ("
                                 + juce::String (processor.getLastBpm(), 1) + " BPM)",
                             juce::dontSendNotification);

    // Shimmer knob emphasis
    const bool isShimmer = (revModeBox.getSelectedId() == 1);
    revShimmerKnob->setControlEnabled (isShimmer);

    // Custom IR label
    const auto irName = processor.getCustomIRName();
    if (irName.isNotEmpty() && processor.hasCustomIRLoaded())
        irNameLabel.setText ("IR: " + irName, juce::dontSendNotification);
    else
        irNameLabel.setText ("Built-in Speaker Voicing", juce::dontSendNotification);

    clearIrBtn.setEnabled (processor.hasCustomIRLoaded());

    // Status bar
    const double sr = processor.getSampleRate();
    statusLabel.setText ("Gate -> Comp -> Octave -> Drive -> Amp/Cab -> Mod/Trem -> Delay -> Reverb    |    "
                             + juce::String (sr / 1000.0, 1) + " kHz    |    "
                             + juce::String (processor.getLastBpm(), 1) + " BPM",
                         juce::dontSendNotification);

    // Live YIN tuner analysis only when visible (zero idle CPU)
    if (tunerVisible)
        tunerPanel.setResult (processor.analyzeTuner());
}

void LuminaWorshipAudioProcessorEditor::paint (juce::Graphics& g)
{
    using namespace lumina::ui;
    const auto bounds = getLocalBounds().toFloat();

    // Rich midnight ambient backdrop
    juce::ColourGradient bg (colors::bgMid, bounds.getCentreX(), 0.0f,
                             colors::bgDark, bounds.getCentreX(), bounds.getBottom(), true);
    g.setGradientFill (bg);
    g.fillAll();

    // Subtle ethereal top glow
    juce::ColourGradient aura (colors::dlyAccent.withAlpha (0.09f), bounds.getCentreX(), 20.0f,
                               juce::Colours::transparentBlack, bounds.getCentreX(), 280.0f, true);
    g.setGradientFill (aura);
    g.fillRect (0, 0, getWidth(), 280);

    // Header bar panel
    g.setColour (juce::Colour (0xff0d131f).withAlpha (0.94f));
    g.fillRect (0, 0, getWidth(), 56);
    g.setColour (colors::cardBorder.withAlpha (0.65f));
    g.fillRect (0, 56, getWidth(), 1);

    // Brand Wordmark
    g.setColour (colors::textPrimary);
    g.setFont (juce::FontOptions (21.0f, juce::Font::bold));
    g.drawText ("LUMINA", 18, 9, 130, 24, juce::Justification::centredLeft, false);

    g.setColour (colors::dlyAccent.withAlpha (0.85f));
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText ("WORSHIP SUITE  •  VST3 / AU", 19, 32, 210, 14, juce::Justification::centredLeft, false);

    // Footer panel
    const int footerH = 66;
    const int footerY = getHeight() - footerH;
    g.setColour (juce::Colour (0xff0b1019));
    g.fillRect (0, footerY, getWidth(), footerH);
    g.setColour (colors::cardBorder.withAlpha (0.65f));
    g.fillRect (0, footerY, getWidth(), 1);
}

void LuminaWorshipAudioProcessorEditor::resized()
{
    const int W = getWidth();
    const int H = getHeight();
    const int pad = 12;

    // --- Header ---
    const int headerMidY = 14;
    const int presetW = 240;
    const int presetStartX = juce::jmax (230, (W - presetW - 180) / 2);
    prevPresetBtn.setBounds (presetStartX, headerMidY, 28, 28);
    presetBox.setBounds (presetStartX + 32, headerMidY, presetW, 28);
    nextPresetBtn.setBounds (presetStartX + 36 + presetW, headerMidY, 28, 28);
    savePresetBtn.setBounds (presetStartX + 72 + presetW, headerMidY, 50, 28);
    loadPresetBtn.setBounds (presetStartX + 126 + presetW, headerMidY, 50, 28);

    tunerToggleBtn.setBounds (W - 102, headerMidY, 86, 28);

    int contentTop = 68;
    if (tunerVisible)
    {
        const int tunerH = 64;
        tunerPanel.setBounds (pad, contentTop, W - pad * 2, tunerH);
        tunerMuteBtn.setBounds (W - pad - 106, contentTop + 18, 90, 28);
        contentTop += tunerH + 10;
    }

    // --- Footer ---
    const int footerH = 66;
    const int footerY = H - footerH;
    inputGainKnob->setBounds (14, footerY + 4, 62, 58);
    inMeter.setBounds (80, footerY + 24, 128, 18);
    outputGainKnob->setBounds (W - 76, footerY + 4, 62, 58);
    outMeter.setBounds (W - 208, footerY + 24, 128, 18);
    statusLabel.setBounds (218, footerY + 20, W - 436, 24);

    // --- 2-Row Pedalboard Grid ---
    const int gridH = footerY - contentTop - pad;
    const int gap = 10;
    const int rowH = (gridH - gap) / 2;
    const int row1Y = contentTop;
    const int row2Y = contentTop + rowH + gap;
    const int innerW = W - pad * 2;

    // Row 1 proportions: Gate(14%) | Comp(27%) | OD(20%) | Amp&Cab(39%)
    const int gW = static_cast<int> ((innerW - gap * 3) * 0.145f);
    const int cW = static_cast<int> ((innerW - gap * 3) * 0.275f);
    const int oW = static_cast<int> ((innerW - gap * 3) * 0.205f);
    const int aW = innerW - gap * 3 - gW - cW - oW;

    int x = pad;
    gateCard.setBounds (x, row1Y, gW, rowH); x += gW + gap;
    compCard.setBounds (x, row1Y, cW, rowH); x += cW + gap;
    odCard.setBounds   (x, row1Y, oW, rowH); x += oW + gap;
    ampCard.setBounds  (x, row1Y, aW, rowH);

    // Row 2 proportions: Octave(16%) | Mod/Trem(20%) | Delay(32%) | Reverb(32%)
    const int octW = static_cast<int> ((innerW - gap * 3) * 0.16f);
    const int mW   = static_cast<int> ((innerW - gap * 3) * 0.20f);
    const int dW   = static_cast<int> ((innerW - gap * 3) * 0.32f);
    const int rW   = innerW - gap * 3 - octW - mW - dW;

    x = pad;
    octCard.setBounds (x, row2Y, octW, rowH); x += octW + gap;
    modCard.setBounds (x, row2Y, mW, rowH);   x += mW + gap;
    dlyCard.setBounds (x, row2Y, dW, rowH);   x += dW + gap;
    revCard.setBounds (x, row2Y, rW, rowH);

    // Helper to lay out a grid of knobs cleanly inside a card
    auto layoutKnobRow = [] (std::initializer_list<lumina::ui::LabeledKnob*> knobs,
                             int startX, int startY, int totalW, int knobH) {
        const int n = static_cast<int> (knobs.size());
        if (n == 0) return;
        const int kw = totalW / n;
        int i = 0;
        for (auto* k : knobs)
        {
            k->setBounds (startX + i * kw, startY, kw, knobH);
            ++i;
        }
    };

    // --- Gate interior ---
    gateOnBtn->setBounds (gateCard.getWidth() - 62, 12, 50, 22);
    const int gateKnobH = juce::jmin (94, (gateCard.getHeight() - 56) / 2);
    gateThreshKnob->setBounds  (12, 48, gateCard.getWidth() - 24, gateKnobH);
    gateReleaseKnob->setBounds (12, 52 + gateKnobH, gateCard.getWidth() - 24, gateKnobH);

    // --- Comp interior ---
    compOnBtn->setBounds (compCard.getWidth() - 62, 12, 50, 22);
    compGrMeter.setBounds (14, 46, compCard.getWidth() - 28, 16);
    const int compKH = juce::jmin (90, (compCard.getHeight() - 78) / 2);
    layoutKnobRow ({ compThreshKnob.get(), compRatioKnob.get(), compAtkKnob.get() },
                   10, 68, compCard.getWidth() - 20, compKH);
    layoutKnobRow ({ compRelKnob.get(), compMakeupKnob.get(), compBlendKnob.get() },
                   10, 72 + compKH, compCard.getWidth() - 20, compKH);

    // --- OD interior ---
    odOnBtn->setBounds (odCard.getWidth() - 62, 12, 50, 22);
    odModeBox.setBounds (14, 48, odCard.getWidth() - 28, 26);
    const int odKH = juce::jmin (104, odCard.getHeight() - 106);
    layoutKnobRow ({ odDriveKnob.get(), odToneKnob.get(), odLevelKnob.get() },
                   8, 92, odCard.getWidth() - 16, odKH);

    // --- Amp & Cab interior ---
    cabOnBtn->setBounds (ampCard.getWidth() - 64, 12, 52, 22);
    ampOnBtn->setBounds (ampCard.getWidth() - 122, 12, 54, 22);
    const int ampW = ampCard.getWidth();
    const int comboW = (ampW - 36) / 2;
    ampModelBox.setBounds (14, 46, comboW, 25);
    cabModelBox.setBounds (22 + comboW, 46, comboW, 25);

    loadIrBtn.setBounds (14, 77, 74, 22);
    clearIrBtn.setBounds (92, 77, 26, 22);
    irNameLabel.setBounds (124, 77, ampW - 138, 22);

    const int ampKH = juce::jmin (84, (ampCard.getHeight() - 114) / 2);
    layoutKnobRow ({ ampGainKnob.get(), ampBassKnob.get(), ampMidKnob.get() },
                   10, 106, ampW - 20, ampKH);
    layoutKnobRow ({ ampTrebleKnob.get(), ampPresKnob.get(), ampMasterKnob.get() },
                   10, 108 + ampKH, ampW - 20, ampKH);

    // --- Octave / Sub interior ---
    octOnBtn->setBounds (octCard.getWidth() - 62, 12, 50, 22);
    const int octKH = juce::jmin (96, (octCard.getHeight() - 60) / 2);
    layoutKnobRow ({ octSubKnob.get(), octUpKnob.get() },
                   8, 50, octCard.getWidth() - 16, octKH);
    layoutKnobRow ({ octDryKnob.get(), octToneKnob.get() },
                   8, 54 + octKH, octCard.getWidth() - 16, octKH);

    // --- Mod / Trem interior ---
    modOnBtn->setBounds (modCard.getWidth() - 62, 12, 50, 22);
    modModeBox.setBounds (14, 48, modCard.getWidth() - 28, 26);
    const int modKH = juce::jmin (104, modCard.getHeight() - 106);
    layoutKnobRow ({ modRateKnob.get(), modDepthKnob.get(), modMixKnob.get() },
                   8, 92, modCard.getWidth() - 16, modKH);

    // --- Delay interior ---
    dlyOnBtn->setBounds (dlyCard.getWidth() - 62, 12, 50, 22);
    const int dWIn = dlyCard.getWidth();
    dlyModeBox.setBounds (12, 46, 108, 25);
    dlySyncBtn.setBounds (125, 46, 62, 25);
    dlyDivBox.setBounds (192, 46, 62, 25);
    dlyTrailsBtn.setBounds (dWIn - 82, 46, 70, 25);
    dlyReadoutLabel.setBounds (14, 76, dWIn - 28, 18);

    const int dlyKH = juce::jmin (108, dlyCard.getHeight() - 118);
    layoutKnobRow ({ dlyTimeKnob.get(), dlyFbKnob.get(), dlyModKnob.get(), dlyToneKnob.get(), dlyMixKnob.get() },
                   6, 104, dWIn - 12, dlyKH);

    // --- Reverb interior ---
    revOnBtn->setBounds (revCard.getWidth() - 62, 12, 50, 22);
    const int rWIn = revCard.getWidth();
    revModeBox.setBounds (12, 46, 134, 25);
    revFreezeBtn.setBounds (152, 46, 80, 25);
    revTrailsBtn.setBounds (rWIn - 82, 46, 70, 25);

    const int revKH = juce::jmin (108, revCard.getHeight() - 118);
    layoutKnobRow ({ revDecayKnob.get(), revPreDelayKnob.get(), revDampKnob.get(), revShimmerKnob.get(), revMixKnob.get() },
                   6, 104, rWIn - 12, revKH);
}

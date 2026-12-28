#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "../DSP/Tuner.h"
#include "LookAndFeel.h"

namespace lumina::ui
{
/** Rotary knob paired with a clean uppercase title and formatted value readout. */
class LabeledKnob final : public juce::Component
{
public:
    LabeledKnob (juce::AudioProcessorValueTreeState& apvts,
                 const juce::String& paramID,
                 const juce::String& labelText,
                 juce::Colour accent,
                 const juce::String& suffix = {})
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
        slider.setPopupDisplayEnabled (false, false, nullptr);
        addAndMakeVisible (slider);

        nameLabel.setText (labelText, juce::dontSendNotification);
        nameLabel.setJustificationType (juce::Justification::centred);
        nameLabel.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        nameLabel.setColour (juce::Label::textColourId, colors::textMuted);
        addAndMakeVisible (nameLabel);

        valueLabel.setJustificationType (juce::Justification::centred);
        valueLabel.setFont (juce::FontOptions (10.5f, juce::Font::plain));
        valueLabel.setColour (juce::Label::textColourId, colors::textPrimary.withAlpha (0.88f));
        addAndMakeVisible (valueLabel);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramID, slider);

        unitSuffix = suffix;
        slider.onValueChange = [this] { updateValueText(); };
        updateValueText();
    }

    void setSuffix (const juce::String& s)
    {
        unitSuffix = s;
        updateValueText();
    }

    void setControlEnabled (bool en)
    {
        slider.setEnabled (en);
        nameLabel.setAlpha (en ? 1.0f : 0.45f);
        valueLabel.setAlpha (en ? 1.0f : 0.45f);
        repaint();
    }

    void resized() override
    {
        auto b = getLocalBounds();
        nameLabel.setBounds (b.removeFromTop (15));
        valueLabel.setBounds (b.removeFromBottom (15));
        slider.setBounds (b);
    }

private:
    void updateValueText()
    {
        const double val = slider.getValue();
        juce::String text;
        if (unitSuffix == "Hz")
            text = juce::String (val, 2) + " Hz";
        else if (unitSuffix == ":1")
            text = juce::String (val, 1) + ":1";
        else if (unitSuffix == "dB")
            text = (val > 0.0f ? "+" : "") + juce::String (val, 1) + " dB";
        else if (unitSuffix == "ms")
            text = juce::String (std::lround (val)) + " ms";
        else if (unitSuffix == "%")
            text = juce::String (std::lround (val)) + "%";
        else
            text = juce::String (val, 1) + unitSuffix;

        valueLabel.setText (text, juce::dontSendNotification);
    }

    juce::Slider slider;
    juce::Label nameLabel;
    juce::Label valueLabel;
    juce::String unitSuffix;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

/** Inverted bypass LED toggle (ON = effect active, OFF = bypassed). */
class BypassLedButton final : public juce::Component
{
public:
    BypassLedButton (juce::AudioProcessorValueTreeState& apvts,
                     const juce::String& bypassParamID,
                     juce::Colour accentColour,
                     const juce::String& text = "ON")
        : accent (accentColour), label (text)
    {
        button.setClickingTogglesState (true);
        addAndMakeVisible (button);

        // Attach to bypass param, invert visually via custom paint
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, bypassParamID, button);
        button.onStateChange = [this] { repaint(); };
        button.setAlpha (0.0f); // hit area only; we draw crisp LED pill
        setInterceptsMouseClicks (false, true);
    }

    bool isActive() const noexcept { return ! button.getToggleState(); }

    void paint (juce::Graphics& g) override
    {
        const bool active = isActive();
        const auto bounds = getLocalBounds().toFloat().reduced (1.0f);

        g.setColour (active ? accent.withAlpha (0.22f) : juce::Colour (0xff0e1420));
        g.fillRoundedRectangle (bounds, bounds.getHeight() * 0.5f);

        g.setColour (active ? accent.withAlpha (0.9f) : colors::cardBorder);
        g.drawRoundedRectangle (bounds, bounds.getHeight() * 0.5f, 1.0f);

        const float ledR = 3.5f;
        const float lx = bounds.getX() + 9.0f;
        const float ly = bounds.getCentreY();
        if (active)
        {
            g.setColour (accent.withAlpha (0.4f));
            g.fillEllipse (lx - ledR * 2.0f, ly - ledR * 2.0f, ledR * 4.0f, ledR * 4.0f);
        }
        g.setColour (active ? accent : colors::textDim.darker (0.3f));
        g.fillEllipse (lx - ledR, ly - ledR, ledR * 2.0f, ledR * 2.0f);

        g.setColour (active ? colors::textPrimary : colors::textDim);
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.drawText (active ? label : "OFF",
                    bounds.withTrimmedLeft (15.0f).withTrimmedRight (4.0f).toNearestInt(),
                    juce::Justification::centred, false);
    }

    void resized() override { button.setBounds (getLocalBounds()); }

private:
    juce::Colour accent;
    juce::String label;
    juce::TextButton button;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

/** Styled pedal module container card with top accent bar and title. */
class PedalCard final : public juce::Component
{
public:
    PedalCard (const juce::String& titleText, const juce::String& subtitleText, juce::Colour accentColour)
        : title (titleText), subtitle (subtitleText), accent (accentColour) {}

    void setActiveState (bool isOn)
    {
        if (active != isOn)
        {
            active = isOn;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat().reduced (1.0f);

        // Soft ambient drop shadow
        g.setColour (juce::Colours::black.withAlpha (0.32f));
        g.fillRoundedRectangle (bounds.translated (0.0f, 2.0f), 12.0f);

        // Card gradient surface
        juce::ColourGradient bg (colors::cardBg.brighter (active ? 0.04f : -0.04f), bounds.getX(), bounds.getY(),
                                 juce::Colour (0xff101622), bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (bounds, 12.0f);

        // Top glowing accent strip
        juce::Path topBar;
        topBar.addRoundedRectangle (bounds.getX() + 14.0f, bounds.getY() + 1.0f,
                                    bounds.getWidth() - 28.0f, 3.0f, 1.5f);
        g.setColour (active ? accent : colors::textDim.withAlpha (0.3f));
        g.fillPath (topBar);

        // Subtle border
        g.setColour (active ? accent.withAlpha (0.38f) : colors::cardBorder.withAlpha (0.7f));
        g.drawRoundedRectangle (bounds, 12.0f, 1.0f);

        // Header text
        g.setColour (active ? colors::textPrimary : colors::textMuted);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (title, 14, 10, getWidth() - 80, 18, juce::Justification::centredLeft, false);

        if (subtitle.isNotEmpty())
        {
            g.setColour (colors::textDim);
            g.setFont (juce::FontOptions (9.5f, juce::Font::plain));
            g.drawText (subtitle, 14, 27, getWidth() - 80, 12, juce::Justification::centredLeft, false);
        }
    }

private:
    juce::String title;
    juce::String subtitle;
    juce::Colour accent;
    bool active = true;
};

/** Horizontal or vertical stereo / mono level meter. */
class StereoLevelMeter final : public juce::Component
{
public:
    explicit StereoLevelMeter (bool isHorizontal = true) : horizontal (isHorizontal) {}

    void setLevels (float leftLin, float rightLin)
    {
        levelL = std::clamp (leftLin, 0.0f, 1.5f);
        levelR = std::clamp (rightLin, 0.0f, 1.5f);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff090d14));
        g.fillRoundedRectangle (b, 3.0f);

        auto toNormDb = [] (float lin) {
            const float db = (lin > 1.0e-4f) ? 20.0f * std::log10 (lin) : -60.0f;
            return std::clamp ((db + 54.0f) / 60.0f, 0.0f, 1.0f);
        };

        const float nL = toNormDb (levelL);
        const float nR = toNormDb (levelR);

        if (horizontal)
        {
            const float halfH = (b.getHeight() - 3.0f) * 0.5f;
            drawBar (g, { b.getX() + 1.0f, b.getY() + 1.0f, (b.getWidth() - 2.0f) * nL, halfH });
            drawBar (g, { b.getX() + 1.0f, b.getY() + 2.0f + halfH, (b.getWidth() - 2.0f) * nR, halfH });
        }
    }

private:
    static void drawBar (juce::Graphics& g, juce::Rectangle<float> r)
    {
        if (r.getWidth() <= 0.5f)
            return;
        juce::ColourGradient grad (colors::goodGreen, r.getX(), r.getY(),
                                   colors::odAccent, r.getX() + 110.0f, r.getY(), false);
        grad.addColour (0.85, colors::ampAccent);
        grad.addColour (1.0, colors::dangerRed);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, 2.0f);
    }

    bool horizontal = true;
    float levelL = 0.0f;
    float levelR = 0.0f;
};

/** Compact horizontal Compressor Gain Reduction meter. */
class GainReductionMeter final : public juce::Component
{
public:
    void setGrDb (float positiveGrDb)
    {
        grDb = std::clamp (positiveGrDb, 0.0f, 24.0f);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff0b1019));
        g.fillRoundedRectangle (b, 3.0f);
        g.setColour (colors::cardBorder.withAlpha (0.6f));
        g.drawRoundedRectangle (b, 3.0f, 0.75f);

        const float norm = grDb / 18.0f;
        const float fillW = std::clamp (norm, 0.0f, 1.0f) * (b.getWidth() - 4.0f);
        if (fillW > 1.0f)
        {
            g.setColour (colors::compAccent.withAlpha (0.9f));
            // Grow right-to-left (classic GR meter feel)
            g.fillRoundedRectangle (b.getRight() - 2.0f - fillW, b.getY() + 2.0f, fillW, b.getHeight() - 4.0f, 2.0f);
        }

        g.setColour (colors::textDim);
        g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
        g.drawText (grDb > 0.2f ? ("GR -" + juce::String (grDb, 1) + " dB") : "GR 0.0 dB",
                    b.toNearestInt(), juce::Justification::centred, false);
    }

private:
    float grDb = 0.0f;
};

/** Chromatic Guitar Tuner overlay drawer using lock-free YIN results. */
class TunerPanel final : public juce::Component
{
public:
    void setResult (const lumina::dsp::TunerResult& r)
    {
        result = r;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (juce::Colour (0xe60a0e16));
        g.fillRoundedRectangle (b, 10.0f);
        g.setColour (colors::dlyAccent.withAlpha (0.55f));
        g.drawRoundedRectangle (b, 10.0f, 1.25f);

        // Left: Detected note badge
        const bool inTune = result.hasSignal && std::abs (result.cents) <= 3.5f;
        const auto noteCol = ! result.hasSignal ? colors::textDim
                                                : (inTune ? colors::goodGreen : colors::odAccent);

        juce::String noteStr = result.hasSignal
                                   ? (juce::String (result.noteName) + juce::String (result.octave))
                                   : "--";
        g.setColour (noteCol);
        g.setFont (juce::FontOptions (34.0f, juce::Font::bold));
        g.drawText (noteStr, 20, 6, 90, getHeight() - 12, juce::Justification::centred, false);

        g.setColour (colors::textMuted);
        g.setFont (juce::FontOptions (11.5f, juce::Font::plain));
        const juce::String freqText = result.hasSignal ? (juce::String (result.frequencyHz, 1) + " Hz") : "Play a string";
        g.drawText (freqText, 108, 12, 110, 20, juce::Justification::centredLeft, false);

        const juce::String centText = result.hasSignal
                                          ? ((result.cents >= 0.0f ? "+" : "") + juce::String (result.cents, 1) + " ct")
                                          : "A4 = 440 Hz";
        g.setColour (inTune ? colors::goodGreen : colors::textDim);
        g.drawText (centText, 108, 32, 110, 20, juce::Justification::centredLeft, false);

        // Centre: Cents needle gauge
        const float gaugeX = 232.0f;
        const float gaugeW = std::max (120.0f, static_cast<float> (getWidth()) - 380.0f);
        const float gaugeCY = b.getCentreY();
        const float gaugeH = 10.0f;

        g.setColour (juce::Colour (0xff1a2333));
        g.fillRoundedRectangle (gaugeX, gaugeCY - gaugeH * 0.5f, gaugeW, gaugeH, 5.0f);

        // Tick marks
        for (int tick = -50; tick <= 50; tick += 10)
        {
            const float nx = gaugeX + ((static_cast<float> (tick) + 50.0f) / 100.0f) * gaugeW;
            const bool isZero = (tick == 0);
            g.setColour (isZero ? colors::goodGreen : colors::textDim.withAlpha (0.55f));
            g.fillRect (nx - (isZero ? 1.5f : 0.75f), gaugeCY - (isZero ? 14.0f : 9.0f),
                        isZero ? 3.0f : 1.5f, isZero ? 28.0f : 18.0f);
        }

        if (result.hasSignal)
        {
            const float norm = std::clamp ((result.cents + 50.0f) / 100.0f, 0.0f, 1.0f);
            const float nx = gaugeX + norm * gaugeW;
            if (inTune)
            {
                g.setColour (colors::goodGreen.withAlpha (0.28f));
                g.fillEllipse (nx - 16.0f, gaugeCY - 16.0f, 32.0f, 32.0f);
            }
            g.setColour (noteCol);
            g.fillRoundedRectangle (nx - 4.0f, gaugeCY - 16.0f, 8.0f, 32.0f, 4.0f);
        }
    }

private:
    lumina::dsp::TunerResult result;
};

} // namespace lumina::ui

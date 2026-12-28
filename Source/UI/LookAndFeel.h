#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace lumina::ui
{
namespace colors
{
    inline const juce::Colour bgDark      { 0xff0b0f17 };
    inline const juce::Colour bgMid       { 0xff121824 };
    inline const juce::Colour cardBg      { 0xff161e2c };
    inline const juce::Colour cardBorder  { 0xff283449 };
    inline const juce::Colour textPrimary { 0xfff1f5f9 };
    inline const juce::Colour textMuted   { 0xff94a3b8 };
    inline const juce::Colour textDim     { 0xff64748b };

    inline const juce::Colour gateAccent  { 0xff8fa3bf };
    inline const juce::Colour compAccent  { 0xff2ec4b6 };
    inline const juce::Colour octAccent   { 0xfff472b6 };
    inline const juce::Colour odAccent    { 0xfff4a261 };
    inline const juce::Colour ampAccent   { 0xffe9c46a };
    inline const juce::Colour modAccent   { 0xffa78bfa };
    inline const juce::Colour dlyAccent   { 0xff38bdf8 };
    inline const juce::Colour revAccent   { 0xff818cf8 };
    inline const juce::Colour goodGreen   { 0xff34d399 };
    inline const juce::Colour dangerRed   { 0xfff87171 };
}

class LuminaLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LuminaLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;

    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;

    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
};

} // namespace lumina::ui

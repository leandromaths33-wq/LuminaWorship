#include "LookAndFeel.h"

namespace lumina::ui
{
LuminaLookAndFeel::LuminaLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, colors::bgDark);
    setColour (juce::Label::textColourId, colors::textPrimary);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0f1520));
    setColour (juce::ComboBox::textColourId, colors::textPrimary);
    setColour (juce::ComboBox::outlineColourId, colors::cardBorder);
    setColour (juce::ComboBox::arrowColourId, colors::textMuted);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff121926));
    setColour (juce::PopupMenu::textColourId, colors::textPrimary);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff26354d));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c2738));
    setColour (juce::TextButton::buttonOnColourId, colors::dlyAccent);
    setColour (juce::TextButton::textColourOffId, colors::textPrimary);
    setColour (juce::TextButton::textColourOnId, colors::bgDark);
}

void LuminaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float rotaryStartAngle,
                                          float rotaryEndAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                static_cast<float> (width), static_cast<float> (height))
                            .reduced (4.0f);
    const float diameter = std::min (bounds.getWidth(), bounds.getHeight());
    const float radius = diameter * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const bool enabled = slider.isEnabled();
    auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
    if (accent.isTransparent())
        accent = colors::dlyAccent;
    if (! enabled)
        accent = colors::textDim;

    // Outer track arc
    const float trackRadius = radius - 2.0f;
    const float trackThickness = std::max (2.6f, diameter * 0.068f);

    juce::Path bgArc;
    bgArc.addCentredArc (centre.x, centre.y, trackRadius, trackRadius, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff243044));
    g.strokePath (bgArc, juce::PathStrokeType (trackThickness, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    // Active value arc
    if (sliderPos > 0.002f)
    {
        juce::Path valArc;
        valArc.addCentredArc (centre.x, centre.y, trackRadius, trackRadius, 0.0f,
                              rotaryStartAngle, angle, true);
        g.setColour (accent.withAlpha (enabled ? 0.95f : 0.4f));
        g.strokePath (valArc, juce::PathStrokeType (trackThickness, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
    }

    // Knob metallic body
    const float knobR = radius * 0.72f;
    const auto knobBounds = juce::Rectangle<float> (knobR * 2.0f, knobR * 2.0f).withCentre (centre);

    // Subtle drop shadow
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (knobBounds.translated (0.0f, 2.0f));

    // Gradient cap
    juce::ColourGradient grad (juce::Colour (0xff2a364c), centre.x - knobR * 0.4f, centre.y - knobR * 0.5f,
                               juce::Colour (0xff121823), centre.x + knobR * 0.5f, centre.y + knobR * 0.6f,
                               true);
    g.setGradientFill (grad);
    g.fillEllipse (knobBounds);

    g.setColour (juce::Colour (0xff3a4a66).withAlpha (0.7f));
    g.drawEllipse (knobBounds.reduced (0.5f), 1.0f);

    // Pointer notch
    juce::Path pointer;
    const float pLen = knobR * 0.55f;
    const float pThick = std::max (2.0f, knobR * 0.11f);
    pointer.addRoundedRectangle (-pThick * 0.5f, -knobR + 2.5f, pThick, pLen, pThick * 0.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (enabled ? accent.brighter (0.35f) : colors::textDim);
    g.fillPath (pointer);
}

void LuminaLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                                      int buttonX, int buttonY, int buttonW, int buttonH,
                                      juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0.5f, 0.5f, static_cast<float> (width - 1),
                                           static_cast<float> (height - 1));
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (box.isMouseOver() ? colors::textMuted : box.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    // Chevron arrow
    const float cx = static_cast<float> (buttonX) + static_cast<float> (buttonW) * 0.5f;
    const float cy = static_cast<float> (buttonY) + static_cast<float> (buttonH) * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath (cx - 4.0f, cy - 2.0f);
    arrow.lineTo (cx, cy + 2.5f);
    arrow.lineTo (cx + 4.0f, cy - 2.0f);
    g.setColour (colors::textMuted);
    g.strokePath (arrow, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void LuminaLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                              const juce::Colour& backgroundColour,
                                              bool shouldDrawButtonAsHighlighted,
                                              bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.75f);
    auto col = backgroundColour;

    if (button.getToggleState())
        col = button.findColour (juce::TextButton::buttonOnColourId);

    if (shouldDrawButtonAsDown)
        col = col.darker (0.18f);
    else if (shouldDrawButtonAsHighlighted)
        col = col.brighter (0.12f);

    g.setColour (col);
    g.fillRoundedRectangle (bounds, 6.0f);

    const auto borderCol = button.getToggleState()
                               ? col.brighter (0.25f)
                               : colors::cardBorder.brighter (shouldDrawButtonAsHighlighted ? 0.35f : 0.0f);
    g.setColour (borderCol);
    g.drawRoundedRectangle (bounds, 6.0f, 1.0f);
}

void LuminaLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                          bool shouldDrawButtonAsHighlighted,
                                          bool /*shouldDrawButtonAsDown*/)
{
    const bool on = button.getToggleState();
    auto accent = button.findColour (juce::ToggleButton::tickColourId);
    if (accent.isTransparent())
        accent = colors::goodGreen;

    const auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (on ? accent.withAlpha (0.20f) : juce::Colour (0xff0f1520));
    g.fillRoundedRectangle (bounds, 10.0f);

    g.setColour (on ? accent.withAlpha (0.85f)
                    : (shouldDrawButtonAsHighlighted ? colors::textMuted : colors::cardBorder));
    g.drawRoundedRectangle (bounds, 10.0f, 1.0f);

    // Status LED dot
    const float ledR = 3.5f;
    const float ledX = bounds.getX() + 9.0f;
    const float ledY = bounds.getCentreY();
    if (on)
    {
        g.setColour (accent.withAlpha (0.35f));
        g.fillEllipse (ledX - ledR * 1.9f, ledY - ledR * 1.9f, ledR * 3.8f, ledR * 3.8f);
    }
    g.setColour (on ? accent : colors::textDim.darker (0.4f));
    g.fillEllipse (ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);

    g.setColour (on ? colors::textPrimary : colors::textMuted);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawFittedText (button.getButtonText(),
                      bounds.withTrimmedLeft (18.0f).withTrimmedRight (6.0f).toNearestInt(),
                      juce::Justification::centredLeft, 1);
}

juce::Font LuminaLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (12.0f, juce::Font::plain));
}

juce::Font LuminaLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return juce::Font (juce::FontOptions (juce::jmin (12.0f, static_cast<float> (buttonHeight) * 0.52f), juce::Font::bold));
}

} // namespace lumina::ui

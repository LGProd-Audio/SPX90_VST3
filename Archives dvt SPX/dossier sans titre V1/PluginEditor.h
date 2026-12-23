#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class SPX90LookAndFeel : public juce::LookAndFeel_V4 {
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, const float rotaryStartAngle,
                          const float rotaryEndAngle, juce::Slider&) override
    {
        auto radius = (float)juce::jmin(width / 2, height / 2) - 4.0f;
        auto centreX = (float)x + (float)width * 0.5f;
        auto centreY = (float)y + (float)height * 0.5f;
        auto rx = centreX - radius;
        auto ry = centreY - radius;
        auto rw = radius * 2.0f;
        auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        g.setColour(juce::Colour(0xff18181a));
        g.fillEllipse(rx, ry, rw, rw);

        g.setColour(juce::Colour(0xff55555a));
        g.drawEllipse(rx, ry, rw, rw, 2.0f);

        juce::Path p;
        auto pointerLength = radius * 0.65f;
        auto pointerThickness = 3.0f;
        p.addRectangle(-pointerThickness * 0.5f, -radius + 3.0f, pointerThickness, pointerLength);
        p.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));

        g.setColour(juce::Colours::white);
        g.fillPath(p);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
    {
        if (button.getComponentID() == "LOGO_BTN")
            return;

        auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
        bool isToggled = button.getToggleState();

        juce::Colour baseColor = shouldDrawButtonAsDown ? juce::Colour(0xff121315)
                               : shouldDrawButtonAsHighlighted ? juce::Colour(0xff34363b)
                               : juce::Colour(0xff292b30);

        g.setColour(baseColor);
        g.fillRoundedRectangle(bounds, 3.0f);

        g.setColour(juce::Colour(0xff101012));
        g.drawRoundedRectangle(bounds, 3.0f, 1.5f);

        if (button.getClickingTogglesState()) {
            juce::Rectangle<float> led(bounds.getX() + 6.0f, bounds.getY() + 6.0f, 6.0f, 6.0f);
            g.setColour(isToggled ? juce::Colour(0xffff1744) : juce::Colour(0xff4a1018));
            g.fillEllipse(led);
        }
    }
};

class SPX90AudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    SPX90AudioProcessorEditor(SPX90AudioProcessor&);
    ~SPX90AudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawInputLedMeter(juce::Graphics& g, juce::Rectangle<int> bounds);
    void changeProgramBy(int delta);

    SPX90AudioProcessor& audioProcessor;
    SPX90LookAndFeel customLookAndFeel;

    bool showInfoScreen = false;
    juce::TextButton logoInfoButton;

    juce::ComboBox programSelector;
    juce::TextButton memDownButton { "MEM -" };
    juce::TextButton memUpButton   { "MEM +" };
    juce::TextButton bypassButton  { "BYPASS" };

    juce::Slider p1Slider, p2Slider, mixSlider;
    juce::Label p1Label, p2Label, mixLabel;
    juce::ToggleButton vintageButton;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ComboAttachment>  programAttachment;
    std::unique_ptr<SliderAttachment> p1Attachment, p2Attachment, mixAttachment;
    std::unique_ptr<ButtonAttachment> vintageAttachment, bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SPX90AudioProcessorEditor)
};

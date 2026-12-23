#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class SPX90LookAndFeel : public juce::LookAndFeel_V4
{
public:
    SPX90LookAndFeel();
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, const float rotaryStartAngle,
                           const float rotaryEndAngle, juce::Slider& slider) override;
    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;
};

class SPX90LevelMeter : public juce::Component
{
public:
    SPX90LevelMeter (const juce::String& titleText);
    void setLevels (float newLevelL, float newLevelR);
    void paint (juce::Graphics& g) override;

private:
    juce::String title;
    float levelL = 0.0f;
    float levelR = 0.0f;
};

class SPX90PushButton : public juce::TextButton
{
public:
    SPX90PushButton (const juce::String& name, juce::Colour ledCol);
    void paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

private:
    juce::Colour ledColor;
};

class SPX90_DSPAudioProcessorEditor  : public juce::AudioProcessorEditor,
                                       private juce::Timer,
                                       private juce::AudioProcessorValueTreeState::Listener
{
public:
    SPX90_DSPAudioProcessorEditor (SPX90_DSPAudioProcessor&);
    ~SPX90_DSPAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& event) override;

private:
    void timerCallback() override;
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void updateLCDDisplay();

    SPX90_DSPAudioProcessor& audioProcessor;
    SPX90LookAndFeel customLookAndFeel;

    SPX90LevelMeter inputMeter  { "INPUT LEVEL" };
    SPX90LevelMeter outputMeter { "OUTPUT LEVEL" };

    juce::Slider inputGainKnob, outputGainKnob;
    juce::Slider param1Knob, param2Knob, balanceKnob;

    juce::Label inputLabel, outputLabel;
    juce::Label param1Label, param2Label, balanceLabel;

    juce::ComboBox presetSelector;

    SPX90PushButton paramSelectButton { "PARAM",   juce::Colour(0xff2ecc71) };
    SPX90PushButton triggerButton     { "TRIGGER", juce::Colour(0xfff1c40f) };
    SPX90PushButton bypassButton      { "BYPASS",  juce::Colour(0xffe74c3c) };
    SPX90PushButton bit12Button       { "12-BIT",  juce::Colour(0xffe67e22) };

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> param1Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> param2Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> balanceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> presetAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bit12Attachment;

    juce::String lcdLine1;
    juce::String lcdLine2;
    int lcdTimeoutCounter = 0;
    int selectedParamPage = 0;
    bool isAboutScrolling = false;
    int aboutScrollTick = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SPX90_DSPAudioProcessorEditor)
};

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// ==============================================================================
// Vu-metre LED vertical stereo (10 LEDs par canal, style SPX90)
// ==============================================================================
class SPX90LedMeter : public juce::Component
{
public:
    SPX90LedMeter(const juce::String& labelText);
    void setLevels(float leftLinear, float rightLinear);
    void paint(juce::Graphics& g) override;

private:
    juce::String title;
    float levelDbL = -60.0f;
    float levelDbR = -60.0f;
};

// ==============================================================================
// Touche poussoir style Yamaha SPX90 avec LED rectangulaire integree
// ==============================================================================
class SPX90PushButton : public juce::TextButton
{
public:
    SPX90PushButton(const juce::String& text, juce::Colour activeLedColor);
    void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

private:
    juce::Colour ledColour;
};

// ==============================================================================
// LookAndFeel personnalise pour les potentiometres rotatifs SPX90
// ==============================================================================
class SPX90LookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, const float rotaryStartAngle,
                          const float rotaryEndAngle, juce::Slider& slider) override;
};

// ==============================================================================
// Editeur principal (Facade Rack 19" Yamaha SPX90)
// ==============================================================================
class SPX90_DSPAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer,
                                      private juce::AudioProcessorValueTreeState::Listener
{
public:
    SPX90_DSPAudioProcessorEditor (SPX90_DSPAudioProcessor&);
    ~SPX90_DSPAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseWheelMove (const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

private:
    void timerCallback() override;
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void updateLCDDisplay();
    void updateKnobLabelsForPreset();

    SPX90_DSPAudioProcessor& audioProcessor;
    SPX90LookAndFeel spxLookAndFeel;

    // Potentiometres
    juce::Slider inputGainKnob;
    juce::Slider outputGainKnob;
    juce::Slider param1Knob;
    juce::Slider param2Knob;
    juce::Slider balanceKnob;

    // Labels des potentiometres
    juce::Label inputLabel;
    juce::Label outputLabel;
    juce::Label param1Label;
    juce::Label param2Label;
    juce::Label balanceLabel;

    // Selecteur de preset et boutons en facade
    juce::ComboBox presetSelector;
    SPX90PushButton paramSelectButton { "PARAM",   juce::Colour(0xff2ecc71) };
    SPX90PushButton triggerButton     { "TRIGGER", juce::Colour(0xfff1c40f) };
    SPX90PushButton bypassButton      { "BYPASS",  juce::Colour(0xffe74c3c) };
    SPX90PushButton bit12Button       { "12-BIT",  juce::Colour(0xffe67e22) };
    SPX90PushButton monoSumButton     { "MONO IN", juce::Colour(0xff3498db) };
    SPX90PushButton storeButton       { "STORE",   juce::Colour(0xffe74c3c) };

    // Vumetres Input et Output
    SPX90LedMeter inputMeter  { "INPUT LEVEL" };
    SPX90LedMeter outputMeter { "OUTPUT LEVEL" };

    // Etat de l'ecran LCD vert
    juce::String lcdLine1 = "01 REV 1 HALL";
    juce::String lcdLine2 = "REV TIME: 2.6 s";
    int lcdTimeoutCounter = 0;
    int selectedParamPage = 0; // 0 = PARAM 1, 1 = PARAM 2, 2 = BALANCE, 3 = 12-BIT
    bool isAboutScrolling = false;
    int aboutScrollTick = 0;
    bool isStoreArmed = false;
    int pendingStoreSlot = 30;
    int lastDisplayedPresetIdx = -1;
    juce::Image cachedChassisImage;
    void renderStaticChassisToCache();
    void refreshPresetComboBox();

    // Attachments APVTS
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> param1Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> param2Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> balanceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bit12Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoSumAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SPX90_DSPAudioProcessorEditor)
};
#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// Vumetre LED Stereo (Input a gauche / Output symetrique a droite)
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

// Bouton poussoir style touche tactile Yamaha SPX90 avec LED temoin
class SPX90PushButton : public juce::TextButton
{
public:
    SPX90PushButton(const juce::String& text, juce::Colour activeLedColor);
    void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

private:
    juce::Colour ledColour;
};

// LookAndFeel custom style rack Yamaha SPX90
class SPX90LookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, const float rotaryStartAngle,
                           const float rotaryEndAngle, juce::Slider& slider) override;
};

class SPX90_DSPAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer,
                                      private juce::AudioProcessorValueTreeState::Listener
{
public:
    SPX90_DSPAudioProcessorEditor (SPX90_DSPAudioProcessor&);
    ~SPX90_DSPAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void updateLCDDisplay();
    void updateKnobLabelsForPreset();

    SPX90_DSPAudioProcessor& audioProcessor;
    SPX90LookAndFeel spxLookAndFeel;

    // Vumetres LED symetriques (Input gauche, Output droite)
    SPX90LedMeter inputMeter  { "INPUT LEVEL" };
    SPX90LedMeter outputMeter { "OUTPUT LEVEL" };

    // Potentiometres
    juce::Slider inputGainKnob, outputGainKnob;
    juce::Slider param1Knob, param2Knob, balanceKnob;
    juce::ComboBox presetSelector;

    // Boutons poussoirs facade Yamaha SPX90
    SPX90PushButton bypassButton      { "BYPASS",       juce::Colour(0xffe74c3c) }; // LED Rouge
    SPX90PushButton paramSelectButton { "PARAM SELECT", juce::Colour(0xff2ecc71) }; // LED Verte
    SPX90PushButton triggerButton     { "TRIGGER",      juce::Colour(0xfff39c12) }; // LED Orange

    // Labels
    juce::Label inputLabel, outputLabel, param1Label, param2Label, balanceLabel;

    // Attachments APVTS
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> param1Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> param2Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> balanceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> presetAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    // Gestion de l'affichage LCD vert et pages PARAM SELECT
    juce::String lcdLine1 = "01 REV 1 HALL";
    juce::String lcdLine2 = "REV TIME: 2570 ms";
    int lcdTimeoutCounter = 0;
    int selectedParamPage = 0; // 0 = PARAM 1, 1 = PARAM 2, 2 = BALANCE

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SPX90_DSPAudioProcessorEditor)
};

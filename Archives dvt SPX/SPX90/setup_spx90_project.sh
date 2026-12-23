#!/bin/bash
set -e

echo "Creation de l'arborescence SPX90_VST3 sur le Bureau..."
mkdir -p "$HOME/Desktop/SPX90_VST3/Source"
cd "$HOME/Desktop/SPX90_VST3"

# 1. CMakeLists.txt
cat << 'EOF' > CMakeLists.txt
cmake_minimum_required(VERSION 3.22)
project(SPX90_Clone VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(SPX90_Clone
    COMPANY_NAME "VintageDSP"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Vdsp
    PLUGIN_CODE Spx9
    FORMATS VST3 AU
    PRODUCT_NAME "SPX90 DSP"
)

target_sources(SPX90_Clone PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(SPX90_Clone PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(SPX90_Clone PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
EOF

# 2. Source/SPX90Engine.h
cat << 'EOF' > Source/SPX90Engine.h
#pragma once
#include <JuceHeader.h>
#include <cmath>
#include <vector>
#include <array>
#include <atomic>

class SPX90Engine {
public:
    void prepare(double sampleRate, int samplesPerBlock) {
        currentSampleRate = sampleRate;

        int maxDelaySamples = static_cast<int>(sampleRate * 0.5);
        delayBufferL.assign(maxDelaySamples, 0.0f);
        delayBufferR.assign(maxDelaySamples, 0.0f);
        writeIndex = 0;

        juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32>(samplesPerBlock), 2 };
        hallReverb.prepare(spec);

        lowPassFilter.prepare(spec);
        lowPassFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        lowPassFilter.setCutoffFrequency(15000.0f);

        for (size_t t = 0; t < reverseTaps.size(); ++t) {
            float progress = static_cast<float>(t + 1) / static_cast<float>(reverseTaps.size());
            reverseTaps[t].delaySamples = static_cast<int>((0.015f + progress * 0.205f) * sampleRate);
            reverseTaps[t].gain = std::pow(progress, 1.6f) * 0.35f;
        }

        lfoPhase1 = 0.0f;
        lfoPhase2 = 1.57f;
        pitchPhase = 0.0f;
        inputPeakLevel.store(0.0f);
    }

    void setParameters(int programIdx, float param1, float param2, float mix, bool vintage16Bit) {
        currentProgram = programIdx;
        p1 = param1;
        p2 = param2;
        wetMix = mix;
        useVintageCrunch = vintage16Bit;

        if (currentProgram == 0) {
            juce::dsp::Reverb::Parameters revParams;
            revParams.roomSize = juce::jlimit(0.1f, 0.98f, p1 / 5.0f);
            revParams.damping = juce::jlimit(0.0f, 1.0f, p2 / 10.0f);
            revParams.wetLevel = 1.0f;
            revParams.dryLevel = 0.0f;
            revParams.width = 0.9f;
            hallReverb.setParameters(revParams);
        }
    }

    void processBlock(juce::AudioBuffer<float>& buffer) {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        const int bufferSize = static_cast<int>(delayBufferL.size());

        float blockPeak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch) {
            blockPeak = std::max(blockPeak, buffer.getMagnitude(ch, 0, numSamples));
        }
        float prevPeak = inputPeakLevel.load();
        inputPeakLevel.store(blockPeak > prevPeak ? blockPeak : prevPeak * 0.85f);

        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        lowPassFilter.process(context);

        juce::AudioBuffer<float> dryBuffer;
        dryBuffer.makeCopyOf(buffer);

        float* channelL = buffer.getWritePointer(0);
        float* channelR = numChannels > 1 ? buffer.getWritePointer(1) : nullptr;

        if (currentProgram == 0) {
            if (useVintageCrunch) {
                for (int i = 0; i < numSamples; ++i) {
                    channelL[i] = apply16BitQuantization(channelL[i]);
                    if (channelR) channelR[i] = apply16BitQuantization(channelR[i]);
                }
            }
            hallReverb.process(context);
        }
        else {
            const float baseDelaySamples = (16.0f / 1000.0f) * static_cast<float>(currentSampleRate);
            const float depthSamples = (p2 / 1000.0f) * static_cast<float>(currentSampleRate);
            const float phaseInc = (2.0f * juce::MathConstants<float>::pi * p1) / static_cast<float>(currentSampleRate);

            const float timeScale = juce::jlimit(0.4f, 1.8f, 0.4f + (p1 * 0.28f));
            const int preDelaySamples = static_cast<int>((p2 * 10.0f / 1000.0f) * currentSampleRate);

            const float semitones = std::round(((p1 - 0.1f) / 4.9f) * 24.0f - 12.0f);
            const float fineCents = (p2 - 5.0f) * 10.0f;
            const float totalSemitones = semitones + (fineCents / 100.0f);
            const float pitchRatio = std::pow(2.0f, totalSemitones / 12.0f);
            const float pitchWindowSamples = 0.045f * static_cast<float>(currentSampleRate);
            const float pitchPhaseInc = (1.0f - pitchRatio) / pitchWindowSamples;

            for (int i = 0; i < numSamples; ++i) {
                float inL = channelL[i];
                float inR = channelR ? channelR[i] : inL;

                if (useVintageCrunch) {
                    inL = apply16BitQuantization(inL);
                    inR = apply16BitQuantization(inR);
                }

                delayBufferL[writeIndex] = inL;
                delayBufferR[writeIndex] = inR;

                float wetL = 0.0f;
                float wetR = 0.0f;

                if (currentProgram == 1) {
                    float modL = std::sin(lfoPhase1) * 0.7f + std::sin(lfoPhase1 * 2.13f) * 0.3f;
                    float modR = std::cos(lfoPhase2) * 0.7f + std::sin(lfoPhase2 * 1.87f) * 0.3f;

                    wetL = readInterpolated(delayBufferL, writeIndex, baseDelaySamples + (modL * depthSamples), bufferSize);
                    wetR = readInterpolated(delayBufferR, writeIndex, baseDelaySamples + (modR * depthSamples), bufferSize);

                    lfoPhase1 += phaseInc;
                    lfoPhase2 += phaseInc * 1.03f;
                    if (lfoPhase1 > juce::MathConstants<float>::twoPi) lfoPhase1 -= juce::MathConstants<float>::twoPi;
                    if (lfoPhase2 > juce::MathConstants<float>::twoPi) lfoPhase2 -= juce::MathConstants<float>::twoPi;
                }
                else if (currentProgram == 2) {
                    float ph1 = pitchPhase;
                    float ph2 = pitchPhase + 0.5f;
                    if (ph2 >= 1.0f) ph2 -= 1.0f;

                    float win1 = 1.0f - std::abs(2.0f * ph1 - 1.0f);
                    float win2 = 1.0f - std::abs(2.0f * ph2 - 1.0f);

                    float delay1 = 2.0f + ph1 * pitchWindowSamples;
                    float delay2 = 2.0f + ph2 * pitchWindowSamples;

                    wetL = readInterpolated(delayBufferL, writeIndex, delay1, bufferSize) * win1
                         + readInterpolated(delayBufferL, writeIndex, delay2, bufferSize) * win2;

                    wetR = readInterpolated(delayBufferR, writeIndex, delay1 * 1.02f, bufferSize) * win1
                         + readInterpolated(delayBufferR, writeIndex, delay2 * 1.02f, bufferSize) * win2;

                    pitchPhase += pitchPhaseInc;
                    while (pitchPhase >= 1.0f) pitchPhase -= 1.0f;
                    while (pitchPhase < 0.0f)  pitchPhase += 1.0f;
                }
                else if (currentProgram == 3) {
                    for (size_t t = 0; t < reverseTaps.size(); ++t) {
                        int tapDelay = static_cast<int>(reverseTaps[t].delaySamples * timeScale) + preDelaySamples;
                        int readIdx = (writeIndex - tapDelay + bufferSize) % bufferSize;
                        if (t % 2 == 0) wetL += delayBufferL[readIdx] * reverseTaps[t].gain;
                        else            wetR += delayBufferR[readIdx] * reverseTaps[t].gain;
                    }
                }

                channelL[i] = wetL;
                if (channelR) channelR[i] = wetR;

                writeIndex = (writeIndex + 1) % bufferSize;
            }
        }

        for (int i = 0; i < numSamples; ++i) {
            channelL[i] = dryBuffer.getSample(0, i) * (1.0f - wetMix) + channelL[i] * wetMix;
            if (channelR) {
                float dryR = numChannels > 1 ? dryBuffer.getSample(1, i) : dryBuffer.getSample(0, i);
                channelR[i] = dryR * (1.0f - wetMix) + channelR[i] * wetMix;
            }
        }
    }

    float getInputLevel() const { return inputPeakLevel.load(); }

private:
    struct Tap { int delaySamples = 0; float gain = 0.0f; };
    std::array<Tap, 16> reverseTaps;

    double currentSampleRate = 44100.0;
    std::vector<float> delayBufferL, delayBufferR;
    int writeIndex = 0;

    int currentProgram = 1;
    float p1 = 0.4f;
    float p2 = 3.5f;
    float wetMix = 0.5f;
    bool useVintageCrunch = true;

    float lfoPhase1 = 0.0f;
    float lfoPhase2 = 0.0f;
    float pitchPhase = 0.0f;

    juce::dsp::Reverb hallReverb;
    juce::dsp::StateVariableTPTFilter<float> lowPassFilter;
    juce::Random randomGen;
    std::atomic<float> inputPeakLevel { 0.0f };

    float apply16BitQuantization(float sample) {
        const float steps = 32768.0f;
        float noise = (randomGen.nextFloat() * 2.0f - 1.0f) * 0.0001f;
        return std::round((sample + noise) * steps) / steps;
    }

    float readInterpolated(const std::vector<float>& buffer, int writePos, float delayInSamples, int size) {
        float readPos = static_cast<float>(writePos) - delayInSamples;
        while (readPos < 0.0f) readPos += static_cast<float>(size);

        int index0 = static_cast<int>(readPos) % size;
        int index1 = (index0 + 1) % size;
        float frac = readPos - std::floor(readPos);

        return buffer[index0] * (1.0f - frac) + buffer[index1] * frac;
    }
};
EOF

# 3. Source/PluginProcessor.h
cat << 'EOF' > Source/PluginProcessor.h
#pragma once
#include <JuceHeader.h>
#include "SPX90Engine.h"

class SPX90AudioProcessor : public juce::AudioProcessor {
public:
    SPX90AudioProcessor();
    ~SPX90AudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    float getInputLevel() const { return spxEngine.getInputLevel(); }

    juce::AudioProcessorValueTreeState apvts;

private:
    SPX90Engine spxEngine;
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SPX90AudioProcessor)
};
EOF

# 4. Source/PluginProcessor.cpp
cat << 'EOF' > Source/PluginProcessor.cpp
#include "PluginProcessor.h"
#include "PluginEditor.h"

SPX90AudioProcessor::SPX90AudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
}

SPX90AudioProcessor::~SPX90AudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout SPX90AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("PROGRAM", 1), "Program",
        juce::StringArray { "P01: HALL", "P15: SYMPHONIC", "P19: PITCH CHANGE", "P21: REVERSE GATE" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("PARAM_1", 1), "Param 1",
        juce::NormalisableRange<float>(0.1f, 5.0f, 0.01f, 0.6f), 0.40f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("PARAM_2", 1), "Param 2",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.1f), 3.5f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("MIX", 1), "Balance",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.50f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("VINTAGE_MODE", 1), "16-Bit Vintage", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("BYPASS", 1), "Bypass", false));

    return { params.begin(), params.end() };
}

juce::AudioProcessorParameter* SPX90AudioProcessor::getBypassParameter() const
{
    return apvts.getParameter("BYPASS");
}

const juce::String SPX90AudioProcessor::getName() const { return JucePlugin_Name; }
bool SPX90AudioProcessor::acceptsMidi() const { return false; }
bool SPX90AudioProcessor::producesMidi() const { return false; }
bool SPX90AudioProcessor::isMidiEffect() const { return false; }
double SPX90AudioProcessor::getTailLengthSeconds() const { return 1.5; }
int SPX90AudioProcessor::getNumPrograms() { return 4; }
int SPX90AudioProcessor::getCurrentProgram() { return static_cast<int>(apvts.getRawParameterValue("PROGRAM")->load()); }
void SPX90AudioProcessor::setCurrentProgram(int index) {
    if (auto* param = apvts.getParameter("PROGRAM"))
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(index)));
}
const juce::String SPX90AudioProcessor::getProgramName(int index) {
    switch (index) {
        case 0: return "P01: HALL";
        case 1: return "P15: SYMPHONIC";
        case 2: return "P19: PITCH CHANGE";
        default: return "P21: REVERSE GATE";
    }
}
void SPX90AudioProcessor::changeProgramName(int, const juce::String&) {}

void SPX90AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    spxEngine.prepare(sampleRate, samplesPerBlock);
}

void SPX90AudioProcessor::releaseResources() {}

bool SPX90AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return (layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
         || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo())
        && (layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet());
}

void SPX90AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    bool isBypassed = apvts.getRawParameterValue("BYPASS")->load() > 0.5f;
    int prog = static_cast<int>(apvts.getRawParameterValue("PROGRAM")->load());
    float p1 = apvts.getRawParameterValue("PARAM_1")->load();
    float p2 = apvts.getRawParameterValue("PARAM_2")->load();
    float mix = isBypassed ? 0.0f : apvts.getRawParameterValue("MIX")->load();
    bool vintage = apvts.getRawParameterValue("VINTAGE_MODE")->load() > 0.5f;

    spxEngine.setParameters(prog, p1, p2, mix, vintage);
    spxEngine.processBlock(buffer);
}

bool SPX90AudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* SPX90AudioProcessor::createEditor() { return new SPX90AudioProcessorEditor(*this); }

void SPX90AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void SPX90AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SPX90AudioProcessor(); }
EOF

# 5. Source/PluginEditor.h
cat << 'EOF' > Source/PluginEditor.h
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
EOF

# 6. Source/PluginEditor.cpp
cat << 'EOF' > Source/PluginEditor.cpp
#include "PluginProcessor.h"
#include "PluginEditor.h"

SPX90AudioProcessorEditor::SPX90AudioProcessorEditor(SPX90AudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&customLookAndFeel);

    logoInfoButton.setComponentID("LOGO_BTN");
    logoInfoButton.setButtonText("");
    logoInfoButton.setTooltip("Cliquez pour afficher les infos & raccourcis");
    logoInfoButton.onClick = [this] {
        showInfoScreen = !showInfoScreen;
        repaint();
    };
    addAndMakeVisible(logoInfoButton);

    programSelector.addItem("P01: HALL REVERB", 1);
    programSelector.addItem("P15: SYMPHONIC", 2);
    programSelector.addItem("P19: PITCH CHANGE", 3);
    programSelector.addItem("P21: REVERSE GATE", 4);
    programSelector.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff141517));
    programSelector.setColour(juce::ComboBox::textColourId, juce::Colour(0xff76ff03));
    programSelector.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff444448));
    programSelector.onChange = [this] { showInfoScreen = false; };
    addAndMakeVisible(programSelector);

    memDownButton.onClick = [this] { showInfoScreen = false; changeProgramBy(-1); };
    memUpButton.onClick   = [this] { showInfoScreen = false; changeProgramBy(1); };
    addAndMakeVisible(memDownButton);
    addAndMakeVisible(memUpButton);

    bypassButton.setClickingTogglesState(true);
    addAndMakeVisible(bypassButton);

    auto setupSlider = [this](juce::Slider& slider, juce::Label& label, const juce::String& text) {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setDoubleClickReturnValue(true, slider.getDoubleClickReturnValue());
        addAndMakeVisible(slider);

        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        label.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
        addAndMakeVisible(label);
    };

    setupSlider(p1Slider, p1Label, "MOD FREQ");
    setupSlider(p2Slider, p2Label, "MOD DEPTH");
    setupSlider(mixSlider, mixLabel, "BALANCE");

    vintageButton.setButtonText("16-BIT / 31.25kHz");
    vintageButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xffcccccc));
    vintageButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xff76ff03));
    addAndMakeVisible(vintageButton);

    programAttachment = std::make_unique<ComboAttachment>(audioProcessor.apvts, "PROGRAM", programSelector);
    p1Attachment      = std::make_unique<SliderAttachment>(audioProcessor.apvts, "PARAM_1", p1Slider);
    p2Attachment      = std::make_unique<SliderAttachment>(audioProcessor.apvts, "PARAM_2", p2Slider);
    mixAttachment     = std::make_unique<SliderAttachment>(audioProcessor.apvts, "MIX", mixSlider);
    vintageAttachment = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "VINTAGE_MODE", vintageButton);
    bypassAttachment  = std::make_unique<ButtonAttachment>(audioProcessor.apvts, "BYPASS", bypassButton);

    setSize(730, 240);
    startTimerHz(24);
}

SPX90AudioProcessorEditor::~SPX90AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void SPX90AudioProcessorEditor::changeProgramBy(int delta)
{
    int numItems = programSelector.getNumItems();
    int currentIdx = programSelector.getSelectedItemIndex();
    int nextIdx = (currentIdx + delta + numItems) % numItems;
    programSelector.setSelectedItemIndex(nextIdx, juce::sendNotification);
}

void SPX90AudioProcessorEditor::timerCallback()
{
    int prog = static_cast<int>(audioProcessor.apvts.getRawParameterValue("PROGRAM")->load());
    if (prog == 0) {
        p1Label.setText("REV TIME", juce::dontSendNotification);
        p2Label.setText("HI DAMP", juce::dontSendNotification);
    } else if (prog == 1) {
        p1Label.setText("MOD FREQ", juce::dontSendNotification);
        p2Label.setText("MOD DEPTH", juce::dontSendNotification);
    } else if (prog == 2) {
        p1Label.setText("PITCH SEMI", juce::dontSendNotification);
        p2Label.setText("FINE CENT", juce::dontSendNotification);
    } else {
        p1Label.setText("GATE TIME", juce::dontSendNotification);
        p2Label.setText("PRE DELAY", juce::dontSendNotification);
    }
    repaint();
}

void SPX90AudioProcessorEditor::drawInputLedMeter(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    g.setColour(juce::Colour(0xffaaaaaa));
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("INPUT", bounds.getX() - 6, bounds.getY() - 16, bounds.getWidth() + 12, 14, juce::Justification::centred);

    float level = audioProcessor.getInputLevel();
    float db = juce::Decibels::gainToDecibels(level, -36.0f);

    const int numLeds = 8;
    const float thresholds[numLeds] = { -30.0f, -24.0f, -18.0f, -12.0f, -6.0f, -3.0f, -1.0f, 0.0f };
    int ledHeight = (bounds.getHeight() - (numLeds - 1) * 3) / numLeds;

    for (int i = 0; i < numLeds; ++i) {
        int yPos = bounds.getBottom() - (i + 1) * ledHeight - i * 3;
        juce::Rectangle<int> ledRect(bounds.getX(), yPos, bounds.getWidth(), ledHeight);

        bool isLit = (db >= thresholds[i]);
        juce::Colour ledColor;

        if (i < 5)      ledColor = isLit ? juce::Colour(0xff39ff14) : juce::Colour(0xff143310);
        else if (i < 7) ledColor = isLit ? juce::Colour(0xffffea00) : juce::Colour(0xff383308);
        else            ledColor = isLit ? juce::Colour(0xffff1744) : juce::Colour(0xff3b0b12);

        g.setColour(ledColor);
        g.fillRoundedRectangle(ledRect.toFloat(), 1.5f);
    }
}

void SPX90AudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1e1f22));

    g.setColour(juce::Colour(0xffd94e34));
    g.fillRect(0, 0, getWidth(), 4);
    g.fillRect(0, getHeight() - 4, getWidth(), 4);

    g.setColour(juce::Colour(0xff141416));
    g.fillRect(0, 4, 24, getHeight() - 8);
    g.fillRect(getWidth() - 24, 4, 24, getHeight() - 8);

    g.setColour(logoInfoButton.isMouseOver() ? juce::Colour(0xff76ff03) : juce::Colours::white);
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("YAMAHA", 40, 16, 110, 24, juce::Justification::left);

    g.setColour(juce::Colour(0xffaaaaaa));
    g.setFont(juce::FontOptions(13.0f, juce::Font::plain));
    g.drawText("DIGITAL SOUND PROCESSOR  SPX90  [?]", 145, 19, 320, 20, juce::Justification::left);

    drawInputLedMeter(g, juce::Rectangle<int>(44, 62, 16, 108));

    juce::Rectangle<int> lcdBezel(76, 52, 260, 120);
    g.setColour(juce::Colour(0xff0d0e10));
    g.fillRoundedRectangle(lcdBezel.toFloat(), 6.0f);

    juce::Rectangle<int> lcdScreen = lcdBezel.reduced(8);
    juce::ColourGradient lcdGrad(juce::Colour(0xff528c3a), (float)lcdScreen.getX(), (float)lcdScreen.getY(),
                                 juce::Colour(0xff3e6e2b), (float)lcdScreen.getRight(), (float)lcdScreen.getBottom(), false);
    g.setGradientFill(lcdGrad);
    g.fillRect(lcdScreen);

    g.setColour(juce::Colour(0xff233d18));
    g.drawRect(lcdScreen, 2);

    g.setColour(juce::Colour(0xff101f0a));

    if (showInfoScreen) {
        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 15.0f, juce::Font::bold));
        g.drawText("SPX90 DSP v1.0 [MACOS]", lcdScreen.getX() + 10, lcdScreen.getY() + 8, lcdScreen.getWidth() - 20, 20, juce::Justification::left);

        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::bold));
        int sr = static_cast<int>(audioProcessor.getSampleRate());
        g.drawText("HOST SR: " + juce::String(sr) + "Hz -> 31.25k", lcdScreen.getX() + 10, lcdScreen.getY() + 34, lcdScreen.getWidth() - 20, 18, juce::Justification::left);
        g.drawText("DAW AUTO & MIDI LEARN: OK", lcdScreen.getX() + 10, lcdScreen.getY() + 54, lcdScreen.getWidth() - 20, 18, juce::Justification::left);
        g.drawText("[CLICK LOGO TO EXIT]", lcdScreen.getX() + 10, lcdScreen.getY() + 76, lcdScreen.getWidth() - 20, 18, juce::Justification::left);
        return;
    }

    int prog = static_cast<int>(audioProcessor.apvts.getRawParameterValue("PROGRAM")->load());
    float p1 = audioProcessor.apvts.getRawParameterValue("PARAM_1")->load();
    float p2 = audioProcessor.apvts.getRawParameterValue("PARAM_2")->load();
    int mixPct = static_cast<int>(audioProcessor.apvts.getRawParameterValue("MIX")->load() * 100.0f);
    bool isBypassed = audioProcessor.apvts.getRawParameterValue("BYPASS")->load() > 0.5f;

    g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 17.0f, juce::Font::bold));

    juce::String title, line1;
    if (prog == 0) {
        title = "P01: HALL";
        line1 = "TIME:" + juce::String(p1, 1) + "s   DAMP:" + juce::String(p2, 1);
    } else if (prog == 1) {
        title = "P15: SYMPHONIC";
        line1 = "FREQ:" + juce::String(p1, 2) + "Hz  DPTH:" + juce::String(p2, 1) + "ms";
    } else if (prog == 2) {
        int semi = static_cast<int>(std::round(((p1 - 0.1f) / 4.9f) * 24.0f - 12.0f));
        int cents = static_cast<int>((p2 - 5.0f) * 10.0f);
        title = "P19: PITCH CHANGE";
        line1 = "PTCH:" + juce::String(semi > 0 ? "+" : "") + juce::String(semi) + "st  FINE:" + juce::String(cents > 0 ? "+" : "") + juce::String(cents) + "c";
    } else {
        title = "P21: REVERSE GATE";
        line1 = "GATE:" + juce::String(static_cast<int>(p1 * 100)) + "ms  PRED:" + juce::String(static_cast<int>(p2 * 10)) + "ms";
    }

    g.drawText(title, lcdScreen.getX() + 10, lcdScreen.getY() + 8, lcdScreen.getWidth() - 20, 24, juce::Justification::left);

    g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::bold));
    juce::String line2 = isBypassed ? "** EFFECT BYPASSED **"
                                    : "BAL :" + juce::String(mixPct) + "% WET  [31.25kHz]";

    g.drawText(line1, lcdScreen.getX() + 10, lcdScreen.getY() + 44, lcdScreen.getWidth() - 20, 20, juce::Justification::left);
    g.drawText(line2, lcdScreen.getX() + 10, lcdScreen.getY() + 68, lcdScreen.getWidth() - 20, 20, juce::Justification::left);
}

void SPX90AudioProcessorEditor::resized()
{
    logoInfoButton.setBounds(40, 14, 105, 28);

    memDownButton.setBounds(348, 54, 68, 34);
    memUpButton.setBounds(348, 94, 68, 34);
    bypassButton.setBounds(348, 136, 68, 34);

    int knobSize = 74;
    int startX = 434;
    int spacing = 92;
    int knobY = 65;

    p1Slider.setBounds(startX, knobY, knobSize, knobSize);
    p1Label.setBounds(startX - 5, knobY + knobSize + 2, knobSize + 10, 20);

    p2Slider.setBounds(startX + spacing, knobY, knobSize, knobSize);
    p2Label.setBounds(startX + spacing - 5, knobY + knobSize + 2, knobSize + 10, 20);

    mixSlider.setBounds(startX + spacing * 2, knobY, knobSize, knobSize);
    mixLabel.setBounds(startX + spacing * 2 - 5, knobY + knobSize + 2, knobSize + 10, 20);

    programSelector.setBounds(76, 188, 175, 26);
    vintageButton.setBounds(265, 189, 160, 24);
}
EOF

# 7. build_installer.sh
cat << 'EOF' > build_installer.sh
#!/bin/bash
set -e

APP_NAME="SPX90 DSP"
BUNDLE_ID="com.vintagedsp.spx90"
VERSION="1.0.0"

DEV_ID_APP=""
DEV_ID_INSTALLER=""
APPLE_ID=""
TEAM_ID=""
APP_PASSWORD=""

echo ">>> Compilation de $APP_NAME..."
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j$(sysctl -n hw.ncpu)

VST3_SRC="$HOME/Library/Audio/Plug-Ins/VST3/${APP_NAME}.vst3"
AU_SRC="$HOME/Library/Audio/Plug-Ins/Components/${APP_NAME}.component"

echo ">>> Signature des plugins..."
if [ -n "$DEV_ID_APP" ]; then
    codesign --force --deep --options runtime --timestamp --sign "$DEV_ID_APP" "$VST3_SRC"
    codesign --force --deep --options runtime --timestamp --sign "$DEV_ID_APP" "$AU_SRC"
else
    echo "    (Mode local : signature ad-hoc)"
    codesign --force --deep --sign - "$VST3_SRC"
    codesign --force --deep --sign - "$AU_SRC"
fi

echo ">>> Creation de l'arborescence de l'installeur..."
rm -rf installer_build
mkdir -p installer_build/vst3_root/Library/Audio/Plug-Ins/VST3
mkdir -p installer_build/au_root/Library/Audio/Plug-Ins/Components

cp -R "$VST3_SRC" installer_build/vst3_root/Library/Audio/Plug-Ins/VST3/
cp -R "$AU_SRC"   installer_build/au_root/Library/Audio/Plug-Ins/Components/

pkgbuild --root installer_build/vst3_root \
         --identifier "${BUNDLE_ID}.vst3.pkg" \
         --version "$VERSION" \
         --install-location "/" \
         installer_build/SPX90_VST3.pkg

pkgbuild --root installer_build/au_root \
         --identifier "${BUNDLE_ID}.au.pkg" \
         --version "$VERSION" \
         --install-location "/" \
         installer_build/SPX90_AU.pkg

cat << XML > installer_build/distribution.xml
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="1">
    <title>$APP_NAME v$VERSION</title>
    <options customize="allow" require-scripts="false"/>
    <choices-outline>
        <line choice="choice_vst3"/>
        <line choice="choice_au"/>
    </choices-outline>
    <choice id="choice_vst3" visible="true" title="Plugin VST3" description="Installe ${APP_NAME}.vst3 dans /Library/Audio/Plug-Ins/VST3">
        <pkg-ref id="${BUNDLE_ID}.vst3.pkg"/>
    </choice>
    <choice id="choice_au" visible="true" title="Plugin Audio Unit (Logic Pro)" description="Installe ${APP_NAME}.component dans /Library/Audio/Plug-Ins/Components">
        <pkg-ref id="${BUNDLE_ID}.au.pkg"/>
    </choice>
    <pkg-ref id="${BUNDLE_ID}.vst3.pkg" version="$VERSION" onConclusion="none">SPX90_VST3.pkg</pkg-ref>
    <pkg-ref id="${BUNDLE_ID}.au.pkg" version="$VERSION" onConclusion="none">SPX90_AU.pkg</pkg-ref>
</installer-gui-script>
XML

FINAL_PKG="SPX90_DSP_Installer_v${VERSION}.pkg"

if [ -n "$DEV_ID_INSTALLER" ]; then
    productbuild --distribution installer_build/distribution.xml \
                 --package-path installer_build \
                 --sign "$DEV_ID_INSTALLER" \
                 "$FINAL_PKG"
else
    productbuild --distribution installer_build/distribution.xml \
                 --package-path installer_build \
                 "$FINAL_PKG"
fi

if [ -n "$APPLE_ID" ] && [ -n "$TEAM_ID" ] && [ -n "$APP_PASSWORD" ]; then
    echo ">>> Envoi de $FINAL_PKG a Apple pour notarisation..."
    xcrun notarytool submit "$FINAL_PKG" \
        --apple-id "$APPLE_ID" \
        --team-id "$TEAM_ID" \
        --password "$APP_PASSWORD" \
        --wait

    echo ">>> Agrafage du ticket de notarisation sur l'installeur..."
    xcrun stapler staple "$FINAL_PKG"
fi

rm -rf installer_build
echo ">>> Termine ! Installeur genere : $FINAL_PKG"
EOF

chmod +x build_installer.sh
echo "Tous les fichiers complets ont ete crees dans ~/Desktop/SPX90_VST3"

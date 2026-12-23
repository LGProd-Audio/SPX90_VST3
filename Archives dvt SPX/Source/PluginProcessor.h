#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>
#include <atomic>

enum class PresetCategory {
    Reverb,
    EarlyRef,
    GateReverb,
    ReverseGate,
    Delay,
    ModDelay,
    Chorus,
    StereoFlange,
    Tremolo,
    Phaser,
    Symphonic,
    PitchChange,
    Freeze,
    AutoPan,
    Vibrato,
    NoiseGate,
    Compressor,
    ParametricEQ,
    Distortion,
    TriggeredPan,
    FlangeGate
};

struct SPX90Preset {
    juce::String name;
    PresetCategory category;
    float defaultParam1;
    float defaultParam2;
    float defaultBalance;
};

class SPX90_DSPAudioProcessor : public juce::AudioProcessor
{
public:
    SPX90_DSPAudioProcessor();
    ~SPX90_DSPAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Niveaux Peak pour les vumetres LED symetriques (Input & Output)
    std::atomic<float> inputLevelL { 0.0f };
    std::atomic<float> inputLevelR { 0.0f };
    std::atomic<float> outputLevelL { 0.0f };
    std::atomic<float> outputLevelR { 0.0f };

    // Liste des 30 presets d'usine SPX90 authentiques et formatage LCD
    static const std::vector<SPX90Preset>& getPresets();
    juce::String formatParameterForLCD(const juce::String& paramID, float value) const;
    juce::String getActiveParamPageSummary(int pageIndex) const;

    // Declenchement manuel (bouton TRIGGER en facade)
    void triggerManualEnvelope();

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // DSP State
    double currentSampleRate = 44100.0;
    juce::Reverb reverb;
    juce::Reverb::Parameters reverbParams;

    // Buffer de retard (Delay / Modulation / Pitch / EarlyRef / Freeze)
    juce::AudioBuffer<float> delayBuffer;
    int delayWritePosition = 0;
    float lfoPhase = 0.0f;

    // Etat Phaser (6 cellules All-Pass par canal)
    std::array<float, 6> apStateL { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    std::array<float, 6> apStateR { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    float phaserFeedbackL = 0.0f;
    float phaserFeedbackR = 0.0f;

    // Etat Freeze
    bool isFrozen = false;
    int freezeWriteCounter = 0;

    // Gate Reverb & Trigger Envelope State
    float gateEnvelope = 0.0f;
    int gateTotalSamples = 1;
    float compEnvelope = 0.0f;
    float trigPanPhase = 1.0f;
    juce::dsp::IIR::Filter<float> eqFilterL, eqFilterR;
    juce::dsp::IIR::Filter<float> distToneL, distToneR;
    float lastEqFreq = -1.0f, lastEqGainDb = -999.0f, lastDistToneFreq = -1.0f;

    int gateHoldCounter = 0;
    std::atomic<bool> manualTriggerFlag { false };

    // Pitch Shifter Dual-Tap Phase
    float pitchPhase = 0.0f;

    // Filtres 12 kHz typiques du convertisseur 31.25 kHz du SPX90
    juce::dsp::IIR::Filter<float> lowPassL, lowPassR;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SPX90_DSPAudioProcessor)
};

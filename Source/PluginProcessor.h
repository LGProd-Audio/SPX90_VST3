#pragma once

#include <JuceHeader.h>
#include "SPX90HardwareCircuit.h"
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
    std::atomic<float> uiScaleFactor { 1.0f };
    std::atomic<double> hostBpmAtomic { 120.0 };

    // Liste des 30 presets d'usine SPX90 authentiques et formatage LCD
    static const std::vector<SPX90Preset>& getPresets();

    // Gestion des memoires utilisateur 31..99 (v3.3.0)
    struct UserPresetSlot {
        bool isUsed = false;
        int basePresetIndex = 0;
        juce::String customName;
        float param1 = 0.5f;
        float param2 = 0.5f;
        float balance = 0.5f;
        bool vintage12Bit = true;
        bool monoSum = true;
    };
    void storeCurrentToUserSlot (int slotIndex0Based, const juce::String& newName = {}); // slot 30..98 (affiche 31..99)
    bool loadUserSlot (int slotIndex0Based);
    juce::String getPresetDisplayName (int index0Based) const;
    int getNextAvailableUserSlot() const;
    std::array<UserPresetSlot, 69> userPresets;
    void saveUserPresetsToDisk() const;
    void loadUserPresetsFromDisk();

    juce::String formatParameterForLCD(const juce::String& paramID, float value) const;
    juce::String getActiveParamPageSummary(int pageIndex) const;

    // Declenchement manuel (bouton TRIGGER en facade)
    void triggerManualEnvelope();

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // DSP State
    double currentSampleRate = 44100.0;
    int lastPresetIdx = -1;
    // Moteur FDN Reverb (8 lignes a retard + matrice de Hadamard)
    static constexpr int fdnNumLines = 8;
    std::array<std::vector<float>, fdnNumLines> fdnBuffers;
    std::array<int, fdnNumLines> fdnDelays { 1481, 1789, 2113, 2477, 2861, 3259, 3677, 4127 };
    std::array<int, fdnNumLines> fdnWritePos { 0, 0, 0, 0, 0, 0, 0, 0 };
    std::array<float, fdnNumLines> fdnLpState { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    float fdnModPhase = 0.0f;

    static constexpr int numDiffusers = 4;
    std::array<std::vector<float>, numDiffusers> diffBufL, diffBufR;
    std::array<int, numDiffusers> diffLenL { 142, 211, 317, 449 };
    std::array<int, numDiffusers> diffLenR { 157, 229, 337, 467 };
    std::array<int, numDiffusers> diffPosL { 0, 0, 0, 0 };
    std::array<int, numDiffusers> diffPosR { 0, 0, 0, 0 };

    double shPhase = 0.0;
    float shHeldL = 0.0f;
    float shHeldR = 0.0f;

    void resetFdnReverb();

    // Buffers pre-alloues (Zero-allocation dans processBlock)
    SPX90ChannelCircuit hwCircuitL, hwCircuitR;
    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> delayBuffer;

    // Lissage temps reel des gains et du mix (anti zipper-noise)
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothInGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothOutGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothBalance;
    int presetFadeInCounter = 0;
    int presetFadeInTotal = 1;
    int delayWritePosition = 0;
    float lfoPhase = 0.0f;

    // Etat Phaser (6 cellules All-Pass par canal)
    std::array<float, 6> apStateL { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    std::array<float, 6> apStateR { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    float phaserFeedbackL = 0.0f;
    float phaserFeedbackR = 0.0f;

    // Etat Sampler Freeze (One-Shot + Pitch)
    juce::AudioBuffer<float> freezeBuffer;
    int freezeRecordState = 0;
    int freezeRecordPos = 0;
    int freezeRecordedLength = 0;
    bool freezeIsPlaying = false;
    double freezePlayPos = 0.0;
    int freezeMidiNote = 60;
    bool freezeMidiHeld = false;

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

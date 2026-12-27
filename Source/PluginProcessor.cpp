#include "PluginProcessor.h"
#include "PluginEditor.h"

static inline double getSyncedStepBeats (float param1Norm)
{
    // Zone 0.90..1.00 decoupee en 5 subdivisions musicales
    if (param1Norm < 0.92f) return 1.0;        // 1/4 (Noire)
    if (param1Norm < 0.94f) return 0.75;       // 1/8D (Croche pointee)
    if (param1Norm < 0.96f) return 0.5;        // 1/8 (Croche)
    if (param1Norm < 0.98f) return 1.0 / 3.0;  // 1/8T (Triolet de croche)
    return 0.25;                               // 1/16 (Double-croche)
}

static inline juce::String getSyncedStepLabel (float param1Norm)
{
    if (param1Norm < 0.92f) return "SYNC 1/4";
    if (param1Norm < 0.94f) return "SYNC 1/8D";
    if (param1Norm < 0.96f) return "SYNC 1/8";
    if (param1Norm < 0.98f) return "SYNC 1/8T";
    return "SYNC 1/16";
}

#include <cmath>

const std::vector<SPX90Preset>& SPX90_DSPAudioProcessor::getPresets()
{
    static const std::vector<SPX90Preset> presets = {
        { "01 REV 1 HALL",     PresetCategory::Reverb,       0.023f, 0.350f, 0.35f },
        { "02 REV 2 ROOM",     PresetCategory::Reverb,       0.012f, 0.180f, 0.30f },
        { "03 REV 3 VOCAL",    PresetCategory::Reverb,       0.021f, 0.450f, 0.35f },
        { "04 REV 4 PLATE",    PresetCategory::Reverb,       0.027f, 0.220f, 0.40f },
        { "05 EARLY REF 1",    PresetCategory::EarlyRef,     0.250f, 0.120f, 0.45f },
        { "06 EARLY REF 2",    PresetCategory::EarlyRef,     0.420f, 0.180f, 0.45f },
        { "07 GATE REVERB",    PresetCategory::GateReverb,   0.220f, 0.080f, 0.50f },
        { "08 REVERSE GATE",   PresetCategory::ReverseGate,  0.320f, 0.100f, 0.50f },
        { "09 DELAY L,R",      PresetCategory::Delay,        0.350f, 0.400f, 0.40f },
        { "10 STEREO ECHO",    PresetCategory::Delay,        0.480f, 0.550f, 0.45f },
        { "11 MOD. DELAY",     PresetCategory::ModDelay,     0.280f, 0.550f, 0.45f },
        { "12 CHORUS A",       PresetCategory::Chorus,       0.120f, 0.500f, 0.50f },
        { "13 CHORUS B",       PresetCategory::Chorus,       0.180f, 0.680f, 0.50f },
        { "14 STEREO FLANGE",  PresetCategory::StereoFlange, 0.080f, 0.720f, 0.50f },
        { "15 TREMOLO",        PresetCategory::Tremolo,      0.420f, 0.850f, 0.50f },
        { "16 PHASER",         PresetCategory::Phaser,       0.110f, 0.780f, 0.50f },
        { "17 SYMPHONIC",      PresetCategory::Symphonic,    0.035f, 0.700f, 1.00f },
        { "18 PITCH CHANGE A", PresetCategory::PitchChange,  0.504f, 0.080f, 0.50f },
        { "19 PITCH CHANGE B", PresetCategory::PitchChange,  0.496f, 0.120f, 0.50f },
        { "20 PITCH CHANGE C", PresetCategory::PitchChange,  0.508f, 0.040f, 0.50f },
        { "21 FREEZE A",       PresetCategory::Freeze,       0.375f, 0.500f, 0.50f },
        { "22 FREEZE B",       PresetCategory::Freeze,       0.635f, 0.500f, 0.50f },
        { "23 PAN",            PresetCategory::AutoPan,      0.200f, 0.900f, 0.50f },
        { "24 VIBRATO",        PresetCategory::Vibrato,      0.550f, 0.450f, 1.00f },
        { "25 ADR/NOISE GATE", PresetCategory::NoiseGate,    0.350f, 0.250f, 1.00f },
        { "26 COMP/LIMITER",   PresetCategory::Compressor,   0.550f, 0.400f, 1.00f },
        { "27 PARAMETRIC EQ",  PresetCategory::ParametricEQ, 0.450f, 0.650f, 1.00f },
        { "28 DISTORTION",     PresetCategory::Distortion,   0.600f, 0.550f, 1.00f },
        { "29 TRIGGERED PAN",  PresetCategory::TriggeredPan, 0.400f, 0.850f, 1.00f },
        { "30 FLANGE+GATE",    PresetCategory::FlangeGate,   0.180f, 0.450f, 0.65f }
    };
    return presets;
}

SPX90_DSPAudioProcessor::SPX90_DSPAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
#endif
       apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

SPX90_DSPAudioProcessor::~SPX90_DSPAudioProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout SPX90_DSPAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "INPUT_GAIN", "Input Gain",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "OUTPUT_GAIN", "Output Gain",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "PARAM_1", "Param 1",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0005f), 0.023f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "PARAM_2", "Param 2",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0005f), 0.350f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "BALANCE", "Balance",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        "BYPASS", "Bypass", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        "VINTAGE_12BIT", "12-Bit Mode", true));
        params.push_back(std::make_unique<juce::AudioParameterBool>("MONO_SUM", "Mono-Sum Input", true));

    juce::StringArray presetNames;
    for (const auto& p : getPresets())
        presetNames.add (p.name);

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "PRESET", "Preset", presetNames, 0));

    return { params.begin(), params.end() };
}

void SPX90_DSPAudioProcessor::triggerManualEnvelope()
{
    manualTriggerFlag.store(true);
}

juce::String SPX90_DSPAudioProcessor::formatParameterForLCD(const juce::String& paramID, float value) const
{
    int presetIdx = static_cast<int>(*apvts.getRawParameterValue("PRESET"));
    const auto& presets = getPresets();
    PresetCategory cat = presets[juce::jlimit(0, (int)presets.size() - 1, presetIdx)].category;

    if (paramID == "INPUT_GAIN")
        return "IN GAIN: " + juce::String(value >= 0.0f ? "+" : "") + juce::String(value, 1) + " dB";

    if (paramID == "OUTPUT_GAIN")
        return "OUT GAIN: " + juce::String(value >= 0.0f ? "+" : "") + juce::String(value, 1) + " dB";

    if (paramID == "BALANCE")
    {
        int pct = juce::roundToInt(value * 100.0f);
        return "BALANCE: " + juce::String(pct) + "% WET";
    }

    if (paramID == "BYPASS")
        return (value > 0.5f) ? "BYPASS: ON (DIRECT)" : "BYPASS: OFF (ACTIVE)";

    if (paramID == "VINTAGE_12BIT")
        return (value > 0.5f) ? "12-BIT: ON (VINTAGE)" : "12-BIT: OFF (HI-FI)";

    if (paramID == "PARAM_1")
    {
        switch (cat)
        {
            case PresetCategory::Reverb:
            {
                float revSec = 0.3f + value * 98.7f;
                if (revSec < 10.0f) return "REV TIME: " + juce::String(juce::roundToInt(revSec * 1000.0f)) + " ms";
                return "REV TIME: " + juce::String(revSec, 1) + " s";
            }
            case PresetCategory::EarlyRef:
            case PresetCategory::GateReverb:
            case PresetCategory::ReverseGate:
                return "SIZE:" + juce::String(0.1f + value * 19.9f, 1) + " (" + juce::String(juce::roundToInt(20.0f + value * 480.0f)) + "ms)";
            case PresetCategory::Delay:
                return "DLY TIME: " + juce::String(0.1f + value * 999.9f, 1) + " ms";
            case PresetCategory::Freeze:
                return "SMP TIME: " + juce::String(juce::roundToInt(10.0f + value * 990.0f)) + " ms";
            case PresetCategory::ModDelay:
                return "DLY TIME: " + juce::String(0.1f + value * 499.9f, 1) + " ms";
            case PresetCategory::Symphonic:
                return "MOD FREQ: " + juce::String(0.10f + value * 19.90f, 2) + " Hz";
            case PresetCategory::Chorus:
            case PresetCategory::StereoFlange:
            case PresetCategory::Tremolo:
            case PresetCategory::Phaser:
            case PresetCategory::AutoPan:
            case PresetCategory::Vibrato:
                return "MOD FREQ: " + juce::String(0.10f + value * 19.90f, 2) + " Hz";
            case PresetCategory::PitchChange:
            {
                int cents = juce::roundToInt((value - 0.5f) * 2400.0f);
                return "PITCH: " + juce::String(cents >= 0 ? "+" : "") + juce::String(cents) + " cents";
            }
            case PresetCategory::NoiseGate:
                return "THRESH: " + juce::String(-60.0f + value * 54.0f, 1) + " dB";
            case PresetCategory::Compressor:
                return "THRESH: " + juce::String(-40.0f + value * 36.0f, 1) + " dB";
            case PresetCategory::ParametricEQ:
            {
                float freqHz = 80.0f * std::pow(100.0f, value);
                return (freqHz < 1000.0f) ? ("FREQ: " + juce::String(juce::roundToInt(freqHz)) + " Hz") : ("FREQ: " + juce::String(freqHz / 1000.0f, 2) + " kHz");
            }
            case PresetCategory::Distortion:
                return "DRIVE: " + juce::String(juce::roundToInt(value * 100.0f)) + "%";
            case PresetCategory::TriggeredPan:
                return "PAN SPD: " + juce::String(juce::roundToInt(20.0f + (1.0f - value) * 980.0f)) + " ms";
            case PresetCategory::FlangeGate:
                return "FLG FRQ: " + juce::String(0.10f + value * 19.90f, 2) + " Hz";
        }
    }

    if (paramID == "PARAM_2")
    {
        switch (cat)
        {
            case PresetCategory::Reverb:
                return "PRE-DLY: " + juce::String(0.1f + value * 49.9f, 1) + " ms";
            case PresetCategory::EarlyRef:
            case PresetCategory::GateReverb:
            case PresetCategory::ReverseGate:
                return "PRE-DLY: " + juce::String(0.1f + value * 399.9f, 1) + " ms";
            case PresetCategory::Delay:
                return "FEEDBACK: " + juce::String(juce::roundToInt(value * 95.0f)) + "%";
            case PresetCategory::Freeze:
            {
                if (presetIdx == 21)
                {
                    int semi = juce::roundToInt((value - 0.5f) * 24.0f);
                    return "PITCH: " + juce::String(semi >= 0 ? "+" : "") + juce::String(semi) + " st";
                }
                float trigDb = -40.0f + value * 36.0f;
                const char* st = (freezeRecordState == 1) ? "REC" : ((freezeRecordState == 2) ? "RDY" : "ARM");
                return "TRG:" + juce::String(trigDb, 0) + "dB [" + st + "]";
            }
            case PresetCategory::ModDelay:
            case PresetCategory::Chorus:
            case PresetCategory::StereoFlange:
            case PresetCategory::Tremolo:
            case PresetCategory::Phaser:
            case PresetCategory::Symphonic:
            case PresetCategory::AutoPan:
            case PresetCategory::Vibrato:
                return "MOD DEPTH: " + juce::String(juce::roundToInt(value * 100.0f)) + "%";
            case PresetCategory::PitchChange:
                return "PTCH DLY: " + juce::String(0.1f + value * 49.9f, 1) + " ms";
            case PresetCategory::NoiseGate:
                return "HOLD: " + juce::String(juce::roundToInt(10.0f + value * 990.0f)) + " ms";
            case PresetCategory::Compressor:
                return (value >= 0.95f) ? "RATIO: INF:1 (LIM)" : ("RATIO: " + juce::String(1.5f + value * 18.5f, 1) + ":1");
            case PresetCategory::ParametricEQ:
            {
                float gainDb = (value - 0.5f) * 30.0f;
                return "GAIN: " + juce::String(gainDb >= 0.0f ? "+" : "") + juce::String(gainDb, 1) + " dB";
            }
            case PresetCategory::Distortion:
                return "TONE: " + juce::String((800.0f + value * 7200.0f) / 1000.0f, 1) + " kHz";
            case PresetCategory::TriggeredPan:
                return "PAN DEPTH: " + juce::String(juce::roundToInt(value * 100.0f)) + "%";
            case PresetCategory::FlangeGate:
                return "GATE: " + juce::String(juce::roundToInt(20.0f + value * 580.0f)) + " ms";
        }
    }

    return "";
}

juce::String SPX90_DSPAudioProcessor::getActiveParamPageSummary(int pageIndex) const
{
    if (pageIndex == 0)
        return formatParameterForLCD("PARAM_1", *apvts.getRawParameterValue("PARAM_1"));
    else if (pageIndex == 1)
        return formatParameterForLCD("PARAM_2", *apvts.getRawParameterValue("PARAM_2"));
    else if (pageIndex == 2)
        return formatParameterForLCD("BALANCE", *apvts.getRawParameterValue("BALANCE"));
    else
        return formatParameterForLCD("VINTAGE_12BIT", *apvts.getRawParameterValue("VINTAGE_12BIT"));
}

const juce::String SPX90_DSPAudioProcessor::getName() const { return JucePlugin_Name; }
bool SPX90_DSPAudioProcessor::acceptsMidi() const { return true; }
bool SPX90_DSPAudioProcessor::producesMidi() const { return false; }
bool SPX90_DSPAudioProcessor::isMidiEffect() const { return false; }
double SPX90_DSPAudioProcessor::getTailLengthSeconds() const { return 3.0; }

int SPX90_DSPAudioProcessor::getNumPrograms() { return (int)getPresets().size(); }
int SPX90_DSPAudioProcessor::getCurrentProgram()
{
    return static_cast<int>(*apvts.getRawParameterValue("PRESET"));
}
void SPX90_DSPAudioProcessor::setCurrentProgram (int index)
{
    if (auto* param = apvts.getParameter("PRESET"))
        param->setValueNotifyingHost(param->convertTo0to1((float)index));
}
const juce::String SPX90_DSPAudioProcessor::getProgramName (int index)
{
    const auto& presets = getPresets();
    if (index >= 0 && index < (int)presets.size())
        return presets[index].name;
    return {};
}
void SPX90_DSPAudioProcessor::changeProgramName (int, const juce::String&) {}

void SPX90_DSPAudioProcessor::resetFdnReverb()
{
    loadUserPresetsFromDisk();
    for (int i = 0; i < fdnNumLines; ++i)
    {
        std::fill(fdnBuffers[i].begin(), fdnBuffers[i].end(), 0.0f);
        fdnWritePos[i] = 0;
        fdnLpState[i] = 0.0f;
    }
    fdnModPhase = 0.0f;
    for (int d = 0; d < numDiffusers; ++d)
    {
        std::fill(diffBufL[d].begin(), diffBufL[d].end(), 0.0f);
        std::fill(diffBufR[d].begin(), diffBufR[d].end(), 0.0f);
        diffPosL[d] = 0;
        diffPosR[d] = 0;
    }
    shPhase = 0.0;
    shHeldL = 0.0f;
    shHeldR = 0.0f;
}

void SPX90_DSPAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    static const int basePrimes[fdnNumLines] = { 1301, 1583, 1889, 2221, 2579, 2953, 3347, 3769 };
    static const int baseDiffL[numDiffusers] = { 142, 211, 317, 449 };
    static const int baseDiffR[numDiffusers] = { 157, 229, 337, 467 };
    double srRatio = sampleRate / 44100.0;
    for (int i = 0; i < fdnNumLines; ++i)
    {
        int dLen = juce::jmax(64, static_cast<int>(std::round(basePrimes[i] * srRatio)));
        fdnDelays[i] = dLen;
        fdnBuffers[i].assign((size_t)(dLen + 32), 0.0f);
    }
    for (int d = 0; d < numDiffusers; ++d)
    {
        diffLenL[d] = juce::jmax(16, static_cast<int>(std::round(baseDiffL[d] * srRatio)));
        diffLenR[d] = juce::jmax(16, static_cast<int>(std::round(baseDiffR[d] * srRatio)));
        diffBufL[d].assign((size_t)(diffLenL[d] + 4), 0.0f);
        diffBufR[d].assign((size_t)(diffLenR[d] + 4), 0.0f);
    }
    resetFdnReverb();

    hwCircuitL.prepare (sampleRate, 0);
    hwCircuitR.prepare (sampleRate, 1);
    dryBuffer.setSize (2, samplesPerBlock + 64);
    dryBuffer.clear();

    smoothInGain.reset (sampleRate, 0.015);
    smoothOutGain.reset (sampleRate, 0.015);
    smoothBalance.reset (sampleRate, 0.015);
    presetFadeInTotal = juce::jmax (1, static_cast<int> (0.005 * sampleRate));
    presetFadeInCounter = 0;

    int maxDelaySamples = static_cast<int>(sampleRate * 3.0) + samplesPerBlock;
    delayBuffer.setSize (2, maxDelaySamples);
    delayBuffer.clear();
    delayWritePosition = 0;

    lfoPhase = 0.0f;
    apStateL.fill(0.0f);
    apStateR.fill(0.0f);
    phaserFeedbackL = 0.0f;
    phaserFeedbackR = 0.0f;
    freezeBuffer.setSize (2, static_cast<int>(sampleRate * 1.2) + samplesPerBlock);
    freezeBuffer.clear();
    freezeRecordState = 0;
    freezeRecordPos = 0;
    freezeRecordedLength = 0;
    freezeIsPlaying = false;
    freezePlayPos = 0.0;

    gateEnvelope = 0.0f;
    gateHoldCounter = 0;
    pitchPhase = 0.0f;

    auto coeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 12000.0f);
    lowPassL.coefficients = coeffs;
    lowPassR.coefficients = coeffs;
    lowPassL.reset();
    lowPassR.reset();
    gateTotalSamples = 1;
    compEnvelope = 0.0f;
    trigPanPhase = 1.0f;
    lastEqFreq = -1.0f;
    lastEqGainDb = -999.0f;
    lastDistToneFreq = -1.0f;
    lastPresetIdx = -1;

    auto eqCoeffs = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sampleRate, 1000.0f, 1.4f, 1.0f);
    eqFilterL.coefficients = eqCoeffs;
    eqFilterR.coefficients = eqCoeffs;
    eqFilterL.reset();
    eqFilterR.reset();

    auto toneCoeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 4500.0f);
    distToneL.coefficients = toneCoeffs;
    distToneR.coefficients = toneCoeffs;
    distToneL.reset();
    distToneR.reset();
}

void SPX90_DSPAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool SPX90_DSPAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainInputChannelSet() != juce::AudioChannelSet::stereo()
     && ! layouts.getMainInputChannelSet().isDisabled())
        return false;

    return true;
}
#endif

void SPX90_DSPAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                if (*bpm > 20.0 && *bpm < 400.0)
                    hostBpmAtomic.store (*bpm);
    }

    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    const float inGainDb  = *apvts.getRawParameterValue ("INPUT_GAIN");
    const float outGainDb = *apvts.getRawParameterValue ("OUTPUT_GAIN");
    const float p1        = *apvts.getRawParameterValue ("PARAM_1");
    const float p2        = *apvts.getRawParameterValue ("PARAM_2");
    const float balance   = *apvts.getRawParameterValue ("BALANCE");
    const bool isBypassed = *apvts.getRawParameterValue ("BYPASS") > 0.5f;
    const bool is12BitOn = *apvts.getRawParameterValue ("VINTAGE_12BIT") > 0.5f;
    bool isMonoSumOn = (*apvts.getRawParameterValue("MONO_SUM") > 0.5f);
    const int presetIdx   = static_cast<int>(*apvts.getRawParameterValue ("PRESET"));

    // Nettoyage automatique des tampons DSP lors d'un changement de preset
    if (presetIdx != lastPresetIdx)
    {
        delayBuffer.clear();
        delayWritePosition = 0;
        resetFdnReverb();
        lfoPhase = 0.0f;
        apStateL.fill(0.0f);
        apStateR.fill(0.0f);
        phaserFeedbackL = 0.0f;
        phaserFeedbackR = 0.0f;
        freezeBuffer.clear();
        freezeRecordState = 0;
        freezeRecordPos = 0;
        freezeRecordedLength = 0;
        freezeIsPlaying = false;
        freezePlayPos = 0.0;
        freezeMidiNote = 60;
        freezeMidiHeld = false;
        gateEnvelope = 0.0f;
        gateHoldCounter = 0;
        compEnvelope = 0.0f;
        trigPanPhase = 1.0f;
        pitchPhase = 0.0f;
        lowPassL.reset();
        lowPassR.reset();
        eqFilterL.reset();
        eqFilterR.reset();
        distToneL.reset();
        distToneR.reset();
        presetFadeInCounter = presetFadeInTotal;
        lastPresetIdx = presetIdx;
    }

    const float inGainLinear  = juce::Decibels::decibelsToGain (inGainDb);
    const float outGainLinear = juce::Decibels::decibelsToGain (outGainDb);
    const int numSamples = buffer.getNumSamples();

    smoothInGain.setTargetValue (inGainLinear);
    smoothInGain.applyGain (buffer, numSamples);

    if (is12BitOn)
    {
        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            float* ptr = buffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float x = ptr[i];
                if (std::abs(x) > 0.55f)
                    ptr[i] = std::tanh(x * 1.15f) / std::tanh(1.15f);
            }
        }
    }

    float inPeakL = buffer.getMagnitude (0, 0, numSamples);
    float inPeakR = totalNumInputChannels > 1 ? buffer.getMagnitude (1, 0, numSamples) : inPeakL;
    inputLevelL.store (inPeakL);
    inputLevelR.store (inPeakR);

    if (isBypassed)
    {
        outputLevelL.store (inPeakL);
        outputLevelR.store (inPeakR);
        return;
    }

    if (dryBuffer.getNumSamples() < numSamples)
        dryBuffer.setSize (2, numSamples, false, false, true);
    for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    const auto& presets = getPresets();
    int safeIdx = juce::jlimit(0, (int)presets.size() - 1, presetIdx);
    PresetCategory cat = presets[safeIdx].category;
    int delayBufLen = delayBuffer.getNumSamples();

    auto readHermite = [&](const float* buf, float readPos) -> float
    {
        while (readPos < 0.0f) readPos += static_cast<float>(delayBufLen);
        int i1 = static_cast<int>(readPos) % delayBufLen;
        int i0 = (i1 - 1 + delayBufLen) % delayBufLen;
        int i2 = (i1 + 1) % delayBufLen;
        int i3 = (i1 + 2) % delayBufLen;
        float t = readPos - std::floor(readPos);

        float y0 = buf[i0], y1 = buf[i1], y2 = buf[i2], y3 = buf[i3];
        float c0 = y1;
        float c1 = 0.5f * (y2 - y0);
        float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * t + c2) * t + c1) * t + c0;
    };

    auto triFromRad = [](float rad) -> float
    {
        float norm = rad / juce::MathConstants<float>::twoPi;
        norm -= std::floor(norm);
        return 1.0f - 4.0f * std::abs(norm - 0.5f);
    };

    if (cat == PresetCategory::Reverb)
    {
        float revSec = 0.3f + p1 * 98.7f;
        int preDelaySamples = static_cast<int>(((0.1f + p2 * 49.9f) / 1000.0) * currentSampleRate);

        float hfDamp = 0.42f, stereoWidth = 1.0f, sizeMult = 1.0f;
        if (safeIdx == 0)      { hfDamp = 0.45f; stereoWidth = 1.00f; sizeMult = 1.00f; }
        else if (safeIdx == 1) { hfDamp = 0.32f; stereoWidth = 0.78f; sizeMult = 0.62f; }
        else if (safeIdx == 2) { hfDamp = 0.58f; stereoWidth = 0.88f; sizeMult = 0.85f; }
        else if (safeIdx == 3) { hfDamp = 0.18f; stereoWidth = 1.00f; sizeMult = 0.74f; }

        float avgDelaySec = (2400.0f * sizeMult) / 44100.0f;
        float feedbackGain = juce::jlimit(0.10f, 0.9965f, std::pow(0.001f, avgDelaySec / juce::jmax(0.25f, revSec)));
        float fdnModInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * 0.55) / currentSampleRate);
        const float diffGain = 0.62f;

        for (int i = 0; i < numSamples; ++i)
        {
            int readPos = (delayWritePosition - preDelaySamples + delayBufLen) % delayBufLen;
            float inL = buffer.getSample(0, i);
            float inR = (totalNumOutputChannels > 1) ? buffer.getSample(1, i) : inL;

            delayBuffer.getWritePointer(0)[delayWritePosition] = inL;
            if (totalNumOutputChannels > 1) delayBuffer.getWritePointer(1)[delayWritePosition] = inR;

            float xL = delayBuffer.getSample(0, readPos);
            float xR = (totalNumOutputChannels > 1) ? delayBuffer.getSample(1, readPos) : xL;
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;

            for (int d = 0; d < numDiffusers; ++d)
            {
                int lenL = diffLenL[d];
                float bL = diffBufL[d][(size_t)diffPosL[d]];
                float vL = xL - diffGain * bL;
                diffBufL[d][(size_t)diffPosL[d]] = vL;
                xL = bL + diffGain * vL;
                diffPosL[d] = (diffPosL[d] + 1) % lenL;

                int lenR = diffLenR[d];
                float bR = diffBufR[d][(size_t)diffPosR[d]];
                float vR = xR - diffGain * bR;
                diffBufR[d][(size_t)diffPosR[d]] = vR;
                xR = bR + diffGain * vR;
                diffPosR[d] = (diffPosR[d] + 1) % lenR;
            }

            float modOffset = std::sin(fdnModPhase) * 4.5f;
            fdnModPhase += fdnModInc;
            if (fdnModPhase >= juce::MathConstants<float>::twoPi)
                fdnModPhase -= juce::MathConstants<float>::twoPi;

            float d[fdnNumLines];
            for (int k = 0; k < fdnNumLines; ++k)
            {
                int bufSize = (int)fdnBuffers[k].size();
                float raw = 0.0f;
                if (k == 0 || k == 1)
                {
                    float sign = (k == 0) ? 1.0f : -1.0f;
                    float exactDelay = juce::jmax(32.0f, fdnDelays[k] * sizeMult + sign * modOffset);
                    float rFloat = (float)fdnWritePos[k] - exactDelay;
                    while (rFloat < 0.0f) rFloat += (float)bufSize;
                    int idxA = static_cast<int>(rFloat) % bufSize;
                    int idxB = (idxA + 1) % bufSize;
                    float frac = rFloat - std::floor(rFloat);
                    raw = fdnBuffers[k][(size_t)idxA] * (1.0f - frac) + fdnBuffers[k][(size_t)idxB] * frac;
                }
                else
                {
                    int activeDelay = juce::jmax(32, static_cast<int>(fdnDelays[k] * sizeMult));
                    int rIdx = (fdnWritePos[k] - activeDelay + bufSize) % bufSize;
                    raw = fdnBuffers[k][(size_t)rIdx];
                }
                fdnLpState[k] = raw * (1.0f - hfDamp) + fdnLpState[k] * hfDamp;
                d[k] = fdnLpState[k];
            }

            float s0 = d[0] + d[1], s1 = d[0] - d[1], s2 = d[2] + d[3], s3 = d[2] - d[3];
            float s4 = d[4] + d[5], s5 = d[4] - d[5], s6 = d[6] + d[7], s7 = d[6] - d[7];
            float t0 = s0 + s2, t1 = s1 + s3, t2 = s0 - s2, t3 = s1 - s3;
            float t4 = s4 + s6, t5 = s5 + s7, t6 = s4 - s6, t7 = s5 - s7;

            constexpr float normH = 0.35355339f;
            float h[fdnNumLines] = {
                (t0 + t4) * normH, (t1 + t5) * normH, (t2 + t6) * normH, (t3 + t7) * normH,
                (t0 - t4) * normH, (t1 - t5) * normH, (t2 - t6) * normH, (t3 - t7) * normH
            };

            for (int k = 0; k < fdnNumLines; ++k)
            {
                float inj = (k % 2 == 0) ? xL : xR;
                int bufSize = (int)fdnBuffers[k].size();
                fdnBuffers[k][(size_t)fdnWritePos[k]] = inj * 0.35f + h[k] * feedbackGain;
                fdnWritePos[k] = (fdnWritePos[k] + 1) % bufSize;
            }

            float wetL = (d[0] + d[2] + d[4] + d[6]) * 0.42f;
            float wetR = (d[1] + d[3] + d[5] + d[7]) * 0.42f;
            float mid  = 0.5f * (wetL + wetR);
            float side = 0.5f * (wetL - wetR) * stereoWidth;

            buffer.getWritePointer(0)[i] = mid + side;
            if (totalNumOutputChannels > 1) buffer.getWritePointer(1)[i] = mid - side;
        }
    }
    else if (cat == PresetCategory::EarlyRef)
    {
        float sizeScale = 0.1f + p1 * 1.9f;
        float preDelayMs = 0.1f + p2 * 399.9f;
        static const float taps1L[8] = { 5.4f, 11.2f, 17.8f, 24.5f, 32.1f, 41.0f, 50.8f, 61.5f };
        static const float taps1R[8] = { 6.9f, 13.1f, 19.6f, 27.2f, 35.4f, 44.8f, 54.9f, 66.2f };
        static const float gains1[8] = { 0.90f, 0.78f, 0.66f, 0.55f, 0.44f, 0.34f, 0.25f, 0.16f };
        static const float taps2L[8] = { 8.0f, 19.5f, 33.2f, 49.0f, 67.4f, 88.1f, 110.5f, 134.0f };
        static const float taps2R[8] = { 11.2f, 23.8f, 38.5f, 55.2f, 74.0f, 95.3f, 118.2f, 142.5f };
        static const float gains2[8] = { 0.22f, 0.34f, 0.48f, 0.62f, 0.76f, 0.88f, 0.72f, 0.45f };

        const float* tL = (safeIdx == 4) ? taps1L : taps2L;
        const float* tR = (safeIdx == 4) ? taps1R : taps2R;
        const float* gArr = (safeIdx == 4) ? gains1 : gains2;

        for (int i = 0; i < numSamples; ++i)
        {
            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* chPtr = buffer.getWritePointer(ch);
                float* dlyPtr = delayBuffer.getWritePointer(ch);
                dlyPtr[delayWritePosition] = chPtr[i];
                const float* tapTimes = (ch == 0) ? tL : tR;
                float sum = 0.0f;
                for (int t = 0; t < 8; ++t)
                {
                    int dlySamples = static_cast<int>(((preDelayMs + tapTimes[t] * sizeScale) / 1000.0) * currentSampleRate);
                    int rPos = (delayWritePosition - dlySamples + delayBufLen) % delayBufLen;
                    sum += dlyPtr[rPos] * gArr[t];
                }
                chPtr[i] = sum * 0.36f;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::GateReverb || cat == PresetCategory::ReverseGate)
    {
        bool isReverse = (cat == PresetCategory::ReverseGate);
        int gateHoldSamples = static_cast<int>(((20.0f + p1 * 480.0f) / 1000.0) * currentSampleRate);
        int preDelaySamples = static_cast<int>(((0.1f + p2 * 399.9f) / 1000.0) * currentSampleRate);
        bool manualTrig = manualTriggerFlag.exchange(false);

        static const float erGateL[12] = { 4.2f, 8.7f, 13.5f, 18.9f, 24.6f, 31.0f, 38.2f, 46.1f, 54.8f, 64.0f, 74.2f, 85.0f };
        static const float erGateR[12] = { 5.5f, 10.1f, 15.2f, 20.8f, 26.9f, 33.7f, 41.0f, 49.3f, 58.1f, 67.6f, 78.0f, 89.2f };

        for (int i = 0; i < numSamples; ++i)
        {
            float inL = std::abs(dryBuffer.getSample(0, i));
            float inR = totalNumOutputChannels > 1 ? std::abs(dryBuffer.getSample(1, i)) : inL;
            if (juce::jmax(inL, inR) > 0.04f || manualTrig)
            {
                gateHoldCounter = gateHoldSamples;
                gateTotalSamples = juce::jmax(1, gateHoldSamples);
                manualTrig = false;
            }

            float targetEnv = 0.0f;
            if (gateHoldCounter > 0)
            {
                targetEnv = isReverse ? std::pow(1.0f - (static_cast<float>(gateHoldCounter) / static_cast<float>(gateTotalSamples)), 2.0f) : 1.0f;
                gateHoldCounter--;
            }

            gateEnvelope += ((targetEnv > gateEnvelope) ? 0.12f : 0.025f) * (targetEnv - gateEnvelope);

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* chPtr = buffer.getWritePointer(ch);
                float* dlyPtr = delayBuffer.getWritePointer(ch);
                dlyPtr[delayWritePosition] = chPtr[i];
                const float* taps = (ch == 0) ? erGateL : erGateR;
                float cluster = 0.0f;
                for (int t = 0; t < 12; ++t)
                {
                    int dlySmp = preDelaySamples + static_cast<int>((taps[t] / 1000.0) * currentSampleRate);
                    int rPos = (delayWritePosition - dlySmp + delayBufLen) % delayBufLen;
                    cluster += dlyPtr[rPos] * (isReverse ? (0.35f + 0.055f * t) : (0.95f - 0.055f * t));
                }
                chPtr[i] = (cluster * 0.24f) * gateEnvelope;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::Delay)
    {
        bool isStereoEcho = (safeIdx == 9);
        float delaySamplesL = static_cast<float>(((0.1f + p1 * 999.9f) / 1000.0) * currentSampleRate);
        float delaySamplesR = isStereoEcho ? (delaySamplesL * 1.333f) : (delaySamplesL * 0.75f);
        float feedback = p2 * 0.94f;

        for (int i = 0; i < numSamples; ++i)
        {
            float dlyL = readHermite(delayBuffer.getReadPointer(0), static_cast<float>(delayWritePosition) - delaySamplesL);
            float dlyR = (totalNumOutputChannels > 1) ? readHermite(delayBuffer.getReadPointer(1), static_cast<float>(delayWritePosition) - delaySamplesR) : dlyL;
            float inL = buffer.getSample(0, i);
            float inR = (totalNumOutputChannels > 1) ? buffer.getSample(1, i) : inL;

            if (isStereoEcho && totalNumOutputChannels > 1)
            {
                int prevPos = (delayWritePosition - 1 + delayBufLen) % delayBufLen;
                delayBuffer.getWritePointer(0)[delayWritePosition] = inL + (0.72f * dlyR + 0.28f * delayBuffer.getSample(0, prevPos)) * feedback;
                delayBuffer.getWritePointer(1)[delayWritePosition] = inR + (0.72f * dlyL + 0.28f * delayBuffer.getSample(1, prevPos)) * feedback;
            }
            else
            {
                delayBuffer.getWritePointer(0)[delayWritePosition] = inL + dlyL * feedback;
                if (totalNumOutputChannels > 1) delayBuffer.getWritePointer(1)[delayWritePosition] = inR + dlyR * feedback;
            }

            buffer.getWritePointer(0)[i] = dlyL;
            if (totalNumOutputChannels > 1) buffer.getWritePointer(1)[i] = dlyR;
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::ModDelay)
    {
        float baseDelaySamples = static_cast<float>(((0.1f + p1 * 499.9f) / 1000.0) * currentSampleRate);
        float depthSamples = static_cast<float>(((0.5f + p2 * 12.0f) / 1000.0) * currentSampleRate);
        float phaseInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * 0.85) / currentSampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
            float lfoL = std::sin(lfoPhase);
            lfoPhase += phaseInc;
            if (lfoPhase >= 2.0f * juce::MathConstants<float>::pi) lfoPhase -= 2.0f * juce::MathConstants<float>::pi;

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* chPtr = buffer.getWritePointer(ch);
                float* dlyPtr = delayBuffer.getWritePointer(ch);
                float modDly = baseDelaySamples + (((ch == 0 ? lfoL : -lfoL) * 0.5f + 0.5f) * depthSamples);
                float wet = readHermite(dlyPtr, static_cast<float>(delayWritePosition) - modDly);
                dlyPtr[delayWritePosition] = chPtr[i] + wet * 0.45f;
                chPtr[i] = wet;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::Chorus)
    {
        bool isChorusB = (safeIdx == 12);
        float modHz = 0.10f + p1 * 19.90f;
        float depthSamples = static_cast<float>(((0.8f + p2 * (isChorusB ? 14.0f : 9.0f)) / 1000.0) * currentSampleRate);
        float baseDelay1 = static_cast<float>((5.5 / 1000.0) * currentSampleRate);
        float baseDelay2 = static_cast<float>((11.0 / 1000.0) * currentSampleRate);
        float phaseInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * modHz) / currentSampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
            float s = std::sin(lfoPhase), c = std::cos(lfoPhase);
            lfoPhase += phaseInc;
            if (lfoPhase >= 2.0f * juce::MathConstants<float>::pi) lfoPhase -= 2.0f * juce::MathConstants<float>::pi;

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* chPtr = buffer.getWritePointer(ch);
                float* dlyPtr = delayBuffer.getWritePointer(ch);
                float sign = (ch == 0) ? 1.0f : -1.0f;
                float v1 = readHermite(dlyPtr, static_cast<float>(delayWritePosition) - (baseDelay1 + (s * sign * 0.5f + 0.5f) * depthSamples));
                float v2 = isChorusB ? readHermite(dlyPtr, static_cast<float>(delayWritePosition) - (baseDelay2 + (c * sign * 0.5f + 0.5f) * depthSamples)) : 0.0f;
                float wet = isChorusB ? (v1 + v2) * 0.55f : v1;
                dlyPtr[delayWritePosition] = chPtr[i] + wet * (isChorusB ? 0.18f : 0.08f);
                chPtr[i] = wet;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::StereoFlange)
    {
        float flgHz = 0.10f + p1 * 19.90f;
        float minDly = static_cast<float>((0.3 / 1000.0) * currentSampleRate);
        float maxSweep = static_cast<float>(((0.5f + p2 * 11.5f) / 1000.0) * currentSampleRate);
        float phaseInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * flgHz) / currentSampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
            float triL = triFromRad(lfoPhase);
            lfoPhase += phaseInc;
            if (lfoPhase >= 2.0f * juce::MathConstants<float>::pi) lfoPhase -= 2.0f * juce::MathConstants<float>::pi;

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* chPtr = buffer.getWritePointer(ch);
                float* dlyPtr = delayBuffer.getWritePointer(ch);
                float normMod = ((ch == 0) ? triL : -triL) * 0.5f + 0.5f;
                float modDly = minDly + (normMod * normMod) * maxSweep;
                float wet = readHermite(dlyPtr, static_cast<float>(delayWritePosition) - modDly);
                dlyPtr[delayWritePosition] = chPtr[i] + wet * 0.65f;
                chPtr[i] = (chPtr[i] + wet) * 0.65f;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::Tremolo)
    {
        float tremHz = 0.10f + p1 * 19.90f;
        float phaseInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * tremHz) / currentSampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
            float modL = 0.5f + 0.5f * std::sin(lfoPhase);
            float modR = 0.5f + 0.5f * std::sin(lfoPhase + juce::MathConstants<float>::pi);
            lfoPhase += phaseInc;
            if (lfoPhase >= 2.0f * juce::MathConstants<float>::pi) lfoPhase -= 2.0f * juce::MathConstants<float>::pi;

            buffer.getWritePointer(0)[i] *= (1.0f - p2 * (1.0f - modL));
            if (totalNumOutputChannels > 1) buffer.getWritePointer(1)[i] *= (1.0f - p2 * (1.0f - modR));
        }
    }
    else if (cat == PresetCategory::Phaser)
    {
        float phsHz = 0.10f + p1 * 19.90f;
        float phaseInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * phsHz) / currentSampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
            float lfoL = triFromRad(lfoPhase) * 0.5f + 0.5f;
            float lfoR = triFromRad(lfoPhase + juce::MathConstants<float>::pi) * 0.5f + 0.5f;
            lfoPhase += phaseInc;
            if (lfoPhase >= 2.0f * juce::MathConstants<float>::pi) lfoPhase -= 2.0f * juce::MathConstants<float>::pi;

            float tanL = std::tan(juce::MathConstants<float>::pi * (240.0f + lfoL * p2 * 2600.0f) / (float)currentSampleRate);
            float coeffL = (tanL - 1.0f) / (tanL + 1.0f);
            float xL = buffer.getSample(0, i) + phaserFeedbackL * 0.55f;
            for (int s = 0; s < 4; ++s) { float y = coeffL * xL + apStateL[s]; apStateL[s] = xL - coeffL * y; xL = y; }
            phaserFeedbackL = xL;
            buffer.getWritePointer(0)[i] = (buffer.getSample(0, i) + xL) * 0.70f;

            if (totalNumOutputChannels > 1)
            {
                float tanR = std::tan(juce::MathConstants<float>::pi * (240.0f + lfoR * p2 * 2600.0f) / (float)currentSampleRate);
                float coeffR = (tanR - 1.0f) / (tanR + 1.0f);
                float xR = buffer.getSample(1, i) + phaserFeedbackR * 0.55f;
                for (int s = 0; s < 4; ++s) { float y = coeffR * xR + apStateR[s]; apStateR[s] = xR - coeffR * y; xR = y; }
                phaserFeedbackR = xR;
                buffer.getWritePointer(1)[i] = (buffer.getSample(1, i) + xR) * 0.70f;
            }
        }
    }
    else if (cat == PresetCategory::Symphonic)
    {
        // Architecture Bit-Exact Yamaha SPX90 Program 17 SYMPHONIC (YM3804 @ 31.25 kHz)
        // 1 entree mono DRAM -> 3 prises fixes (71, 169, 279 ech. a 31.25 kHz) -> L / R / Centre
        float modHz = 0.10f + p1 * 19.90f;
        if (p1 >= 0.90f)
        {
            double beats = getSyncedStepBeats (p1);
            modHz = static_cast<float> ((hostBpmAtomic.load() / 60.0) / beats);
        }

        float depthSamples = static_cast<float> (((0.35f + p2 * 4.45f) / 1000.0) * currentSampleRate);

        float baseDelaysSamples[3];
        for (int v = 0; v < 3; ++v)
            baseDelaysSamples[v] = static_cast<float> (SPX90HardwareSpecs::scaleNativeSamples (
                currentSampleRate, SPX90HardwareSpecs::kSymphonicDelays31k[(size_t) v], delayBufLen));

        float phaseInc = static_cast<float> (modHz / currentSampleRate);
        if (lfoPhase >= 1.0f) lfoPhase -= std::floor (lfoPhase);

        float* dlyPtr0 = delayBuffer.getWritePointer (0);

        for (int i = 0; i < numSamples; ++i)
        {
            lfoPhase += phaseInc;
            if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;

            // 3 LFO triangulaires numeriques 16-bit dephases a 0 deg, 120 deg et 240 deg
            float t0 = SPX90ChannelCircuit::ym3804TriangleLFO (lfoPhase) * 0.5f + 0.5f;
            float t1 = SPX90ChannelCircuit::ym3804TriangleLFO (lfoPhase + 0.33333334f) * 0.5f + 0.5f;
            float t2 = SPX90ChannelCircuit::ym3804TriangleLFO (lfoPhase + 0.66666667f) * 0.5f + 0.5f;

            float monoIn = (totalNumOutputChannels > 1)
                         ? 0.5f * (buffer.getSample (0, i) + buffer.getSample (1, i))
                         : buffer.getSample (0, i);

            // Ecriture DRAM 16-bit YM3804 sans feedback interne
            dlyPtr0[delayWritePosition] = is12BitOn
                ? SPX90ChannelCircuit::ym3804DramWrite (monoIn)
                : monoIn;

            float vLeft   = readHermite (dlyPtr0, static_cast<float> (delayWritePosition) - (baseDelaysSamples[0] + t0 * depthSamples));
            float vRight  = readHermite (dlyPtr0, static_cast<float> (delayWritePosition) - (baseDelaysSamples[1] + t1 * depthSamples));
            float vCenter = readHermite (dlyPtr0, static_cast<float> (delayWritePosition) - (baseDelaysSamples[2] + t2 * depthSamples));

            // Matrice de sortie Yamaha : Voix 1 -> Gauche, Voix 2 -> Droite, Voix 3 -> Centre (0.707 L+R)
            const float centerGain = 0.70710678f;
            const float outNorm    = 0.58f;
            buffer.getWritePointer (0)[i] = (vLeft  + vCenter * centerGain) * outNorm;
            if (totalNumOutputChannels > 1)
                buffer.getWritePointer (1)[i] = (vRight + vCenter * centerGain) * outNorm;

            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::PitchChange)
    {
        bool isPitchB = (safeIdx == 18);
        bool isPitchC = (safeIdx == 19);
        float semitonesBase = (p1 - 0.5f) * 24.0f;
        float windowSize = static_cast<float>(0.042 * currentSampleRate);
        float baseDelay = static_cast<float>(((0.1f + p2 * 49.9f) / 1000.0) * currentSampleRate);
        float phaseIncL = (1.0f - std::pow(2.0f, semitonesBase / 12.0f)) / windowSize;

        for (int i = 0; i < numSamples; ++i)
        {
            pitchPhase += phaseIncL;
            while (pitchPhase >= 1.0f) pitchPhase -= 1.0f;
            while (pitchPhase < 0.0f)  pitchPhase += 1.0f;

            float phR = isPitchC ? (1.0f - pitchPhase) : pitchPhase;
            if (phR >= 1.0f) phR -= 1.0f;
            float phL2 = (pitchPhase + 0.5f >= 1.0f) ? (pitchPhase - 0.5f) : (pitchPhase + 0.5f);
            float phR2 = (phR + 0.5f >= 1.0f) ? (phR - 0.5f) : (phR + 0.5f);

            float winL1 = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * pitchPhase));
            float winL2 = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * phL2));
            float winR1 = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * phR));
            float winR2 = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * phR2));

            float* chPtrL = buffer.getWritePointer(0);
            float* dlyPtrL = delayBuffer.getWritePointer(0);
            float outL = readHermite(dlyPtrL, static_cast<float>(delayWritePosition) - (baseDelay + pitchPhase * windowSize)) * winL1
                       + readHermite(dlyPtrL, static_cast<float>(delayWritePosition) - (baseDelay + phL2 * windowSize)) * winL2;
            dlyPtrL[delayWritePosition] = chPtrL[i] + (isPitchB ? outL * 0.25f : 0.0f);
            chPtrL[i] = outL;

            if (totalNumOutputChannels > 1)
            {
                float* chPtrR = buffer.getWritePointer(1);
                float* dlyPtrR = delayBuffer.getWritePointer(1);
                float stereoOffset = isPitchC ? 0.0f : static_cast<float>(0.0045 * currentSampleRate);
                float outR = readHermite(dlyPtrR, static_cast<float>(delayWritePosition) - (baseDelay + phR * windowSize + stereoOffset)) * winR1
                           + readHermite(dlyPtrR, static_cast<float>(delayWritePosition) - (baseDelay + phR2 * windowSize + stereoOffset)) * winR2;
                dlyPtrR[delayWritePosition] = chPtrR[i] + (isPitchB ? outR * 0.25f : 0.0f);
                chPtrR[i] = outR;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::Freeze)
    {
        bool isFreezeB = (safeIdx == 21); // 21 = One-Shot, 22 = Loop / Hold + Pitch
        float sampleMs = 10.0f + p1 * 990.0f;
        int maxFreezeLen = freezeBuffer.getNumSamples() - 4;
        int targetLen = juce::jlimit(64, maxFreezeLen, static_cast<int>((sampleMs / 1000.0) * currentSampleRate));
        float trigThreshLin = juce::Decibels::decibelsToGain(-40.0f + p2 * 36.0f);
        bool manualTrig = manualTriggerFlag.exchange(false);

        // Lecture des evenements MIDI entrants (NoteOn / NoteOff)
        bool midiNoteTriggered = false;
        for (const auto metadata : midiMessages)
        {
            const auto msg = metadata.getMessage();
            if (msg.isNoteOn())
            {
                freezeMidiNote = msg.getNoteNumber();
                freezeMidiHeld = true;
                midiNoteTriggered = true;
            }
            else if (msg.isNoteOff() && msg.getNoteNumber() == freezeMidiNote)
            {
                freezeMidiHeld = false;
                if (isFreezeB)
                    freezeIsPlaying = false; // Relachement de la boucle sur Freeze B
            }
        }

        // Rearmement si changement de duree SMP TIME
        if (freezeRecordState == 2 && std::abs(targetLen - freezeRecordedLength) > 32)
        {
            freezeRecordState = 0;
            freezeIsPlaying = false;
        }

        // Calcul de la hauteur : note MIDI (C3 = 60) + decalage SMP PITCH sur Freeze B
        float midiSemitones = static_cast<float>(freezeMidiNote - 60);
        float knobSemitones = isFreezeB ? ((p2 - 0.5f) * 24.0f) : 0.0f;
        double playSpeed = std::pow(2.0, (midiSemitones + knobSemitones) / 12.0);

        if (midiNoteTriggered)
        {
            if (freezeRecordState == 0)
            {
                // Si non encore enregistre, la 1ere note MIDI lance la capture
                freezeBuffer.clear();
                freezeRecordState = 1;
                freezeRecordPos = 0;
                freezeRecordedLength = targetLen;
                freezeIsPlaying = false;
            }
            else if (freezeRecordState == 2 && freezeRecordedLength > 0)
            {
                // Joue immediatement le sample a la hauteur de la note MIDI !
                freezeIsPlaying = true;
                freezePlayPos = 0.0;
            }
        }
        else if (manualTrig)
        {
            if (freezeRecordState == 0 || freezeIsPlaying)
            {
                // Bouton TRIGGER en facade : capture / re-capture un nouvel extrait
                freezeBuffer.clear();
                freezeRecordState = 1;
                freezeRecordPos = 0;
                freezeRecordedLength = targetLen;
                freezeIsPlaying = false;
                freezeMidiNote = 60;
            }
            else if (freezeRecordState == 2 && freezeRecordedLength > 0)
            {
                freezeMidiNote = 60;
                freezeIsPlaying = true;
                freezePlayPos = 0.0;
            }
        }

        int fadeSamples = juce::jmax(1, static_cast<int>(0.005 * currentSampleRate));

        for (int i = 0; i < numSamples; ++i)
        {
            float inL = buffer.getSample(0, i);
            float inR = totalNumOutputChannels > 1 ? buffer.getSample(1, i) : inL;

            if (!isFreezeB && freezeRecordState == 0 && juce::jmax(std::abs(inL), std::abs(inR)) >= trigThreshLin)
            {
                freezeBuffer.clear();
                freezeRecordState = 1;
                freezeRecordPos = 0;
                freezeRecordedLength = targetLen;
                freezeIsPlaying = false;
            }

            if (freezeRecordState == 1)
            {
                if (freezeRecordPos < freezeRecordedLength)
                {
                    freezeBuffer.setSample(0, freezeRecordPos, inL);
                    if (totalNumOutputChannels > 1) freezeBuffer.setSample(1, freezeRecordPos, inR);
                    freezeRecordPos++;
                }
                if (freezeRecordPos >= freezeRecordedLength)
                {
                    freezeRecordState = 2;
                    freezeIsPlaying = true;
                    freezePlayPos = 0.0;
                }
            }

            float outL = 0.0f, outR = 0.0f;
            if (freezeIsPlaying && freezeRecordState == 2 && freezeRecordedLength > 0)
            {
                int idx0 = static_cast<int>(freezePlayPos);
                if (idx0 < freezeRecordedLength - 1)
                {
                    float frac = static_cast<float>(freezePlayPos - idx0);
                    float sL = freezeBuffer.getSample(0, idx0) * (1.0f - frac) + freezeBuffer.getSample(0, idx0 + 1) * frac;
                    float sR = (totalNumOutputChannels > 1)
                             ? (freezeBuffer.getSample(1, idx0) * (1.0f - frac) + freezeBuffer.getSample(1, idx0 + 1) * frac) : sL;

                    float env = 1.0f;
                    if (idx0 < fadeSamples) env = static_cast<float>(idx0) / static_cast<float>(fadeSamples);
                    else if (idx0 > freezeRecordedLength - fadeSamples) env = static_cast<float>(freezeRecordedLength - idx0) / static_cast<float>(fadeSamples);

                    outL = sL * env;
                    outR = sR * env;
                    freezePlayPos += playSpeed;
                }
                else
                {
                    if (isFreezeB)
                        freezePlayPos = 0.0;
                    else
                        freezeIsPlaying = false;
                }
            }

            buffer.getWritePointer(0)[i] = outL;
            if (totalNumOutputChannels > 1) buffer.getWritePointer(1)[i] = outR;
        }
    }
    else if (cat == PresetCategory::AutoPan)
    {
        float panHz = 0.10f + p1 * 9.90f;
        float phaseInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * panHz) / currentSampleRate);
        for (int i = 0; i < numSamples; ++i)
        {
            float lfo = std::sin(lfoPhase);
            lfoPhase += phaseInc;
            if (lfoPhase >= 2.0f * juce::MathConstants<float>::pi) lfoPhase -= 2.0f * juce::MathConstants<float>::pi;
            if (totalNumOutputChannels >= 2)
            {
                float angle = (0.5f + 0.5f * lfo * p2) * juce::MathConstants<float>::halfPi;
                float mono = 0.5f * (buffer.getSample(0, i) + buffer.getSample(1, i)) * 1.414f;
                buffer.getWritePointer(0)[i] = mono * std::cos(angle);
                buffer.getWritePointer(1)[i] = mono * std::sin(angle);
            }
        }
    }
    else if (cat == PresetCategory::Vibrato)
    {
        float vibHz = 0.50f + p1 * 11.50f;
        float depthSamples = static_cast<float>(((0.2f + p2 * 5.0f) / 1000.0) * currentSampleRate);
        float baseDelay = static_cast<float>((6.0 / 1000.0) * currentSampleRate);
        float phaseInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * vibHz) / currentSampleRate);
        for (int i = 0; i < numSamples; ++i)
        {
            float lfo = std::sin(lfoPhase);
            lfoPhase += phaseInc;
            if (lfoPhase >= 2.0f * juce::MathConstants<float>::pi) lfoPhase -= 2.0f * juce::MathConstants<float>::pi;
            float modDly = baseDelay + (lfo * 0.5f + 0.5f) * depthSamples;
            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* chPtr = buffer.getWritePointer(ch);
                float* dlyPtr = delayBuffer.getWritePointer(ch);
                dlyPtr[delayWritePosition] = chPtr[i];
                chPtr[i] = readHermite(dlyPtr, static_cast<float>(delayWritePosition) - modDly);
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::NoiseGate)
    {
        float threshLin = juce::Decibels::decibelsToGain(-60.0f + p1 * 54.0f);
        int holdSamples = static_cast<int>(((10.0f + p2 * 990.0f) / 1000.0) * currentSampleRate);
        bool manualTrig = manualTriggerFlag.exchange(false);
        for (int i = 0; i < numSamples; ++i)
        {
            float inL = std::abs(buffer.getSample(0, i));
            float inR = totalNumOutputChannels > 1 ? std::abs(buffer.getSample(1, i)) : inL;
            if (juce::jmax(inL, inR) >= threshLin || manualTrig) { gateHoldCounter = holdSamples; manualTrig = false; }
            float targetEnv = (gateHoldCounter > 0) ? 1.0f : 0.0f;
            if (gateHoldCounter > 0) gateHoldCounter--;
            gateEnvelope += ((targetEnv > gateEnvelope) ? 0.03f : 0.002f) * (targetEnv - gateEnvelope);
            for (int ch = 0; ch < totalNumOutputChannels; ++ch) buffer.getWritePointer(ch)[i] *= gateEnvelope;
        }
    }
    else if (cat == PresetCategory::Compressor)
    {
        float threshDb = -40.0f + p1 * 36.0f;
        float ratio = (p2 >= 0.95f) ? 100.0f : (1.5f + p2 * 18.5f);
        float slope = 1.0f - (1.0f / ratio);
        float kneeWidth = 6.0f;
        float makeup = juce::Decibels::decibelsToGain(juce::jmax(0.0f, -threshDb * slope * 0.35f));
        float att = std::exp(-1.0f / (0.004f * (float)currentSampleRate));
        float rel = std::exp(-1.0f / (0.110f * (float)currentSampleRate));
        for (int i = 0; i < numSamples; ++i)
        {
            float inL = std::abs(buffer.getSample(0, i));
            float inR = totalNumOutputChannels > 1 ? std::abs(buffer.getSample(1, i)) : inL;
            float peak = juce::jmax(inL, inR, 1e-6f);
            float coeff = (peak > compEnvelope) ? att : rel;
            compEnvelope = coeff * compEnvelope + (1.0f - coeff) * peak;
            float overDb = juce::Decibels::gainToDecibels(compEnvelope, -80.0f) - threshDb;
            float grDb = (overDb > kneeWidth * 0.5f) ? (-overDb * slope)
                       : ((overDb > -kneeWidth * 0.5f) ? (-(slope * std::pow(overDb + kneeWidth * 0.5f, 2.0f)) / (2.0f * kneeWidth)) : 0.0f);
            float gain = juce::Decibels::decibelsToGain(grDb) * makeup;
            for (int ch = 0; ch < totalNumOutputChannels; ++ch) buffer.getWritePointer(ch)[i] *= gain;
        }
    }
    else if (cat == PresetCategory::ParametricEQ)
    {
        float freqHz = 80.0f * std::pow(100.0f, p1);
        float gainDb = (p2 - 0.5f) * 30.0f;
        if (std::abs(freqHz - lastEqFreq) > 0.5f || std::abs(gainDb - lastEqGainDb) > 0.05f)
        {
            auto eqC = juce::dsp::IIR::Coefficients<float>::makePeakFilter(currentSampleRate, freqHz, 1.4f, juce::Decibels::decibelsToGain(gainDb));
            eqFilterL.coefficients = eqC;
            eqFilterR.coefficients = eqC;
            lastEqFreq = freqHz;
            lastEqGainDb = gainDb;
        }
        for (int i = 0; i < numSamples; ++i)
        {
            buffer.getWritePointer(0)[i] = eqFilterL.processSample(buffer.getSample(0, i));
            if (totalNumOutputChannels > 1) buffer.getWritePointer(1)[i] = eqFilterR.processSample(buffer.getSample(1, i));
        }
    }
    else if (cat == PresetCategory::Distortion)
    {
        float drive = 1.0f + p1 * p1 * 50.0f;
        float toneHz = 800.0f + p2 * 7200.0f;
        if (std::abs(toneHz - lastDistToneFreq) > 5.0f)
        {
            auto tC = juce::dsp::IIR::Coefficients<float>::makeLowPass(currentSampleRate, toneHz);
            distToneL.coefficients = tC;
            distToneR.coefficients = tC;
            lastDistToneFreq = toneHz;
        }
        float norm = 0.52f / std::tanh(drive * 0.35f + 0.65f);
        for (int i = 0; i < numSamples; ++i)
        {
            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float x = buffer.getSample(ch, i) * drive;
                float stage1 = (x >= 0.0f) ? std::tanh(x) : std::tanh(x * 0.78f);
                float stage2 = std::tanh(stage1 * 1.35f) * norm;
                buffer.getWritePointer(ch)[i] = (ch == 0) ? distToneL.processSample(stage2) : distToneR.processSample(stage2);
            }
        }
    }
    else if (cat == PresetCategory::TriggeredPan)
    {
        float speedMs = 20.0f + (1.0f - p1) * 980.0f;
        float step = 1.0f / juce::jmax(1.0f, (speedMs / 1000.0f) * (float)currentSampleRate);
        bool manualTrig = manualTriggerFlag.exchange(false);
        for (int i = 0; i < numSamples; ++i)
        {
            float inL = std::abs(dryBuffer.getSample(0, i));
            float inR = totalNumOutputChannels > 1 ? std::abs(dryBuffer.getSample(1, i)) : inL;
            if ((juce::jmax(inL, inR) > 0.08f && trigPanPhase >= 0.85f) || manualTrig) { trigPanPhase = 0.0f; manualTrig = false; }
            if (trigPanPhase < 1.0f) trigPanPhase = juce::jmin(1.0f, trigPanPhase + step);
            if (totalNumOutputChannels >= 2)
            {
                float pan = 0.5f - 0.5f * std::cos(trigPanPhase * juce::MathConstants<float>::pi) * p2;
                float mono = 0.5f * (buffer.getSample(0, i) + buffer.getSample(1, i)) * 1.414f;
                buffer.getWritePointer(0)[i] = mono * std::cos(pan * juce::MathConstants<float>::halfPi);
                buffer.getWritePointer(1)[i] = mono * std::sin(pan * juce::MathConstants<float>::halfPi);
            }
        }
    }
    else if (cat == PresetCategory::FlangeGate)
    {
        float flgHz = 0.10f + p1 * 7.90f;
        int holdSamples = static_cast<int>(((20.0f + p2 * 580.0f) / 1000.0) * currentSampleRate);
        float phaseInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * flgHz) / currentSampleRate);
        float minDly = static_cast<float>((0.6 / 1000.0) * currentSampleRate);
        float sweep = static_cast<float>((5.0 / 1000.0) * currentSampleRate);
        bool manualTrig = manualTriggerFlag.exchange(false);
        for (int i = 0; i < numSamples; ++i)
        {
            float inL = std::abs(dryBuffer.getSample(0, i));
            float inR = totalNumOutputChannels > 1 ? std::abs(dryBuffer.getSample(1, i)) : inL;
            if (juce::jmax(inL, inR) > 0.04f || manualTrig) { gateHoldCounter = holdSamples; manualTrig = false; }
            float targetEnv = (gateHoldCounter > 0) ? 1.0f : 0.0f;
            if (gateHoldCounter > 0) gateHoldCounter--;
            gateEnvelope += ((targetEnv > gateEnvelope) ? 0.05f : 0.004f) * (targetEnv - gateEnvelope);

            float lfoL = std::sin(lfoPhase);
            lfoPhase += phaseInc;
            if (lfoPhase >= 2.0f * juce::MathConstants<float>::pi) lfoPhase -= 2.0f * juce::MathConstants<float>::pi;

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* data = buffer.getWritePointer(ch);
                float* dlyData = delayBuffer.getWritePointer(ch);
                float modDly = minDly + (((ch == 0) ? lfoL : -lfoL) * 0.5f + 0.5f) * sweep;
                float flg = readHermite(dlyData, static_cast<float>(delayWritePosition) - modDly);
                dlyData[delayWritePosition] = data[i] + flg * 0.62f;
                data[i] = (data[i] + flg) * 0.65f * gateEnvelope;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }

    smoothBalance.setTargetValue (balance);
    smoothOutGain.setTargetValue (outGainLinear);

    double shStep = 31250.0 / juce::jmax(1.0, currentSampleRate);
    for (int i = 0; i < numSamples; ++i)
    {
        bool takeNewSample = false;
        shPhase += shStep;
        if (shPhase >= 1.0)
        {
            shPhase -= 1.0;
            takeNewSample = true;
        }

        float curBal = smoothBalance.getNextValue();
        float curOut = smoothOutGain.getNextValue();

        float fadeEnv = 1.0f;
        if (presetFadeInCounter > 0)
        {
            fadeEnv = 1.0f - (static_cast<float>(presetFadeInCounter) / static_cast<float>(presetFadeInTotal));
            presetFadeInCounter--;
        }

        for (int ch = 0; ch < totalNumOutputChannels; ++ch)
        {
            float* wet = buffer.getWritePointer (ch);
            const float* dry = dryBuffer.getReadPointer (ch);
            float processedWet = wet[i] * fadeEnv;

            processedWet = (ch == 0)
                ? hwCircuitL.processConverterAndOutputStage (processedWet, is12BitOn)
                : hwCircuitR.processConverterAndOutputStage (processedWet, is12BitOn);

            float outSample = (dry[i] * (1.0f - curBal) + processedWet * curBal) * curOut;
            wet[i] = std::isfinite(outSample) ? outSample : 0.0f;
        }
    }

    float outPeakL = buffer.getMagnitude (0, 0, numSamples);
    float outPeakR = totalNumOutputChannels > 1 ? buffer.getMagnitude (1, 0, numSamples) : outPeakL;
    outputLevelL.store (outPeakL);
    outputLevelR.store (outPeakR);
}

bool SPX90_DSPAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* SPX90_DSPAudioProcessor::createEditor()
{
    return new SPX90_DSPAudioProcessorEditor (*this);
}

void SPX90_DSPAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("UI_SCALE", uiScaleFactor.load(), nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void SPX90_DSPAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
    {
        if (xmlState->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xmlState);
            if (tree.hasProperty ("UI_SCALE"))
                uiScaleFactor.store (juce::jlimit (1.0f, 2.0f, (float) tree.getProperty ("UI_SCALE")));
            apvts.replaceState (tree);
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SPX90_DSPAudioProcessor();
}

// ==============================================================================
// Memoires Utilisateur 31..99 (v3.3.0)
// ==============================================================================
juce::String SPX90_DSPAudioProcessor::getPresetDisplayName (int index0Based) const
{
    const auto& factory = getPresets();
    if (index0Based >= 0 && index0Based < (int) factory.size())
        return factory[(size_t) index0Based].name;

    int uIdx = index0Based - 30;
    if (uIdx >= 0 && uIdx < (int) userPresets.size())
    {
        juce::String numStr = juce::String (index0Based + 1).paddedLeft ('0', 2);
        const auto& slot = userPresets[(size_t) uIdx];
        if (slot.isUsed)
        {
            if (slot.customName.isNotEmpty())
                return numStr + " " + slot.customName.toUpperCase().substring (0, 14);
            int bIdx = juce::jlimit (0, 29, slot.basePresetIndex);
            juce::String baseShort = factory[(size_t) bIdx].name.substring (3).trim();
            return numStr + " USER:" + baseShort.substring (0, 9);
        }
        return numStr + " [EMPTY USER]";
    }
    return "01 REV 1 HALL";
}

int SPX90_DSPAudioProcessor::getNextAvailableUserSlot() const
{
    int cur = static_cast<int> (*apvts.getRawParameterValue ("PRESET"));
    if (cur >= 30 && cur <= 98)
        return cur;
    for (int i = 0; i < (int) userPresets.size(); ++i)
        if (! userPresets[(size_t) i].isUsed)
            return 30 + i;
    return 30;
}

void SPX90_DSPAudioProcessor::storeCurrentToUserSlot (int slotIndex0Based, const juce::String& newName)
{
    int uIdx = slotIndex0Based - 30;
    if (uIdx < 0 || uIdx >= (int) userPresets.size())
        return;

    int cur = juce::jlimit (0, 98, static_cast<int> (*apvts.getRawParameterValue ("PRESET")));
    int baseIdx = (cur < 30) ? cur : userPresets[(size_t) (cur - 30)].basePresetIndex;

    auto& slot = userPresets[(size_t) uIdx];
    slot.isUsed          = true;
    slot.basePresetIndex = baseIdx;
    if (newName.trim().isNotEmpty()) slot.customName = newName.trim().toUpperCase().substring (0, 14);
    slot.param1          = *apvts.getRawParameterValue ("PARAM_1");
    slot.param2          = *apvts.getRawParameterValue ("PARAM_2");
    slot.balance         = *apvts.getRawParameterValue ("BALANCE");
    slot.vintage12Bit    = (*apvts.getRawParameterValue ("VINTAGE_12BIT") > 0.5f);
    slot.monoSum         = (*apvts.getRawParameterValue ("MONO_SUM") > 0.5f);

    saveUserPresetsToDisk();
}

bool SPX90_DSPAudioProcessor::loadUserSlot (int slotIndex0Based)
{
    int uIdx = slotIndex0Based - 30;
    if (uIdx < 0 || uIdx >= (int) userPresets.size())
        return false;

    const auto& slot = userPresets[(size_t) uIdx];
    if (! slot.isUsed)
        return false;

    if (auto* p1 = apvts.getParameter ("PARAM_1"))       p1->setValueNotifyingHost (slot.param1);
    if (auto* p2 = apvts.getParameter ("PARAM_2"))       p2->setValueNotifyingHost (slot.param2);
    if (auto* b  = apvts.getParameter ("BALANCE"))       b->setValueNotifyingHost (slot.balance);
    if (auto* v  = apvts.getParameter ("VINTAGE_12BIT")) v->setValueNotifyingHost (slot.vintage12Bit ? 1.0f : 0.0f);
    if (auto* m  = apvts.getParameter ("MONO_SUM"))      m->setValueNotifyingHost (slot.monoSum ? 1.0f : 0.0f);
    return true;
}

void SPX90_DSPAudioProcessor::saveUserPresetsToDisk() const
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("SPX90_DSP");
    dir.createDirectory();
    auto file = dir.getChildFile ("UserPresets.xml");

    juce::XmlElement root ("SPX90_USER_PRESETS");
    for (int i = 0; i < (int) userPresets.size(); ++i)
    {
        const auto& s = userPresets[(size_t) i];
        if (! s.isUsed) continue;
        auto* el = root.createNewChildElement ("SLOT");
        el->setAttribute ("index", i);
        el->setAttribute ("base", s.basePresetIndex);
        el->setAttribute ("name", s.customName);
        el->setAttribute ("p1", (double) s.param1);
        el->setAttribute ("p2", (double) s.param2);
        el->setAttribute ("bal", (double) s.balance);
        el->setAttribute ("v12", s.vintage12Bit ? 1 : 0);
        el->setAttribute ("mono", s.monoSum ? 1 : 0);
    }
    root.writeTo (file);
}

void SPX90_DSPAudioProcessor::loadUserPresetsFromDisk()
{
    auto file = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                    .getChildFile ("SPX90_DSP")
                    .getChildFile ("UserPresets.xml");
    if (! file.existsAsFile()) return;

    if (auto xml = juce::XmlDocument::parse (file))
    {
        for (auto* el : xml->getChildIterator())
        {
            int idx = el->getIntAttribute ("index", -1);
            if (idx >= 0 && idx < (int) userPresets.size())
            {
                auto& s = userPresets[(size_t) idx];
                s.isUsed          = true;
                s.basePresetIndex = juce::jlimit (0, 29, el->getIntAttribute ("base", 0));
                s.customName      = el->getStringAttribute ("name", {});
                s.param1          = (float) el->getDoubleAttribute ("p1", 0.5);
                s.param2          = (float) el->getDoubleAttribute ("p2", 0.5);
                s.balance         = (float) el->getDoubleAttribute ("bal", 0.5);
                s.vintage12Bit    = (el->getIntAttribute ("v12", 1) != 0);
                s.monoSum         = (el->getIntAttribute ("mono", 1) != 0);
            }
        }
    }
}

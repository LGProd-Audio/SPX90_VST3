Voici cette fonction seule (48 lignes) à copier-coller pour remplacer uniquement updateKnobLabelsForPreset() dans votre PluginEditor.cpp d'origine :

void SPX90_DSPAudioProcessorEditor::updateKnobLabelsForPreset()
{
    int presetIdx = static_cast<int>(*audioProcessor.apvts.getRawParameterValue("PRESET"));
    const auto& presets = SPX90_DSPAudioProcessor::getPresets();
    PresetCategory cat = presets[juce::jlimit(0, (int)presets.size() - 1, presetIdx)].category;

    switch (cat)
    {
        case PresetCategory::Reverb:
            param1Label.setText("REV TIME", juce::dontSendNotification);
            param2Label.setText("PRE-DLY", juce::dontSendNotification);
            break;
        case PresetCategory::EarlyRef:
        case PresetCategory::GateReverb:
        case PresetCategory::ReverseGate:
            param1Label.setText("ROOM SIZE", juce::dontSendNotification);
            param2Label.setText("PRE-DLY", juce::dontSendNotification);
            break;
        case PresetCategory::Delay:
        case PresetCategory::Freeze:
            param1Label.setText("DLY TIME", juce::dontSendNotification);
            param2Label.setText("FEEDBACK", juce::dontSendNotification);
            break;
        case PresetCategory::ModDelay:
            param1Label.setText("DLY TIME", juce::dontSendNotification);
            param2Label.setText("MOD DEPTH", juce::dontSendNotification);
            break;
        case PresetCategory::Chorus:
        case PresetCategory::StereoFlange:
        case PresetCategory::Tremolo:
        case PresetCategory::Phaser:
        case PresetCategory::Symphonic:
        case PresetCategory::AutoPan:
        case PresetCategory::Vibrato:
            param1Label.setText("MOD FREQ", juce::dontSendNotification);
            param2Label.setText("MOD DEPTH", juce::dontSendNotification);
            break;
        case PresetCategory::PitchChange:
            param1Label.setText("PITCH", juce::dontSendNotification);
            param2Label.setText("PTCH DLY", juce::dontSendNotification);
            break;
        case PresetCategory::NoiseGate:
            param1Label.setText("THRESH", juce::dontSendNotification);
            param2Label.setText("HOLD", juce::dontSendNotification);
            break;
        case PresetCategory::Compressor:
            param1Label.setText("THRESH", juce::dontSendNotification);
            param2Label.setText("RATIO", juce::dontSendNotification);
            break;
        case PresetCategory::ParametricEQ:
            param1Label.setText("FREQ", juce::dontSendNotification);
            param2Label.setText("GAIN", juce::dontSendNotification);
            break;
        case PresetCategory::Distortion:
            param1Label.setText("DRIVE", juce::dontSendNotification);
            param2Label.setText("TONE", juce::dontSendNotification);
            break;
        case PresetCategory::TriggeredPan:
            param1Label.setText("PAN SPD", juce::dontSendNotification);
            param2Label.setText("DEPTH", juce::dontSendNotification);
            break;
        case PresetCategory::FlangeGate:
            param1Label.setText("FLG FRQ", juce::dontSendNotification);
            param2Label.setText("GATE", juce::dontSendNotification);
            break;
    }
}




Voici le Bloc 1/4 de PluginProcessor.cpp (du début du fichier jusqu'à triggerManualEnvelope()). Copiez-le pour remplacer le début de votre fichier PluginProcessor.cpp


#include "PluginProcessor.h"
#include "PluginEditor.h"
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
        { "17 SYMPHONIC",      PresetCategory::Symphonic,    0.180f, 0.720f, 0.55f },
        { "18 PITCH CHANGE A", PresetCategory::PitchChange,  0.504f, 0.080f, 0.50f },
        { "19 PITCH CHANGE B", PresetCategory::PitchChange,  0.496f, 0.120f, 0.50f },
        { "20 PITCH CHANGE C", PresetCategory::PitchChange,  0.508f, 0.040f, 0.50f },
        { "21 FREEZE A",       PresetCategory::Freeze,       0.400f, 0.990f, 0.50f },
        { "22 FREEZE B",       PresetCategory::Freeze,       0.650f, 0.990f, 0.50f },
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


Voici le Bloc 2/4 de PluginProcessor.cpp (formatParameterForLCD jusqu'à isBusesLayoutSupported). Collez-le immédiatement à la suite du Bloc 1/4.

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

    if (paramID == "PARAM_1")
    {
        switch (cat)
        {
            case PresetCategory::Reverb:
            {
                float revSec = 0.3f + value * 98.7f;
                if (revSec < 10.0f)
                    return "REV TIME: " + juce::String(juce::roundToInt(revSec * 1000.0f)) + " ms";
                return "REV TIME: " + juce::String(revSec, 1) + " s";
            }
            case PresetCategory::EarlyRef:
            case PresetCategory::GateReverb:
            case PresetCategory::ReverseGate:
            {
                float roomSize = 0.1f + value * 19.9f;
                int gateMs = juce::roundToInt(20.0f + value * 480.0f);
                return "SIZE:" + juce::String(roomSize, 1) + " (" + juce::String(gateMs) + "ms)";
            }
            case PresetCategory::Delay:
            case PresetCategory::Freeze:
                return "DLY TIME: " + juce::String(0.1f + value * 999.9f, 1) + " ms";
            case PresetCategory::ModDelay:
                return "DLY TIME: " + juce::String(10.0f + value * 490.0f, 1) + " ms";
            case PresetCategory::Symphonic:
                return "MOD FREQ: " + juce::String(0.10f + value * 3.90f, 2) + " Hz";
            case PresetCategory::Chorus:
            case PresetCategory::StereoFlange:
            case PresetCategory::Tremolo:
            case PresetCategory::Phaser:
            case PresetCategory::AutoPan:
            case PresetCategory::Vibrato:
                return "MOD FREQ: " + juce::String(0.10f + value * 9.90f, 2) + " Hz";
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
                if (freqHz < 1000.0f) return "FREQ: " + juce::String(juce::roundToInt(freqHz)) + " Hz";
                return "FREQ: " + juce::String(freqHz / 1000.0f, 2) + " kHz";
            }
            case PresetCategory::Distortion:
                return "DRIVE: " + juce::String(juce::roundToInt(value * 100.0f)) + "%";
            case PresetCategory::TriggeredPan:
                return "PAN SPD: " + juce::String(juce::roundToInt(20.0f + (1.0f - value) * 980.0f)) + " ms";
            case PresetCategory::FlangeGate:
                return "FLG FRQ: " + juce::String(0.10f + value * 7.90f, 2) + " Hz";
        }
    }

    if (paramID == "PARAM_2")
    {
        switch (cat)
        {
            case PresetCategory::Reverb:
                return "PRE-DLY: " + juce::String(0.1f + value * 99.9f, 1) + " ms";
            case PresetCategory::EarlyRef:
            case PresetCategory::GateReverb:
            case PresetCategory::ReverseGate:
                return "PRE-DLY: " + juce::String(0.1f + value * 299.9f, 1) + " ms";
            case PresetCategory::Delay:
                return "FEEDBACK: " + juce::String(juce::roundToInt(value * 95.0f)) + "%";
            case PresetCategory::Freeze:
                return isFrozen ? "STATUS: FROZEN (HOLD)" : "STATUS: ARMED (TRIG)";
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
    else
        return formatParameterForLCD("BALANCE", *apvts.getRawParameterValue("BALANCE"));
}

const juce::String SPX90_DSPAudioProcessor::getName() const { return JucePlugin_Name; }
bool SPX90_DSPAudioProcessor::acceptsMidi() const { return false; }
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

void SPX90_DSPAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    reverb.setSampleRate (sampleRate);

    int maxDelaySamples = static_cast<int>(sampleRate * 3.0) + samplesPerBlock;
    delayBuffer.setSize (2, maxDelaySamples);
    delayBuffer.clear();
    delayWritePosition = 0;

    lfoPhase = 0.0f;
    apStateL.fill(0.0f);
    apStateR.fill(0.0f);
    phaserFeedbackL = 0.0f;
    phaserFeedbackR = 0.0f;
    isFrozen = false;
    freezeWriteCounter = 0;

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

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}
#endif



oici le Bloc 3/5 complet et intact de PluginProcessor.cpp (début de processBlock jusqu'à la fin des Presets 09-10 Delay).
Pour éviter toute coupure d'affichage, je divise la fin en petits blocs courts (Presets 01–10, puis 11–17, puis 18–30).

Bloc 3/5 : processBlock (En-tête + Presets 01 à 10)


void SPX90_DSPAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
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
    const int presetIdx   = static_cast<int>(*apvts.getRawParameterValue ("PRESET"));

    const float inGainLinear  = juce::Decibels::decibelsToGain (inGainDb);
    const float outGainLinear = juce::Decibels::decibelsToGain (outGainDb);
    const int numSamples = buffer.getNumSamples();

    buffer.applyGain (inGainLinear);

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

    juce::AudioBuffer<float> dryBuffer;
    dryBuffer.makeCopyOf (buffer);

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

    if (cat == PresetCategory::Reverb)
    {
        float revSec = 0.3f + p1 * 98.7f;
        float normRoom = juce::jlimit(0.15f, 0.99f, std::log10(revSec + 0.7f) * 0.48f);
        int preDelaySamples = static_cast<int>(((0.1f + p2 * 99.9f) / 1000.0) * currentSampleRate);

        float damping = 0.42f, width = 1.0f;
        if (safeIdx == 0)      { damping = 0.48f; width = 1.00f; }
        else if (safeIdx == 1) { damping = 0.30f; width = 0.80f; }
        else if (safeIdx == 2) { damping = 0.55f; width = 0.90f; }
        else if (safeIdx == 3) { damping = 0.22f; width = 1.00f; }

        for (int i = 0; i < numSamples; ++i)
        {
            int readPos = (delayWritePosition - preDelaySamples + delayBufLen) % delayBufLen;
            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* chPtr = buffer.getWritePointer(ch);
                float* dlyPtr = delayBuffer.getWritePointer(ch);
                dlyPtr[delayWritePosition] = chPtr[i];
                chPtr[i] = dlyPtr[readPos];
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }

        reverbParams.roomSize = normRoom;
        reverbParams.damping = damping;
        reverbParams.wetLevel = 1.0f;
        reverbParams.dryLevel = 0.0f;
        reverbParams.width = width;
        reverbParams.freezeMode = 0.0f;
        reverb.setParameters (reverbParams);

        if (totalNumOutputChannels >= 2)
            reverb.processStereo (buffer.getWritePointer(0), buffer.getWritePointer(1), numSamples);
        else
            reverb.processMono (buffer.getWritePointer(0), numSamples);
    }
    else if (cat == PresetCategory::EarlyRef)
    {
        float sizeScale = 0.25f + p1 * 1.75f;
        float preDelayMs = 0.1f + p2 * 299.9f;
        static const float tapsL[6]  = { 7.2f, 14.8f, 23.1f, 34.5f, 47.9f, 63.2f };
        static const float tapsR[6]  = { 9.5f, 17.3f, 27.6f, 39.2f, 53.4f, 69.8f };
        static const float gains1[6] = { 0.85f, 0.72f, 0.60f, 0.48f, 0.36f, 0.25f };
        static const float gains2[6] = { 0.35f, 0.50f, 0.68f, 0.82f, 0.70f, 0.55f };
        const float* activeGains = (safeIdx == 4) ? gains1 : gains2;

        for (int i = 0; i < numSamples; ++i)
        {
            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* chPtr = buffer.getWritePointer(ch);
                float* dlyPtr = delayBuffer.getWritePointer(ch);
                dlyPtr[delayWritePosition] = chPtr[i];

                const float* tapTimes = (ch == 0) ? tapsL : tapsR;
                float sum = 0.0f;
                for (int t = 0; t < 6; ++t)
                {
                    float totalMs = preDelayMs + tapTimes[t] * sizeScale;
                    int dlySamples = static_cast<int>((totalMs / 1000.0) * currentSampleRate);
                    int rPos = (delayWritePosition - dlySamples + delayBufLen) % delayBufLen;
                    sum += dlyPtr[rPos] * activeGains[t];
                }
                chPtr[i] = sum * 0.42f;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::GateReverb || cat == PresetCategory::ReverseGate)
    {
        bool isReverse = (cat == PresetCategory::ReverseGate);
        int gateHoldSamples = static_cast<int>(((20.0f + p1 * 480.0f) / 1000.0) * currentSampleRate);
        int preDelaySamples = static_cast<int>(((0.1f + p2 * 299.9f) / 1000.0) * currentSampleRate);
        bool manualTrig = manualTriggerFlag.exchange(false);

        reverbParams.roomSize = isReverse ? 0.88f : 0.78f;
        reverbParams.damping = isReverse ? 0.18f : 0.28f;
        reverbParams.wetLevel = 1.0f;
        reverbParams.dryLevel = 0.0f;
        reverbParams.width = 1.0f;
        reverbParams.freezeMode = 0.0f;
        reverb.setParameters (reverbParams);

        if (totalNumOutputChannels >= 2)
            reverb.processStereo (buffer.getWritePointer(0), buffer.getWritePointer(1), numSamples);
        else
            reverb.processMono (buffer.getWritePointer(0), numSamples);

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
                if (isReverse)
                {
                    float progress = 1.0f - (static_cast<float>(gateHoldCounter) / static_cast<float>(gateTotalSamples));
                    targetEnv = progress * progress;
                }
                else
                    targetEnv = 1.0f;
                gateHoldCounter--;
            }

            float coeff = (targetEnv > gateEnvelope) ? 0.08f : 0.015f;
            gateEnvelope += coeff * (targetEnv - gateEnvelope);

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* wetPtr = buffer.getWritePointer(ch);
                float* dlyPtr = delayBuffer.getWritePointer(ch);
                dlyPtr[delayWritePosition] = wetPtr[i] * gateEnvelope;
                int readPos = (delayWritePosition - preDelaySamples + delayBufLen) % delayBufLen;
                wetPtr[i] = dlyPtr[readPos];
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::Delay)
    {
        bool isStereoEcho = (safeIdx == 9);
        float baseDelayMs = 0.1f + p1 * 999.9f;
        float delaySamplesL = static_cast<float>((baseDelayMs / 1000.0) * currentSampleRate);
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
                delayBuffer.getWritePointer(0)[delayWritePosition] = inL + dlyR * feedback;
                delayBuffer.getWritePointer(1)[delayWritePosition] = inR + dlyL * feedback;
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


Voici le Bloc 4/5 de PluginProcessor.cpp (Presets 11 à 17 : ModDelay, Chorus, StereoFlange, Tremolo, Phaser, Symphonic). Collez-le immédiatement à la suite du Bloc 3/5.

    else if (cat == PresetCategory::ModDelay)
    {
        float baseDelaySamples = static_cast<float>(((10.0f + p1 * 490.0f) / 1000.0) * currentSampleRate);
        float depthSamples = static_cast<float>(((0.5f + p2 * 12.0f) / 1000.0) * currentSampleRate);
        float phaseInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * 0.65) / currentSampleRate);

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
                dlyPtr[delayWritePosition] = chPtr[i] + wet * 0.38f;
                chPtr[i] = wet;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::Chorus)
    {
        bool isChorusB = (safeIdx == 12);
        float modHz = 0.10f + p1 * 7.90f;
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
                dlyPtr[delayWritePosition] = chPtr[i] + wet * (isChorusB ? 0.18f : 0.10f);
                chPtr[i] = wet;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::StereoFlange)
    {
        float flgHz = 0.08f + p1 * 5.92f;
        float minDly = static_cast<float>((0.5 / 1000.0) * currentSampleRate);
        float maxSweep = static_cast<float>(((0.5f + p2 * 5.5f) / 1000.0) * currentSampleRate);
        float phaseInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * flgHz) / currentSampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
            float lfoL = std::sin(lfoPhase);
            lfoPhase += phaseInc;
            if (lfoPhase >= 2.0f * juce::MathConstants<float>::pi) lfoPhase -= 2.0f * juce::MathConstants<float>::pi;

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* chPtr = buffer.getWritePointer(ch);
                float* dlyPtr = delayBuffer.getWritePointer(ch);
                float normMod = ((ch == 0) ? lfoL : -lfoL) * 0.5f + 0.5f;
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
        float tremHz = 0.20f + p1 * 11.80f;
        float phaseInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * tremHz) / currentSampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
            float modL = 0.5f + 0.5f * std::sin(lfoPhase);
            float modR = 0.5f + 0.5f * std::sin(lfoPhase + juce::MathConstants<float>::pi * 0.5f);
            lfoPhase += phaseInc;
            if (lfoPhase >= 2.0f * juce::MathConstants<float>::pi) lfoPhase -= 2.0f * juce::MathConstants<float>::pi;

            buffer.getWritePointer(0)[i] *= (1.0f - p2 * (1.0f - modL));
            if (totalNumOutputChannels > 1) buffer.getWritePointer(1)[i] *= (1.0f - p2 * (1.0f - modR));
        }
    }
    else if (cat == PresetCategory::Phaser)
    {
        float phsHz = 0.10f + p1 * 6.90f;
        float phaseInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * phsHz) / currentSampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
            float lfoL = std::sin(lfoPhase) * 0.5f + 0.5f;
            float lfoR = std::cos(lfoPhase) * 0.5f + 0.5f;
            lfoPhase += phaseInc;
            if (lfoPhase >= 2.0f * juce::MathConstants<float>::pi) lfoPhase -= 2.0f * juce::MathConstants<float>::pi;

            float tanL = std::tan(juce::MathConstants<float>::pi * (220.0f + lfoL * p2 * 2800.0f) / (float)currentSampleRate);
            float coeffL = (tanL - 1.0f) / (tanL + 1.0f);
            float xL = buffer.getSample(0, i) + phaserFeedbackL * 0.55f;
            for (int s = 0; s < 6; ++s) { float y = coeffL * xL + apStateL[s]; apStateL[s] = xL - coeffL * y; xL = y; }
            phaserFeedbackL = xL;
            buffer.getWritePointer(0)[i] = (buffer.getSample(0, i) + xL) * 0.68f;

            if (totalNumOutputChannels > 1)
            {
                float tanR = std::tan(juce::MathConstants<float>::pi * (220.0f + lfoR * p2 * 2800.0f) / (float)currentSampleRate);
                float coeffR = (tanR - 1.0f) / (tanR + 1.0f);
                float xR = buffer.getSample(1, i) + phaserFeedbackR * 0.55f;
                for (int s = 0; s < 6; ++s) { float y = coeffR * xR + apStateR[s]; apStateR[s] = xR - coeffR * y; xR = y; }
                phaserFeedbackR = xR;
                buffer.getWritePointer(1)[i] = (buffer.getSample(1, i) + xR) * 0.68f;
            }
        }
    }
    else if (cat == PresetCategory::Symphonic)
    {
        float modHz = 0.10f + p1 * 3.90f;
        float depthSamples = static_cast<float>(((0.8f + p2 * 8.5f) / 1000.0) * currentSampleRate);
        const float baseDelaysMs[3] = { 6.5f, 11.2f, 16.8f };
        float baseDelaysSamples[3];
        for (int v = 0; v < 3; ++v) baseDelaysSamples[v] = static_cast<float>((baseDelaysMs[v] / 1000.0) * currentSampleRate);

        float phaseInc = static_cast<float>(modHz / currentSampleRate);
        auto triangleLFO = [](float ph) -> float { ph -= std::floor(ph); return 1.0f - 4.0f * std::abs(ph - 0.5f); };
        if (lfoPhase >= 1.0f) lfoPhase -= std::floor(lfoPhase);

        for (int i = 0; i < numSamples; ++i)
        {
            lfoPhase += phaseInc;
            if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
            float tri[3] = { triangleLFO(lfoPhase), triangleLFO(lfoPhase + 0.3333333f), triangleLFO(lfoPhase + 0.6666667f) };

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* chPtr = buffer.getWritePointer(ch);
                float* dlyPtr = delayBuffer.getWritePointer(ch);
                float sign = (ch == 0) ? 1.0f : -1.0f;
                float v0 = readHermite(dlyPtr, static_cast<float>(delayWritePosition) - (baseDelaysSamples[0] + (tri[0] * sign * 0.5f + 0.5f) * depthSamples));
                float v1 = readHermite(dlyPtr, static_cast<float>(delayWritePosition) - (baseDelaysSamples[1] + (tri[1] * sign * 0.5f + 0.5f) * depthSamples));
                float v2 = readHermite(dlyPtr, static_cast<float>(delayWritePosition) - (baseDelaysSamples[2] + (tri[2] * sign * 0.5f + 0.5f) * depthSamples));
                float wetSample = v0 * 0.36f + v1 * 0.42f + v2 * 0.36f;
                dlyPtr[delayWritePosition] = chPtr[i] + wetSample * 0.12f;
                chPtr[i] = wetSample;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }

Voici les deux dernières parties courtes et 100 % intactes (Bloc 5A et Bloc 5B) pour terminer PluginProcessor.cpp sans aucune altération de syntaxe.
Supprimez ce que vous aviez collé du Bloc 5 précédent, puis collez le Bloc 5A à la suite du Bloc 4.

    else if (cat == PresetCategory::PitchChange)
    {
        float semitones = (p1 - 0.5f) * 24.0f;
        float pitchRatio = std::pow(2.0f, semitones / 12.0f);
        float windowSize = static_cast<float>(0.042 * currentSampleRate);
        float phaseInc = (1.0f - pitchRatio) / windowSize;
        float baseDelay = static_cast<float>(((0.1f + p2 * 49.9f) / 1000.0) * currentSampleRate);
        float stereoOffsetSamples = static_cast<float>(0.0045 * currentSampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
            pitchPhase += phaseInc;
            while (pitchPhase >= 1.0f) pitchPhase -= 1.0f;
            while (pitchPhase < 0.0f)  pitchPhase += 1.0f;
            float phase2 = pitchPhase + 0.5f;
            if (phase2 >= 1.0f) phase2 -= 1.0f;

            float win1 = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * pitchPhase));
            float win2 = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * phase2));
            float dly1 = baseDelay + pitchPhase * windowSize;
            float dly2 = baseDelay + phase2 * windowSize;

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* chPtr = buffer.getWritePointer(ch);
                float* dlyPtr = delayBuffer.getWritePointer(ch);
                float chOffset = (ch == 1) ? stereoOffsetSamples : 0.0f;
                dlyPtr[delayWritePosition] = chPtr[i];
                chPtr[i] = readHermite(dlyPtr, static_cast<float>(delayWritePosition) - (dly1 + chOffset)) * win1
                         + readHermite(dlyPtr, static_cast<float>(delayWritePosition) - (dly2 + chOffset)) * win2;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::Freeze)
    {
        float loopMs = 40.0f + p1 * 960.0f;
        int loopSamples = juce::jlimit(64, delayBufLen - 1, static_cast<int>((loopMs / 1000.0) * currentSampleRate));
        if (manualTriggerFlag.exchange(false))
        {
            isFrozen = !isFrozen;
            if (isFrozen) freezeWriteCounter = loopSamples;
        }

        for (int i = 0; i < numSamples; ++i)
        {
            float inL = std::abs(buffer.getSample(0, i));
            float inR = totalNumOutputChannels > 1 ? std::abs(buffer.getSample(1, i)) : inL;
            if (!isFrozen && juce::jmax(inL, inR) > 0.25f) { isFrozen = true; freezeWriteCounter = loopSamples; }

            int readPos = (delayWritePosition - loopSamples + delayBufLen) % delayBufLen;
            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* chPtr = buffer.getWritePointer(ch);
                float* dlyPtr = delayBuffer.getWritePointer(ch);
                float loopedSample = dlyPtr[readPos];
                if (isFrozen && freezeWriteCounter <= 0) { dlyPtr[delayWritePosition] = loopedSample; chPtr[i] = loopedSample; }
                else { dlyPtr[delayWritePosition] = chPtr[i]; chPtr[i] = loopedSample; }
            }
            if (freezeWriteCounter > 0) freezeWriteCounter--;
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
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

Voici le Bloc 5B/5 (Presets 27 à 30 + fin du fichier PluginProcessor.cpp). Collez-le immédiatement à la suite du Bloc 5A, puis sauvegardez PluginProcessor.cpp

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

    for (int ch = 0; ch < totalNumOutputChannels; ++ch)
    {
        float* wet = buffer.getWritePointer (ch);
        const float* dry = dryBuffer.getReadPointer (ch);

        for (int i = 0; i < numSamples; ++i)
        {
            float filteredWet = (ch == 0) ? lowPassL.processSample(wet[i]) : lowPassR.processSample(wet[i]);
            filteredWet = std::round(filteredWet * 4096.0f) / 4096.0f;
            wet[i] = dry[i] * (1.0f - balance) + filteredWet * balance;
        }
    }

    buffer.applyGain (outGainLinear);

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
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void SPX90_DSPAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SPX90_DSPAudioProcessor();
}


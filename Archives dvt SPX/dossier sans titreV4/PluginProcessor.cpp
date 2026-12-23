#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

const std::vector<SPX90Preset>& SPX90_DSPAudioProcessor::getPresets()
{
    static const std::vector<SPX90Preset> presets = {
        { "01 REV 1 HALL",     PresetCategory::Reverb,      0.023f, 0.599f, 0.35f },
        { "02 REV 2 ROOM",     PresetCategory::Reverb,      0.012f, 0.399f, 0.30f },
        { "03 REV 3 VOCAL",    PresetCategory::Reverb,      0.021f, 0.899f, 0.35f },
        { "04 REV 4 PLATE",    PresetCategory::Reverb,      0.027f, 0.499f, 0.40f },
        { "05 EARLY REF 1",    PresetCategory::EarlyRef,    0.160f, 0.049f, 0.45f },
        { "06 EARLY REF 2",    PresetCategory::EarlyRef,    0.220f, 0.075f, 0.45f },
        { "07 GATE REVERB",    PresetCategory::GateReverb,  0.095f, 0.049f, 0.50f },
        { "08 REVERSE GATE",   PresetCategory::ReverseGate, 0.160f, 0.072f, 0.50f },
        { "09 DELAY L,R",      PresetCategory::Delay,       0.350f, 0.400f, 0.40f },
        { "10 STEREO ECHO",    PresetCategory::Delay,       0.500f, 0.550f, 0.45f },
        { "11 MOD. DELAY",     PresetCategory::Modulation,  0.150f, 0.600f, 0.45f },
        { "12 CHORUS A",       PresetCategory::Modulation,  0.115f, 0.500f, 0.50f },
        { "13 CHORUS B",       PresetCategory::Modulation,  0.180f, 0.650f, 0.50f },
        { "14 STEREO FLANGE",  PresetCategory::Modulation,  0.070f, 0.700f, 0.50f },
        { "15 TREMOLO",        PresetCategory::Modulation,  0.420f, 0.850f, 0.50f },
        { "16 PHASER",         PresetCategory::Modulation,  0.090f, 0.750f, 0.50f },
        { "17 SYMPHONIC",      PresetCategory::Symphonic,   0.180f, 0.720f, 0.55f },
        { "18 PITCH CHANGE A", PresetCategory::PitchChange, 0.504f, 0.020f, 0.50f },
        { "19 PITCH CHANGE B", PresetCategory::PitchChange, 0.496f, 0.040f, 0.50f },
        { "20 PITCH CHANGE C", PresetCategory::PitchChange, 0.508f, 0.008f, 0.50f },
        { "21 FREEZE A",       PresetCategory::Delay,       0.400f, 0.990f, 0.50f },
        { "22 FREEZE B",       PresetCategory::Delay,       0.650f, 0.990f, 0.50f },
        { "23 PAN",            PresetCategory::Modulation,  0.200f, 0.900f, 0.50f },
        { "24 VIBRATO",        PresetCategory::Modulation,  0.550f, 0.450f, 1.00f },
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
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0005f), 0.599f));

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
    {
        return (value > 0.5f) ? "BYPASS: ON (DIRECT)" : "BYPASS: OFF (ACTIVE)";
    }

    if (paramID == "PARAM_1")
    {
        switch (cat)
        {
            case PresetCategory::Reverb:
            {
                float revSec = 0.3f + value * 98.7f;
                if (revSec < 10.0f)
                    return "REV TIME: " + juce::String(juce::roundToInt(revSec * 1000.0f)) + " ms";
                else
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
            {
                float delayMs = 0.1f + value * 999.9f;
                return "DLY TIME: " + juce::String(delayMs, 1) + " ms";
            }
            case PresetCategory::Modulation:
            {
                float modHz = 0.10f + value * 9.90f;
                return "MOD FREQ: " + juce::String(modHz, 2) + " Hz";
            }
            case PresetCategory::Symphonic:
            {
                float modHz = 0.10f + value * 3.90f;
                return "MOD FREQ: " + juce::String(modHz, 2) + " Hz";
            }

            case PresetCategory::PitchChange:
            {
                int cents = juce::roundToInt((value - 0.5f) * 2400.0f);
                return "PITCH: " + juce::String(cents >= 0 ? "+" : "") + juce::String(cents) + " cents";
            }
            case PresetCategory::NoiseGate:
            {
                float threshDb = -60.0f + value * 54.0f;
                return "THRESH: " + juce::String(threshDb, 1) + " dB";
            }
            case PresetCategory::Compressor:
            {
                float threshDb = -40.0f + value * 36.0f;
                return "THRESH: " + juce::String(threshDb, 1) + " dB";
            }
            case PresetCategory::ParametricEQ:
            {
                float freqHz = 80.0f * std::pow(100.0f, value);
                if (freqHz < 1000.0f)
                    return "FREQ: " + juce::String(juce::roundToInt(freqHz)) + " Hz";
                return "FREQ: " + juce::String(freqHz / 1000.0f, 2) + " kHz";
            }
            case PresetCategory::Distortion:
                return "DRIVE: " + juce::String(juce::roundToInt(value * 100.0f)) + "%";
            case PresetCategory::TriggeredPan:
            {
                float speedMs = 20.0f + (1.0f - value) * 980.0f;
                return "PAN SPD: " + juce::String(juce::roundToInt(speedMs)) + " ms";
            }
            case PresetCategory::FlangeGate:
            {
                float flgHz = 0.10f + value * 7.90f;
                return "FLG FRQ: " + juce::String(flgHz, 2) + " Hz";
            }
        }
    }

    if (paramID == "PARAM_2")
    {
        switch (cat)
        {
            case PresetCategory::Reverb:
            {
                float preDelayMs = 0.1f + value * 49.9f;
                return "DELAY: " + juce::String(preDelayMs, 1) + " ms";
            }
            case PresetCategory::EarlyRef:
            case PresetCategory::GateReverb:
            case PresetCategory::ReverseGate:
            {
                float erDelayMs = 0.1f + value * 399.9f;
                return "PRE-DLY: " + juce::String(erDelayMs, 1) + " ms";
            }
            case PresetCategory::Delay:
            {
                int fbPct = juce::roundToInt(value * 99.0f);
                return "FEEDBACK: " + juce::String(fbPct) + "%";
            }
            case PresetCategory::Symphonic:
            case PresetCategory::Modulation:
            {
                int depthPct = juce::roundToInt(value * 100.0f);
                return "MOD DEPTH: " + juce::String(depthPct) + "%";
            }
            case PresetCategory::PitchChange:
            {
                float pitchDlyMs = 0.1f + value * 49.9f;
                return "PTCH DLY: " + juce::String(pitchDlyMs, 1) + " ms";
            }
            case PresetCategory::NoiseGate:
                return "HOLD: " + juce::String(juce::roundToInt(10.0f + value * 990.0f)) + " ms";
            case PresetCategory::Compressor:
            {
                if (value >= 0.95f) return "RATIO: INF:1 (LIM)";
                return "RATIO: " + juce::String(1.5f + value * 18.5f, 1) + ":1";
            }
            case PresetCategory::ParametricEQ:
            {
                float gainDb = (value - 0.5f) * 30.0f;
                return "GAIN: " + juce::String(gainDb >= 0.0f ? "+" : "") + juce::String(gainDb, 1) + " dB";
            }
            case PresetCategory::Distortion:
            {
                float toneHz = 800.0f + value * 7200.0f;
                return "TONE: " + juce::String(toneHz / 1000.0f, 1) + " kHz";
            }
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

    int maxDelaySamples = static_cast<int>(sampleRate * 2.5) + samplesPerBlock;
    delayBuffer.setSize (2, maxDelaySamples);
    delayBuffer.clear();
    delayWritePosition = 0;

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
    PresetCategory cat = presets[juce::jlimit(0, (int)presets.size() - 1, presetIdx)].category;
    int delayBufLen = delayBuffer.getNumSamples();

    if (cat == PresetCategory::Reverb)
    {
        float revSec = 0.3f + p1 * 98.7f;
        float normRoom = juce::jlimit(0.15f, 0.99f, std::log10(revSec + 0.7f) * 0.48f);
        reverbParams.roomSize   = normRoom;
        reverbParams.damping    = 0.42f;
        reverbParams.wetLevel   = 1.0f;
        reverbParams.dryLevel   = 0.0f;
        reverbParams.width      = 1.0f;
        reverbParams.freezeMode = 0.0f;
        reverb.setParameters (reverbParams);

        if (totalNumOutputChannels >= 2)
            reverb.processStereo (buffer.getWritePointer(0), buffer.getWritePointer(1), numSamples);
        else
            reverb.processMono (buffer.getWritePointer(0), numSamples);
    }
    else if (cat == PresetCategory::EarlyRef || cat == PresetCategory::GateReverb)
    {
        int gateHoldSamples = static_cast<int>(((10.0f + p1 * 490.0f) / 1000.0f) * currentSampleRate);
        int preDelaySamples = static_cast<int>(((0.1f + p2 * 399.9f) / 1000.0f) * currentSampleRate);
        bool manualTrig = manualTriggerFlag.exchange(false);

        reverbParams.roomSize   = 0.75f;
        reverbParams.damping    = 0.25f;
        reverbParams.wetLevel   = 1.0f;
        reverbParams.dryLevel   = 0.0f;
        reverbParams.width      = 1.0f;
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
            float peak = juce::jmax(inL, inR);

            if (peak > 0.04f || manualTrig)
            {
                gateHoldCounter = gateHoldSamples;
                manualTrig = false;
            }

            float targetEnv = (gateHoldCounter > 0) ? 1.0f : 0.0f;
            if (gateHoldCounter > 0)
                gateHoldCounter--;

            float coeff = (targetEnv > gateEnvelope) ? 0.05f : 0.005f;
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
        float delayMs = 0.1f + p1 * 999.9f;
        float delaySamples = static_cast<float>((delayMs / 1000.0) * currentSampleRate);
        float feedback = p2 * 0.95f;

        for (int i = 0; i < numSamples; ++i)
        {
            float readPos = static_cast<float>(delayWritePosition) - delaySamples;
            while (readPos < 0.0f) readPos += static_cast<float>(delayBufLen);

            int idx0 = static_cast<int>(readPos) % delayBufLen;
            int idx1 = (idx0 + 1) % delayBufLen;
            float frac = readPos - std::floor(readPos);

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* channelData = buffer.getWritePointer(ch);
                float* delayData = delayBuffer.getWritePointer(ch);

                float delayedSample = delayData[idx0] * (1.0f - frac) + delayData[idx1] * frac;
                float inSample = channelData[i];

                delayData[delayWritePosition] = inSample + delayedSample * feedback;
                channelData[i] = delayedSample;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::Modulation)
    {
        float modHz = 0.10f + p1 * 9.90f;
        float depthSamples = static_cast<float>(((0.5f + p2 * 18.0f) / 1000.0) * currentSampleRate);
        float baseDelaySamples = static_cast<float>((4.0 / 1000.0) * currentSampleRate);
        float phaseInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * modHz) / currentSampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
            float lfoL = std::sin(lfoPhase);
            float lfoR = std::cos(lfoPhase);
            lfoPhase += phaseInc;
            if (lfoPhase >= 2.0f * juce::MathConstants<float>::pi)
                lfoPhase -= 2.0f * juce::MathConstants<float>::pi;

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* channelData = buffer.getWritePointer(ch);
                float* delayData = delayBuffer.getWritePointer(ch);

                float lfoVal = (ch == 0) ? lfoL : lfoR;
                float modDelay = baseDelaySamples + (lfoVal * 0.5f + 0.5f) * depthSamples;
                float readPos = static_cast<float>(delayWritePosition) - modDelay;
                while (readPos < 0.0f) readPos += static_cast<float>(delayBufLen);

                int idx0 = static_cast<int>(readPos) % delayBufLen;
                int idx1 = (idx0 + 1) % delayBufLen;
                float frac = readPos - std::floor(readPos);

                float wetSample = delayData[idx0] * (1.0f - frac) + delayData[idx1] * frac;
                delayData[delayWritePosition] = channelData[i];
                channelData[i] = wetSample;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::Symphonic)
    {
        // Plage authentique SPX90 Symphonic : 0.10 Hz a 4.00 Hz
        float modHz = 0.10f + p1 * 3.90f;
        float depthMs = 0.8f + p2 * 8.5f; // Excursion douce (0.8 ms a 9.3 ms)
        float depthSamples = static_cast<float>((depthMs / 1000.0) * currentSampleRate);

        // 3 lignes a retard de base decalees pour eviter le filtrage en peigne metallique
        const float baseDelaysMs[3] = { 6.5f, 11.2f, 16.8f };
        float baseDelaysSamples[3];
        for (int v = 0; v < 3; ++v)
            baseDelaysSamples[v] = static_cast<float>((baseDelaysMs[v] / 1000.0) * currentSampleRate);

        // Increments de phase normalises [0..1] pour LFO triangulaire
        float phaseInc = static_cast<float>(modHz / currentSampleRate);

        // Helper d'interpolation cubique (Hermite 4 points) pour preserver les aigus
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

        // Helper onde triangulaire bipolaire [-1..1] a partir d'une phase [0..1]
        auto triangleLFO = [](float ph) -> float
        {
            ph -= std::floor(ph);
            return 1.0f - 4.0f * std::abs(ph - 0.5f);
        };

        // Normalisation de phase (lfoPhase servait en radians ailleurs, on le garde entre 0 et 1 ici)
        if (lfoPhase >= 1.0f) lfoPhase -= std::floor(lfoPhase);

        for (int i = 0; i < numSamples; ++i)
        {
            lfoPhase += phaseInc;
            if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;

            // 3 phases decalees de 120 degres (1/3 de cycle)
            float ph[3] = {
                lfoPhase,
                lfoPhase + 0.3333333f,
                lfoPhase + 0.6666667f
            };

            float tri[3] = {
                triangleLFO(ph[0]),
                triangleLFO(ph[1]),
                triangleLFO(ph[2])
            };

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* channelData = buffer.getWritePointer(ch);
                float* delayData = delayBuffer.getWritePointer(ch);

                // Inversion de polarite des LFO sur le canal droit pour un elargissement stereo massif
                float stereoSign = (ch == 0) ? 1.0f : -1.0f;

                // Sommation des 3 voix Symphonic avec legere ponderation panoramique
                float voice0 = readHermite(delayData, static_cast<float>(delayWritePosition) - (baseDelaysSamples[0] + (tri[0] * stereoSign * 0.5f + 0.5f) * depthSamples));
                float voice1 = readHermite(delayData, static_cast<float>(delayWritePosition) - (baseDelaysSamples[1] + (tri[1] * stereoSign * 0.5f + 0.5f) * depthSamples));
                float voice2 = readHermite(delayData, static_cast<float>(delayWritePosition) - (baseDelaysSamples[2] + (tri[2] * stereoSign * 0.5f + 0.5f) * depthSamples));

                // Mix des 3 voix (voix centrale légèrement plus présente)
                float wetSample = (voice0 * 0.36f + voice1 * 0.42f + voice2 * 0.36f);

                // Feedback tres leger (12%) typique de la boucle interne du SPX90
                delayData[delayWritePosition] = channelData[i] + wetSample * 0.12f;
                channelData[i] = wetSample;
            }

            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::PitchChange)
    {
        float semitones = (p1 - 0.5f) * 24.0f;
        float pitchRatio = std::pow(2.0f, semitones / 12.0f);
        float windowSize = static_cast<float>(0.035 * currentSampleRate);
        float phaseInc = (1.0f - pitchRatio) / windowSize;
        float baseDelay = static_cast<float>(((0.1f + p2 * 49.9f) / 1000.0) * currentSampleRate);

        for (int i = 0; i < numSamples; ++i)
        {
            pitchPhase += phaseInc;
            while (pitchPhase >= 1.0f) pitchPhase -= 1.0f;
            while (pitchPhase < 0.0f)  pitchPhase += 1.0f;

            float phase2 = pitchPhase + 0.5f;
            if (phase2 >= 1.0f) phase2 -= 1.0f;

            float win1 = 1.0f - std::abs(2.0f * pitchPhase - 1.0f);
            float win2 = 1.0f - std::abs(2.0f * phase2 - 1.0f);

            float dly1 = baseDelay + pitchPhase * windowSize;
            float dly2 = baseDelay + phase2 * windowSize;

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float* channelData = buffer.getWritePointer(ch);
                float* delayData = delayBuffer.getWritePointer(ch);

                float stereoSign = (ch == 1) ? -1.0f : 1.0f;

                delayData[delayWritePosition] = channelData[i];

                auto readTap = [&](float dly) -> float {
                    float rp = static_cast<float>(delayWritePosition) - dly;
                    while (rp < 0.0f) rp += static_cast<float>(delayBufLen);
                    int i0 = static_cast<int>(rp) % delayBufLen;
                    int i1 = (i0 + 1) % delayBufLen;
                    float fr = rp - std::floor(rp);
                    return delayData[i0] * (1.0f - fr) + delayData[i1] * fr;
                };

                float pitched = (readTap(dly1) * win1 + readTap(dly2) * win2) * stereoSign;
                channelData[i] = pitched;
            }
            delayWritePosition = (delayWritePosition + 1) % delayBufLen;
        }
    }
    else if (cat == PresetCategory::NoiseGate)
    {
        float threshLin = juce::Decibels::decibelsToGain(-60.0f + p1 * 54.0f);
        int holdSamples = static_cast<int>(((10.0f + p2 * 990.0f) / 1000.0f) * currentSampleRate);
        bool manualTrig = manualTriggerFlag.exchange(false);

        for (int i = 0; i < numSamples; ++i)
        {
            float inL = std::abs(buffer.getSample(0, i));
            float inR = totalNumOutputChannels > 1 ? std::abs(buffer.getSample(1, i)) : inL;
            if (juce::jmax(inL, inR) >= threshLin || manualTrig)
            {
                gateHoldCounter = holdSamples;
                manualTrig = false;
            }
            float targetEnv = (gateHoldCounter > 0) ? 1.0f : 0.0f;
            if (gateHoldCounter > 0) gateHoldCounter--;
            gateEnvelope += ((targetEnv > gateEnvelope) ? 0.02f : 0.0015f) * (targetEnv - gateEnvelope);

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
                buffer.getWritePointer(ch)[i] *= gateEnvelope;
        }
    }
    else if (cat == PresetCategory::Compressor)
    {
        float threshDb = -40.0f + p1 * 36.0f;
        float ratio = (p2 >= 0.95f) ? 100.0f : (1.5f + p2 * 18.5f);
        float slope = 1.0f - (1.0f / ratio);
        float makeup = juce::Decibels::decibelsToGain(juce::jmax(0.0f, -threshDb * slope * 0.35f));
        float att = std::exp(-1.0f / (0.005f * (float)currentSampleRate));
        float rel = std::exp(-1.0f / (0.120f * (float)currentSampleRate));

        for (int i = 0; i < numSamples; ++i)
        {
            float inL = std::abs(buffer.getSample(0, i));
            float inR = totalNumOutputChannels > 1 ? std::abs(buffer.getSample(1, i)) : inL;
            float peak = juce::jmax(inL, inR, 1e-6f);
            float coeff = (peak > compEnvelope) ? att : rel;
            compEnvelope = coeff * compEnvelope + (1.0f - coeff) * peak;

            float envDb = juce::Decibels::gainToDecibels(compEnvelope, -80.0f);
            float grDb = (envDb > threshDb) ? (threshDb - envDb) * slope : 0.0f;
            float gain = juce::Decibels::decibelsToGain(grDb) * makeup;

            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
                buffer.getWritePointer(ch)[i] *= gain;
        }
    }
    else if (cat == PresetCategory::ParametricEQ)
    {
        float freqHz = 80.0f * std::pow(100.0f, p1);
        float gainDb = (p2 - 0.5f) * 30.0f;
        if (std::abs(freqHz - lastEqFreq) > 0.5f || std::abs(gainDb - lastEqGainDb) > 0.05f)
        {
            auto eqC = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
                currentSampleRate, freqHz, 1.4f, juce::Decibels::decibelsToGain(gainDb));
            eqFilterL.coefficients = eqC;
            eqFilterR.coefficients = eqC;
            lastEqFreq = freqHz;
            lastEqGainDb = gainDb;
        }
        for (int i = 0; i < numSamples; ++i)
        {
            buffer.getWritePointer(0)[i] = eqFilterL.processSample(buffer.getSample(0, i));
            if (totalNumOutputChannels > 1)
                buffer.getWritePointer(1)[i] = eqFilterR.processSample(buffer.getSample(1, i));
        }
    }
    else if (cat == PresetCategory::Distortion)
    {
        float drive = 1.0f + p1 * p1 * 45.0f;
        float toneHz = 800.0f + p2 * 7200.0f;
        if (std::abs(toneHz - lastDistToneFreq) > 5.0f)
        {
            auto tC = juce::dsp::IIR::Coefficients<float>::makeLowPass(currentSampleRate, toneHz);
            distToneL.coefficients = tC;
            distToneR.coefficients = tC;
            lastDistToneFreq = toneHz;
        }
        float norm = 0.55f / std::tanh(drive * 0.35f + 0.65f);
        for (int i = 0; i < numSamples; ++i)
        {
            for (int ch = 0; ch < totalNumOutputChannels; ++ch)
            {
                float x = buffer.getSample(ch, i) * drive;
                float shaped = ((x >= 0.0f) ? std::tanh(x) : std::tanh(x * 0.82f)) * norm;
                buffer.getWritePointer(ch)[i] = (ch == 0) ? distToneL.processSample(shaped) : distToneR.processSample(shaped);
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
            if ((juce::jmax(inL, inR) > 0.08f && trigPanPhase >= 0.85f) || manualTrig)
            {
                trigPanPhase = 0.0f;
                manualTrig = false;
            }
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
        int holdSamples = static_cast<int>(((20.0f + p2 * 580.0f) / 1000.0f) * currentSampleRate);
        float phaseInc = static_cast<float>((2.0 * juce::MathConstants<double>::pi * flgHz) / currentSampleRate);
        float minDly = static_cast<float>((0.8 / 1000.0) * currentSampleRate);
        float sweep = static_cast<float>((6.5 / 1000.0) * currentSampleRate);
        bool manualTrig = manualTriggerFlag.exchange(false);

        for (int i = 0; i < numSamples; ++i)
        {
            float inL = std::abs(dryBuffer.getSample(0, i));
            float inR = totalNumOutputChannels > 1 ? std::abs(dryBuffer.getSample(1, i)) : inL;
            if (juce::jmax(inL, inR) > 0.04f || manualTrig)
            {
                gateHoldCounter = holdSamples;
                manualTrig = false;
            }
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
                float lfoVal = (ch == 0) ? lfoL : -lfoL;
                float rp = static_cast<float>(delayWritePosition) - (minDly + (lfoVal * 0.5f + 0.5f) * sweep);
                while (rp < 0.0f) rp += static_cast<float>(delayBufLen);

                int i0 = static_cast<int>(rp) % delayBufLen;
                float fr = rp - std::floor(rp);
                float flg = dlyData[i0] * (1.0f - fr) + dlyData[(i0 + 1) % delayBufLen] * fr;
                dlyData[delayWritePosition] = data[i] + flg * 0.58f;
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

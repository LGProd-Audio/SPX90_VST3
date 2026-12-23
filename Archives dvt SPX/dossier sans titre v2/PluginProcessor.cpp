#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

const std::vector<SPX90Preset>& SPX90_DSPAudioProcessor::getPresets()
{
    static const std::vector<SPX90Preset> presets = {
        { "01 REV 1 HALL",    PresetCategory::Reverb,      0.023f, 0.599f, 0.35f }, // ~2.6s, 30.0ms
        { "02 REV 2 ROOM",    PresetCategory::Reverb,      0.012f, 0.399f, 0.30f }, // ~1.5s, 20.0ms
        { "03 REV 3 VOCAL",   PresetCategory::Reverb,      0.021f, 0.899f, 0.35f }, // ~2.4s, 45.0ms
        { "04 REV 4 PLATE",   PresetCategory::Reverb,      0.027f, 0.499f, 0.40f }, // ~3.0s, 25.0ms
        { "05 EARLY REF 1",   PresetCategory::EarlyRef,    0.160f, 0.049f, 0.45f }, // Room 4.0, Pre-Dly 20.0ms
        { "06 GATE REVERB",   PresetCategory::GateReverb,  0.095f, 0.049f, 0.50f }, // Room 2.0, Pre-Dly 20.0ms
        { "07 REVERSE GATE",  PresetCategory::GateReverb,  0.160f, 0.072f, 0.50f }, // Room 3.3, Pre-Dly 29.0ms
        { "08 DELAY L,R",     PresetCategory::Delay,       0.350f, 0.400f, 0.40f }, // 350.0ms, 38% FB
        { "09 STEREO ECHO",   PresetCategory::Delay,       0.500f, 0.550f, 0.45f }, // 500.0ms, 52% FB
        { "10 CHORUS A",      PresetCategory::Modulation,  0.115f, 0.500f, 0.50f }, // 1.25Hz, 50% Depth
        { "11 STEREO FLANGE", PresetCategory::Modulation,  0.070f, 0.700f, 0.50f }, // 0.80Hz, 70% Depth
        { "12 SYMPHONIC",     PresetCategory::Modulation,  0.085f, 0.800f, 0.55f }, // 0.95Hz, 80% Depth
        { "13 PITCH CHANGE C",PresetCategory::PitchChange,  0.508f, 0.008f, 0.50f }  // +8 cents, 0.4ms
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

    // Gain d'entree et de sortie (-24.0 dB a +24.0 dB)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "INPUT_GAIN", "Input Gain",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "OUTPUT_GAIN", "Output Gain",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f));

    // Parametres principaux SPX90 (normalises 0..1, mappes aux plages exactes du manuel Yamaha)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "PARAM_1", "Param 1",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0005f), 0.023f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "PARAM_2", "Param 2",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.0005f), 0.599f));

    // Balance Dry/Wet (0% a 100%)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "BALANCE", "Balance",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f));

    // Bouton BYPASS (true = Direct signal only)
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        "BYPASS", "Bypass", false));

    // Selecteur de preset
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

    // Mapping des plages exactes du manuel original Yamaha SPX90
    if (paramID == "PARAM_1")
    {
        switch (cat)
        {
            case PresetCategory::Reverb:
            {
                // Manuel SPX90 : REV TIME = 0.3s (300 ms) a 99.0s (99000 ms)
                float revSec = 0.3f + value * 98.7f;
                if (revSec < 10.0f)
                    return "REV TIME: " + juce::String(juce::roundToInt(revSec * 1000.0f)) + " ms";
                else
                    return "REV TIME: " + juce::String(revSec, 1) + " s";
            }
            case PresetCategory::EarlyRef:
            case PresetCategory::GateReverb:
            {
                // Manuel SPX90 : ROOM SIZE = 0.1 a 20.0 (equivalent porte 10 ms a 500 ms)
                float roomSize = 0.1f + value * 19.9f;
                int gateMs = juce::roundToInt(10.0f + value * 490.0f);
                return "SIZE:" + juce::String(roomSize, 1) + " (" + juce::String(gateMs) + "ms)";
            }
            case PresetCategory::Delay:
            {
                // Manuel SPX90 : DELAY = 0.1 ms a 1000.0 ms
                float delayMs = 0.1f + value * 999.9f;
                return "DLY TIME: " + juce::String(delayMs, 1) + " ms";
            }
            case PresetCategory::Modulation:
            {
                // Manuel SPX90 : MOD FREQ = 0.10 Hz a 10.00 Hz (ou jusqu'a 20 Hz sur Vibrato)
                float modHz = 0.10f + value * 9.90f;
                return "MOD FREQ: " + juce::String(modHz, 2) + " Hz";
            }
            case PresetCategory::PitchChange:
            {
                // Manuel SPX90 : PITCH = -1200 cents (-12 demis-tons) a +1200 cents (+12 demis-tons)
                int cents = juce::roundToInt((value - 0.5f) * 2400.0f);
                return "PITCH: " + juce::String(cents >= 0 ? "+" : "") + juce::String(cents) + " cents";
            }
        }
    }

    if (paramID == "PARAM_2")
    {
        switch (cat)
        {
            case PresetCategory::Reverb:
            {
                // Manuel SPX90 : INITIAL DELAY = 0.1 ms a 50.0 ms
                float preDelayMs = 0.1f + value * 49.9f;
                return "DELAY: " + juce::String(preDelayMs, 1) + " ms";
            }
            case PresetCategory::EarlyRef:
            case PresetCategory::GateReverb:
            {
                // Manuel SPX90 : DELAY (Early Ref / Gate) = 0.1 ms a 400.0 ms
                float erDelayMs = 0.1f + value * 399.9f;
                return "PRE-DLY: " + juce::String(erDelayMs, 1) + " ms";
            }
            case PresetCategory::Delay:
            {
                // Manuel SPX90 : FEEDBACK GAIN = 0% a 99%
                int fbPct = juce::roundToInt(value * 99.0f);
                return "FEEDBACK: " + juce::String(fbPct) + "%";
            }
            case PresetCategory::Modulation:
            {
                // Manuel SPX90 : MOD DEPTH = 0% a 100%
                int depthPct = juce::roundToInt(value * 100.0f);
                return "MOD DEPTH: " + juce::String(depthPct) + "%";
            }
            case PresetCategory::PitchChange:
            {
                // Manuel SPX90 : PITCH DELAY = 0.1 ms a 50.0 ms
                float pitchDlyMs = 0.1f + value * 49.9f;
                return "PTCH DLY: " + juce::String(pitchDlyMs, 1) + " ms";
            }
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

    // Buffer de delay max 2.5 secondes
    int maxDelaySamples = static_cast<int>(sampleRate * 2.5) + samplesPerBlock;
    delayBuffer.setSize (2, maxDelaySamples);
    delayBuffer.clear();
    delayWritePosition = 0;

    gateEnvelope = 0.0f;
    gateHoldCounter = 0;
    pitchPhase = 0.0f;

    // Filtre passe-bas 12 kHz typique de la bande passante du SPX90 (31.25 kHz Fs)
    auto coeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, 12000.0f);
    lowPassL.coefficients = coeffs;
    lowPassR.coefficients = coeffs;
    lowPassL.reset();
    lowPassR.reset();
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

    // 1. Gain d'entree et mesure des vumetres LED INPUT
    buffer.applyGain (inGainLinear);

    float inPeakL = buffer.getMagnitude (0, 0, numSamples);
    float inPeakR = totalNumInputChannels > 1 ? buffer.getMagnitude (1, 0, numSamples) : inPeakL;
    inputLevelL.store (inPeakL);
    inputLevelR.store (inPeakR);

    // Si BYPASS actif : signal direct uniquement (conforme au manuel SPX90)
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

    // 2. Moteur DSP selon le programme SPX90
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
        // Gate Reverb / Early Reflections avec declenchement auto ou manuel (bouton TRIGGER)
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

            // Seuil de declenchement (-28 dBFS) ou pression sur TRIGGER
            if (peak > 0.04f || manualTrig)
            {
                gateHoldCounter = gateHoldSamples;
                manualTrig = false;
            }

            float targetEnv = (gateHoldCounter > 0) ? 1.0f : 0.0f;
            if (gateHoldCounter > 0)
                gateHoldCounter--;

            // Fermeture abrupte typique du Gate Reverb SPX90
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
    else if (cat == PresetCategory::PitchChange)
    {
        // Pitch Shifter Dual-Tap avec fenetrage triangulaire (typique Pitch Change C)
        float semitones = (p1 - 0.5f) * 24.0f; // -12 a +12 demis-tons
        float pitchRatio = std::pow(2.0f, semitones / 12.0f);
        float windowSize = static_cast<float>(0.035 * currentSampleRate); // 35 ms grain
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

                // Inversion de phase sur le canal droit pour elargissement stereo Pitch Change C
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

    // 3. Filtrage 12 kHz / Quantification 16-bit vintage SPX90 & Mix Balance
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

    // 4. Gain de sortie et mesure du vumetre LED OUTPUT symetrique a droite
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

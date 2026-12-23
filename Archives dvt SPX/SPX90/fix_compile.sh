#!/bin/bash
set -e

cd "$HOME/Desktop/SPX90_VST3"

echo ">>> Diagnostic et correction du code C++ (SPX90Engine.h, PluginProcessor, PluginEditor)..."

# Correction des types de parametres IIR et de la compilation dans SPX90Engine.h
cat << 'EOF' > Source/SPX90Engine.h
#pragma once
#include <JuceHeader.h>
#include <cmath>
#include <vector>
#include <array>
#include <atomic>
#include <algorithm>

enum class SPX90Algo {
    Reverb = 0,
    EarlyRef,
    DelayEcho,
    Modulation,
    Gate,
    PitchChange,
    Freeze,
    AutoPan,
    ParametricEQ
};

struct SPX90Preset {
    int number;
    const char* name;
    SPX90Algo algo;
    int subMode;
    float defaultP1;
    float defaultP2;
    float defaultMix;
    const char* p1Label;
    const char* p2Label;
};

static constexpr std::array<SPX90Preset, 30> kSPX90FactoryPresets = {{
    {  1, "01: REV 1 HALL",       SPX90Algo::Reverb,       0, 0.55f, 0.40f, 0.45f, "REV TIME", "HI DAMP"  },
    {  2, "02: REV 2 ROOM",       SPX90Algo::Reverb,       1, 0.30f, 0.30f, 0.40f, "REV TIME", "HI DAMP"  },
    {  3, "03: REV 3 VOCAL",      SPX90Algo::Reverb,       2, 0.50f, 0.50f, 0.45f, "REV TIME", "HI DAMP"  },
    {  4, "04: REV 4 PLATE",      SPX90Algo::Reverb,       3, 0.42f, 0.15f, 0.45f, "REV TIME", "HI DAMP"  },
    {  5, "05: EARLY REF 1",      SPX90Algo::EarlyRef,     0, 0.45f, 0.30f, 0.50f, "ROOM SIZE","LIVENESS" },
    {  6, "06: EARLY REF 2",      SPX90Algo::EarlyRef,     1, 0.70f, 0.60f, 0.50f, "ROOM SIZE","LIVENESS" },
    {  7, "07: DELAY L,R",        SPX90Algo::DelayEcho,    0, 0.45f, 0.25f, 0.40f, "DLY TIME", "FEEDBACK" },
    {  8, "08: STEREO ECHO",      SPX90Algo::DelayEcho,    1, 0.55f, 0.55f, 0.45f, "ECHO TIME","FEEDBACK" },
    {  9, "09: STEREO FLANGE A",  SPX90Algo::Modulation,   0, 0.25f, 0.70f, 0.50f, "MOD FREQ", "MOD DEPTH"},
    { 10, "10: STEREO FLANGE B",  SPX90Algo::Modulation,   1, 0.65f, 0.85f, 0.50f, "MOD FREQ", "MOD DEPTH"},
    { 11, "11: CHORUS A",         SPX90Algo::Modulation,   2, 0.30f, 0.50f, 0.50f, "MOD FREQ", "MOD DEPTH"},
    { 12, "12: CHORUS B",         SPX90Algo::Modulation,   3, 0.55f, 0.75f, 0.50f, "MOD FREQ", "MOD DEPTH"},
    { 13, "13: STEREO PHASING",   SPX90Algo::Modulation,   4, 0.35f, 0.80f, 0.50f, "MOD FREQ", "MOD DEPTH"},
    { 14, "14: TREMOLO",          SPX90Algo::Modulation,   5, 0.50f, 0.75f, 1.00f, "MOD FREQ", "MOD DEPTH"},
    { 15, "15: SYMPHONIC",        SPX90Algo::Modulation,   6, 0.15f, 0.45f, 0.50f, "MOD FREQ", "MOD DEPTH"},
    { 16, "16: GATE REVERB",      SPX90Algo::Gate,         0, 0.40f, 0.20f, 0.55f, "GATE TIME","PRE DELAY"},
    { 17, "17: REVERSE GATE",     SPX90Algo::Gate,         1, 0.45f, 0.20f, 0.60f, "GATE TIME","PRE DELAY"},
    { 18, "18: ADR NOISE GATE",   SPX90Algo::Gate,         2, 0.20f, 0.40f, 1.00f, "THRESH",   "RELEASE"  },
    { 19, "19: COMPRESSOR",       SPX90Algo::Gate,         3, 0.50f, 0.60f, 1.00f, "THRESH",   "RATIO"    },
    { 20, "20: REVERB & GATE",    SPX90Algo::Gate,         4, 0.50f, 0.35f, 0.50f, "GATE TIME","REV LEVEL"},
    { 21, "21: PITCH CHANGE A",   SPX90Algo::PitchChange,  0, 0.50f, 0.65f, 0.50f, "PITCH",    "FINE CENT"},
    { 22, "22: PITCH CHANGE B",   SPX90Algo::PitchChange,  1, 0.79f, 0.50f, 0.50f, "PITCH",    "FINE CENT"},
    { 23, "23: PITCH CHANGE C",   SPX90Algo::PitchChange,  2, 0.00f, 0.50f, 0.50f, "PITCH",    "FINE CENT"},
    { 24, "24: PITCH CHANGE D",   SPX90Algo::PitchChange,  3, 0.50f, 0.85f, 0.50f, "PITCH",    "STEREO DET"},
    { 25, "25: FREEZE A",         SPX90Algo::Freeze,       0, 0.50f, 0.50f, 0.60f, "LOOP LEN", "HOLD/TRIG"},
    { 26, "26: FREEZE B",         SPX90Algo::Freeze,       1, 0.80f, 0.50f, 0.60f, "LOOP LEN", "HOLD/TRIG"},
    { 27, "27: AUTO PAN",         SPX90Algo::AutoPan,      0, 0.35f, 0.85f, 1.00f, "PAN SPEED","PAN DEPTH"},
    { 28, "28: TRIGGERED PAN",    SPX90Algo::AutoPan,      1, 0.50f, 0.80f, 1.00f, "PAN SPEED","SENSITIV" },
    { 29, "29: DELAY VIBRATO",    SPX90Algo::Modulation,   7, 0.60f, 0.40f, 1.00f, "VIB FREQ", "VIB DEPTH"},
    { 30, "30: PARAMETRIC EQ",    SPX90Algo::ParametricEQ, 0, 0.65f, 0.70f, 1.00f, "MID FREQ", "MID GAIN" }
}};

class SPX90Engine {
public:
    void prepare(double sampleRate, int samplesPerBlock) {
        currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;

        int maxDelaySamples = static_cast<int>(currentSampleRate * 1.5);
        delayBufferL.assign(maxDelaySamples, 0.0f);
        delayBufferR.assign(maxDelaySamples, 0.0f);
        freezeBufferL.assign(maxDelaySamples, 0.0f);
        freezeBufferR.assign(maxDelaySamples, 0.0f);
        writeIndex = 0;
        freezeReadIndex = 0;
        freezeCaptured = false;

        juce::dsp::ProcessSpec spec { currentSampleRate, static_cast<juce::uint32>(samplesPerBlock), 2 };
        reverb.prepare(spec);

        lowPassFilter.prepare(spec);
        lowPassFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        lowPassFilter.setCutoffFrequency(15000.0f);

        highPassFilter.prepare(spec);
        highPassFilter.setType(juce::dsp::StateVariableTPTFilterType::highpass);
        highPassFilter.setCutoffFrequency(30.0f);

        eqFilterL.reset();
        eqFilterR.reset();

        for (size_t t = 0; t < multiTaps.size(); ++t) {
            float progress = static_cast<float>(t + 1) / static_cast<float>(multiTaps.size());
            multiTaps[t].delaySamples = static_cast<int>((0.012f + progress * 0.210f) * currentSampleRate);
            multiTaps[t].gain = progress;
        }

        lfoPhase1 = 0.0f;
        lfoPhase2 = 1.57f;
        pitchPhase = 0.0f;
        pitchPhaseR = 0.0f;
        envFollower = 0.0f;
        panTriggerPhase = 0.0f;
        inputPeakLevel.store(0.0f);
    }

    void setParameters(int presetIdx, float normP1, float normP2, float mix, bool vintage16Bit) {
        int safeIdx = juce::jlimit(0, 29, presetIdx);
        if (safeIdx != currentPresetIdx) {
            freezeCaptured = false;
            panTriggerPhase = 0.0f;
        }
        currentPresetIdx = safeIdx;
        p1 = juce::jlimit(0.0f, 1.0f, normP1);
        p2 = juce::jlimit(0.0f, 1.0f, normP2);
        wetMix = juce::jlimit(0.0f, 1.0f, mix);
        useVintageCrunch = vintage16Bit;

        const auto& preset = kSPX90FactoryPresets[static_cast<size_t>(currentPresetIdx)];

        if (preset.algo == SPX90Algo::Reverb || (preset.algo == SPX90Algo::Gate && preset.subMode == 4)) {
            juce::dsp::Reverb::Parameters revParams;
            float baseSize = (preset.subMode == 1) ? 0.45f : (preset.subMode == 3) ? 0.72f : 0.85f;
            revParams.roomSize = juce::jlimit(0.1f, 0.98f, baseSize * (0.3f + p1 * 0.8f));
            revParams.damping = juce::jlimit(0.0f, 1.0f, p2);
            revParams.wetLevel = 1.0f;
            revParams.dryLevel = 0.0f;
            revParams.width = 0.95f;
            reverb.setParameters(revParams);

            highPassFilter.setCutoffFrequency(preset.subMode == 2 ? 90.0f : 30.0f);
            lowPassFilter.setCutoffFrequency(preset.subMode == 3 ? 15500.0f : 13500.0f);
        } else {
            highPassFilter.setCutoffFrequency(30.0f);
            lowPassFilter.setCutoffFrequency(15000.0f);
        }

        if (preset.algo == SPX90Algo::ParametricEQ) {
            float centerFreq = 200.0f * std::pow(25.0f, p1);
            float gainDb = (p2 - 0.5f) * 24.0f;
            auto coeffs = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
                currentSampleRate, centerFreq, 1.4f, juce::Decibels::decibelsToGain(gainDb));
            eqFilterL.coefficients = coeffs;
            eqFilterR.coefficients = coeffs;
        }
    }

    void processBlock(juce::AudioBuffer<float>& buffer) {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        const int bufferSize = static_cast<int>(delayBufferL.size());

        if (bufferSize <= 0 || numSamples <= 0 || numChannels <= 0)
            return;

        float blockPeak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch) {
            blockPeak = std::max(blockPeak, buffer.getMagnitude(ch, 0, numSamples));
        }
        float prevPeak = inputPeakLevel.load();
        inputPeakLevel.store(blockPeak > prevPeak ? blockPeak : prevPeak * 0.85f);

        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        highPassFilter.process(context);
        lowPassFilter.process(context);

        juce::AudioBuffer<float> dryBuffer;
        dryBuffer.makeCopyOf(buffer);

        float* channelL = buffer.getWritePointer(0);
        float* channelR = numChannels > 1 ? buffer.getWritePointer(1) : nullptr;

        const auto& preset = kSPX90FactoryPresets[static_cast<size_t>(currentPresetIdx)];
        const float srFloat = static_cast<float>(currentSampleRate);

        if (useVintageCrunch) {
            for (int i = 0; i < numSamples; ++i) {
                channelL[i] = apply16BitQuantization(channelL[i]);
                if (channelR) channelR[i] = apply16BitQuantization(channelR[i]);
            }
        }

        if (preset.algo == SPX90Algo::Reverb) {
            reverb.process(context);
        }
        else if (preset.algo == SPX90Algo::ParametricEQ) {
            for (int i = 0; i < numSamples; ++i) {
                channelL[i] = eqFilterL.processSample(channelL[i]);
                if (channelR) channelR[i] = eqFilterR.processSample(channelR[i]);
            }
        }
        else {
            float modFreqHz = 0.1f + p1 * 6.0f;
            if (preset.subMode == 6) modFreqHz = 0.15f + p1 * 2.5f;
            const float phaseInc = (juce::MathConstants<float>::twoPi * modFreqHz) / srFloat;

            float semitones = std::round((p1 * 24.0f) - 12.0f);
            float fineCents = (p2 - 0.5f) * 100.0f;
            if (preset.subMode == 3) {
                semitones = 0.0f;
                fineCents = p2 * 35.0f;
            }
            const float pitchRatioL = std::pow(2.0f, (semitones + fineCents / 100.0f) / 12.0f);
            const float pitchRatioR = (preset.subMode == 3)
                ? std::pow(2.0f, (semitones - fineCents / 100.0f) / 12.0f)
                : pitchRatioL;
            const float pitchWinSamples = 0.045f * srFloat;
            const float pitchIncL = (1.0f - pitchRatioL) / pitchWinSamples;
            const float pitchIncR = (1.0f - pitchRatioR) / pitchWinSamples;

            const float delaySamplesL = (0.020f + p1 * 0.450f) * srFloat;
            const float delaySamplesR = (preset.subMode == 0) ? delaySamplesL * 0.75f : delaySamplesL;
            const float feedback = p2 * 0.85f;

            const float timeScale = 0.35f + p1 * 1.45f;
            const int preDelaySamples = static_cast<int>(p2 * 0.080f * srFloat);

            const int freezeLen = std::max(1024, static_cast<int>((0.08f + p1 * 0.75f) * srFloat));

            for (int i = 0; i < numSamples; ++i) {
                float inL = channelL[i];
                float inR = channelR ? channelR[i] : inL;
                float absIn = std::max(std::abs(inL), std::abs(inR));

                float attack = 0.01f;
                float release = 0.0005f / (0.2f + p2);
                if (absIn > envFollower) envFollower += attack * (absIn - envFollower);
                else                     envFollower += release * (absIn - envFollower);

                delayBufferL[static_cast<size_t>(writeIndex)] = inL;
                delayBufferR[static_cast<size_t>(writeIndex)] = inR;

                float wetL = inL;
                float wetR = inR;

                switch (preset.algo) {
                    case SPX90Algo::EarlyRef: {
                        wetL = 0.0f; wetR = 0.0f;
                        for (size_t t = 0; t < multiTaps.size(); ++t) {
                            int d = static_cast<int>(multiTaps[t].delaySamples * timeScale) + preDelaySamples;
                            int rIdx = (writeIndex - d + bufferSize) % bufferSize;
                            float g = (preset.subMode == 0)
                                ? (1.0f - multiTaps[t].gain * 0.6f) * 0.25f
                                : (0.5f + p2 * 0.5f) * 0.22f;
                            if (t % 2 == 0) wetL += delayBufferL[static_cast<size_t>(rIdx)] * g;
                            else            wetR += delayBufferR[static_cast<size_t>(rIdx)] * g;
                        }
                        break;
                    }
                    case SPX90Algo::DelayEcho: {
                        float dL = readInterpolated(delayBufferL, writeIndex, delaySamplesL, bufferSize);
                        float dR = readInterpolated(delayBufferR, writeIndex, delaySamplesR, bufferSize);
                        delayBufferL[static_cast<size_t>(writeIndex)] = inL + dL * feedback;
                        delayBufferR[static_cast<size_t>(writeIndex)] = inR + dR * feedback;
                        wetL = dL;
                        wetR = dR;
                        break;
                    }
                    case SPX90Algo::Modulation: {
                        float lfoL = std::sin(lfoPhase1);
                        float lfoR = std::sin(lfoPhase2);

                        if (preset.subMode == 0 || preset.subMode == 1) {
                            float dL = (0.001f + (0.5f + 0.5f * lfoL) * p2 * 0.006f) * srFloat;
                            float dR = (0.001f + (0.5f + 0.5f * lfoR) * p2 * 0.006f) * srFloat;
                            wetL = readInterpolated(delayBufferL, writeIndex, dL, bufferSize);
                            wetR = readInterpolated(delayBufferR, writeIndex, dR, bufferSize);
                            delayBufferL[static_cast<size_t>(writeIndex)] = inL + wetL * (preset.subMode == 1 ? 0.65f : 0.35f);
                            delayBufferR[static_cast<size_t>(writeIndex)] = inR + wetR * (preset.subMode == 1 ? 0.65f : 0.35f);
                        }
                        else if (preset.subMode == 2 || preset.subMode == 3) {
                            float dL = (0.010f + (0.5f + 0.5f * lfoL) * p2 * 0.010f) * srFloat;
                            float dR = (0.010f + (0.5f + 0.5f * lfoR) * p2 * 0.010f) * srFloat;
                            wetL = readInterpolated(delayBufferL, writeIndex, dL, bufferSize);
                            wetR = readInterpolated(delayBufferR, writeIndex, dR, bufferSize);
                        }
                        else if (preset.subMode == 4) {
                            float dL = (0.0005f + (0.5f + 0.5f * lfoL) * p2 * 0.003f) * srFloat;
                            float dR = (0.0005f + (0.5f + 0.5f * lfoR) * p2 * 0.003f) * srFloat;
                            wetL = inL - readInterpolated(delayBufferL, writeIndex, dL, bufferSize) * 0.8f;
                            wetR = inR - readInterpolated(delayBufferR, writeIndex, dR, bufferSize) * 0.8f;
                        }
                        else if (preset.subMode == 5) {
                            float ampL = 1.0f - p2 * (0.5f + 0.5f * lfoL);
                            float ampR = 1.0f - p2 * (0.5f + 0.5f * lfoR);
                            wetL = inL * ampL;
                            wetR = inR * ampR;
                        }
                        else if (preset.subMode == 6) {
                            float symL = std::sin(lfoPhase1) * 0.7f + std::sin(lfoPhase1 * 2.13f) * 0.3f;
                            float symR = std::cos(lfoPhase2) * 0.7f + std::sin(lfoPhase2 * 1.87f) * 0.3f;
                            float dL = (0.016f + symL * p2 * 0.006f) * srFloat;
                            float dR = (0.016f + symR * p2 * 0.006f) * srFloat;
                            wetL = readInterpolated(delayBufferL, writeIndex, dL, bufferSize);
                            wetR = readInterpolated(delayBufferR, writeIndex, dR, bufferSize);
                        }
                        else {
                            float dL = (0.005f + (0.5f + 0.5f * lfoL) * p2 * 0.004f) * srFloat;
                            float dR = (0.005f + (0.5f + 0.5f * lfoR) * p2 * 0.004f) * srFloat;
                            wetL = readInterpolated(delayBufferL, writeIndex, dL, bufferSize);
                            wetR = readInterpolated(delayBufferR, writeIndex, dR, bufferSize);
                        }
                        break;
                    }
                    case SPX90Algo::Gate: {
                        if (preset.subMode == 0 || preset.subMode == 1 || preset.subMode == 4) {
                            wetL = 0.0f; wetR = 0.0f;
                            for (size_t t = 0; t < multiTaps.size(); ++t) {
                                int d = static_cast<int>(multiTaps[t].delaySamples * timeScale) + preDelaySamples;
                                int rIdx = (writeIndex - d + bufferSize) % bufferSize;
                                float env = (preset.subMode == 1)
                                    ? std::pow(multiTaps[t].gain, 1.6f) * 0.35f
                                    : 0.25f;
                                if (t % 2 == 0) wetL += delayBufferL[static_cast<size_t>(rIdx)] * env;
                                else            wetR += delayBufferR[static_cast<size_t>(rIdx)] * env;
                            }
                        }
                        else if (preset.subMode == 2) {
                            float thresh = 0.001f + p1 * 0.25f;
                            float gateGain = (envFollower >= thresh) ? 1.0f : 0.0f;
                            wetL = inL * gateGain;
                            wetR = inR * gateGain;
                        }
                        else {
                            float thresh = 0.05f + (1.0f - p1) * 0.6f;
                            float ratio = 1.0f + p2 * 9.0f;
                            float gain = 1.0f;
                            if (envFollower > thresh) {
                                float over = envFollower / thresh;
                                gain = std::pow(over, (1.0f / ratio) - 1.0f);
                            }
                            float makeup = 1.0f + p1 * 0.8f;
                            wetL = inL * gain * makeup;
                            wetR = inR * gain * makeup;
                        }
                        break;
                    }
                    case SPX90Algo::PitchChange: {
                        float ph1 = pitchPhase;
                        float ph2 = ph1 + 0.5f;
                        if (ph2 >= 1.0f) ph2 -= 1.0f;

                        float win1 = 1.0f - std::abs(2.0f * ph1 - 1.0f);
                        float win2 = 1.0f - std::abs(2.0f * ph2 - 1.0f);

                        float d1 = 2.0f + ph1 * pitchWinSamples;
                        float d2 = 2.0f + ph2 * pitchWinSamples;

                        wetL = readInterpolated(delayBufferL, writeIndex, d1, bufferSize) * win1
                             + readInterpolated(delayBufferL, writeIndex, d2, bufferSize) * win2;

                        float phR1 = pitchPhaseR;
                        float phR2 = phR1 + 0.5f;
                        if (phR2 >= 1.0f) phR2 -= 1.0f;
                        float wR1 = 1.0f - std::abs(2.0f * phR1 - 1.0f);
                        float wR2 = 1.0f - std::abs(2.0f * phR2 - 1.0f);

                        wetR = readInterpolated(delayBufferR, writeIndex, 2.0f + phR1 * pitchWinSamples, bufferSize) * wR1
                             + readInterpolated(delayBufferR, writeIndex, 2.0f + phR2 * pitchWinSamples, bufferSize) * wR2;

                        pitchPhase += pitchIncL;
                        while (pitchPhase >= 1.0f) pitchPhase -= 1.0f;
                        while (pitchPhase < 0.0f)  pitchPhase += 1.0f;

                        pitchPhaseR += pitchIncR;
                        while (pitchPhaseR >= 1.0f) pitchPhaseR -= 1.0f;
                        while (pitchPhaseR < 0.0f)  pitchPhaseR += 1.0f;
                        break;
                    }
                    case SPX90Algo::Freeze: {
                        float trigThresh = 0.02f + (1.0f - p2) * 0.3f;
                        if (!freezeCaptured && absIn > trigThresh) {
                            for (int k = 0; k < freezeLen; ++k) {
                                int src = (writeIndex - freezeLen + k + bufferSize) % bufferSize;
                                freezeBufferL[static_cast<size_t>(k)] = delayBufferL[static_cast<size_t>(src)];
                                freezeBufferR[static_cast<size_t>(k)] = delayBufferR[static_cast<size_t>(src)];
                            }
                            freezeCaptured = true;
                            freezeReadIndex = 0;
                        }
                        if (freezeCaptured) {
                            wetL = freezeBufferL[static_cast<size_t>(freezeReadIndex % freezeLen)];
                            wetR = freezeBufferR[static_cast<size_t>(freezeReadIndex % freezeLen)];
                            freezeReadIndex = (freezeReadIndex + 1) % freezeLen;
                        } else {
                            wetL = 0.0f;
                            wetR = 0.0f;
                        }
                        break;
                    }
                    case SPX90Algo::AutoPan: {
                        float panPos = 0.5f;
                        if (preset.subMode == 0) {
                            panPos = 0.5f + 0.5f * std::sin(lfoPhase1) * p2;
                        } else {
                            float trigThresh = 0.05f + (1.0f - p2) * 0.3f;
                            if (absIn > trigThresh && panTriggerPhase <= 0.01f)
                                panTriggerPhase = 1.0f;
                            panPos = 0.5f + 0.5f * std::sin(panTriggerPhase * juce::MathConstants<float>::pi);
                            if (panTriggerPhase > 0.0f)
                                panTriggerPhase = std::max(0.0f, panTriggerPhase - (0.5f + p1 * 3.0f) / srFloat);
                        }
                        float mono = 0.5f * (inL + inR);
                        wetL = mono * std::cos(panPos * juce::MathConstants<float>::halfPi);
                        wetR = mono * std::sin(panPos * juce::MathConstants<float>::halfPi);
                        break;
                    }
                    default:
                        break;
                }

                channelL[i] = wetL;
                if (channelR) channelR[i] = wetR;

                writeIndex = (writeIndex + 1) % bufferSize;
                lfoPhase1 += phaseInc;
                lfoPhase2 += phaseInc * 1.03f;
                if (lfoPhase1 > juce::MathConstants<float>::twoPi) lfoPhase1 -= juce::MathConstants<float>::twoPi;
                if (lfoPhase2 > juce::MathConstants<float>::twoPi) lfoPhase2 -= juce::MathConstants<float>::twoPi;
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
    std::array<Tap, 16> multiTaps;

    double currentSampleRate = 44100.0;
    std::vector<float> delayBufferL, delayBufferR;
    std::vector<float> freezeBufferL, freezeBufferR;
    int writeIndex = 0;
    int freezeReadIndex = 0;
    bool freezeCaptured = false;

    int currentPresetIdx = 14;
    float p1 = 0.15f;
    float p2 = 0.45f;
    float wetMix = 0.50f;
    bool useVintageCrunch = true;

    float lfoPhase1 = 0.0f;
    float lfoPhase2 = 0.0f;
    float pitchPhase = 0.0f;
    float pitchPhaseR = 0.0f;
    float envFollower = 0.0f;
    float panTriggerPhase = 0.0f;

    juce::dsp::Reverb reverb;
    juce::dsp::StateVariableTPTFilter<float> lowPassFilter;
    juce::dsp::StateVariableTPTFilter<float> highPassFilter;
    juce::dsp::IIR::Filter<float> eqFilterL, eqFilterR;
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

        return buffer[static_cast<size_t>(index0)] * (1.0f - frac) + buffer[static_cast<size_t>(index1)] * frac;
    }
};
EOF

echo ">>> Verification de la compilation et affichage de l'erreur exacte si presente..."
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j$(sysctl -n hw.ncpu)

echo ">>> Generation de l'installeur..."
./build_installer.sh

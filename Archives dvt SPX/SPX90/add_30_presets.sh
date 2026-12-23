#!/bin/bash
set -e

cd "$HOME/Desktop/SPX90_VST3"

echo ">>> Mise a jour de Source/SPX90Engine.h avec les moteurs des 30 presets..."
cat << 'EOF' > Source/SPX90Engine.h
#pragma once
#include <JuceHeader.h>
#include <cmath>
#include <vector>
#include <array>
#include <atomic>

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
    int subMode;      // Variante interne de l'algorithme
    float defaultP1;  // 0.0 a 1.0 normalise
    float defaultP2;  // 0.0 a 1.0 normalise
    float defaultMix; // 0.0 a 1.0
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
        currentSampleRate = sampleRate;

        int maxDelaySamples = static_cast<int>(sampleRate * 1.2); // Jusqu'a 1.2s pour Freeze/Delay
        delayBufferL.assign(maxDelaySamples, 0.0f);
        delayBufferR.assign(maxDelaySamples, 0.0f);
        freezeBufferL.assign(maxDelaySamples, 0.0f);
        freezeBufferR.assign(maxDelaySamples, 0.0f);
        writeIndex = 0;
        freezeReadIndex = 0;
        freezeCaptured = false;

        juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32>(samplesPerBlock), 2 };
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
            multiTaps[t].delaySamples = static_cast<int>((0.012f + progress * 0.210f) * sampleRate);
            multiTaps[t].gain = progress;
        }

        lfoPhase1 = 0.0f;
        lfoPhase2 = 1.57f;
        pitchPhase = 0.0f;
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

        const auto& preset = kSPX90FactoryPresets[currentPresetIdx];

        if (preset.algo == SPX90Algo::Reverb || (preset.algo == SPX90Algo::Gate && preset.subMode == 4)) {
            juce::dsp::Reverb::Parameters revParams;
            float baseSize = (preset.subMode == 1) ? 0.45f : (preset.subMode == 3) ? 0.72f : 0.85f;
            revParams.roomSize = juce::jlimit(0.1f, 0.98f, baseSize * (0.3f + p1 * 0.8f));
            revParams.damping = juce::jlimit(0.0f, 1.0f, p2);
            revParams.wetLevel = 1.0f;
            revParams.dryLevel = 0.0f;
            revParams.width = 0.95f;
            reverb.setParameters(revParams);

            // Vocal Reverb coupe un peu plus les graves (80 Hz)
            highPassFilter.setCutoffFrequency(preset.subMode == 2 ? 90.0f : 30.0f);
            // Plate monte plus haut dans l'aigu
            lowPassFilter.setCutoffFrequency(preset.subMode == 3 ? 15500.0f : 13500.0f);
        } else {
            highPassFilter.setCutoffFrequency(30.0f);
            lowPassFilter.setCutoffFrequency(15000.0f);
        }

        if (preset.algo == SPX90Algo::ParametricEQ) {
            float centerFreq = 200.0f * std::pow(25.0f, p1); // 200 Hz a 5000 Hz
            float gainDb = (p2 - 0.5f) * 24.0f;              // -12 dB a +12 dB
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

        const auto& preset = kSPX90FactoryPresets[currentPresetIdx];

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
            // Traitements echantillon par echantillon
            float modFreqHz = 0.1f + p1 * 6.0f;
            if (preset.subMode == 6) modFreqHz = 0.15f + p1 * 2.5f; // Symphonic plus lent
            const float phaseInc = (juce::MathConstants<float>::twoPi * modFreqHz) / static_cast<float>(currentSampleRate);

            // Pitch change : p1 -> -12 a +12 demi-tons, p2 -> -50 a +50 cents
            float semitones = std::round((p1 * 24.0f) - 12.0f);
            float fineCents = (p2 - 0.5f) * 100.0f;
            if (preset.subMode == 3) { // Pitch D : Stereo detune
                semitones = 0.0f;
                fineCents = p2 * 35.0f;
            }
            const float pitchRatioL = std::pow(2.0f, (semitones + fineCents / 100.0f) / 12.0f);
            const float pitchRatioR = (preset.subMode == 3)
                ? std::pow(2.0f, (semitones - fineCents / 100.0f) / 12.0f)
                : pitchRatioL;
            const float pitchWinSamples = 0.045f * static_cast<float>(currentSampleRate);
            const float pitchIncL = (1.0f - pitchRatioL) / pitchWinSamples;
            const float pitchIncR = (1.0f - pitchRatioR) / pitchWinSamples;

            // Delay / Echo
            const float delaySamplesL = (0.020f + p1 * 0.450f) * static_cast<float>(currentSampleRate);
            const float delaySamplesR = (preset.subMode == 0) ? delaySamplesL * 0.75f : delaySamplesL;
            const float feedback = p2 * 0.85f;

            // Gate / Early Ref
            const float timeScale = 0.35f + p1 * 1.45f;
            const int preDelaySamples = static_cast<int>(p2 * 0.080f * currentSampleRate);

            // Freeze loop length
            const int freezeLen = std::max(1024, static_cast<int>((0.08f + p1 * 0.75f) * currentSampleRate));

            for (int i = 0; i < numSamples; ++i) {
                float inL = channelL[i];
                float inR = channelR ? channelR[i] : inL;
                float absIn = std::max(std::abs(inL), std::abs(inR));

                // Suiveur d'enveloppe pour Gate, Compressor, Triggered Pan, Freeze
                float attack = 0.01f;
                float release = 0.0005f / (0.2f + p2);
                if (absIn > envFollower) envFollower += attack * (absIn - envFollower);
                else                     envFollower += release * (absIn - envFollower);

                delayBufferL[writeIndex] = inL;
                delayBufferR[writeIndex] = inR;

                float wetL = inL;
                float wetR = inR;

                switch (preset.algo) {
                    case SPX90Algo::EarlyRef: {
                        wetL = 0.0f; wetR = 0.0f;
                        for (size_t t = 0; t < multiTaps.size(); ++t) {
                            int d = static_cast<int>(multiTaps[t].delaySamples * timeScale) + preDelaySamples;
                            int rIdx = (writeIndex - d + bufferSize) % bufferSize;
                            // ER1 decroit, ER2 reste dense (random/hall)
                            float g = (preset.subMode == 0)
                                ? (1.0f - multiTaps[t].gain * 0.6f) * 0.25f
                                : (0.5f + p2 * 0.5f) * 0.22f;
                            if (t % 2 == 0) wetL += delayBufferL[rIdx] * g;
                            else            wetR += delayBufferR[rIdx] * g;
                        }
                        break;
                    }
                    case SPX90Algo::DelayEcho: {
                        float dL = readInterpolated(delayBufferL, writeIndex, delaySamplesL, bufferSize);
                        float dR = readInterpolated(delayBufferR, writeIndex, delaySamplesR, bufferSize);
                        // Reinjection feedback dans le buffer circulaire
                        delayBufferL[writeIndex] = inL + dL * feedback;
                        delayBufferR[writeIndex] = inR + dR * feedback;
                        wetL = dL;
                        wetR = dR;
                        break;
                    }
                    case SPX90Algo::Modulation: {
                        float lfoL = std::sin(lfoPhase1);
                        float lfoR = std::sin(lfoPhase2);

                        if (preset.subMode == 0 || preset.subMode == 1) {
                            // Stereo Flange A / B (1 ms a 7 ms + feedback)
                            float dL = (0.001f + (0.5f + 0.5f * lfoL) * p2 * 0.006f) * currentSampleRate;
                            float dR = (0.001f + (0.5f + 0.5f * lfoR) * p2 * 0.006f) * currentSampleRate;
                            wetL = readInterpolated(delayBufferL, writeIndex, dL, bufferSize);
                            wetR = readInterpolated(delayBufferR, writeIndex, dR, bufferSize);
                            delayBufferL[writeIndex] = inL + wetL * (preset.subMode == 1 ? 0.65f : 0.35f);
                            delayBufferR[writeIndex] = inR + wetR * (preset.subMode == 1 ? 0.65f : 0.35f);
                        }
                        else if (preset.subMode == 2 || preset.subMode == 3) {
                            // Chorus A / B (8 ms a 22 ms)
                            float dL = (0.010f + (0.5f + 0.5f * lfoL) * p2 * 0.010f) * currentSampleRate;
                            float dR = (0.010f + (0.5f + 0.5f * lfoR) * p2 * 0.010f) * currentSampleRate;
                            wetL = readInterpolated(delayBufferL, writeIndex, dL, bufferSize);
                            wetR = readInterpolated(delayBufferR, writeIndex, dR, bufferSize);
                        }
                        else if (preset.subMode == 4) {
                            // Stereo Phasing (All-pass / Comb court)
                            float dL = (0.0005f + (0.5f + 0.5f * lfoL) * p2 * 0.003f) * currentSampleRate;
                            float dR = (0.0005f + (0.5f + 0.5f * lfoR) * p2 * 0.003f) * currentSampleRate;
                            wetL = inL - readInterpolated(delayBufferL, writeIndex, dL, bufferSize) * 0.8f;
                            wetR = inR - readInterpolated(delayBufferR, writeIndex, dR, bufferSize) * 0.8f;
                        }
                        else if (preset.subMode == 5) {
                            // Tremolo
                            float ampL = 1.0f - p2 * (0.5f + 0.5f * lfoL);
                            float ampR = 1.0f - p2 * (0.5f + 0.5f * lfoR);
                            wetL = inL * ampL;
                            wetR = inR * ampR;
                        }
                        else if (preset.subMode == 6) {
                            // Symphonic (Modulation double harmonique)
                            float symL = std::sin(lfoPhase1) * 0.7f + std::sin(lfoPhase1 * 2.13f) * 0.3f;
                            float symR = std::cos(lfoPhase2) * 0.7f + std::sin(lfoPhase2 * 1.87f) * 0.3f;
                            float dL = (0.016f + symL * p2 * 0.006f) * currentSampleRate;
                            float dR = (0.016f + symR * p2 * 0.006f) * currentSampleRate;
                            wetL = readInterpolated(delayBufferL, writeIndex, dL, bufferSize);
                            wetR = readInterpolated(delayBufferR, writeIndex, dR, bufferSize);
                        }
                        else {
                            // Delay Vibrato (100% wet pitch vibrato)
                            float dL = (0.005f + (0.5f + 0.5f * lfoL) * p2 * 0.004f) * currentSampleRate;
                            float dR = (0.005f + (0.5f + 0.5f * lfoR) * p2 * 0.004f) * currentSampleRate;
                            wetL = readInterpolated(delayBufferL, writeIndex, dL, bufferSize);
                            wetR = readInterpolated(delayBufferR, writeIndex, dR, bufferSize);
                        }
                        break;
                    }
                    case SPX90Algo::Gate: {
                        if (preset.subMode == 0 || preset.subMode == 1 || preset.subMode == 4) {
                            // Gate Reverb (0), Reverse Gate (1), Reverb & Gate (4)
                            wetL = 0.0f; wetR = 0.0f;
                            for (size_t t = 0; t < multiTaps.size(); ++t) {
                                int d = static_cast<int>(multiTaps[t].delaySamples * timeScale) + preDelaySamples;
                                int rIdx = (writeIndex - d + bufferSize) % bufferSize;
                                float env = (preset.subMode == 1)
                                    ? std::pow(multiTaps[t].gain, 1.6f) * 0.35f  // Reverse (croissant)
                                    : 0.25f;                                      // Gate plateau
                                if (t % 2 == 0) wetL += delayBufferL[rIdx] * env;
                                else            wetR += delayBufferR[rIdx] * env;
                            }
                        }
                        else if (preset.subMode == 2) {
                            // ADR Noise Gate
                            float thresh = 0.001f + p1 * 0.25f;
                            float gateGain = (envFollower >= thresh) ? 1.0f : 0.0f;
                            wetL = inL * gateGain;
                            wetR = inR * gateGain;
                        }
                        else {
                            // Compressor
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
                        // Capture automatique des que le signal depasse le seuil p2
                        float trigThresh = 0.02f + (1.0f - p2) * 0.3f;
                        if (!freezeCaptured && absIn > trigThresh) {
                            for (int k = 0; k < freezeLen; ++k) {
                                int src = (writeIndex - freezeLen + k + bufferSize) % bufferSize;
                                freezeBufferL[k] = delayBufferL[src];
                                freezeBufferR[k] = delayBufferR[src];
                            }
                            freezeCaptured = true;
                            freezeReadIndex = 0;
                        }
                        if (freezeCaptured) {
                            wetL = freezeBufferL[freezeReadIndex % freezeLen];
                            wetR = freezeBufferR[freezeReadIndex % freezeLen];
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
                                panTriggerPhase = std::max(0.0f, panTriggerPhase - (0.5f + p1 * 3.0f) / currentSampleRate);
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

    int currentPresetIdx = 14; // Preset 15: Symphonic par defaut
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

        return buffer[index0] * (1.0f - frac) + buffer[index1] * frac;
    }
};
EOF

echo ">>> Mise a jour de Source/PluginProcessor.h et PluginProcessor.cpp..."
cat << 'EOF' > Source/PluginProcessor.h
#pragma once
#include <JuceHeader.h>
#include "SPX90Engine.h"

class SPX90AudioProcessor : public juce::AudioProcessor,
                            private juce::AudioProcessorValueTreeState::Listener {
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
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void applyFactoryPresetDefaults(int presetIndex);

    SPX90Engine spxEngine;
    std::atomic<bool> isLoadingPreset { false };
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SPX90AudioProcessor)
};
EOF

cat << 'EOF' > Source/PluginProcessor.cpp
#include "PluginProcessor.h"
#include "PluginEditor.h"

SPX90AudioProcessor::SPX90AudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    apvts.addParameterListener("PROGRAM", this);
}

SPX90AudioProcessor::~SPX90AudioProcessor()
{
    apvts.removeParameterListener("PROGRAM", this);
}

juce::AudioProcessorValueTreeState::ParameterLayout SPX90AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    juce::StringArray presetNames;
    for (const auto& p : kSPX90FactoryPresets)
        presetNames.add(p.name);

    // Index 14 = Preset 15 ("15: SYMPHONIC") par defaut
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("PROGRAM", 1), "Program", presetNames, 14));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("PARAM_1", 1), "Param 1",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.15f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("PARAM_2", 1), "Param 2",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.45f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("MIX", 1), "Balance",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.50f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("VINTAGE_MODE", 1), "16-Bit Vintage", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("BYPASS", 1), "Bypass", false));

    return { params.begin(), params.end() };
}

void SPX90AudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID == "PROGRAM" && !isLoadingPreset.load()) {
        applyFactoryPresetDefaults(static_cast<int>(newValue));
    }
}

void SPX90AudioProcessor::applyFactoryPresetDefaults(int presetIndex)
{
    int idx = juce::jlimit(0, 29, presetIndex);
    const auto& preset = kSPX90FactoryPresets[idx];

    isLoadingPreset.store(true);
    if (auto* p1 = apvts.getParameter("PARAM_1"))
        p1->setValueNotifyingHost(preset.defaultP1);
    if (auto* p2 = apvts.getParameter("PARAM_2"))
        p2->setValueNotifyingHost(preset.defaultP2);
    if (auto* mix = apvts.getParameter("MIX"))
        mix->setValueNotifyingHost(preset.defaultMix);
    isLoadingPreset.store(false);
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
int SPX90AudioProcessor::getNumPrograms() { return 30; }
int SPX90AudioProcessor::getCurrentProgram() { return static_cast<int>(apvts.getRawParameterValue("PROGRAM")->load()); }
void SPX90AudioProcessor::setCurrentProgram(int index) {
    if (auto* param = apvts.getParameter("PROGRAM"))
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(index)));
}
const juce::String SPX90AudioProcessor::getProgramName(int index) {
    return kSPX90FactoryPresets[juce::jlimit(0, 29, index)].name;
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
    isLoadingPreset.store(true);
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
    isLoadingPreset.store(false);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SPX90AudioProcessor(); }
EOF

echo ">>> Mise a jour de Source/PluginEditor.cpp..."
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

    // Remplissage des 30 presets d'usine Yamaha SPX90
    for (int i = 0; i < 30; ++i) {
        programSelector.addItem(kSPX90FactoryPresets[i].name, i + 1);
    }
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
    int prog = juce::jlimit(0, 29, static_cast<int>(audioProcessor.apvts.getRawParameterValue("PROGRAM")->load()));
    const auto& preset = kSPX90FactoryPresets[prog];
    p1Label.setText(preset.p1Label, juce::dontSendNotification);
    p2Label.setText(preset.p2Label, juce::dontSendNotification);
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
    g.drawText("DIGITAL SOUND PROCESSOR  SPX90  [30 ROM PRESETS]", 145, 19, 360, 20, juce::Justification::left);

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
        g.drawText("SPX90 DSP v1.1 [30 ROM]", lcdScreen.getX() + 10, lcdScreen.getY() + 8, lcdScreen.getWidth() - 20, 20, juce::Justification::left);

        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::bold));
        int sr = static_cast<int>(audioProcessor.getSampleRate());
        g.drawText("HOST SR: " + juce::String(sr) + "Hz -> 31.25k", lcdScreen.getX() + 10, lcdScreen.getY() + 34, lcdScreen.getWidth() - 20, 18, juce::Justification::left);
        g.drawText("ALL 30 ROM PRESETS LOADED", lcdScreen.getX() + 10, lcdScreen.getY() + 54, lcdScreen.getWidth() - 20, 18, juce::Justification::left);
        g.drawText("[CLICK LOGO TO EXIT]", lcdScreen.getX() + 10, lcdScreen.getY() + 76, lcdScreen.getWidth() - 20, 18, juce::Justification::left);
        return;
    }

    int prog = juce::jlimit(0, 29, static_cast<int>(audioProcessor.apvts.getRawParameterValue("PROGRAM")->load()));
    float p1 = audioProcessor.apvts.getRawParameterValue("PARAM_1")->load();
    float p2 = audioProcessor.apvts.getRawParameterValue("PARAM_2")->load();
    int mixPct = static_cast<int>(audioProcessor.apvts.getRawParameterValue("MIX")->load() * 100.0f);
    bool isBypassed = audioProcessor.apvts.getRawParameterValue("BYPASS")->load() > 0.5f;

    const auto& preset = kSPX90FactoryPresets[prog];

    g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 16.0f, juce::Font::bold));
    g.drawText("P" + juce::String(preset.name), lcdScreen.getX() + 10, lcdScreen.getY() + 8, lcdScreen.getWidth() - 20, 24, juce::Justification::left);

    g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::bold));
    juce::String line1 = juce::String(preset.p1Label).substring(0, 4) + ":" + juce::String(static_cast<int>(p1 * 100)) + "%  "
                       + juce::String(preset.p2Label).substring(0, 4) + ":" + juce::String(static_cast<int>(p2 * 100)) + "%";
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

    programSelector.setBounds(76, 188, 185, 26);
    vintageButton.setBounds(272, 189, 160, 24);
}
EOF

echo ">>> Recompilation rapide du plugin..."
./build_installer.sh

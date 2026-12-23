#!/usr/bin/env bash
set -euo pipefail

python3 - <<'PY'
import re

with open("PluginProcessor.cpp", "r", encoding="utf-8") as f:
    code = f.read()

bloc_rev_dly = """    auto triFromRad = [](float rad) -> float
    {
        float norm = rad / juce::MathConstants<float>::twoPi;
        norm -= std::floor(norm);
        return 1.0f - 4.0f * std::abs(norm - 0.5f);
    };

    if (cat == PresetCategory::Reverb)
    {
        float revSec = 0.3f + p1 * 98.7f;
        float normRoom = juce::jlimit(0.15f, 0.99f, std::log10(revSec + 0.7f) * 0.48f);
        int preDelaySamples = static_cast<int>(((0.1f + p2 * 49.9f) / 1000.0) * currentSampleRate);

        float damping = 0.42f, width = 1.0f;
        if (safeIdx == 0)      { damping = 0.48f; width = 1.00f; }
        else if (safeIdx == 1) { damping = 0.32f; width = 0.78f; }
        else if (safeIdx == 2) { damping = 0.56f; width = 0.88f; }
        else if (safeIdx == 3) { damping = 0.20f; width = 1.00f; }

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
    else if (cat == PresetCategory::ModDelay)"""

code = re.sub(r'    if \(cat == PresetCategory::Reverb\).*?    else if \(cat == PresetCategory::ModDelay\)', bloc_rev_dly, code, count=1, flags=re.DOTALL)
with open("PluginProcessor.cpp", "w", encoding="utf-8") as f:
    f.write(code)
print("OK : Etape 2/3 (Reverb, EarlyRef, Gate, Delay) appliquee.")
PY

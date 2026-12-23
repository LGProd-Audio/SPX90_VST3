#!/usr/bin/env bash
set -euo pipefail

python3 - <<'PY'
import re

with open("PluginProcessor.cpp", "r", encoding="utf-8") as f:
    code = f.read()

bloc_pitch = """    else if (cat == PresetCategory::PitchChange)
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
        bool allowAutoTrigger = (safeIdx == 20);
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
            if (allowAutoTrigger && !isFrozen && juce::jmax(inL, inR) > 0.25f) { isFrozen = true; freezeWriteCounter = loopSamples; }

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
    else if (cat == PresetCategory::AutoPan)"""

code = re.sub(r'    else if \(cat == PresetCategory::PitchChange\).*?    else if \(cat == PresetCategory::AutoPan\)', bloc_pitch, code, count=1, flags=re.DOTALL)

with open("PluginProcessor.cpp", "w", encoding="utf-8") as f:
    f.write(code)
print("OK : Etape 3B (PitchChange A/B/C & Freeze A/B) appliquee.")
PY

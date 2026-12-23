#!/usr/bin/env bash
set -euo pipefail

python3 - <<'PY'
import re

with open("PluginProcessor.cpp", "r", encoding="utf-8") as f:
    code = f.read()

bloc_mod = """    else if (cat == PresetCategory::ModDelay)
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
    else if (cat == PresetCategory::Symphonic)"""

code = re.sub(r'    else if \(cat == PresetCategory::ModDelay\).*?    else if \(cat == PresetCategory::Symphonic\)', bloc_mod, code, count=1, flags=re.DOTALL)

with open("PluginProcessor.cpp", "w", encoding="utf-8") as f:
    f.write(code)
print("OK : Etape 3A (ModDelay, Chorus, Flange, Tremolo, Phaser) appliquee.")
PY

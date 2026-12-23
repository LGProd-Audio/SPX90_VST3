#!/usr/bin/env bash
set -euo pipefail

python3 - <<'PY'
import re

with open("PluginProcessor.cpp", "r", encoding="utf-8") as f:
    code = f.read()

new_dsp = """    else if (cat == PresetCategory::Freeze)
    {
        bool isFreezeB = (safeIdx == 21);
        float sampleMs = 40.0f + p1 * 960.0f;
        int maxFreezeLen = freezeBuffer.getNumSamples() - 4;
        int targetLen = juce::jlimit(64, maxFreezeLen, static_cast<int>((sampleMs / 1000.0) * currentSampleRate));
        bool manualTrig = manualTriggerFlag.exchange(false);

        double playSpeed = 1.0;
        if (isFreezeB)
            playSpeed = std::pow(2.0, ((p2 - 0.5f) * 24.0f) / 12.0);

        if (manualTrig)
        {
            if (freezeRecordState == 0)
            {
                freezeBuffer.clear();
                freezeRecordState = 1;
                freezeRecordPos = 0;
                freezeRecordedLength = targetLen;
                freezeIsPlaying = false;
            }
            else if (freezeRecordState == 2 && freezeRecordedLength > 0)
            {
                freezeIsPlaying = true;
                freezePlayPos = 0.0;
            }
        }

        int fadeSamples = juce::jmax(1, static_cast<int>(0.003 * currentSampleRate));

        for (int i = 0; i < numSamples; ++i)
        {
            float inL = buffer.getSample(0, i);
            float inR = totalNumOutputChannels > 1 ? buffer.getSample(1, i) : inL;

            if (!isFreezeB && freezeRecordState == 0 && juce::jmax(std::abs(inL), std::abs(inR)) > 0.08f)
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
                    if (!isFreezeB) { freezeIsPlaying = true; freezePlayPos = 0.0; }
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
                    freezeIsPlaying = false;
            }

            buffer.getWritePointer(0)[i] = outL;
            if (totalNumOutputChannels > 1) buffer.getWritePointer(1)[i] = outR;
        }
    }
    else if (cat == PresetCategory::AutoPan)"""

code, count = re.subn(
    r'    else if \(cat == PresetCategory::Freeze\).*?    else if \(cat == PresetCategory::AutoPan\)',
    new_dsp, code, count=1, flags=re.DOTALL
)
assert count == 1, "Bloc DSP Freeze introuvable"

with open("PluginProcessor.cpp", "w", encoding="utf-8") as f:
    f.write(code)

print("SUCCES : Etape 3/3 (Sampler One-Shot Freeze A & B) terminee !")
PY

#!/usr/bin/env bash
set -euo pipefail

cp PluginEditor.cpp PluginEditor.cpp.bak
cp PluginProcessor.cpp PluginProcessor.cpp.bak

python3 - <<'PY'
import re

# 1. Mise a jour des libelles de boutons dans PluginEditor.cpp
with open("PluginEditor.cpp", "r", encoding="utf-8") as f:
    ed_code = f.read()

old_lbl = """        case PresetCategory::Freeze:
            param1Label.setText("SMP TIME", juce::dontSendNotification);
            param2Label.setText("SMP PITCH", juce::dontSendNotification);
            break;"""

new_lbl = """        case PresetCategory::Freeze:
        {
            param1Label.setText("SMP TIME", juce::dontSendNotification);
            param2Label.setText((presetIdx == 20) ? "TRIG LVL" : "SMP PITCH", juce::dontSendNotification);
            break;
        }"""

assert old_lbl in ed_code, "Bloc label Freeze introuvable dans PluginEditor.cpp"
with open("PluginEditor.cpp", "w", encoding="utf-8") as f:
    f.write(ed_code.replace(old_lbl, new_lbl, 1))

# 2. Mise a jour LCD et DSP Freeze dans PluginProcessor.cpp
with open("PluginProcessor.cpp", "r", encoding="utf-8") as f:
    cpp_code = f.read()

cpp_code = cpp_code.replace(
    '            case PresetCategory::Freeze:\n                return "SMP TIME: " + juce::String(juce::roundToInt(40.0f + value * 960.0f)) + " ms";',
    '            case PresetCategory::Freeze:\n                return "SMP TIME: " + juce::String(juce::roundToInt(10.0f + value * 990.0f)) + " ms";', 1
)

old_p2 = """            case PresetCategory::Freeze:
            {
                if (presetIdx == 21)
                {
                    int semi = juce::roundToInt((value - 0.5f) * 24.0f);
                    return "PITCH: " + juce::String(semi >= 0 ? "+" : "") + juce::String(semi) + " st";
                }
                if (freezeRecordState == 1) return "STATUS: SAMPLING...";
                if (freezeRecordState == 2) return "STATUS: READY (TRIG)";
                return "STATUS: ARMED (WAIT)";
            }"""

new_p2 = """            case PresetCategory::Freeze:
            {
                if (presetIdx == 21)
                {
                    int semi = juce::roundToInt((value - 0.5f) * 24.0f);
                    return "PITCH: " + juce::String(semi >= 0 ? "+" : "") + juce::String(semi) + " st";
                }
                float trigDb = -40.0f + value * 36.0f;
                const char* st = (freezeRecordState == 1) ? "REC" : ((freezeRecordState == 2) ? "RDY" : "ARM");
                return "TRG:" + juce::String(trigDb, 0) + "dB [" + st + "]";
            }"""

assert old_p2 in cpp_code, "Bloc LCD P2 Freeze introuvable"
cpp_code = cpp_code.replace(old_p2, new_p2, 1)

new_dsp = """    else if (cat == PresetCategory::Freeze)
    {
        bool isFreezeB = (safeIdx == 21); // 21 = One-Shot Auto-Trig, 22 = Loop Manuel + Pitch
        float sampleMs = 10.0f + p1 * 990.0f;
        int maxFreezeLen = freezeBuffer.getNumSamples() - 4;
        int targetLen = juce::jlimit(64, maxFreezeLen, static_cast<int>((sampleMs / 1000.0) * currentSampleRate));
        float trigThreshLin = juce::Decibels::decibelsToGain(-40.0f + p2 * 36.0f);
        bool manualTrig = manualTriggerFlag.exchange(false);

        // Rearmement automatique si l'utilisateur change la duree SMP TIME
        if (freezeRecordState == 2 && std::abs(targetLen - freezeRecordedLength) > 32)
        {
            freezeRecordState = 0;
            freezeIsPlaying = false;
        }

        double playSpeed = isFreezeB ? std::pow(2.0, ((p2 - 0.5f) * 24.0f) / 12.0) : 1.0;

        if (manualTrig)
        {
            if (freezeRecordState == 0 || freezeIsPlaying)
            {
                // Si arme ou deja en lecture, TRIGGER lance une nouvelle capture !
                freezeBuffer.clear();
                freezeRecordState = 1;
                freezeRecordPos = 0;
                freezeRecordedLength = targetLen;
                freezeIsPlaying = false;
            }
            else if (freezeRecordState == 2 && freezeRecordedLength > 0)
            {
                // Declenchement de la lecture (One-Shot sur A, Boucle sur B)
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
                        freezePlayPos = 0.0; // Boucle continue sur 22 FREEZE B
                    else
                        freezeIsPlaying = false; // Fin One-Shot sur 21 FREEZE A
                }
            }

            buffer.getWritePointer(0)[i] = outL;
            if (totalNumOutputChannels > 1) buffer.getWritePointer(1)[i] = outR;
        }
    }
    else if (cat == PresetCategory::AutoPan)"""

cpp_code, count = re.subn(
    r'    else if \(cat == PresetCategory::Freeze\).*?    else if \(cat == PresetCategory::AutoPan\)',
    new_dsp, cpp_code, count=1, flags=re.DOTALL
)
assert count == 1, "Bloc DSP Freeze introuvable"

with open("PluginProcessor.cpp", "w", encoding="utf-8") as f:
    f.write(cpp_code)

print("SUCCES : Presets 21 FREEZE A (One-Shot + Seuil) et 22 FREEZE B (Loop + Pitch) calibres !")
PY

#!/usr/bin/env bash
set -euo pipefail

cp PluginProcessor.h PluginProcessor.h.bak
cp PluginEditor.cpp PluginEditor.cpp.bak

python3 - <<'PY'
with open("PluginProcessor.h", "r", encoding="utf-8") as f:
    h_code = f.read()

old_h = """    // Etat Freeze
    bool isFrozen = false;
    int freezeWriteCounter = 0;"""

new_h = """    // Etat Sampler Freeze (One-Shot + Pitch)
    juce::AudioBuffer<float> freezeBuffer;
    int freezeRecordState = 0;
    int freezeRecordPos = 0;
    int freezeRecordedLength = 0;
    bool freezeIsPlaying = false;
    double freezePlayPos = 0.0;"""

assert old_h in h_code, "Bloc Freeze introuvable dans PluginProcessor.h"
with open("PluginProcessor.h", "w", encoding="utf-8") as f:
    f.write(h_code.replace(old_h, new_h, 1))

with open("PluginEditor.cpp", "r", encoding="utf-8") as f:
    ed_code = f.read()

old_trig = """    triggerButton.onClick = [this]()
    {
        audioProcessor.triggerManualEnvelope();
        lcdLine2 = "GATE TRIGGERED!";
        lcdTimeoutCounter = 45;
        repaint();
    };"""

new_trig = """    triggerButton.onClick = [this]()
    {
        audioProcessor.triggerManualEnvelope();
        int presetIdx = static_cast<int>(*audioProcessor.apvts.getRawParameterValue("PRESET"));
        lcdLine2 = (presetIdx == 20 || presetIdx == 21) ? "FREEZE TRIGGERED!" : "GATE TRIGGERED!";
        lcdTimeoutCounter = 45;
        repaint();
    };"""

assert old_trig in ed_code, "triggerButton introuvable dans PluginEditor.cpp"
ed_code = ed_code.replace(old_trig, new_trig, 1)

old_lbl = """        case PresetCategory::Delay:
        case PresetCategory::Freeze:
            param1Label.setText("DLY TIME", juce::dontSendNotification);
            param2Label.setText("FEEDBACK", juce::dontSendNotification);
            break;"""

new_lbl = """        case PresetCategory::Delay:
            param1Label.setText("DLY TIME", juce::dontSendNotification);
            param2Label.setText("FEEDBACK", juce::dontSendNotification);
            break;
        case PresetCategory::Freeze:
            param1Label.setText("SMP TIME", juce::dontSendNotification);
            param2Label.setText("SMP PITCH", juce::dontSendNotification);
            break;"""

assert old_lbl in ed_code, "Label Freeze introuvable dans PluginEditor.cpp"
with open("PluginEditor.cpp", "w", encoding="utf-8") as f:
    f.write(ed_code.replace(old_lbl, new_lbl, 1))

print("OK : Etape 1/3 (PluginProcessor.h & PluginEditor.cpp) appliquee.")
PY

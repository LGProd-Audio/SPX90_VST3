#!/usr/bin/env bash
set -euo pipefail

cp PluginProcessor.cpp PluginProcessor.cpp.bak

python3 - <<'PY'
with open("PluginProcessor.cpp", "r", encoding="utf-8") as f:
    code = f.read()

code = code.replace(
    '{ "21 FREEZE A",       PresetCategory::Freeze,       0.400f, 0.990f, 0.50f },',
    '{ "21 FREEZE A",       PresetCategory::Freeze,       0.375f, 0.500f, 0.50f },', 1
).replace(
    '{ "22 FREEZE B",       PresetCategory::Freeze,       0.650f, 0.990f, 0.50f },',
    '{ "22 FREEZE B",       PresetCategory::Freeze,       0.635f, 0.500f, 0.50f },', 1
)

code = code.replace(
    '            case PresetCategory::Delay:\n            case PresetCategory::Freeze:\n                return "DLY TIME: " + juce::String(0.1f + value * 999.9f, 1) + " ms";',
    '            case PresetCategory::Delay:\n                return "DLY TIME: " + juce::String(0.1f + value * 999.9f, 1) + " ms";\n            case PresetCategory::Freeze:\n                return "SMP TIME: " + juce::String(juce::roundToInt(40.0f + value * 960.0f)) + " ms";', 1
)

old_p2 = """            case PresetCategory::Freeze:
                return isFrozen ? "STATUS: FROZEN (HOLD)" : "STATUS: ARMED (TRIG)";"""

new_p2 = """            case PresetCategory::Freeze:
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

assert old_p2 in code, "LCD P2 Freeze introuvable"
code = code.replace(old_p2, new_p2, 1)

old_prep = """    isFrozen = false;
    freezeWriteCounter = 0;"""

new_prep = """    freezeBuffer.setSize (2, static_cast<int>(sampleRate * 1.2) + samplesPerBlock);
    freezeBuffer.clear();
    freezeRecordState = 0;
    freezeRecordPos = 0;
    freezeRecordedLength = 0;
    freezeIsPlaying = false;
    freezePlayPos = 0.0;"""

assert old_prep in code, "prepareToPlay Freeze introuvable"
code = code.replace(old_prep, new_prep, 1)

old_rst = """        isFrozen = false;
        freezeWriteCounter = 0;"""

new_rst = """        freezeBuffer.clear();
        freezeRecordState = 0;
        freezeRecordPos = 0;
        freezeRecordedLength = 0;
        freezeIsPlaying = false;
        freezePlayPos = 0.0;"""

assert old_rst in code, "Reset Freeze introuvable"
code = code.replace(old_rst, new_rst, 1)

with open("PluginProcessor.cpp", "w", encoding="utf-8") as f:
    f.write(code)

print("OK : Etape 2/3 (Setup & LCD Freeze) appliquee.")
PY

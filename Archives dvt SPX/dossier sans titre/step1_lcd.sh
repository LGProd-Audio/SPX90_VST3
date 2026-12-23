#!/usr/bin/env bash
set -euo pipefail
cp PluginProcessor.cpp PluginProcessor.cpp.bak

python3 - <<'PY'
import re

with open("PluginProcessor.cpp", "r", encoding="utf-8") as f:
    code = f.read()

new_lcd = """    if (paramID == "PARAM_1")
    {
        switch (cat)
        {
            case PresetCategory::Reverb:
            {
                float revSec = 0.3f + value * 98.7f;
                if (revSec < 10.0f) return "REV TIME: " + juce::String(juce::roundToInt(revSec * 1000.0f)) + " ms";
                return "REV TIME: " + juce::String(revSec, 1) + " s";
            }
            case PresetCategory::EarlyRef:
            case PresetCategory::GateReverb:
            case PresetCategory::ReverseGate:
                return "SIZE:" + juce::String(0.1f + value * 19.9f, 1) + " (" + juce::String(juce::roundToInt(20.0f + value * 480.0f)) + "ms)";
            case PresetCategory::Delay:
            case PresetCategory::Freeze:
                return "DLY TIME: " + juce::String(0.1f + value * 999.9f, 1) + " ms";
            case PresetCategory::ModDelay:
                return "DLY TIME: " + juce::String(0.1f + value * 499.9f, 1) + " ms";
            case PresetCategory::Symphonic:
                return "MOD FREQ: " + juce::String(0.10f + value * 3.90f, 2) + " Hz";
            case PresetCategory::Chorus:
            case PresetCategory::StereoFlange:
            case PresetCategory::Tremolo:
            case PresetCategory::Phaser:
            case PresetCategory::AutoPan:
            case PresetCategory::Vibrato:
                return "MOD FREQ: " + juce::String(0.10f + value * 19.90f, 2) + " Hz";
            case PresetCategory::PitchChange:
            {
                int cents = juce::roundToInt((value - 0.5f) * 2400.0f);
                return "PITCH: " + juce::String(cents >= 0 ? "+" : "") + juce::String(cents) + " cents";
            }
            case PresetCategory::NoiseGate:
                return "THRESH: " + juce::String(-60.0f + value * 54.0f, 1) + " dB";
            case PresetCategory::Compressor:
                return "THRESH: " + juce::String(-40.0f + value * 36.0f, 1) + " dB";
            case PresetCategory::ParametricEQ:
            {
                float freqHz = 80.0f * std::pow(100.0f, value);
                return (freqHz < 1000.0f) ? ("FREQ: " + juce::String(juce::roundToInt(freqHz)) + " Hz") : ("FREQ: " + juce::String(freqHz / 1000.0f, 2) + " kHz");
            }
            case PresetCategory::Distortion:
                return "DRIVE: " + juce::String(juce::roundToInt(value * 100.0f)) + "%";
            case PresetCategory::TriggeredPan:
                return "PAN SPD: " + juce::String(juce::roundToInt(20.0f + (1.0f - value) * 980.0f)) + " ms";
            case PresetCategory::FlangeGate:
                return "FLG FRQ: " + juce::String(0.10f + value * 19.90f, 2) + " Hz";
        }
    }

    if (paramID == "PARAM_2")
    {
        switch (cat)
        {
            case PresetCategory::Reverb:
                return "PRE-DLY: " + juce::String(0.1f + value * 49.9f, 1) + " ms";
            case PresetCategory::EarlyRef:
            case PresetCategory::GateReverb:
            case PresetCategory::ReverseGate:
                return "PRE-DLY: " + juce::String(0.1f + value * 399.9f, 1) + " ms";
            case PresetCategory::Delay:
                return "FEEDBACK: " + juce::String(juce::roundToInt(value * 95.0f)) + "%";
            case PresetCategory::Freeze:
                return isFrozen ? "STATUS: FROZEN (HOLD)" : "STATUS: ARMED (TRIG)";
            case PresetCategory::ModDelay:
            case PresetCategory::Chorus:
            case PresetCategory::StereoFlange:
            case PresetCategory::Tremolo:
            case PresetCategory::Phaser:
            case PresetCategory::Symphonic:
            case PresetCategory::AutoPan:
            case PresetCategory::Vibrato:
                return "MOD DEPTH: " + juce::String(juce::roundToInt(value * 100.0f)) + "%";
            case PresetCategory::PitchChange:
                return "PTCH DLY: " + juce::String(0.1f + value * 49.9f, 1) + " ms";
            case PresetCategory::NoiseGate:
                return "HOLD: " + juce::String(juce::roundToInt(10.0f + value * 990.0f)) + " ms";
            case PresetCategory::Compressor:
                return (value >= 0.95f) ? "RATIO: INF:1 (LIM)" : ("RATIO: " + juce::String(1.5f + value * 18.5f, 1) + ":1");
            case PresetCategory::ParametricEQ:
            {
                float gainDb = (value - 0.5f) * 30.0f;
                return "GAIN: " + juce::String(gainDb >= 0.0f ? "+" : "") + juce::String(gainDb, 1) + " dB";
            }
            case PresetCategory::Distortion:
                return "TONE: " + juce::String((800.0f + value * 7200.0f) / 1000.0f, 1) + " kHz";
            case PresetCategory::TriggeredPan:
                return "PAN DEPTH: " + juce::String(juce::roundToInt(value * 100.0f)) + "%";
            case PresetCategory::FlangeGate:
                return "GATE: " + juce::String(juce::roundToInt(20.0f + value * 580.0f)) + " ms";
        }
    }

    return "";
}"""

code = re.sub(r'    if \(paramID == "PARAM_1"\).*?    return "";\n\}', new_lcd, code, count=1, flags=re.DOTALL)
with open("PluginProcessor.cpp", "w", encoding="utf-8") as f:
    f.write(code)
print("OK : Etape 1/3 (LCD) appliquee.")
PY

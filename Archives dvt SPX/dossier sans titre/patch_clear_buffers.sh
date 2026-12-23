#!/usr/bin/env bash
set -euo pipefail

for f in PluginProcessor.h PluginProcessor.cpp; do
    if [[ ! -f "$f" ]]; then
        echo "Erreur : $f introuvable dans $(pwd)."
        exit 1
    fi
    cp "$f" "${f}.bak"
done

python3 - <<'PY'
with open("PluginProcessor.h", "r", encoding="utf-8") as f:
    h_code = f.read()

target_h = "    double currentSampleRate = 44100.0;"
add_h = """    double currentSampleRate = 44100.0;
    int lastPresetIdx = -1;"""

assert target_h in h_code, "Ligne currentSampleRate introuvable dans PluginProcessor.h"
if "lastPresetIdx" not in h_code:
    h_code = h_code.replace(target_h, add_h, 1)

with open("PluginProcessor.h", "w", encoding="utf-8") as f:
    f.write(h_code)

with open("PluginProcessor.cpp", "r", encoding="utf-8") as f:
    cpp_code = f.read()

target_prep = "    lastDistToneFreq = -1.0f;"
add_prep = """    lastDistToneFreq = -1.0f;
    lastPresetIdx = -1;"""

assert target_prep in cpp_code, "Ligne lastDistToneFreq introuvable dans prepareToPlay"
if "lastPresetIdx = -1;" not in cpp_code:
    cpp_code = cpp_code.replace(target_prep, add_prep, 1)

target_proc = "    const int presetIdx   = static_cast<int>(*apvts.getRawParameterValue (\"PRESET\"));"
add_proc = """    const int presetIdx   = static_cast<int>(*apvts.getRawParameterValue ("PRESET"));

    // Nettoyage automatique des tampons DSP lors d'un changement de preset
    if (presetIdx != lastPresetIdx)
    {
        delayBuffer.clear();
        delayWritePosition = 0;
        reverb.reset();
        lfoPhase = 0.0f;
        apStateL.fill(0.0f);
        apStateR.fill(0.0f);
        phaserFeedbackL = 0.0f;
        phaserFeedbackR = 0.0f;
        isFrozen = false;
        freezeWriteCounter = 0;
        gateEnvelope = 0.0f;
        gateHoldCounter = 0;
        compEnvelope = 0.0f;
        trigPanPhase = 1.0f;
        pitchPhase = 0.0f;
        lowPassL.reset();
        lowPassR.reset();
        eqFilterL.reset();
        eqFilterR.reset();
        distToneL.reset();
        distToneR.reset();
        lastPresetIdx = presetIdx;
    }"""

assert target_proc in cpp_code, "Ligne presetIdx introuvable dans processBlock"
if "presetIdx != lastPresetIdx" not in cpp_code:
    cpp_code = cpp_code.replace(target_proc, add_proc, 1)

with open("PluginProcessor.cpp", "w", encoding="utf-8") as f:
    f.write(cpp_code)

print("SUCCES : Nettoyage automatique des tampons DSP ajoute !")
PY

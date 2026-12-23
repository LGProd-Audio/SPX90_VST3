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
import re

# ==============================================================================
# 1. PluginProcessor.h : Ajout de l'etat MIDI pour le Sampler Freeze
# ==============================================================================
with open("PluginProcessor.h", "r", encoding="utf-8") as f:
    h_code = f.read()

old_h = """    bool freezeIsPlaying = false;
    double freezePlayPos = 0.0;"""

new_h = """    bool freezeIsPlaying = false;
    double freezePlayPos = 0.0;
    int freezeMidiNote = 60;
    bool freezeMidiHeld = false;"""

assert old_h in h_code, "Bloc Freeze introuvable dans PluginProcessor.h"
with open("PluginProcessor.h", "w", encoding="utf-8") as f:
    f.write(h_code.replace(old_h, new_h, 1))

# ==============================================================================
# 2. PluginProcessor.cpp : acceptsMidi(), Reset MIDI & Traitement MidiBuffer
# ==============================================================================
with open("PluginProcessor.cpp", "r", encoding="utf-8") as f:
    cpp_code = f.read()

# Activer acceptsMidi()
assert "bool SPX90_DSPAudioProcessor::acceptsMidi() const { return false; }" in cpp_code, "acceptsMidi() introuvable"
cpp_code = cpp_code.replace(
    "bool SPX90_DSPAudioProcessor::acceptsMidi() const { return false; }",
    "bool SPX90_DSPAudioProcessor::acceptsMidi() const { return true; }", 1
)

# Reset lors du changement de preset
old_rst = """        freezeIsPlaying = false;
        freezePlayPos = 0.0;"""

new_rst = """        freezeIsPlaying = false;
        freezePlayPos = 0.0;
        freezeMidiNote = 60;
        freezeMidiHeld = false;"""

assert old_rst in cpp_code, "Bloc reset Freeze introuvable"
cpp_code = cpp_code.replace(old_rst, new_rst, 1)

# Recuperer le MidiBuffer dans processBlock
old_sig = "void SPX90_DSPAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)"
new_sig = "void SPX90_DSPAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)"
assert old_sig in cpp_code, "Signature processBlock introuvable"
cpp_code = cpp_code.replace(old_sig, new_sig, 1)

# Traitement des messages MIDI + moteur Freeze MIDI
new_freeze_midi = """    else if (cat == PresetCategory::Freeze)
    {
        bool isFreezeB = (safeIdx == 21); // 21 = One-Shot, 22 = Loop / Hold + Pitch
        float sampleMs = 10.0f + p1 * 990.0f;
        int maxFreezeLen = freezeBuffer.getNumSamples() - 4;
        int targetLen = juce::jlimit(64, maxFreezeLen, static_cast<int>((sampleMs / 1000.0) * currentSampleRate));
        float trigThreshLin = juce::Decibels::decibelsToGain(-40.0f + p2 * 36.0f);
        bool manualTrig = manualTriggerFlag.exchange(false);

        // Lecture des evenements MIDI entrants (NoteOn / NoteOff)
        bool midiNoteTriggered = false;
        for (const auto metadata : midiMessages)
        {
            const auto msg = metadata.getMessage();
            if (msg.isNoteOn())
            {
                freezeMidiNote = msg.getNoteNumber();
                freezeMidiHeld = true;
                midiNoteTriggered = true;
            }
            else if (msg.isNoteOff() && msg.getNoteNumber() == freezeMidiNote)
            {
                freezeMidiHeld = false;
                if (isFreezeB)
                    freezeIsPlaying = false; // Relachement de la boucle sur Freeze B
            }
        }

        // Rearmement si changement de duree SMP TIME
        if (freezeRecordState == 2 && std::abs(targetLen - freezeRecordedLength) > 32)
        {
            freezeRecordState = 0;
            freezeIsPlaying = false;
        }

        // Calcul de la hauteur : note MIDI (C3 = 60) + decalage SMP PITCH sur Freeze B
        float midiSemitones = static_cast<float>(freezeMidiNote - 60);
        float knobSemitones = isFreezeB ? ((p2 - 0.5f) * 24.0f) : 0.0f;
        double playSpeed = std::pow(2.0, (midiSemitones + knobSemitones) / 12.0);

        if (midiNoteTriggered)
        {
            if (freezeRecordState == 0)
            {
                // Si non encore enregistre, la 1ere note MIDI lance la capture
                freezeBuffer.clear();
                freezeRecordState = 1;
                freezeRecordPos = 0;
                freezeRecordedLength = targetLen;
                freezeIsPlaying = false;
            }
            else if (freezeRecordState == 2 && freezeRecordedLength > 0)
            {
                // Joue immediatement le sample a la hauteur de la note MIDI !
                freezeIsPlaying = true;
                freezePlayPos = 0.0;
            }
        }
        else if (manualTrig)
        {
            if (freezeRecordState == 0 || freezeIsPlaying)
            {
                // Bouton TRIGGER en facade : capture / re-capture un nouvel extrait
                freezeBuffer.clear();
                freezeRecordState = 1;
                freezeRecordPos = 0;
                freezeRecordedLength = targetLen;
                freezeIsPlaying = false;
                freezeMidiNote = 60;
            }
            else if (freezeRecordState == 2 && freezeRecordedLength > 0)
            {
                freezeMidiNote = 60;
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
                        freezePlayPos = 0.0;
                    else
                        freezeIsPlaying = false;
                }
            }

            buffer.getWritePointer(0)[i] = outL;
            if (totalNumOutputChannels > 1) buffer.getWritePointer(1)[i] = outR;
        }
    }
    else if (cat == PresetCategory::AutoPan)"""

cpp_code, count = re.subn(
    r'    else if \(cat == PresetCategory::Freeze\).*?    else if \(cat == PresetCategory::AutoPan\)',
    new_freeze_midi, cpp_code, count=1, flags=re.DOTALL
)
assert count == 1, "Bloc DSP Freeze introuvable"

with open("PluginProcessor.cpp", "w", encoding="utf-8") as f:
    f.write(cpp_code)

print("SUCCES : Declenchement et jeu chromatique MIDI actives pour FREEZE A & B !")
PY

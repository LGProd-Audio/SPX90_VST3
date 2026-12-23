#!/usr/bin/env bash
set -euo pipefail

if [[ ! -f "CMakeLists.txt" ]]; then
    echo "Erreur : CMakeLists.txt introuvable dans $(pwd). Placez-vous dans /Users/imacmaison/Desktop/SPX90_VST3."
    exit 1
fi

cp CMakeLists.txt CMakeLists.txt.bak

python3 - <<'PY'
import re

with open("CMakeLists.txt", "r", encoding="utf-8") as f:
    cmake = f.read()

if re.search(r'\bNEEDS_MIDI_INPUT\s+FALSE\b', cmake):
    cmake = re.sub(r'\bNEEDS_MIDI_INPUT\s+FALSE\b', 'NEEDS_MIDI_INPUT TRUE', cmake)
    print("OK : NEEDS_MIDI_INPUT passe de FALSE a TRUE.")
elif re.search(r'\bNEEDS_MIDI_INPUT\s+TRUE\b', cmake):
    print("OK : NEEDS_MIDI_INPUT est deja defini a TRUE.")
else:
    cmake, count = re.subn(
        r'(juce_add_plugin\s*\([^)]+)',
        r'\1\n    NEEDS_MIDI_INPUT TRUE',
        cmake,
        count=1,
        flags=re.DOTALL
    )
    assert count == 1, "Bloc juce_add_plugin(...) introuvable dans CMakeLists.txt"
    print("OK : Directive NEEDS_MIDI_INPUT TRUE ajoutee dans juce_add_plugin.")

with open("CMakeLists.txt", "w", encoding="utf-8") as f:
    f.write(cmake)
PY

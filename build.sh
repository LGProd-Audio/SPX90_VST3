#!/usr/bin/env bash
set -e

echo "=========================================="
echo "   Compilation du plugin SPX90_DSP (JUCE) "
echo "=========================================="

# Verification de la presence de CMake
if ! command -v cmake &> /dev/null; then
    echo "Erreur : CMake n'est pas installe. Veuillez installer CMake (>= 3.15)."
    exit 1
fi

# Creation de la structure Source/ si les fichiers sont a la racine
if [ -f "PluginProcessor.cpp" ] && [ ! -d "Source" ]; then
    echo "Organisation des fichiers sources dans Source/..."
    mkdir -p Source
    cp PluginProcessor.h PluginProcessor.cpp PluginEditor.h PluginEditor.cpp Source/
fi

# Verification ou clonage automatique de JUCE si absent
if [ ! -d "JUCE" ]; then
    echo "Dossier JUCE introuvable. Clonage de JUCE (branche master)..."
    git clone --depth 1 https://github.com/juce-framework/JUCE.git JUCE
fi

# Configuration et compilation en mode Release
BUILD_DIR="build"
echo "Configuration CMake dans ${BUILD_DIR}/..."
cmake -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release

# Detection du nombre de coeurs CPU (macOS / Linux)
if command -v nproc &> /dev/null; then
    CORES=$(nproc)
elif command -v sysctl &> /dev/null; then
    CORES=$(sysctl -n hw.ncpu)
else
    CORES=4
fi

echo "Compilation sur ${CORES} coeurs..."
cmake --build "${BUILD_DIR}" --config Release -j "${CORES}"

echo "=========================================="
echo " Compilation terminee avec succes !"
echo " Les binaires (VST3 / AU / Standalone) se"
echo " trouvent dans : ${BUILD_DIR}/SPX90_DSP_artefacts/Release/"
echo "=========================================="

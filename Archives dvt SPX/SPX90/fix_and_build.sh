#!/bin/bash
set -e

cd "$HOME/Desktop/SPX90_VST3"
rm -rf build juce.zip

echo ">>> Telechargement de JUCE 8.0.4 depuis GitHub..."
curl -fL "https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.4.zip" -o juce.zip

echo ">>> Mise a jour de CMakeLists.txt..."
cat << 'EOF' > CMakeLists.txt
cmake_minimum_required(VERSION 3.22)
project(SPX90_Clone VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)

include(FetchContent)
FetchContent_Declare(
    JUCE
    URL ${CMAKE_CURRENT_SOURCE_DIR}/juce.zip
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(SPX90_Clone
    COMPANY_NAME "VintageDSP"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Vdsp
    PLUGIN_CODE Spx9
    FORMATS VST3 AU
    PRODUCT_NAME "SPX90 DSP"
)

juce_generate_juce_header(SPX90_Clone)

target_sources(SPX90_Clone PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(SPX90_Clone PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(SPX90_Clone PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
EOF

echo ">>> Lancement de la compilation et creation de l'installeur..."
./build_installer.sh

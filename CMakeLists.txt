cmake_minimum_required(VERSION 3.15)
project(SPX90_DSP VERSION 2.1.1)

set(CMAKE_CXX_STANDARD 17)

add_subdirectory(JUCE)

juce_add_plugin(SPX90_DSP
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "SPX90_DSP requires audio input access to process sound."
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/SPX90_Icon_1024.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Assets/SPX90_Icon_1024.png"
    COMPANY_NAME "VintageDSP"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Vdsp
    PLUGIN_CODE Sx90
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "SPX90_DSP")

target_sources(SPX90_DSP PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h)

target_compile_definitions(SPX90_DSP PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

juce_generate_juce_header(SPX90_DSP)

target_link_libraries(SPX90_DSP PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

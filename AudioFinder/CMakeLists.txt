cmake_minimum_required(VERSION 3.22)
project(AudioFinder VERSION 0.1.0)

# JUCE como submódulo: git submodule add https://github.com/juce-framework/JUCE.git JUCE
add_subdirectory(JUCE)

juce_add_plugin(AudioFinder
    COMPANY_NAME "Personal"
    PLUGIN_MANUFACTURER_CODE Pers
    PLUGIN_CODE Afnd
    FORMATS VST3 Standalone
    PRODUCT_NAME "AudioFinder"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL TRUE)

target_sources(AudioFinder PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/SearchSources.cpp)

target_compile_definitions(AudioFinder PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=1
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(AudioFinder PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_formats
    juce::juce_gui_extra
    PUBLIC juce::juce_recommended_config_flags)

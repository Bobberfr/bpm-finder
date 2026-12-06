cmake_minimum_required(VERSION 3.22)
project(KeyTempoAnalyzer VERSION 1.0.0)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(KeyTempoAnalyzer
    COMPANY_NAME "Wit Audio"
    BUNDLE_ID "com.witaudio.keytempoanalyzer"
    PLUGIN_MANUFACTURER_CODE Wita
    PLUGIN_CODE KtAn
    FORMATS VST3 Standalone
    PRODUCT_NAME "KeyTempo Analyzer"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(KeyTempoAnalyzer PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h)

target_compile_features(KeyTempoAnalyzer PRIVATE cxx_std_17)
target_compile_definitions(KeyTempoAnalyzer PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(KeyTempoAnalyzer PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)

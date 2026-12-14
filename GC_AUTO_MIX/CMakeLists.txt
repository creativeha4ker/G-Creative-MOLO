cmake_minimum_required(VERSION 3.22)
project(GCreativeAutoMix VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(GCreativeAutoMix
    COMPANY_NAME "G-Creative"
    BUNDLE_ID "com.gcreative.automix"
    PLUGIN_MANUFACTURER_CODE GCre
    PLUGIN_CODE GAm1
    FORMATS VST3 Standalone
    PRODUCT_NAME "G-CREATIVE AUTO MIX"
    DESCRIPTION "Automatic vocal mixing processor"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx
)
juce_generate_juce_header(GCreativeAutoMix)
target_sources(GCreativeAutoMix PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(GCreativeAutoMix PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(GCreativeAutoMix PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

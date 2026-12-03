cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
project(ReviComp76 VERSION 1.0.0)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.10 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(ReviComp76
    COMPANY_NAME "keiso"
    COMPANY_COPYRIGHT "Copyright (c) 2026 keiso"
    BUNDLE_ID "com.keiso.revicomp76"
    PLUGIN_MANUFACTURER_CODE Keis
    PLUGIN_CODE RC76
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "ReviComp 76"
    DESCRIPTION "FET compressor in the style of a classic 1176-type hardware compressor (fast attack, ratio push-buttons, ALL mode, transformer-style saturation)"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Dynamics
    AU_MAIN_TYPE kAudioUnitType_Effect)
juce_generate_juce_header(ReviComp76)
target_sources(ReviComp76 PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/ParameterSnapshot.h Source/Comp76DSP.h)
target_compile_definitions(ReviComp76 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ReviComp76 PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
option(REVICOMP76_BUILD_TESTS "Build the ReviComp 76 DSP test harness" OFF)
if(REVICOMP76_BUILD_TESTS)
    juce_add_console_app(ReviComp76Test PRODUCT_NAME "ReviComp76Test" VERSION 1.0.0)
    juce_generate_juce_header(ReviComp76Test)
    target_sources(ReviComp76Test PRIVATE Test/TestMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/ParameterSnapshot.h Source/Comp76DSP.h)
    target_compile_definitions(ReviComp76Test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="ReviComp 76" JucePlugin_Desc="FET compressor" JucePlugin_Manufacturer="keiso" JucePlugin_ManufacturerCode=0x4b656973 JucePlugin_PluginCode=0x52433736 JucePlugin_VersionString="1.0.0")
    target_link_libraries(ReviComp76Test PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()

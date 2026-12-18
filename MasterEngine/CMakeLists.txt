cmake_minimum_required(VERSION 3.22)
project(MasterEngine VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if (MSVC)
    # Static CRT so the plugin has no VC++ redistributable dependency
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(MASTER_ENGINE_COPY_AFTER_BUILD "Copy VST3 to the system VST3 folder after build (needs admin on Windows)" OFF)
option(MASTER_ENGINE_BUILD_STANDALONE "Also build a Standalone app (handy for testing without a DAW)" ON)

# ---- JUCE (fetched automatically, pinned to a release tag) -----------------
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.6
    GIT_SHALLOW    ON)
FetchContent_MakeAvailable(JUCE)

set(ME_FORMATS VST3)
if (MASTER_ENGINE_BUILD_STANDALONE)
    list(APPEND ME_FORMATS Standalone)
endif()

juce_add_plugin(MasterEngine
    COMPANY_NAME                "MasterEngine Audio"
    PRODUCT_NAME                "MASTER ENGINE"
    PLUGIN_MANUFACTURER_CODE    Mste
    PLUGIN_CODE                 Meng
    FORMATS                     ${ME_FORMATS}
    VST3_CATEGORIES             Fx Mastering Dynamics
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     ${MASTER_ENGINE_COPY_AFTER_BUILD})

target_sources(MasterEngine PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(MasterEngine PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(MasterEngine
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

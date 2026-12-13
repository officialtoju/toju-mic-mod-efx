cmake_minimum_required(VERSION 3.22)

# Universal binary on macOS (must be set before project())
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
# Static MSVC runtime so Windows users don't need the VC++ redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(TojuMicModEFX VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# AAX needs the Avid SDK and a developer agreement, so it is OFF by default.
option(TOJU_BUILD_AAX "Build the AAX format (requires the AAX SDK)" OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

set(TOJU_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND TOJU_FORMATS AU)
endif()
if(TOJU_BUILD_AAX)
    list(APPEND TOJU_FORMATS AAX)
endif()

juce_add_plugin(TojuMicModEFX
    COMPANY_NAME "TOJU"
    PRODUCT_NAME "TOJU MIC MOD EFX"
    BUNDLE_ID "com.toju.micmodefx"
    PLUGIN_MANUFACTURER_CODE Toju
    PLUGIN_CODE Tmme
    FORMATS ${TOJU_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Fx
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(TojuAssets SOURCES assets/toju-logo.svg)

target_sources(TojuMicModEFX PRIVATE
    Source/MicModels.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(TojuMicModEFX PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(TojuMicModEFX
    PRIVATE
        TojuAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

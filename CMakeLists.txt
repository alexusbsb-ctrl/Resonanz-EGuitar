cmake_minimum_required(VERSION 3.22)
project(ResonanzEGuitar VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ResonanzEGuitar
    COMPANY_NAME "Resonanz Audio"
    BUNDLE_ID "audio.resonanz.eguitar"
    PLUGIN_MANUFACTURER_CODE RzAu
    PLUGIN_CODE RzG1
    FORMATS VST3
    PRODUCT_NAME "Resonanz E-Guitar"
    DESCRIPTION "Physical modelling electric guitar instrument"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

# JUCE 8 does not guarantee JuceHeader.h unless it is explicitly requested.
# Generate it in the target build tree and expose it to plugin source files.
juce_generate_juce_header(ResonanzEGuitar)

target_sources(ResonanzEGuitar PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_definitions(ResonanzEGuitar PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(ResonanzEGuitar PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags
)

if(MSVC)
    target_compile_options(ResonanzEGuitar PRIVATE /permissive- /W4 /EHsc)
endif()

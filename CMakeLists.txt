cmake_minimum_required(VERSION 3.22)
project(Mawj VERSION 0.1.0 LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.12
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(juce)

file(GLOB MAWJ_PROFILE_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/profiles/*.json")
juce_add_binary_data(MawjProfiles HEADER_NAME MawjProfilesData.h NAMESPACE MawjProfiles SOURCES ${MAWJ_PROFILE_FILES})

juce_add_plugin(Mawj
    COMPANY_NAME "Mawj Audio"
    BUNDLE_ID "audio.mawj.vocaltuning"
    PLUGIN_MANUFACTURER_CODE Mwaj
    PLUGIN_CODE Mw01
    FORMATS VST3
    PRODUCT_NAME "Mawj"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(Mawj PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/PitchTracker.cpp)
target_compile_features(Mawj PRIVATE cxx_std_17)
target_compile_definitions(Mawj PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Mawj PRIVATE
    MawjProfiles
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)


cmake_minimum_required(VERSION 3.22)
project(M1010 VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
# JUCE is downloaded as a plain zip over HTTPS (no git submodules / SSH keys needed)
FetchContent_Declare(juce URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.4.zip)
FetchContent_MakeAvailable(juce)

juce_add_plugin(M1010
    COMPANY_NAME "Landgren Audio"
    BUNDLE_ID com.landgrenaudio.m1010
    PRODUCT_NAME "M-1010"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Lgau
    PLUGIN_CODE M110
    VST3_CATEGORIES Instrument Synth
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/icon.png"
    FORMATS VST3 Standalone)

juce_generate_juce_header(M1010)

target_sources(M1010 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(M1010 PRIVATE Source)

target_compile_definitions(M1010 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

# Built-in sound library: every .syx file in library/ is packed into the plugin
file(GLOB M1010_LIBRARY_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/library/*.syx"
    "${CMAKE_CURRENT_SOURCE_DIR}/library/*.SYX")
if(M1010_LIBRARY_FILES)
    message(STATUS "M-1010 library files: ${M1010_LIBRARY_FILES}")
    juce_add_binary_data(M1010Library SOURCES ${M1010_LIBRARY_FILES})
    target_link_libraries(M1010 PRIVATE M1010Library)
    target_compile_definitions(M1010 PRIVATE M1010_HAS_LIBRARY=1)
else()
    message(STATUS "M-1010 library: no .syx files in library/ (optional)")
endif()

if(MSVC)
    target_compile_options(M1010 PRIVATE /bigobj /utf-8)
endif()

target_link_libraries(M1010
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

cmake_minimum_required(VERSION 3.22)

# Pinned JUCE release. Override with -DJUCE_VERSION=<tag>.
set(JUCE_VERSION "9.0.6" CACHE STRING "JUCE git tag to fetch")

project(TrePan VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- JUCE -------------------------------------------------------------------
# JUCE is fetched from git at JUCE_VERSION (9.0.6 by default) unless a local
# checkout is supplied with -DJUCE_DIR=/path/to/JUCE.
include(FetchContent)

if (NOT DEFINED JUCE_DIR)
  set(JUCE_DIR "${CMAKE_BINARY_DIR}/_deps/JUCE-src")
  if (NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    FetchContent_Declare(JUCE
      GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
      GIT_TAG        ${JUCE_VERSION}
      GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
    set(JUCE_DIR "${juce_SOURCE_DIR}")
  endif()
endif()

if (NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
  message(FATAL_ERROR
    "JUCE not found at '${JUCE_DIR}'.\n"
    "Pass -DJUCE_DIR=<path to JUCE> or let CMake fetch it from git.")
endif()

if (EXISTS "${JUCE_DIR}/CMakeLists.txt")
  message(STATUS "Using JUCE at ${JUCE_DIR}")
  add_subdirectory("${JUCE_DIR}" JUCE)
endif()

# --- Plugin -----------------------------------------------------------------
juce_add_plugin(TrePan
  COMPANY_NAME "Omega9"
  PLUGIN_MANUFACTURER_CODE MtlT
  PLUGIN_CODE Trim
  FORMATS VST3 Standalone
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD TRUE
  PRODUCT_NAME "TrePan")

target_sources(TrePan PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp
  Source/PluginProcessor.h
  Source/PluginEditor.h
  Source/LookAndFeel.h)

# Plugin name at runtime: JUCE takes it from JucePlugin_Name (PRODUCT_NAME),
# Set name, version and description explicitly so no stale strings end up in the binary.
target_compile_definitions(TrePan PRIVATE
  JucePlugin_Name="TrePan"
  JucePlugin_Desc="TrePan"
  JucePlugin_VersionString="1.0.0"
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0
  JUCE_REPORT_APP_USAGE=0)

target_link_libraries(TrePan PRIVATE
  juce::juce_audio_utils
  juce::juce_dsp
  PUBLIC
  juce::juce_recommended_config_flags
  juce::juce_recommended_lto_flags
  juce::juce_recommended_warning_flags)

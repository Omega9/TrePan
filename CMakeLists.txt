cmake_minimum_required(VERSION 3.22)

# Pinned JUCE release. Override with -DJUCE_VERSION=<tag>.
set(JUCE_VERSION "9.0.6" CACHE STRING "JUCE git tag to fetch")

project(TrePan VERSION 1.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- JUCE -------------------------------------------------------------------
# JUCE is fetched from git at JUCE_VERSION (9.0.6 by default) unless a local
# checkout is supplied with -DJUCE_DIR=/path/to/JUCE.
include(FetchContent)

# A local checkout wins; otherwise FetchContent both downloads and adds JUCE,
# so add_subdirectory must not be called a second time (duplicate targets).
if (DEFINED JUCE_DIR)
  if (NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found at '${JUCE_DIR}'.")
  endif()
  message(STATUS "Using local JUCE at ${JUCE_DIR}")
  add_subdirectory("${JUCE_DIR}" JUCE)
else()
  message(STATUS "Fetching JUCE ${JUCE_VERSION}")
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        ${JUCE_VERSION}
    GIT_SHALLOW    TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

# --- CLAP support -----------------------------------------------------------
# clap-juce-extensions is vendored under third_party so the build needs no
# network. It must be included before juce_add_plugin.
add_subdirectory(third_party/clap-juce-extensions EXCLUDE_FROM_ALL)

# --- Plugin -----------------------------------------------------------------
juce_add_plugin(TrePan
  COMPANY_NAME "Omega9"
  PLUGIN_MANUFACTURER_CODE MtlT
  PLUGIN_CODE Trim
  FORMATS VST3 CLAP
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD TRUE
  PRODUCT_NAME "TrePan")

# Logo art: the drill is cut out of the reference render at build time and
# embedded as binary data, so the plugin has no external file dependency.
juce_add_binary_data(TrePanBinaryData SOURCES Source/Assets/drill_96.webp
                                                Source/Assets/drill_192.webp)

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
  JucePlugin_VersionString="${PROJECT_VERSION}"
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0
  JUCE_REPORT_APP_USAGE=0)

# Generates the CLAP target for the plugin itself.
clap_juce_extensions_plugin(TARGET TrePan CLAP_ID "web.omega9.trepan")

target_link_libraries(TrePan PRIVATE
  TrePanBinaryData
  juce::juce_audio_utils
  juce::juce_dsp
  PUBLIC
  juce::juce_recommended_config_flags
  juce::juce_recommended_lto_flags
  juce::juce_recommended_warning_flags)

cmake_minimum_required(VERSION 3.22)

# Pinned JUCE release. Override with -DJUCE_VERSION=<tag>.
set(JUCE_VERSION "9.0.6" CACHE STRING "JUCE git tag to fetch")

project(TrePan VERSION 1.3.5 LANGUAGES C CXX)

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

# --- SurgeUI ---
# Shared UI library, taken as a sibling checkout so edits in it are picked up
# on the next build. Override with -DSURGEUI_DIR=/path/to/SurgeUI.
if (NOT DEFINED SURGEUI_DIR)
  set(SURGEUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../SurgeUI")
endif()

if (NOT EXISTS "${SURGEUI_DIR}/CMakeLists.txt")
  message(FATAL_ERROR
    "SurgeUI not found at '${SURGEUI_DIR}'.\n"
    "Pass -DSURGEUI_DIR=<path to SurgeUI> or place it next to this project.")
endif()

message(STATUS "Using SurgeUI at ${SURGEUI_DIR}")

# Added as a subproject, not as a copied source list: SurgeUI's own CMakeLists
# stays the single source of truth for its contents, so a component added or
# renamed in the library needs no edit here. It reuses the JUCE configured
# above (no second fetch, no duplicate juceaide target) and skips its demo.
set(SURGEUI_BUILD_DEMO OFF CACHE BOOL "SurgeUI demo, unused by the plugin" FORCE)
add_subdirectory("${SURGEUI_DIR}" SurgeUI)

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
  COPY_PLUGIN_AFTER_BUILD FALSE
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

target_link_libraries(TrePan PRIVATE
  TrePanBinaryData
  SurgeUI
  juce::juce_audio_utils
  juce::juce_dsp
  PUBLIC
  juce::juce_recommended_config_flags
  juce::juce_recommended_lto_flags
  juce::juce_recommended_warning_flags)

# Themes travel with the standalone during development, so the settings plate
# lists the same set as the library demo. Installs ship the folder alongside.
add_custom_command(TARGET TrePan_Standalone POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${SURGEUI_DIR}/themes" "$<TARGET_FILE_DIR:TrePan_Standalone>/themes")

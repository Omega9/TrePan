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

# --- SurgeUI -----------------------------------------------------------------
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

# SurgeUI has its own CMakeLists that also adds JUCE and a demo app, which
# cannot be nested into this project (duplicate juceaide target). Link its
# sources directly instead, reusing the JUCE already configured here.
set(SURGEUI_SOURCES
  ${SURGEUI_DIR}/src/ValueFormat.cpp
  ${SURGEUI_DIR}/src/Theme.cpp
  ${SURGEUI_DIR}/src/ParameterBinder.cpp
  ${SURGEUI_DIR}/src/Layout.cpp
  ${SURGEUI_DIR}/src/StateStore.cpp
  ${SURGEUI_DIR}/src/AnimatedKnob.cpp
  ${SURGEUI_DIR}/src/SurgeLookAndFeel.cpp
  ${SURGEUI_DIR}/src/PianoKeyboard.cpp
  ${SURGEUI_DIR}/src/EqCurve.cpp
  ${SURGEUI_DIR}/src/ModulePanel.cpp
  ${SURGEUI_DIR}/src/Defaults.cpp
  ${SURGEUI_DIR}/src/CardOverlay.cpp
  ${SURGEUI_DIR}/src/DiceButton.cpp
  ${SURGEUI_DIR}/src/ABCompare.cpp
  ${SURGEUI_DIR}/src/SettingsButton.cpp
  ${SURGEUI_DIR}/src/LayoutDefaults.cpp
  ${SURGEUI_DIR}/src/LayoutStore.cpp
  ${SURGEUI_DIR}/src/LayoutModel.cpp
  ${SURGEUI_DIR}/src/LFOView.cpp)

add_library(SurgeUI STATIC ${SURGEUI_SOURCES})

# The plugin target links SurgeUI into a shared VST3, so its objects
# must be position-independent.
set_target_properties(SurgeUI PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(SurgeUI PUBLIC ${SURGEUI_DIR}/include)

# JUCE by header path only. Linking the juce module targets would add their
# compilation units to this static library - including juce_gui_extra, which
# needs GTK headers the plugin itself never compiles. The plugin target already
# provides every module symbol, so headers plus the module defines are enough.
target_include_directories(SurgeUI PUBLIC
  ${JUCE_DIR}/modules
  ${JUCE_DIR}/modules/juce_core
  ${JUCE_DIR}/modules/juce_graphics
  ${JUCE_DIR}/modules/juce_events
  ${JUCE_DIR}/modules/juce_data_structures
  ${JUCE_DIR}/modules/juce_gui_basics
  ${JUCE_DIR}/modules/juce_audio_basics
  ${JUCE_DIR}/modules/juce_audio_processors)
target_compile_definitions(SurgeUI PRIVATE
  JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1
  JUCE_MODULE_AVAILABLE_juce_core=1
  JUCE_MODULE_AVAILABLE_juce_events=1
  JUCE_MODULE_AVAILABLE_juce_graphics=1
  JUCE_MODULE_AVAILABLE_juce_data_structures=1
  JUCE_MODULE_AVAILABLE_juce_gui_basics=1
  JUCE_MODULE_AVAILABLE_juce_audio_basics=1
  JUCE_MODULE_AVAILABLE_juce_audio_processors=1
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0)

# --- Plugin -----------------------------------------------------------------
juce_add_plugin(TrePan
  COMPANY_NAME "Omega9"
  PLUGIN_MANUFACTURER_CODE MtlT
  PLUGIN_CODE Trim
  FORMATS VST3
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

target_link_libraries(TrePan PRIVATE
  TrePanBinaryData
  SurgeUI
  juce::juce_audio_utils
  juce::juce_dsp
  PUBLIC
  juce::juce_recommended_config_flags
  juce::juce_recommended_lto_flags
  juce::juce_recommended_warning_flags)

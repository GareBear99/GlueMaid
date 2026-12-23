cmake_minimum_required(VERSION 3.22)

# Static MSVC runtime on Windows: shipped binaries must not depend
# on a separately installed Visual C++ redistributable (VCRUNTIME /
# MSVCP DLLs). CMP0091 lets CMAKE_MSVC_RUNTIME_LIBRARY select the
# runtime for every target created below, JUCE's included, so it is
# set before JUCE is added. The release workflow asserts the result
# with dumpbin /dependents.
if(POLICY CMP0091)
  cmake_policy(SET CMP0091 NEW)
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Catalina-safe by default: macOS 10.15 deployment target, universal
# Intel + Apple silicon, CPU-drawn editor with no GPU requirement.
# These must be set before project() so local builds do not silently
# default to the build machine's system version and architecture.
if(APPLE)
  if(NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")
  endif()
  if(NOT DEFINED CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
  endif()
endif()

project(GlueMaid VERSION 1.0.0)

# JUCE is pinned to the exact commit the 8.0.0 tag points at
# (61a03097ec9e01693c87ac71935e97b9714cff1a, verified with git ls-remote against
# juce-framework/JUCE refs/tags/8.0.0), not merely to the movable
# tag name. A local checkout can be supplied with
# -DJUCE_PATH=/path/to/JUCE (or an installed JUCE with
# -DJUCE_DIR=...); otherwise that exact commit is fetched, so a
# fresh clone builds as-is. Whichever route supplies JUCE, its
# version header is validated below and configure fails on any
# version other than 8.0.0.
set(GLUEMAID_JUCE_COMMIT "61a03097ec9e01693c87ac71935e97b9714cff1a")
if (DEFINED JUCE_DIR)
  list(APPEND CMAKE_PREFIX_PATH "${JUCE_DIR}")
  find_package(JUCE CONFIG REQUIRED)
  set(_gluemaid_juce_roots "${JUCE_DIR}")
elseif(DEFINED JUCE_PATH)
  add_subdirectory("${JUCE_PATH}" JUCE)
  set(_gluemaid_juce_roots "${JUCE_PATH}")
else()
  include(FetchContent)
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG ${GLUEMAID_JUCE_COMMIT}
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
  set(_gluemaid_juce_roots "${juce_SOURCE_DIR}")
endif()

# Validate the JUCE actually in use is 8.0.0, from its own version
# header (modules/juce_core/system/juce_StandardHeader.h), for the
# fetched, local-checkout and installed routes alike. An installed
# package may nest the modules under include/JUCE-<version>/, so
# those layouts are searched too. Configure fails rather than
# silently building against a different JUCE than the one pinned
# and measured.
set(_gluemaid_juce_header "")
foreach(_root IN LISTS _gluemaid_juce_roots)
  file(GLOB _candidates
    "${_root}/modules/juce_core/system/juce_StandardHeader.h"
    "${_root}/include/JUCE-*/modules/juce_core/system/juce_StandardHeader.h"
    "${_root}/include/modules/juce_core/system/juce_StandardHeader.h")
  if(_candidates)
    list(GET _candidates 0 _gluemaid_juce_header)
    break()
  endif()
endforeach()
if(NOT _gluemaid_juce_header)
  message(FATAL_ERROR
    "Could not find JUCE's juce_StandardHeader.h under: "
    "${_gluemaid_juce_roots} -- cannot verify JUCE is 8.0.0, refusing to configure.")
endif()
file(READ "${_gluemaid_juce_header}" _gluemaid_juce_header_text)
foreach(_part MAJOR MINOR BUILDNUMBER)
  string(REGEX MATCH "#define JUCE_${_part}_VERSION[ \t]+([0-9]+)"
         _match "${_gluemaid_juce_header_text}")
  if(NOT _match)
    # JUCE_BUILDNUMBER has no _VERSION suffix in the header.
    string(REGEX MATCH "#define JUCE_${_part}[ \t]+([0-9]+)"
           _match "${_gluemaid_juce_header_text}")
  endif()
  if(NOT _match)
    message(FATAL_ERROR "Could not parse JUCE_${_part} from ${_gluemaid_juce_header}")
  endif()
  set(_gluemaid_juce_${_part} "${CMAKE_MATCH_1}")
endforeach()
set(_gluemaid_juce_version
  "${_gluemaid_juce_MAJOR}.${_gluemaid_juce_MINOR}.${_gluemaid_juce_BUILDNUMBER}")
if(NOT _gluemaid_juce_version STREQUAL "8.0.0")
  message(FATAL_ERROR
    "JUCE version mismatch: pinned 8.0.0 (commit ${GLUEMAID_JUCE_COMMIT}) "
    "but ${_gluemaid_juce_header} reports ${_gluemaid_juce_version}. "
    "Point JUCE_PATH/JUCE_DIR at a JUCE 8.0.0 checkout/install.")
endif()
message(STATUS "JUCE ${_gluemaid_juce_version} verified from ${_gluemaid_juce_header}")

if (APPLE)
  set(GLUEMAID_FORMATS AU VST3 Standalone)
else()
  set(GLUEMAID_FORMATS VST3 Standalone)
endif()

juce_add_plugin(GlueMaid
    COMPANY_NAME "TizWildin Entertainment"
    BUNDLE_ID com.tizwildinentertainment.gluemaid
    PRODUCT_NAME "GlueMaid"
    VERSION 1.0.0
    PLUGIN_MANUFACTURER_CODE GaBr
    PLUGIN_CODE GlMd
    FORMATS ${GLUEMAID_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

if(APPLE)
  # JUCE ad-hoc signs the VST3 bundle before its manifest step writes
  # Contents/Resources/moduleinfo.json, which breaks the seal
  # ("a sealed resource is missing or invalid"). Re-seal ad-hoc after
  # the manifest exists and verify. This is not distribution signing:
  # a future Developer ID signature must replace this ad-hoc seal as
  # the final step, after the manifest, with nothing in the bundle
  # modified afterwards.
  add_custom_command(TARGET GlueMaid_VST3 POST_BUILD
      COMMAND /usr/bin/codesign --force --sign -
              "$<TARGET_BUNDLE_DIR:GlueMaid_VST3>"
      COMMAND /usr/bin/codesign --verify --deep --strict
              "$<TARGET_BUNDLE_DIR:GlueMaid_VST3>"
      COMMENT "Re-sealing GlueMaid.vst3 after moduleinfo.json generation"
      VERBATIM)
  # The AU and Standalone bundles can come out of the build with no
  # signature at all (observed on the Intel Mac mini build,
  # 2026-12-22: "code object is not signed at all"), so seal and
  # verify them the same way. Ad-hoc only, as above.
  foreach(gluemaid_bundle_target GlueMaid_AU GlueMaid_Standalone)
    add_custom_command(TARGET ${gluemaid_bundle_target} POST_BUILD
        COMMAND /usr/bin/codesign --force --sign -
                "$<TARGET_BUNDLE_DIR:${gluemaid_bundle_target}>"
        COMMAND /usr/bin/codesign --verify --deep --strict
                "$<TARGET_BUNDLE_DIR:${gluemaid_bundle_target}>"
        COMMENT "Ad-hoc sealing ${gluemaid_bundle_target} bundle"
        VERBATIM)
  endforeach()
endif()

target_compile_features(GlueMaid PRIVATE cxx_std_20)

target_sources(GlueMaid PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/LockFree.h
)

# Plus/full edition flag. Default OFF = GlueMaid Lite (grey LITE
# title spot). ON puts the Void Gold treatment in that title spot
# instead. It gates presentation only today: do not ship a Plus
# build until the real Plus features (external sidechain,
# lookahead, full sidechain EQ, AAX, gold-plate second colour)
# exist and are proven. See docs/ROADMAP.md.
option(GLUEMAID_PLUS "Build the Plus/full edition title treatment" OFF)

target_compile_definitions(GlueMaid PRIVATE
    GLUEMAID_PLUS=$<BOOL:${GLUEMAID_PLUS}>
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(GlueMaid PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
)

juce_generate_juce_header(GlueMaid)

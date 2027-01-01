cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()
project(Klavish VERSION 0.2.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Where new versions are published, as "owner/name" on GitHub. Empty: the update check is off and nothing touches the network.
set(KLAVISH_UPDATE_REPO "graavis/klavish" CACHE STRING "")

set(JUCE_PATH "" CACHE PATH "Local JUCE checkout (downloaded if empty)")
if(JUCE_PATH)
  add_subdirectory(${JUCE_PATH} juce EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE GIT_TAG 9.0.7 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(FORMATS VST3 Standalone)
if(APPLE)
  enable_language(OBJCXX)
  list(APPEND FORMATS AU)
endif()

# VST3 keeps the maker's name in plain ASCII, and on Windows the letter with a line over it turned into a broken character
if(APPLE)
  set(MAKER "Dāvis")
else()
  set(MAKER "Davis")
endif()

# The IDs and the name must never change after the first release.
juce_add_plugin(Klavish
  PRODUCT_NAME "Klavish" COMPANY_NAME "${MAKER}" BUNDLE_ID "com.davis.klavish"
  PLUGIN_MANUFACTURER_CODE Dvis PLUGIN_CODE Klav
  FORMATS ${FORMATS} IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_CURL TRUE
  VST3_CATEGORIES Instrument Piano AU_MAIN_TYPE kAudioUnitType_MusicDevice)
juce_add_binary_data(KlavishData SOURCES assets/DelaGothicOne-Subset.ttf)

set(DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=$<PLATFORM_ID:Linux> JUCE_LOAD_CURL_SO_LAZILY=1 JUCE_VST3_CAN_REPLACE_VST2=0 KLAVISH_VERSION="${PROJECT_VERSION}")
set(LIBS KlavishData juce::juce_audio_utils juce::juce_recommended_config_flags)
target_sources(Klavish PRIVATE Source/Processor.cpp Source/Editor.cpp)
target_compile_definitions(Klavish PUBLIC ${DEFS} PRIVATE KLAVISH_UPDATE_REPO="${KLAVISH_UPDATE_REPO}")
target_link_libraries(Klavish PRIVATE ${LIBS} juce::juce_recommended_lto_flags PUBLIC juce::juce_recommended_warning_flags)
if(MSVC)
  target_compile_options(Klavish PUBLIC /utf-8)
endif()

option(BUILD_TESTS "Build the test program" OFF)
if(BUILD_TESTS)
  juce_add_console_app(Tests NEEDS_CURL TRUE)
  target_sources(Tests PRIVATE tests/Tests.cpp Source/Processor.cpp Source/Editor.cpp)
  target_include_directories(Tests PRIVATE Source)
  target_compile_definitions(Tests PRIVATE ${DEFS} JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="Klavish")
  target_link_libraries(Tests PRIVATE ${LIBS})
  if(MSVC)
    target_compile_options(Tests PRIVATE /utf-8)
  endif()
endif()

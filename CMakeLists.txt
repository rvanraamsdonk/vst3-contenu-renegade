cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")

project(Renegade VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20) # the Contenu kit (contenu/ui) uses C++20
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(RENEGADE_BUILD_PLUGIN "Build the plugin (needs JUCE)" ON)
option(RENEGADE_BUILD_SNAPSHOT "Build the headless UI snapshot tool" OFF)
set(RENEGADE_JUCE_PATH "" CACHE PATH "Use a local JUCE checkout instead of downloading")

# ---- Sound engine tests and demo renderer (no dependencies) ----
enable_testing()
add_executable(engine_tests tests/engine_tests.cpp)
add_test(NAME engine_tests COMMAND engine_tests)
add_executable(render tools/render.cpp)

if(NOT RENEGADE_BUILD_PLUGIN)
    return()
endif()

# ---- Plugin ----
if(RENEGADE_JUCE_PATH)
    add_subdirectory(${RENEGADE_JUCE_PATH} juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.8
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

set(RENEGADE_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND RENEGADE_FORMATS AU)
endif()

juce_add_plugin(Renegade
    PRODUCT_NAME "Renegade"
    COMPANY_NAME "Contenu"
    BUNDLE_ID "nl.contenu.renegade"
    PLUGIN_MANUFACTURER_CODE Cntn
    PLUGIN_CODE Rgnd
    FORMATS ${RENEGADE_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD FALSE)

# Contenu house typefaces (SIL Open Font License, see third_party/fonts).
juce_add_binary_data(RenegadeFonts HEADER_NAME FontData.h NAMESPACE FontData SOURCES
    third_party/fonts/Inter-Regular.ttf
    third_party/fonts/Inter-SemiBold.ttf
    third_party/fonts/InterDisplay-SemiBold.ttf
    third_party/fonts/JetBrainsMono-Medium.ttf
    third_party/fonts/Michroma-Regular.ttf
    third_party/fonts/Inter-OFL.txt
    third_party/fonts/JetBrainsMono-OFL.txt
    third_party/fonts/Michroma-OFL.txt)
set_target_properties(RenegadeFonts PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

# Short commit for the About box.
execute_process(COMMAND git rev-parse --short HEAD WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT_VARIABLE RENEGADE_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT RENEGADE_COMMIT)
    set(RENEGADE_COMMIT "local")
endif()

target_sources(Renegade PRIVATE
    plugin/PluginProcessor.cpp
    plugin/PluginEditor.cpp
    contenu/ui/Brand.cpp
    contenu/ui/Deck.cpp
    contenu/ui/Standalone.cpp)
target_include_directories(Renegade PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_definitions(Renegade PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    RENEGADE_COMMIT="${RENEGADE_COMMIT}")

target_link_libraries(Renegade
    PRIVATE
        RenegadeFonts
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

if(RENEGADE_BUILD_SNAPSHOT)
    juce_add_console_app(ui_snapshot PRODUCT_NAME "ui_snapshot")
    target_sources(ui_snapshot PRIVATE
        tools/ui_snapshot.cpp
        plugin/PluginProcessor.cpp
        plugin/PluginEditor.cpp
        contenu/ui/Brand.cpp
        contenu/ui/Deck.cpp
    contenu/ui/Standalone.cpp)
    target_include_directories(ui_snapshot PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(ui_snapshot PRIVATE RENEGADE_COMMIT="${RENEGADE_COMMIT}"
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
        JucePlugin_Name="Renegade" JucePlugin_Desc="Renegade" JucePlugin_Manufacturer="Contenu"
        JucePlugin_ManufacturerCode=0x436e746e JucePlugin_PluginCode=0x52676e64
        JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0
        JucePlugin_VersionCode=0x10000 JucePlugin_VersionString="${PROJECT_VERSION}"
        JucePlugin_Build_Standalone=1)
    target_link_libraries(ui_snapshot PRIVATE RenegadeFonts juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()

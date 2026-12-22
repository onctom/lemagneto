cmake_minimum_required(VERSION 3.22)

project(LeMagneto
    VERSION 1.0.0
    DESCRIPTION "4 Track Stereo Home Studio - four-track cassette-style DAW and plug-in host"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
endif()

option(LEMAGNETO_BUILD_TESTS "Build the LeMagneto engine tests" ON)
option(LEMAGNETO_BUILD_PREVIEW "Build the off-screen interface preview renderer" OFF)
set(JUCE_DIR "$ENV{JUCE_DIR}" CACHE PATH "Path to a local JUCE 9 source tree")

if(JUCE_DIR)
    message(STATUS "Using local JUCE from ${JUCE_DIR}")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_binary_data(LeMagnetoAssets
    HEADER_NAME LeMagnetoAssets.h
    NAMESPACE LeMagnetoAssets
    SOURCES
        Assets/LeMagnetoSkin.jpg
        Assets/onctom_logo.png
        Assets/fonts/BarlowCondensed-Regular.ttf
        Assets/fonts/BarlowCondensed-Medium.ttf
        Assets/fonts/BarlowCondensed-SemiBold.ttf)

set(LEMAGNETO_ENGINE_SOURCES
    Source/Engine/LeMagnetoTypes.h
    Source/Engine/ShelvingEq.h
    Source/Engine/AudioEngine.h
    Source/Engine/AudioEngine.cpp
    Source/Engine/PluginHost.cpp
    Source/Engine/ProjectIO.cpp)

set(LEMAGNETO_UI_SOURCES
    Source/UI/Theme.h
    Source/UI/LookAndFeel.h
    Source/UI/LookAndFeel.cpp
    Source/UI/Widgets.h
    Source/UI/Widgets.cpp
    Source/UI/PluginBrowserPanel.h
    Source/UI/PluginBrowserPanel.cpp
    Source/UI/Dialogs.h
    Source/UI/Dialogs.cpp
    Source/UI/MainPanel.h
    Source/UI/MainPanel.cpp)

set(LEMAGNETO_APP_SOURCES
    Source/MainComponent.h
    Source/MainComponent.cpp
    Source/Main.cpp)

set(LEMAGNETO_COMMON_DEFINITIONS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_VST=0
    JUCE_PLUGINHOST_LV2=0)

if(APPLE)
    list(APPEND LEMAGNETO_COMMON_DEFINITIONS JUCE_PLUGINHOST_AU=1)
endif()

#===============================================================================
# Main application
#===============================================================================
juce_add_gui_app(LeMagneto
    PRODUCT_NAME "LeMagneto"
    COMPANY_NAME "oncTom"
    BUNDLE_ID "com.onctom.lemagneto"
    DESCRIPTION "4 Track Stereo Home Studio"
    VERSION ${PROJECT_VERSION}
    BUILD_VERSION ${PROJECT_VERSION}
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "LeMagneto records audio from your audio interface inputs."
    BLUETOOTH_PERMISSION_ENABLED FALSE
    HARDENED_RUNTIME_ENABLED FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE)

target_sources(LeMagneto PRIVATE
    ${LEMAGNETO_ENGINE_SOURCES}
    ${LEMAGNETO_UI_SOURCES}
    ${LEMAGNETO_APP_SOURCES})

target_include_directories(LeMagneto PRIVATE Source)
target_compile_definitions(LeMagneto PRIVATE
    ${LEMAGNETO_COMMON_DEFINITIONS}
    JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(LeMagneto
    PRIVATE
        LeMagnetoAssets
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

if(APPLE)
    target_link_libraries(LeMagneto PRIVATE
        "-framework AudioToolbox"
        "-framework CoreAudio"
        "-framework CoreMIDI"
        "-framework AVFoundation"
        "-framework Accelerate")
endif()

#===============================================================================
# Test console app
#===============================================================================
if(LEMAGNETO_BUILD_TESTS)
    juce_add_console_app(LeMagnetoTests PRODUCT_NAME "LeMagnetoTests")
    target_sources(LeMagnetoTests PRIVATE
        Source/Tests/LeMagnetoTests.cpp
        ${LEMAGNETO_ENGINE_SOURCES})
    target_include_directories(LeMagnetoTests PRIVATE Source)
    target_compile_definitions(LeMagnetoTests PRIVATE
        ${LEMAGNETO_COMMON_DEFINITIONS}
        JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(LeMagnetoTests
        PRIVATE
            juce::juce_audio_devices
            juce::juce_audio_formats
            juce::juce_audio_processors
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)

    enable_testing()
    add_test(NAME LeMagnetoEngineTests COMMAND LeMagnetoTests)
endif()

#===============================================================================
# Off-screen preview renderer (UI development / documentation screenshots)
#===============================================================================
if(LEMAGNETO_BUILD_PREVIEW)
    juce_add_console_app(LeMagnetoPreview PRODUCT_NAME "LeMagnetoPreview")
    target_sources(LeMagnetoPreview PRIVATE
        Source/Tools/PreviewRender.cpp
        ${LEMAGNETO_ENGINE_SOURCES}
        ${LEMAGNETO_UI_SOURCES})
    target_include_directories(LeMagnetoPreview PRIVATE Source)
    target_compile_definitions(LeMagnetoPreview PRIVATE
        ${LEMAGNETO_COMMON_DEFINITIONS}
        JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(LeMagnetoPreview
        PRIVATE
            LeMagnetoAssets
            juce::juce_audio_devices
            juce::juce_audio_formats
            juce::juce_audio_processors
            juce::juce_audio_utils
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()

cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version")
project(Chano1 VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CHANO1_BUILD_PLUGIN "Build the JUCE plugin (downloads JUCE)" ON)
option(CHANO1_COPY_AFTER_BUILD "Install the built plugin into the system plugin folders" ON)

# Framework-free DSP core (header-only).
add_library(chano1_dsp INTERFACE)
target_include_directories(chano1_dsp INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

# DSP tests: no dependencies, run with `ctest`.
enable_testing()
add_executable(dsp_tests tests/dsp_tests.cpp)
target_link_libraries(dsp_tests PRIVATE chano1_dsp)
add_test(NAME dsp_tests COMMAND dsp_tests)

if(CHANO1_BUILD_PLUGIN)
    # Use the JUCE checkout in ./JUCE if it's there; otherwise download JUCE.
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
        add_subdirectory(JUCE)
    else()
        include(FetchContent)
        FetchContent_Declare(JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG 9.0.7
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(JUCE)
    endif()

    juce_add_plugin(Chano1
        PRODUCT_NAME "chano 1"
        COMPANY_NAME "Xena Labs"
        BUNDLE_ID "com.xenalabs.chano1"
        PLUGIN_MANUFACTURER_CODE Xena
        PLUGIN_CODE Chn1
        FORMATS VST3 AU Standalone
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        NEEDS_WEB_BROWSER TRUE
        NEEDS_WEBVIEW2 TRUE            # Windows: link the WebView2 loader statically
        NEEDS_CURL FALSE
        VST3_CATEGORIES Fx Dynamics EQ
        AU_MAIN_TYPE kAudioUnitType_Effect
        COPY_PLUGIN_AFTER_BUILD ${CHANO1_COPY_AFTER_BUILD})

    # The panel UI (plain HTML/CSS/JS, no build step) plus JUCE's webview-interop library.
    juce_add_binary_data(Chano1Assets
        HEADER_NAME "Chano1Assets.h"
        NAMESPACE Chano1Assets
        SOURCES
            ui/index.html
            ui/panel.css
            ui/panel.js
            "${JUCE_SOURCE_DIR}/modules/juce_gui_extra/native/typescript/webview-interop/dist/index.js")

    target_sources(Chano1 PRIVATE
        plugin/Params.cpp
        plugin/PluginEditor.cpp
        plugin/PluginProcessor.cpp)

    target_compile_definitions(Chano1 PUBLIC
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)

    target_link_libraries(Chano1
        PRIVATE
            chano1_dsp
            Chano1Assets
            juce::juce_audio_utils
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endif()

cmake_minimum_required(VERSION 3.22)

project(LuminaWorship VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Allow passing -DJUCE_DIR=/path/to/JUCE for offline / cached builds; otherwise fetch automatically.
set(JUCE_DIR "" CACHE PATH "Optional path to a local JUCE checkout")

if(JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(STATUS "Using local JUCE from: ${JUCE_DIR}")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/juce_build" EXCLUDE_FROM_ALL)
elseif(EXISTS "${CMAKE_SOURCE_DIR}/external/JUCE/CMakeLists.txt")
    message(STATUS "Using bundled external/JUCE")
    add_subdirectory("${CMAKE_SOURCE_DIR}/external/JUCE" "${CMAKE_BINARY_DIR}/juce_build" EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    message(STATUS "Fetching JUCE 8.0.9 via FetchContent...")
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.9
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# Cross-platform plugin formats: AU + VST3 + Standalone on macOS, VST3 + Standalone on Windows/Linux
set(LUMINA_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND LUMINA_FORMATS AU)
endif()

option(LUMINA_COPY_AFTER_BUILD "Install plugin to system VST3/AU folder after building" FALSE)
option(LUMINA_BUILD_TESTS "Build standalone C++ DSP verification tests" TRUE)

juce_add_plugin(LuminaWorship
    COMPANY_NAME                "Lumina Audio"
    COMPANY_WEBSITE             "https://example.com"
    BUNDLE_ID                   "com.luminaaudio.luminaworship"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     ${LUMINA_COPY_AFTER_BUILD}
    PLUGIN_MANUFACTURER_CODE    Lmna
    PLUGIN_CODE                 LmWr
    FORMATS                     ${LUMINA_FORMATS}
    PRODUCT_NAME                "Lumina Worship"
    VST3_CATEGORIES             Fx Distortion Delay Reverb Guitar
    AU_MAIN_TYPE                kAudioUnitType_Effect
)

target_sources(LuminaWorship
    PRIVATE
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
        Source/Parameters.h
        Source/Presets.h
        Source/Presets.cpp
        Source/UI/LookAndFeel.h
        Source/UI/LookAndFeel.cpp
        Source/UI/CustomControls.h
        Source/DSP/DspUtils.h
        Source/DSP/Tuner.h
        Source/DSP/NoiseGate.h
        Source/DSP/Compressor.h
        Source/DSP/Octave.h
        Source/DSP/Overdrive.h
        Source/DSP/AmpCabSim.h
        Source/DSP/Modulation.h
        Source/DSP/StereoDelay.h
        Source/DSP/AmbientReverb.h
)

target_include_directories(LuminaWorship PRIVATE Source)

target_compile_definitions(LuminaWorship
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_STRICT_REFCOUNTEDPOINTER=1
)

target_link_libraries(LuminaWorship
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(LUMINA_BUILD_TESTS)
    enable_testing()
    add_executable(LuminaDspTests Tests/DspTests.cpp)
    target_include_directories(LuminaDspTests PRIVATE Source)
    if(MSVC)
        target_compile_options(LuminaDspTests PRIVATE /W4)
    else()
        target_compile_options(LuminaDspTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME LuminaDspTests COMMAND LuminaDspTests)
endif()

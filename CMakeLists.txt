cmake_minimum_required(VERSION 3.22)
project(Sunsetter VERSION 1.3.0)   # bump this whenever you rebuild, so DAWs rescan the plugin

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

# --- JUCE --------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.12
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

# --- Faust: Sunsetter.dsp -> SunsetterDSP.h ------------------------------------
# Normally Faust runs as part of the build. The GitHub workflow instead generates the
# header once and passes it in with -DSUNSETTER_DSP_HEADER=..., so the Mac and Windows
# builds use identical DSP code (and Windows doesn't need Faust installed).
set(GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${GEN_DIR})
set(SUNSETTER_DSP_HEADER "" CACHE FILEPATH "Pre-generated SunsetterDSP.h (skips running Faust)")
if(SUNSETTER_DSP_HEADER)
    configure_file(${SUNSETTER_DSP_HEADER} ${GEN_DIR}/SunsetterDSP.h COPYONLY)
else()
    find_program(FAUST faust REQUIRED)
    add_custom_command(
        OUTPUT  ${GEN_DIR}/SunsetterDSP.h
        COMMAND ${FAUST} -i -cn SunsetterDSP
                -a ${CMAKE_CURRENT_SOURCE_DIR}/Source/faust-arch.h
                -o ${GEN_DIR}/SunsetterDSP.h
                ${CMAKE_CURRENT_SOURCE_DIR}/Sunsetter.dsp
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Sunsetter.dsp ${CMAKE_CURRENT_SOURCE_DIR}/Source/faust-arch.h
        COMMENT "Compiling Sunsetter.dsp with Faust")
endif()

# --- Artwork and fonts --------------------------------------------------------
juce_add_binary_data(SunsetterAssets SOURCES
    assets/background.png
    assets/knob_cream_body.png
    assets/knob_cream_pointer.png
    assets/knob_orange_body.png
    assets/knob_orange_pointer.png
    assets/Lexend-Regular.ttf
    assets/Lexend-SemiBold.ttf
    assets/presets.csv)

# --- Plugin -------------------------------------------------------------------
if(APPLE)
    set(FORMATS AU VST3)
elseif(WIN32)
    set(FORMATS VST3)
else()
    set(FORMATS VST3 Standalone)
endif()

juce_add_plugin(Sunsetter
    PRODUCT_NAME              "Sunsetter"
    COMPANY_NAME              "2182kHz"
    BUNDLE_ID                 com.jeremyclark.sunsetter
    PLUGIN_MANUFACTURER_CODE  Jclk
    PLUGIN_CODE               Snst
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    AU_MAIN_TYPE              kAudioUnitType_Effect
    VST3_CATEGORIES           Fx Reverb
    COPY_PLUGIN_AFTER_BUILD   FALSE
    FORMATS                   ${FORMATS})

target_sources(Sunsetter PRIVATE
    ${GEN_DIR}/SunsetterDSP.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(Sunsetter PRIVATE Source ${GEN_DIR})

target_compile_definitions(Sunsetter PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Sunsetter
    PRIVATE
        SunsetterAssets
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

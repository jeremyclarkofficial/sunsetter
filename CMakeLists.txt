cmake_minimum_required(VERSION 3.22)
project(Sunsetter VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

# --- JUCE --------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.12
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

# --- Faust -> C++ --------------------------------------------------------------
find_program(FAUST faust REQUIRED)
set(DSP       ${CMAKE_CURRENT_SOURCE_DIR}/Sunsetter.dsp)
set(GENERATED ${CMAKE_CURRENT_BINARY_DIR}/FaustPluginProcessor.cpp)
add_custom_command(
    OUTPUT  ${GENERATED}
    COMMAND ${FAUST} -scn base_dsp -uim -i -a juce/juce-plugin.cpp -o ${GENERATED} ${DSP}
    DEPENDS ${DSP}
    COMMENT "Compiling Sunsetter.dsp with Faust")

# --- Plugin -------------------------------------------------------------------
if(APPLE)
    set(FORMATS AU VST3)
else()
    set(FORMATS VST3)
endif()

juce_add_plugin(Sunsetter
    PRODUCT_NAME              "Sunsetter"
    COMPANY_NAME              "Jeremy Clark"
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

target_sources(Sunsetter PRIVATE ${GENERATED})
# The Faust architecture includes both "JuceLibraryCode/JuceHeader.h" and
# "../JuceLibraryCode/JuceHeader.h"; these two paths make both resolve to the shim.
target_include_directories(Sunsetter PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Source
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/JuceLibraryCode)

target_compile_definitions(Sunsetter PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Sunsetter
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

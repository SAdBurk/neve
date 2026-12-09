cmake_minimum_required(VERSION 3.22)
project(Purr73 VERSION 1.0.0)

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.7 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

# AAX builds only on macOS/Windows. VST2 needs Steinberg's discontinued VST2 SDK: pass -DVST2_SDK_PATH=/path/to/vstsdk2.4
set(PURR73_FORMATS VST3)
if(APPLE OR WIN32)
    list(APPEND PURR73_FORMATS AAX)
endif()
if(VST2_SDK_PATH)
    juce_set_vst2_sdk_path("${VST2_SDK_PATH}")
    list(APPEND PURR73_FORMATS VST)
endif()

juce_add_plugin(Purr73
    COMPANY_NAME "Purple Cat Audio"
    PLUGIN_MANUFACTURER_CODE PcAu
    PLUGIN_CODE Pr73
    PRODUCT_NAME "Purr73"
    FORMATS ${PURR73_FORMATS}
    VST3_CATEGORIES Fx EQ
    AAX_CATEGORY EQ)

set(PURR73_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
set(PURR73_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)

target_sources(Purr73 PRIVATE ${PURR73_SOURCES})
target_compile_definitions(Purr73 PUBLIC ${PURR73_DEFS})
target_link_libraries(Purr73
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

juce_add_console_app(Purr73Tests)
target_sources(Purr73Tests PRIVATE tests/Purr73Tests.cpp ${PURR73_SOURCES})
target_compile_definitions(Purr73Tests PRIVATE ${PURR73_DEFS} JucePlugin_Name="Purr73")
target_link_libraries(Purr73Tests PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)

enable_testing()
add_test(NAME Purr73Tests COMMAND Purr73Tests)

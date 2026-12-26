cmake_minimum_required(VERSION 3.22)
project(BpmToMs VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(BpmToMs
    PRODUCT_NAME "BPM to MS"
    COMPANY_NAME "MyTools"
    PLUGIN_MANUFACTURER_CODE Mytl
    PLUGIN_CODE Bpms
    FORMATS VST3
    VST3_CATEGORIES Fx Tools)
target_sources(BpmToMs PRIVATE Source/Plugin.cpp)
target_compile_definitions(BpmToMs PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(BpmToMs PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)

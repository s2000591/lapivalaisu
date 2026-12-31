cmake_minimum_required(VERSION 3.16)
project(Lapivalaisu VERSION 0.3.0 LANGUAGES C CXX)

add_library(lapivalaisu INTERFACE)
target_include_directories(lapivalaisu INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(lapivalaisu INTERFACE cxx_std_17)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    include(CTest)
    if(BUILD_TESTING)
        add_executable(lapi_tests tests.cpp)
        target_link_libraries(lapi_tests PRIVATE lapivalaisu)
        add_test(NAME engine COMMAND lapi_tests)
    endif()
endif()

option(LAPI_PLUGIN "Build JUCE VST3 and Standalone (CMake 3.22+)" OFF)
if(LAPI_PLUGIN)
    cmake_minimum_required(VERSION 3.22)
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                        GIT_TAG 8.0.17-security GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
    juce_add_plugin(LapiPlugin
        COMPANY_NAME "Attic Workshop" PRODUCT_NAME "Lapivalaisu"
        PLUGIN_MANUFACTURER_CODE S2k5 PLUGIN_CODE Lpv1
        IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE FORMATS VST3 Standalone)
    target_sources(LapiPlugin PRIVATE Plugin.cpp)
    target_compile_definitions(LapiPlugin PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(LapiPlugin PRIVATE lapivalaisu juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
endif()

option(LAPI_DEMOS "Build 18 material listening examples" OFF)
if(LAPI_DEMOS)
    add_executable(lapi_demos demos.cpp)
    target_link_libraries(lapi_demos PRIVATE lapivalaisu)
endif()

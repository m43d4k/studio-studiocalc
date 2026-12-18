cmake_minimum_required(VERSION 3.22)

if(CMAKE_HOST_APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "StudioCalc macOS architecture")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

project(StudioCalc VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.16-security
    GIT_SHALLOW TRUE)
FetchContent_Declare(clap_juce_extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG 1a1f724153f7fe9960804b045d8d708f3eb29ac3
    GIT_SUBMODULES clap-libs/clap clap-libs/clap-helpers)
FetchContent_MakeAvailable(JUCE clap_juce_extensions)

add_library(StudioCalcCalculations STATIC Source/Calculations.cpp)
target_include_directories(StudioCalcCalculations PUBLIC Source)
target_compile_features(StudioCalcCalculations PUBLIC cxx_std_17)
set_target_properties(StudioCalcCalculations PROPERTIES POSITION_INDEPENDENT_CODE ON)

juce_add_plugin(StudioCalc
    COMPANY_NAME Warf
    BUNDLE_ID com.warfarcana.studiocalc.Vst3
    PLUGIN_MANUFACTURER_CODE Warf
    PLUGIN_CODE Stcl
    PRODUCT_NAME StudioCalc
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Tools
    FORMATS VST3)

target_sources(StudioCalc PRIVATE
    Source/CalculatorViews.cpp
    Source/PluginEditor.cpp
    Source/PluginProcessor.cpp)
target_compile_definitions(StudioCalc PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(StudioCalc PRIVATE
    StudioCalcCalculations
    juce::juce_audio_processors
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

clap_juce_extensions_plugin(
    TARGET StudioCalc
    CLAP_ID com.warfarcana.studiocalc
    CLAP_FEATURES audio-effect utility mono stereo)

if(APPLE)
    set_target_properties(StudioCalc_CLAP PROPERTIES
        MACOSX_BUNDLE_GUI_IDENTIFIER com.warfarcana.studiocalc.Clap)

    foreach(plugin_target IN ITEMS StudioCalc_CLAP StudioCalc_VST3)
        add_custom_command(TARGET ${plugin_target} POST_BUILD
            COMMAND /usr/bin/codesign --force --sign - --timestamp=none
                "$<TARGET_BUNDLE_DIR:${plugin_target}>"
            COMMENT "Ad-hoc signing ${plugin_target}"
            VERBATIM)
    endforeach()
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(StudioCalcCalculationsTests Tests/CalculationsTests.cpp)
    target_link_libraries(StudioCalcCalculationsTests PRIVATE StudioCalcCalculations)
    add_test(NAME StudioCalc.Calculations COMMAND StudioCalcCalculationsTests)
endif()

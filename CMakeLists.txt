cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version") # before project(), or the newest macOS wins
project(KickAss VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(KICKASS_JUCE_PATH "" CACHE PATH "Path to a JUCE checkout (optional; otherwise 8.0.9 is fetched)")
option(KICKASS_INSTALL "Copy the plug-ins to ~/Library after a build" OFF)
option(KICKASS_LTO "Link-time optimisation, for release builds" OFF)
if(KICKASS_JUCE_PATH)
    add_subdirectory("${KICKASS_JUCE_PATH}" juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.9 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(KICKASS_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND KICKASS_FORMATS AU)
endif()

# PLUGIN_CODE, PLUGIN_MANUFACTURER_CODE and BUNDLE_ID never change, even in a rename: projects find the plug-in by them.
juce_add_plugin(KickAss
    PRODUCT_NAME "KickAss"
    COMPANY_NAME "Fintonlabs"
    BUNDLE_ID "com.fintonlabs.kickass"
    PLUGIN_MANUFACTURER_CODE Fntl
    PLUGIN_CODE KkAs
    FORMATS ${KICKASS_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD ${KICKASS_INSTALL}
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)

file(GLOB KICKASS_SAMPLES CONFIGURE_DEPENDS assets/samples/*.flac)
juce_add_binary_data(KickAssData SOURCES assets/fonts/AtkinsonHyperlegible-Regular.ttf assets/fonts/AtkinsonHyperlegible-Bold.ttf ${KICKASS_SAMPLES})
set_target_properties(KickAssData PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(KickAss PRIVATE plugin/Processor.cpp plugin/Editor.cpp)
target_include_directories(KickAss PUBLIC core plugin)
target_compile_definitions(KickAss PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(KickAss
    PRIVATE juce::juce_audio_utils KickAssData
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
if(KICKASS_LTO)
    target_link_libraries(KickAss PUBLIC juce::juce_recommended_lto_flags)
endif()

enable_testing()
add_executable(kickass_engine_tests tests/engine_tests.cpp)
target_include_directories(kickass_engine_tests PRIVATE core)
add_test(NAME engine COMMAND kickass_engine_tests)
juce_add_console_app(kickass_plugin_tests PRODUCT_NAME "kickass_plugin_tests")
target_sources(kickass_plugin_tests PRIVATE tests/plugin_tests.cpp)
target_link_libraries(kickass_plugin_tests PRIVATE KickAss KickAssData juce::juce_audio_utils)
add_test(NAME plugin COMMAND kickass_plugin_tests)

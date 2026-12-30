cmake_minimum_required(VERSION 3.22)
project(HyperCrush VERSION 3.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Fetch JUCE automatically
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(HyperCrush
    COMPANY_NAME            "HyperStaq"
    PLUGIN_MANUFACTURER_CODE HStq
    PLUGIN_CODE             HCrh
    FORMATS                 VST3 AU Standalone
    PRODUCT_NAME            "HyperCrush"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES         "Fx" "Distortion"
    AU_MAIN_TYPE            kAudioUnitType_Effect
)

juce_generate_juce_header(HyperCrush)

juce_add_binary_data(HyperCrushAssets SOURCES
    Resources/Unbounded-ExtraBold.ttf
    Resources/ChakraPetch-SemiBold.ttf
    Resources/ChakraPetch-Medium.ttf
)

target_sources(HyperCrush
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Params.cpp
        Source/Presets.cpp
)

target_compile_definitions(HyperCrush
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(HyperCrush
    PRIVATE
        HyperCrushAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Offline sound + UI checks: cmake -DHYPERCRUSH_TESTS=ON, build HyperCrushTests, then run ctest
option(HYPERCRUSH_TESTS "Build the offline test runner" OFF)
if(HYPERCRUSH_TESTS)
    enable_testing()
    juce_add_console_app(HyperCrushTests PRODUCT_NAME "HyperCrushTests")
    juce_generate_juce_header(HyperCrushTests)
    target_sources(HyperCrushTests PRIVATE Tests/Main.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Params.cpp Source/Presets.cpp)
    target_compile_definitions(HyperCrushTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="HyperCrush")
    target_link_libraries(HyperCrushTests PRIVATE HyperCrushAssets juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    add_test(NAME sound COMMAND HyperCrushTests)
endif()

juce_add_binary_data(AnimeAssets HEADER_NAME BinaryData.h SOURCES Resources/MochiyPopOne-Regular.ttf Resources/Fredoka-SemiBold.ttf)
juce_add_binary_data(PaperAssets HEADER_NAME BinaryData.h SOURCES Resources/AmaticSC-Bold.ttf Resources/PatrickHand-Regular.ttf)
set_target_properties(HyperCrushAssets AnimeAssets PaperAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

# The synths (one engine, two personalities) and the drum machines
add_subdirectory(Synth)
add_subdirectory(Drums)

# HyperBloom: polyphonic synth. Shares effects, theme and fonts with HyperCrush.
juce_add_plugin(HyperBloom
    COMPANY_NAME            "HyperStaq"
    PLUGIN_MANUFACTURER_CODE HStq
    PLUGIN_CODE             HBlm
    BUNDLE_ID               com.HyperStaq.HyperBloom
    VERSION                 1.0.0
    FORMATS                 VST3 AU Standalone
    PRODUCT_NAME            "HyperBloom"
    IS_SYNTH                TRUE
    NEEDS_MIDI_INPUT        TRUE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES         Instrument Synth
    AU_MAIN_TYPE            kAudioUnitType_MusicDevice
)
juce_generate_juce_header(HyperBloom)
set(BLOOM_SOURCES Source/Processor.cpp Source/Editor.cpp Source/Params.cpp Source/Presets.cpp)
target_sources(HyperBloom PRIVATE ${BLOOM_SOURCES})
target_compile_definitions(HyperBloom PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(HyperBloom
    PRIVATE HyperCrushAssets juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

if(HYPERCRUSH_TESTS)
    juce_add_console_app(HyperBloomTests PRODUCT_NAME "HyperBloomTests")
    juce_generate_juce_header(HyperBloomTests)
    target_sources(HyperBloomTests PRIVATE Tests/Main.cpp ${BLOOM_SOURCES})
    target_compile_definitions(HyperBloomTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(HyperBloomTests PRIVATE HyperCrushAssets juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    add_test(NAME synth COMMAND HyperBloomTests)
endif()

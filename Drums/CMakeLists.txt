# One drum core, two machines:
#   HyperBeat  anime look, club and console drums
#   Seedpod    paper forest look, wood, hide, seeds and water
set(DRUM_SOURCES Source/Processor.cpp Source/Editor.cpp Source/Params.cpp)

function(add_drums NAME MAKER MFR CODE ASSETS DEFS)
    juce_add_plugin(${NAME}
        COMPANY_NAME            "${MAKER}"
        PLUGIN_MANUFACTURER_CODE ${MFR}
        PLUGIN_CODE             ${CODE}
        BUNDLE_ID               com.${MAKER}.${NAME}
        VERSION                 1.0.0
        FORMATS                 VST3 AU Standalone
        PRODUCT_NAME            "${NAME}"
        IS_SYNTH                TRUE
        NEEDS_MIDI_INPUT        TRUE
        NEEDS_MIDI_OUTPUT       FALSE
        IS_MIDI_EFFECT          FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        VST3_CATEGORIES         Instrument Drum
        AU_MAIN_TYPE            kAudioUnitType_MusicDevice)
    juce_generate_juce_header(${NAME})
    target_sources(${NAME} PRIVATE ${DRUM_SOURCES})
    target_compile_definitions(${NAME} PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 ${DEFS})
    target_link_libraries(${NAME} PRIVATE ${ASSETS} juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
    if(HYPERCRUSH_TESTS)
        juce_add_console_app(${NAME}Tests PRODUCT_NAME "${NAME}Tests")
        juce_generate_juce_header(${NAME}Tests)
        target_sources(${NAME}Tests PRIVATE Tests/Main.cpp ${DRUM_SOURCES})
        target_compile_definitions(${NAME}Tests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 ${DEFS})
        target_link_libraries(${NAME}Tests PRIVATE ${ASSETS} juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
        add_test(NAME ${NAME} COMMAND ${NAME}Tests)
    endif()
endfunction()

add_drums(HyperBeat HyperStaq HStq HBet AnimeAssets "BOTANICA=0;SKIN_PAPER=0")
add_drums(Seedpod Anthesis Anth Sdpd PaperAssets "BOTANICA=1;SKIN_PAPER=1")

# VTB3 (docs/vtb3/SPEC.md). Source lists are split by owner so that parallel work touches
# separate blocks: core/engine/state/processor, sequencer (source/seq), Voice (source/dsp), editor.

set(VTB3_CORE_SOURCES
    source/PluginProcessor.cpp
    source/PluginProcessor.h
    source/Parameters.cpp
    source/Parameters.h
    source/core/Instrumentation.h
    source/core/PanelEvent.h
    source/core/SequencerInterface.h
    source/core/Types.h
    source/core/VoiceInterface.h
    source/engine/Engine.cpp
    source/engine/Engine.h
    source/engine/EventOrder.cpp
    source/engine/EventOrder.h
    source/engine/PanelEventQueue.h
    source/engine/PanelInput.cpp
    source/engine/PanelInput.h
    source/engine/Snapshot.h
    source/engine/TripleBuffer.h
    source/state/StateCodec.cpp
    source/state/StateCodec.h)

# Sequencer (spec 7.0 to 7.11): source/seq only.
set(VTB3_SEQ_SOURCES
    source/seq/Memory.cpp
    source/seq/Memory.h
    source/seq/MemoryImage.h
    source/seq/Sequencer.cpp
    source/seq/Sequencer.h
    source/seq/SequencerLeds.cpp
    source/seq/SequencerPanel.cpp)

# Voice (Appendix A, B; R-V, R-PAR-1): source/dsp only.
set(VTB3_DSP_SOURCES
    source/dsp/Circuit.h
    source/dsp/CutoffControl.cpp
    source/dsp/CutoffControl.h
    source/dsp/Decimator.cpp
    source/dsp/Decimator.h
    source/dsp/Filter.cpp
    source/dsp/Filter.h
    source/dsp/GateEnvelope.cpp
    source/dsp/GateEnvelope.h
    source/dsp/Linear.h
    source/dsp/Oscillator.cpp
    source/dsp/Oscillator.h
    source/dsp/Trimmers.h
    source/dsp/Voice.cpp
    source/dsp/Voice.h)

# Panel editor (spec 5, 11): source/editor only.
set(VTB3_EDITOR_SOURCES
    source/editor/KeyMap.h
    source/editor/Overlays.cpp
    source/editor/Overlays.h
    source/editor/PanelControls.cpp
    source/editor/PanelControls.h
    source/editor/PanelEditor.cpp
    source/editor/PanelEditor.h
    source/editor/PanelLayout.h
    source/editor/PanelView.cpp
    source/editor/PanelView.h)

add_template_plugin(VTB3
    PRODUCT_NAME "VTB3"
    VERSION      0.1.0
    PLUGIN_CODE  Vtb3
    TYPE         instrument
    # Bus layout (main mono/stereo + optional stereo CV/Gate output, R-OUT-2): see
    # createBusesProperties() and isBusesLayoutSupported() in source/PluginProcessor.cpp
    SOURCES
        ${VTB3_CORE_SOURCES}
        ${VTB3_SEQ_SOURCES}
        ${VTB3_DSP_SOURCES}
        ${VTB3_EDITOR_SOURCES})

# The computer-key map of the Panel needs keyboard focus (spec 5.2, 15).
set_target_properties(VTB3 PROPERTIES JUCE_EDITOR_WANTS_KEYBOARD_FOCUS TRUE)

if(TEMPLATE_BUILD_TESTS)
    set(VTB3_SUPPORT_TESTS
        tests/support/AllocationCounter.cpp
        tests/support/AllocationCounter.h
        tests/support/Fixtures.h
        tests/support/Measure.h
        tests/support/ProbeRecorder.h
        tests/support/TestController.cpp
        tests/support/TestController.h
        tests/MeasureTests.cpp
        tests/SupportTests.cpp)

    set(VTB3_CORE_TESTS
        tests/VTB3Tests.cpp
        tests/EngineTests.cpp
        tests/StateTests.cpp
        tests/NonFunctionalTests.cpp)

    # Sequencer agent (rules 7.0 to 7.10).
    set(VTB3_SEQ_TESTS
        tests/SeqTestSupport.h
        tests/SeqGestureTests.cpp
        tests/SeqModeRunTests.cpp
        tests/SeqClockTests.cpp
        tests/SeqPlaybackTests.cpp
        tests/SeqPatternWriteTests.cpp
        tests/SeqTapWriteTests.cpp
        tests/SeqPatternPlayTests.cpp
        tests/SeqTrackTests.cpp
        tests/SeqLedTests.cpp)

    # Voice agent (Appendix A/B, R-V, R-PAR, N-4, N-10).
    set(VTB3_VOICE_TESTS
        tests/VoiceRig.h
        tests/VoiceChecks.h
        tests/VoicePitchTests.cpp
        tests/VoiceFilterTests.cpp
        tests/VoiceEnvelopeTests.cpp
        tests/VoiceCalibrationTests.cpp
        tests/VoiceOutputTests.cpp
        tests/VoicePluginTests.cpp)

    # Later slices (MIDI, outputs, edge cases, flows, editor).
    set(VTB3_LATER_TESTS
        tests/MidiTests.cpp
        tests/EdgeCaseTests.cpp
        tests/FlowTests.cpp
        tests/EditorTests.cpp)

    # Hardening: the hidden [.demo] test that writes docs/vtb3/demo.wav (KICKOFF step 6).
    set(VTB3_HARDENING_TESTS
        tests/DemoRenderTests.cpp)

    # The template's aliasing regression check (AudioPluginsCore tmpl_test/Aliasing.h).
    set(VTB3_ALIASING_TESTS
        tests/AliasingTests.cpp)
    set_source_files_properties(tests/DemoRenderTests.cpp PROPERTIES
        COMPILE_DEFINITIONS "VTB3_DEMO_WAV_PATH=\"${PROJECT_SOURCE_DIR}/docs/vtb3/demo.wav\"")

    template_add_plugin_tests(VTB3 SOURCES
        ${VTB3_SUPPORT_TESTS}
        ${VTB3_CORE_TESTS}
        ${VTB3_SEQ_TESTS}
        ${VTB3_VOICE_TESTS}
        ${VTB3_LATER_TESTS}
        ${VTB3_HARDENING_TESTS}
        ${VTB3_ALIASING_TESTS})

    # AC-N-2.1: wall-clock test, hidden from the `unit` discovery by its [.perf] tag, Release only,
    # never with sanitizers.
    if(NOT TEMPLATE_ENABLE_SANITIZERS)
        add_test(NAME "VTB3Tests: AC-N-2.1 perf" COMMAND VTB3Tests "[.perf]" CONFIGURATIONS Release)
        set_tests_properties("VTB3Tests: AC-N-2.1 perf" PROPERTIES LABELS perf RUN_SERIAL TRUE)
    endif()
endif()

# AC-N-5.1: an ID-named CTest entry for the template's pluginval tests. The pluginval tests become
# the setup of a fixture that this entry requires, so it runs them (once) and fails ("Not Run") when
# either fails: `ctest -R AC-N-5.1` or `ctest -L pluginval`.
set(VTB3_PLUGINVAL_TESTS)
foreach(format VST3 LV2)
    if(TEST "pluginval: VTB3 ${format}")
        list(APPEND VTB3_PLUGINVAL_TESTS "pluginval: VTB3 ${format}")
    endif()
endforeach()
if(VTB3_PLUGINVAL_TESTS)
    set_tests_properties(${VTB3_PLUGINVAL_TESTS} PROPERTIES FIXTURES_SETUP VTB3_pluginval)
    add_test(NAME "VTB3: AC-N-5.1 the template's pluginval tests pass for VTB3" COMMAND ${CMAKE_COMMAND} -E true)
    set_tests_properties("VTB3: AC-N-5.1 the template's pluginval tests pass for VTB3" PROPERTIES
        LABELS pluginval
        FIXTURES_REQUIRED VTB3_pluginval)
endif()

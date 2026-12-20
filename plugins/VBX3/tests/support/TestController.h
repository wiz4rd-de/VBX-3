#pragma once

// The UI-independent controller of N-13 for tests. It renders the real VBX3AudioProcessor through
// the template's OfflineRenderer and drives the Panel through the processor's PanelInput (the same
// code path as the editor), with explicit sample positions.
//
// Positions are absolute samples since the controller was created (= time zero of the first
// prepare). Schedule input first, then render past it:
//
//   TestController c;                         // Fresh: 48 kHz, blocks of 64, stereo + CV/Gate
//   c.press(Control::runStop, 1000);          // down at 1000, up at 1240
//   c.render(48000);
//   CHECK(c.state().running);

#include "../../source/PluginProcessor.h"

#include <tmpl_test/OfflineRenderer.h>

#include <functional>
#include <memory>
#include <vector>

namespace vbx3::test
{

struct ControllerOptions
{
    double sampleRate = 48000.0;
    std::vector<int> blockSizes { 64 };
    bool monoMain = false;
    bool cvGateBus = true;
    /** Parameter values set before prepare (id, plain value). */
    std::vector<std::pair<juce::String, float>> initialParameters;
};

class TestController
{
public:
    static constexpr int pressLength = 240; ///< "Press X": up 240 samples (5 ms at 48 kHz) later

    explicit TestController(ControllerOptions options = {});
    ~TestController();

    VBX3AudioProcessor& processor() noexcept { return *plugin; }
    tmpl_test::OfflineRenderer& renderer() noexcept { return *offline; }
    double sampleRate() const noexcept { return options.sampleRate; }

    /** The next sample to be rendered. */
    juce::int64 now() const noexcept { return offline->getSamplesRendered(); }

    /** Samples for a duration, rounded up (first sample at or after the time). */
    juce::int64 samples(double seconds) const;

    // ---- Panel input (N-13 item 1) ------------------------------------------------------------------
    void press(Control control, juce::int64 at, int holdSamples = pressLength);
    void hold(Control control, juce::int64 at);    ///< pointer down
    void release(Control control, juce::int64 at); ///< pointer up
    void latch(Control control, juce::int64 at);   ///< Shift-click on an unlatched control
    void unlatch(Control control, juce::int64 at); ///< click on a latched control
    void keyDown(Control control, juce::int64 at);
    void keyUp(Control control, juce::int64 at);
    void loseFocus(juce::int64 at);
    void openOverlay(juce::int64 at);
    void closeEditor(juce::int64 at);

    // ---- MIDI ----------------------------------------------------------------------------------------
    void midi(const juce::MidiMessage& message, juce::int64 at);
    void noteOn(int note, int velocity, juce::int64 at);
    void noteOff(int note, juce::int64 at);

    // ---- Parameters (N-13 item 2): take effect at the next block start, i.e. at now() ----------------
    void setParameter(const juce::ParameterID& id, float plainValue);

    // ---- Rendering ---------------------------------------------------------------------------------
    /** Renders numSamples and returns all output channels of that segment. */
    juce::AudioBuffer<float> render(int numSamples, bool bypassed = false);
    juce::AudioBuffer<float> renderUntil(juce::int64 sample, bool bypassed = false);

    /** Re-prepare (E-22). Time zero restarts in the plugin; now() keeps counting. */
    void reprepare(double sampleRate, std::vector<int> blockSizes);

    /** Host play-head, installed on first use (without it the processor has no play-head). */
    tmpl_test::ScriptedPlayHead& playHead();

    void setInstrumentation(Instrumentation* instrumentation);

    // ---- Observation (N-8 per-block Probes) --------------------------------------------------------
    Snapshot snapshot();
    SequencerState state();
    LedArray leds();
    Memory memory();
    PanelState panel();

    // ---- Memory access (N-13 item 3), Memory Reset (item 8), editor scale (item 9) -------------------
    void editMemory(const std::function<void(Memory&, PanelState&)>& edit);
    void writePattern(int group, Section section, int number, const Pattern& pattern);
    Pattern pattern(int group, Section section, int number);
    void writeMeasure(int track, int measureNumber, const Measure& measure);
    void setDcMeasure(int track, int measureNumber);
    void setSegnoMeasure(int track, int measureNumber);
    void confirmMemoryReset();
    void setEditorScale(double percent);

private:
    struct Action
    {
        juce::int64 at = 0;
        std::function<void(int offset)> run;
    };

    void schedule(juce::int64 at, std::function<void(int offset)> run);
    void runActions(juce::int64 blockStart, int blockSize);

    ControllerOptions options;
    std::unique_ptr<VBX3AudioProcessor> plugin;
    std::unique_ptr<tmpl_test::OfflineRenderer> offline;
    std::unique_ptr<tmpl_test::ScriptedPlayHead> scriptedPlayHead;
    std::vector<Action> actions; // sorted by `at`, stable
    juce::MidiBuffer scheduledMidi; // absolute positions
};

} // namespace vbx3::test

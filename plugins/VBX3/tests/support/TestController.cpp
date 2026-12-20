#include "TestController.h"

#include <cmath>
#include <stdexcept>

namespace vbx3::test
{

namespace
{
juce::AudioProcessor::BusesLayout makeBuses(const ControllerOptions& options)
{
    juce::AudioProcessor::BusesLayout layout;
    layout.outputBuses.add(options.monoMain ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo());
    layout.outputBuses.add(options.cvGateBus ? juce::AudioChannelSet::stereo() : juce::AudioChannelSet::disabled());
    return layout;
}
} // namespace

TestController::TestController(ControllerOptions optionsToUse)
    : options(std::move(optionsToUse)), plugin(std::make_unique<VBX3AudioProcessor>())
{
    for (const auto& [id, value] : options.initialParameters)
        tmpl_test::setParameter(*plugin, id, value);

    offline = std::make_unique<tmpl_test::OfflineRenderer>(*plugin, makeBuses(options), options.sampleRate,
                                                           options.blockSizes);
    offline->setBeforeBlockCallback([this](juce::int64 blockStart, int blockSize) { runActions(blockStart, blockSize); });
}

TestController::~TestController()
{
    offline.reset();
    plugin.reset();
}

juce::int64 TestController::samples(double seconds) const
{
    return static_cast<juce::int64>(std::ceil(seconds * options.sampleRate - 1e-9));
}

void TestController::schedule(juce::int64 at, std::function<void(int offset)> run)
{
    if (at < now())
        throw std::invalid_argument("cannot schedule input in the past");
    auto it = std::upper_bound(actions.begin(), actions.end(), at,
                               [](juce::int64 position, const Action& a) { return position < a.at; });
    actions.insert(it, Action { at, std::move(run) });
}

void TestController::runActions(juce::int64 blockStart, int blockSize)
{
    std::size_t done = 0;
    while (done < actions.size() && actions[done].at < blockStart + blockSize)
    {
        actions[done].run(static_cast<int>(actions[done].at - blockStart));
        ++done;
    }
    actions.erase(actions.begin(), actions.begin() + static_cast<std::ptrdiff_t>(done));
}

void TestController::press(Control control, juce::int64 at, int holdSamples)
{
    hold(control, at);
    release(control, at + holdSamples);
}

void TestController::hold(Control control, juce::int64 at)
{
    schedule(at, [this, control](int offset) { plugin->getPanelInput().pointerDown(control, false, offset); });
}

void TestController::release(Control control, juce::int64 at)
{
    schedule(at, [this, control](int offset) { plugin->getPanelInput().pointerUp(control, offset); });
}

void TestController::latch(Control control, juce::int64 at)
{
    schedule(at, [this, control](int offset) { plugin->getPanelInput().pointerDown(control, true, offset); });
}

void TestController::unlatch(Control control, juce::int64 at)
{
    schedule(at,
             [this, control](int offset)
             {
                 auto& input = plugin->getPanelInput();
                 if (input.isLatched(control))
                     input.pointerDown(control, false, offset);
             });
}

void TestController::keyDown(Control control, juce::int64 at)
{
    schedule(at, [this, control](int offset) { plugin->getPanelInput().keyDown(control, offset); });
}

void TestController::keyUp(Control control, juce::int64 at)
{
    schedule(at, [this, control](int offset) { plugin->getPanelInput().keyUp(control, offset); });
}

void TestController::loseFocus(juce::int64 at)
{
    schedule(at, [this](int offset) { plugin->getPanelInput().focusLost(offset); });
}

void TestController::openOverlay(juce::int64 at)
{
    schedule(at, [this](int offset) { plugin->getPanelInput().overlayOpened(offset); });
}

void TestController::closeEditor(juce::int64 at)
{
    schedule(at, [this](int offset) { plugin->getPanelInput().editorClosed(offset); });
}

void TestController::midi(const juce::MidiMessage& message, juce::int64 at)
{
    if (at < now())
        throw std::invalid_argument("cannot schedule MIDI in the past");
    scheduledMidi.addEvent(message, static_cast<int>(at));
}

void TestController::noteOn(int note, int velocity, juce::int64 at)
{
    midi(juce::MidiMessage::noteOn(1, note, static_cast<juce::uint8>(velocity)), at);
}

void TestController::noteOff(int note, juce::int64 at) { midi(juce::MidiMessage::noteOff(1, note), at); }

void TestController::setParameter(const juce::ParameterID& id, float plainValue)
{
    tmpl_test::setParameter(*plugin, id.getParamID(), plainValue);
}

juce::AudioBuffer<float> TestController::render(int numSamples, bool bypassed)
{
    const auto start = now();
    juce::MidiBuffer segment;
    segment.addEvents(scheduledMidi, static_cast<int>(start), numSamples, -static_cast<int>(start));
    return offline->render({}, segment, numSamples, bypassed);
}

juce::AudioBuffer<float> TestController::renderUntil(juce::int64 sample, bool bypassed)
{
    return render(static_cast<int>(std::max<juce::int64>(0, sample - now())), bypassed);
}

void TestController::reprepare(double sampleRate, std::vector<int> blockSizes)
{
    options.sampleRate = sampleRate;
    options.blockSizes = blockSizes;
    offline->reprepare(sampleRate, std::move(blockSizes));
}

tmpl_test::ScriptedPlayHead& TestController::playHead()
{
    if (scriptedPlayHead == nullptr)
    {
        scriptedPlayHead = std::make_unique<tmpl_test::ScriptedPlayHead>();
        offline->setPlayHead(scriptedPlayHead.get());
    }
    return *scriptedPlayHead;
}

void TestController::setInstrumentation(Instrumentation* instrumentation)
{
    plugin->setInstrumentation(instrumentation);
}

Snapshot TestController::snapshot()
{
    auto s = std::make_unique<Snapshot>();
    plugin->copySnapshot(*s);
    return *s;
}

SequencerState TestController::state() { return snapshot().state; }
LedArray TestController::leds() { return snapshot().leds; }
Memory TestController::memory() { return snapshot().memory; }
PanelState TestController::panel() { return snapshot().panel; }

void TestController::editMemory(const std::function<void(Memory&, PanelState&)>& edit)
{
    auto s = std::make_unique<Snapshot>();
    plugin->copySnapshot(*s);
    const PanelState before = s->panel;
    edit(s->memory, s->panel);
    // The Panel state is replaced only if the edit changed it, so that a Memory-only edit never
    // writes back a Panel state that events still in the queue are about to change (D-17).
    if (s->panel == before)
        plugin->writeMemoryForTesting(s->memory);
    else
        plugin->writeMemoryForTesting(s->memory, s->panel);
}

void TestController::writePattern(int group, Section section, int number, const Pattern& p)
{
    editMemory([&](Memory& m, PanelState&) { m.pattern(group, section, number) = p; });
}

Pattern TestController::pattern(int group, Section section, int number)
{
    return memory().pattern(group, section, number);
}

void TestController::writeMeasure(int track, int measureNumber, const Measure& measure)
{
    editMemory([&](Memory& m, PanelState&) { m.measure(track, measureNumber) = measure; });
}

void TestController::setDcMeasure(int track, int measureNumber)
{
    editMemory([&](Memory& m, PanelState&) { m.track(track).dcMeasure = static_cast<std::uint16_t>(measureNumber); });
}

void TestController::setSegnoMeasure(int track, int measureNumber)
{
    editMemory([&](Memory& m, PanelState&)
               { m.track(track).segnoMeasure = static_cast<std::uint16_t>(measureNumber); });
}

void TestController::confirmMemoryReset() { plugin->resetMemory(); }

void TestController::setEditorScale(double percent) { plugin->setEditorScale(percent); }

} // namespace vbx3::test

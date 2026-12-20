// Engine plumbing: R-GEN-2 event order, PanelInput (5.2, R-KEY-2 cancel-releases), the event
// queue (E-28), images versus events (N-14), direct Memory access while unprepared, Probes and Hooks.

#include "../source/engine/EventOrder.h"
#include "../source/engine/PanelEventQueue.h"
#include "../source/engine/PanelInput.h"
#include "../source/engine/TripleBuffer.h"
#include "support/Fixtures.h"
#include "support/ProbeRecorder.h"
#include "support/TestController.h"

#include <catch2/catch_test_macros.hpp>

#include <vector>

using namespace vbx3;
using namespace vbx3::test;

namespace
{
PanelEvent event(Control control, PanelEventType type, int offset, std::uint64_t seq)
{
    PanelEvent e;
    e.control = control;
    e.type = type;
    e.sampleOffset = offset;
    e.seq = seq;
    return e;
}

constexpr std::uint32_t bit(Control c) { return std::uint32_t { 1 } << index(c); }

class RecordingSink final : public PanelEventSink
{
public:
    void pushPanelEvent(const PanelEvent& e) override { events.push_back(e); }
    std::vector<PanelEvent> events;
};
} // namespace

TEST_CASE("VBX3: simultaneous Panel events are ordered per R-GEN-2", "[engine][R-GEN-2]")
{
    using T = PanelEventType;
    std::vector<PanelEvent> events {
        event(Control::runStop, T::press, 5, 1),   event(Control::noteE, T::release, 5, 2),
        event(Control::noteC, T::press, 5, 3),     event(Control::function, T::release, 5, 4),
        event(Control::tap, T::press, 5, 5),       event(Control::function, T::press, 5, 6),
        event(Control::clear, T::press, 2, 7),     event(Control::pitchMode, T::press, 5, 8),
        event(Control::k9, T::cancelRelease, 5, 9), event(Control::back, T::press, 5, 10),
        event(Control::timeMode, T::press, 5, 11), event(Control::k200, T::press, 5, 12),
    };
    orderPanelEvents(events.data(), static_cast<int>(events.size()));

    std::vector<std::uint64_t> order;
    for (const auto& e : events)
        order.push_back(e.seq);

    // Sample 2 first. On sample 5: presses FUNCTION (keeps queue order with its own release: the
    // release seq 4 takes FUNCTION's first slot), PITCH MODE, K200, TAP, C, TIME MODE, BACK, RUN/STOP;
    // then releases FUNCTION (seq 6 moved there), K9, E.
    CHECK(order == std::vector<std::uint64_t> { 7, 4, 8, 12, 5, 3, 11, 10, 1, 6, 9, 2 });
}

TEST_CASE("VBX3: PanelInput combines pointer, latch and key holds (5.2)", "[engine][panel-input]")
{
    RecordingSink sink;
    PanelInput input(sink);
    using T = PanelEventType;

    SECTION("pointer press and release")
    {
        input.pointerDown(Control::tap);
        input.pointerUp(Control::tap);
        REQUIRE(sink.events.size() == 2);
        CHECK(sink.events[0].type == T::press);
        CHECK(sink.events[1].type == T::release);
    }

    SECTION("key and pointer overlap give one press and one release")
    {
        input.keyDown(Control::noteC);
        input.pointerDown(Control::noteC);
        input.keyDown(Control::noteC); // auto-repeat
        input.keyUp(Control::noteC);
        CHECK(input.isHeld(Control::noteC));
        input.pointerUp(Control::noteC);
        REQUIRE(sink.events.size() == 2);
        CHECK(sink.events[1].type == T::release);
    }

    SECTION("latch by Shift-click, unlatch by any click")
    {
        input.pointerDown(Control::function, true);
        input.pointerUp(Control::function);
        CHECK(input.isLatched(Control::function));
        CHECK(input.isHeld(Control::function));
        input.pointerDown(Control::function); // removes the latch, no pointer hold
        CHECK_FALSE(input.isHeld(Control::function));
        input.pointerUp(Control::function);
        REQUIRE(sink.events.size() == 2);
        CHECK(sink.events[0].type == T::press);
        CHECK(sink.events[1].type == T::release);
    }

    SECTION("focus loss cancels key holds only; the key must go up before it presses again")
    {
        input.keyDown(Control::noteC);
        input.pointerDown(Control::noteD);
        input.focusLost();
        CHECK_FALSE(input.isHeld(Control::noteC));
        CHECK(input.isHeld(Control::noteD));
        REQUIRE(sink.events.size() == 3);
        CHECK(sink.events[2].control == Control::noteC);
        CHECK(sink.events[2].type == T::cancelRelease);
        input.keyUp(Control::noteC);
        CHECK(sink.events.size() == 3);
        input.keyDown(Control::noteC);
        CHECK(sink.events.size() == 4);
    }

    SECTION("an overlay cancels pointer and key holds and keeps latches")
    {
        input.pointerDown(Control::tap);
        input.pointerDown(Control::clear, true);
        input.overlayOpened();
        CHECK_FALSE(input.isHeld(Control::tap));
        CHECK(input.isLatched(Control::clear));
        input.pointerUp(Control::tap); // the cancelled pointer goes up: nothing more
        REQUIRE(sink.events.size() == 3);
        CHECK(sink.events[2].type == T::cancelRelease);
    }

    SECTION("closing the editor cancels holds and removes latches")
    {
        input.pointerDown(Control::function, true);
        input.keyDown(Control::k9);
        input.editorClosed();
        CHECK_FALSE(input.isLatched(Control::function));
        CHECK_FALSE(input.isHeld(Control::function));
        CHECK_FALSE(input.isHeld(Control::k9));
        REQUIRE(sink.events.size() == 4);
        CHECK(sink.events[2].type == T::cancelRelease);
        CHECK(sink.events[3].type == T::cancelRelease);
    }
}

TEST_CASE("VBX3: event queue keeps 256 events and never drops the release of a queued press", "[engine][E-28]")
{
    PanelEventQueue queue;
    using T = PanelEventType;
    std::uint64_t seq = 0;
    REQUIRE(queue.push(event(Control::noteC, T::press, 0, ++seq)));
    for (int i = 0; i < 300; ++i)
    {
        queue.push(event(Control::tap, T::press, 0, ++seq));
        queue.push(event(Control::tap, T::release, 0, ++seq));
    }
    CHECK(queue.getNumReady() <= PanelEventQueue::eventCapacity + 1);
    CHECK(queue.push(event(Control::noteC, T::release, 0, ++seq)));

    PanelEvent e;
    PanelEvent last;
    int presses = 0, releases = 0;
    while (queue.pop(e))
    {
        if (e.control == Control::tap)
            (e.type == T::press ? presses : releases)++;
        last = e;
    }
    CHECK(presses == releases);
    CHECK(last.control == Control::noteC);
    CHECK(last.type == T::release);
}

TEST_CASE("AC-E-28.1 queued events wait while processBlock is not called; the release of C survives", "[engine]")
{
    // Pattern Write, Pitch Submode, so that C's press has an observable effect: it writes Pitch Entry 1
    // (R-PW-6). TAP presses there only sound and move the pointer (R-PW-7), so nothing else writes it.
    TestController c;
    c.setParameter(params::mode, static_cast<float>(Mode::patternWrite));
    c.press(Control::pitchMode, 128);
    c.render(640);
    REQUIRE(c.state().submode == Submode::pitch);
    REQUIRE(c.state().pitchPointer == 0);
    auto before = c.pattern(0, Section::A, 1);
    before.pitch[0] = PitchEntry { 7, false, true, true, false };
    c.writePattern(0, Section::A, 1, before);
    c.render(64);
    REQUIRE(c.pattern(0, Section::A, 1).pitch[0] == before.pitch[0]);

    auto& input = c.processor().getPanelInput();
    input.pointerDown(Control::noteC);
    for (int i = 0; i < 300; ++i)
    {
        input.pointerDown(Control::tap);
        input.pointerUp(Control::tap);
    }
    input.pointerUp(Control::noteC);

    // Processing resumes.
    c.render(64);
    CHECK((c.state().heldControls & bit(Control::noteC)) == 0);
    CHECK((c.state().heldControls & bit(Control::tap)) == 0);
    // C's press was applied, not dropped: Pitch Entry 1 is now C (R-PW-6).
    CHECK(c.pattern(0, Section::A, 1).pitch[0] == PitchEntry {});
    // The TAP pairs that fitted moved the pointer (R-PW-7): C's press and 128 pairs fill the 256 event
    // slots (the 128th release uses a reserved slot); later presses were dropped with their releases.
    CHECK(c.state().pitchPointer == (1 + 128) % 16);
}

TEST_CASE("VBX3: Panel events reach the sequencer on their sample offset", "[engine]")
{
    TestController c;
    ProbeRecorder recorder(4096);
    c.setInstrumentation(&recorder);
    // The held-control bits show when events arrive.
    c.hold(Control::function, 100);
    c.render(64);
    CHECK((c.state().heldControls & bit(Control::function)) == 0);
    c.render(64);
    CHECK((c.state().heldControls & bit(Control::function)) != 0);
    c.release(Control::function, 300);
    c.render(512);
    CHECK((c.state().heldControls & bit(Control::function)) == 0);
    c.setInstrumentation(nullptr);

    REQUIRE(recorder.size() == 640);
    for (std::size_t i = 0; i < recorder.size(); ++i)
        REQUIRE(recorder.all()[i].sampleTime == static_cast<std::int64_t>(i));
}

TEST_CASE("VBX3: events queued before an image are applied before it (N-14)", "[engine][threading]")
{
    TestController c;
    c.render(64);
    auto& input = c.processor().getPanelInput();
    input.pointerDown(Control::noteC); // queued, seq n
    c.confirmMemoryReset();            // image, seq n + 1: releases everything
    input.pointerDown(Control::noteD); // queued, seq n + 2
    c.render(64);
    const auto held = c.state().heldControls;
    CHECK((held & bit(Control::noteC)) == 0);
    CHECK((held & bit(Control::noteD)) != 0);
}

TEST_CASE("VBX3: test Memory access keeps queued Panel changes unless asked, and applies R-TR-8 (D-17)",
          "[engine][threading]")
{
    TestController c;
    c.render(64);
    REQUIRE(c.state().selectedPattern == 1);

    SECTION("a Memory-only access does not write back a Panel state that queued events change")
    {
        auto& input = c.processor().getPanelInput();
        input.pointerDown(patternKey(3)); // queued before the image: selects Pattern 3 (R-SEL-1)
        input.pointerUp(patternKey(3));
        Pattern p;
        p.stepCount = 5;
        c.writePattern(1, Section::B, 4, p); // copies a snapshot taken before the selection
        c.render(64);
        CHECK(c.state().selectedPattern == 3);
        CHECK(c.pattern(1, Section::B, 4) == p);
    }

    SECTION("a Memory access that edits the Panel state replaces it")
    {
        c.editMemory([](Memory&, PanelState& panel) { panel.selectedPattern = 6; });
        c.render(64);
        CHECK(c.state().selectedPattern == 6);
    }

    SECTION("a current Measure past the Run-on Limit of the playing Track becomes 1")
    {
        c.setParameter(params::trackgroup, 7.0f); // Track 7: Run-on Limit 64
        c.render(64);
        c.editMemory([](Memory&, PanelState& panel) { panel.currentMeasure = 200; });
        c.render(64);
        CHECK(c.state().currentMeasure == 1);
        c.editMemory([](Memory&, PanelState& panel) { panel.currentMeasure = 64; });
        c.render(64);
        CHECK(c.state().currentMeasure == 64);
    }

    SECTION("an access while a state load is pending keeps the load's Panel state")
    {
        juce::MemoryBlock state;
        {
            VBX3AudioProcessor source;
            source.getPanelInput().pointerDown(patternKey(5));
            source.getPanelInput().pointerUp(patternKey(5));
            source.getStateInformation(state);
        }
        c.processor().setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        Pattern p;
        p.stepCount = 9;
        c.writePattern(2, Section::A, 2, p);
        c.render(64);
        CHECK(c.state().selectedPattern == 5);
        CHECK(c.pattern(2, Section::A, 2) == p);
    }
}

TEST_CASE("VBX3: while not prepared, Panel events and images act on Memory directly (E-28)", "[engine][threading]")
{
    VBX3AudioProcessor processor;
    processor.getPanelInput().pointerDown(Control::noteE);
    Snapshot snapshot;
    processor.copySnapshot(snapshot);
    CHECK((snapshot.state.heldControls & bit(Control::noteE)) != 0);

    Memory memory = makeDemoMemory();
    memory.pattern(2, Section::B, 3).stepCount = 7;
    processor.writeMemoryForTesting(memory, PanelState {});
    processor.copySnapshot(snapshot);
    CHECK(snapshot.memory == memory);
    CHECK(snapshot.appliedImageSeq > 0);
}

TEST_CASE("VBX3: Memory Reset restores the demo content and keeps the editor scale", "[engine]")
{
    TestController c;
    c.writePattern(0, Section::A, 1, Pattern {});
    c.setEditorScale(80.0);
    c.render(64);
    CHECK(c.memory() != makeDemoMemory());
    c.confirmMemoryReset();
    c.render(64);
    CHECK(c.memory() == makeDemoMemory());
    CHECK(c.panel() == PanelState {});
    CHECK(c.processor().getEditorScale() == 80.0);
}

TEST_CASE("VBX3: Probes and Hooks reach the Instrumentation for every sample", "[engine][probes]")
{
    TestController c;
    ProbeRecorder recorder(1000, 100, 300);
    int hookCalls = 0;
    recorder.hooks = [&](std::int64_t, VoiceHooks& hooks)
    {
        ++hookCalls;
        CHECK_FALSE(hooks.freezeEnvelopes); // starts all-off on every sample
        hooks.freezeEnvelopes = true;
    };
    c.setInstrumentation(&recorder);
    c.render(1000);
    c.setInstrumentation(nullptr);

    CHECK(hookCalls == 1000);
    REQUIRE(recorder.size() == 200);
    CHECK(recorder.all().front().sampleTime == 100);
    CHECK(recorder.all().front().cvBus == 0.2f);
    CHECK(recorder.all().front().voice.cv == 2.0f);
}

TEST_CASE("VBX3: TripleBuffer hands over the latest published value", "[engine][threading]")
{
    TripleBuffer<int> buffer(0);
    CHECK_FALSE(buffer.acquire());
    CHECK(buffer.readBuffer() == 0);
    buffer.writeBuffer() = 1;
    buffer.publish();
    buffer.writeBuffer() = 2;
    buffer.publish();
    CHECK(buffer.acquire());
    CHECK(buffer.readBuffer() == 2);
    CHECK_FALSE(buffer.acquire());
    buffer.writeBuffer() = 3;
    buffer.publish();
    CHECK(buffer.acquire());
    CHECK(buffer.readBuffer() == 3);
}

TEST_CASE("VBX3: re-prepare restarts time zero and keeps Memory (E-22)", "[engine]")
{
    TestController c;
    c.writePattern(1, Section::B, 2, fixtures::d3());
    c.render(1000);
    CHECK(c.snapshot().sampleTime == 1000);
    c.reprepare(96000.0, { 128 });
    CHECK(c.snapshot().sampleTime == 0);
    c.render(256);
    CHECK(c.snapshot().sampleTime == 256);
    CHECK(c.pattern(1, Section::B, 2) == fixtures::d3());
}

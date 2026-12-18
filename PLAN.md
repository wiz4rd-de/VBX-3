# VTB3 implementation plan

Normative source: `docs/vtb3/SPEC.md`. Decisions: `DECISIONS.md`. This file is the task list and the
architecture contract for parallel work. Status as of the foundation commit (slice 1).

## 1. Vertical slices

Order of KICKOFF step 1. "Owner" names the work stream that does it (see 3).

| # | Slice | Rules | Acceptance criteria | Owner | Status |
|---|---|---|---|---|---|
| 1 | Scaffold, parameters, state format, engine, threading, test interface | 4.1 to 4.5, R-OUT-2, R-OUT-3, R-STATE-1, R-STATE-2 (format and validation), R-GEN-1/2 (event transport and order), N-8, N-9, N-13, N-14, E-28 | AC-R-PAR-1.2, AC-R-OUT-3.1, AC-R-STATE-1.1, AC-R-STATE-2.2, AC-R-STATE-2.1 (part), AC-N-9.1, AC-N-14.1, AC-E-28.1, AC-N-3.1 and AC-N-2.1 infrastructure | Core | done |
| 2 | Pitch CV, oscillator, wave shaper | A.1 to A.5, A.13, R-V-1, R-V-3, R-V-4, R-PAR-1 (smoothers) | AC-R-V-1.1, AC-R-V-3.1, AC-R-V-4.1 | Voice | done |
| 3 | Filter and cutoff control, trimmers | A.6, A.7, B.1, B.2, R-V-5 to R-V-9, R-V-16 | AC-R-V-5.1, 6.1, 6.2, 7.1, 8.1, 9.1, 16.1 | Voice | done |
| 4 | Envelopes, accent, amplifier, output | A.8 to A.11, R-V-10, 11, 14, 15, 17, R-PAR-1, R-OUT-1 (signal) | AC-R-V-10.1, 11.1, 14.1, 15.1, 17.1, AC-R-PAR-1.1, AC-R-PAR-1.3 | Voice | done |
| 5 | Gate conditioning and slide; determinism, rates, aliasing | A.3 slide, A.9 gate/trigger, R-V-2, 12, 13, 18, 19, 20, N-1, N-4, N-10 | AC-R-V-2.1, 12.1, 13.1, 18.1, 19.1, 20.1, AC-N-1.1, AC-N-4.1, AC-N-10.1 | Voice | done |
| 6 | Clock and pattern playback, Pattern Play, LEDs | 7.1, R-CLK-1, R-CLK-4, 7.3, 7.6, 7.10, E-1 to E-7, E-22, E-24, E-29 | AC-R-MODE-*, SEL-*, RUN-1/2, CLK-1.*, CLK-4.1, SEQ-*, PP-*, LED-* (Pattern modes), AC-E-2.1, 3.1, 7.1, 8.1, 22.1, 24.1, 29.1 | Seq | planned |
| 7 | Pattern Write and tap write, gestures | 7.0, 7.4, 7.5, E-8 to E-11, E-18, E-19 | AC-R-GEN-2.1, KEY-*, PW-*, TAPW-*, AC-E-18.1, 19.1 | Seq | planned |
| 8 | Track Write and Track Play | 7.7 to 7.9, E-12 to E-16 | AC-R-TR-*, TW-*, TP-*, LED-* (Track modes), AC-E-14.1, 15.1 | Seq | planned |
| 9 | MIDI and host sync, outputs | 7.11, R-CLK-2, R-CLK-3, R-RUN-3 (MIDI part), R-OUT-1, R-OUT-2 (bus values), R-OUT-4, E-20, E-21, E-25 | AC-R-MIDI-*, AC-R-CLK-2.*, 3.*, AC-R-RUN-3.1, AC-R-OUT-1.1, 2.1, 4.1, AC-E-20.1, 21.1, AC-F-10.1 | Seq (R-CLK-2/3), MIDI/IO | planned |
| 10 | State load effects and Memory Reset | R-STATE-2 (Stop, cancel-release, CPU Gate off), F-9, F-11, E-23 | AC-R-STATE-2.1 (rest), AC-F-9.1, 9.2, AC-F-11.1 | Core + Seq | planned |
| 11 | Panel editor | 5, 11, R-KEY-2 (editor side), N-7, F-1 to F-8 flows | AC-R-GEN-1.1, AC-N-7.1, 7.2, 7.3, AC-F-1.1 to 8.1 | Panel | planned |
| 12 | Hardening | N-1 to N-5, N-10, N-12; demo.wav; README; REPORT | AC-N-2.1, 3.1, 5.1 (re-verify), sanitizer run, Standalone check | Hardening | planned |

## 2. Architecture

All product code is in `plugins/VTB3/source/`. DSP (`dsp/`) and sequencer (`seq/`) code is plain C++20
(no JUCE at all), so both can be unit tested directly. Only the engine (MIDI buffer), the state codec
and the processor use JUCE; only the editor uses JUCE GUI.

```
source/
  core/Types.h               Control, Mode, Submode, SyncSource, Waveform, Section, Led, LedState
  core/PanelEvent.h          PanelEvent {seq, sampleOffset, control, type(press/release/cancelRelease)}
  core/VoiceInterface.h      ControlFrame, VoiceParameters, VoiceOutput, VoiceHooks, VoiceProbes
  core/SequencerInterface.h  TransportInfo, SequencerBlockInput, SequencerState, SequencerSampleProbes
  core/Instrumentation.h     ProbeFrame, Instrumentation (runtime hook for Probes and Hooks)
  seq/Memory.h/.cpp          Pattern, PitchEntry, Measure, TrackMarkers, Memory, PanelState, demo content
  seq/MemoryImage.h          MemoryImage {seq, kind (stateLoad/memoryReset/memoryAccess), Memory, PanelState}
  seq/Sequencer.h/.cpp       emulated CPU (7.0 to 7.11, Clock, Service Tick edges, LEDs)   [Seq]
  dsp/Voice.h/.cpp           circuit model (Appendix A/B, R-V, R-PAR-1)                     [Voice]
  engine/Engine.h/.cpp       per-sample driver of Sequencer and Voice
  engine/EventOrder.h/.cpp   R-GEN-2 ordering of one block's events
  engine/PanelEventQueue.h   SPSC queue with the E-28 capacity rules
  engine/PanelInput.h/.cpp   5.2 hold logic (pointer, latch, key; cancel-releases); message thread
  engine/TripleBuffer.h      lock-free latest-value exchange (snapshot and image mailbox)
  engine/Snapshot.h          what the audio thread publishes after each block
  state/StateCodec.h/.cpp    R-STATE-1/2 encode, decode, validate
  Parameters.h/.cpp          spec 4.5 parameters with value text and parsing
  PluginProcessor.h/.cpp     buses, lifecycle, threading glue, state, test interface
  editor/                    Panel editor                                                   [Panel]
```

### 2a. Voice (Appendix A/B, R-V-*, R-PAR-1)

The Voice owns everything analog from the DAC onward. It receives, per host sample, the logic-level
outputs of the CPU and produces the main output sample and the CV/Gate bus voltages.

```cpp
// core/VoiceInterface.h
struct ControlFrame {            // per sample, from the sequencer
    std::uint8_t dacCode = 23;   // Latched DAC code 0..63; V_DAC = (code + 1) / 12
    bool accent = false;         // Latched Accent bit
    bool cpuGate = false;        // CPU Gate (logic)
    bool slideLine = false;      // Slide Line: C35 connected (A.3)
    bool latchEvent = false;     // true on the sample a Latch takes effect
};
struct VoiceParameters { float tuning, cutoff, resonance, envmod, decay, accent, volume; Waveform waveform; };
struct VoiceOutput { float main; float cvVolts; float gateVolts; };   // main = jack volts / 6.5
struct VoiceHooks { bool replaceVin; double vin; bool holdVcfin; double vcfin;
                    bool replaceVcfout; double vcfout; bool freezeEnvelopes; };   // H1..H4
struct VoiceProbes { float cv, gate, saw, sqr, vcfin, ladder, vcfout, resw, env, ce, iF, vC13,
                     iVeg, iAcc, iCtl, v3, mixout, waveformMix; std::array<float, 7> smoothed; };

// dsp/Voice.h
class Voice {
public:
    void prepare(double hostSampleRate, const VoiceParameters& current);   // A.13 DC point, snap smoothers
    void setParameters(const VoiceParameters& target) noexcept;           // block start; smoothing inside
    VoiceOutput process(const ControlFrame&, const VoiceHooks* hooksOrNull,
                        VoiceProbes* probesOrNull) noexcept;               // one host sample
};
```

- The Voice agent may add any files under `source/dsp/` (oversampling, ladder solver, envelopes, trimmer
  constants) and lists them in `VTB3_DSP_SOURCES`. `prepare` may allocate; `process` must not.
- R-PAR-1 smoothing lives in the Voice: `setParameters` gives the new targets at sample 0 of a block.
- Probes are written only when `probes != nullptr` (values in V and A). Hooks are applied only when
  `hooks != nullptr`.
- Placeholder now: `main = 0`, `cvVolts = V_DAC` (no slide), `gateVolts = cpuGate ? 11.85 : 0`.

### 2b. Sequencer (Memory, Panel state, 7.0 to 7.11, Clock, LEDs, MIDI)

```cpp
// seq/Sequencer.h
class Sequencer {
public:
    Sequencer() noexcept;                                   // Fresh: defaults + demo content
    void prepare(double sampleRate, bool firstPrepare) noexcept;   // E-22 re-prepare semantics
    const Memory& memory() const noexcept;  const PanelState& panelState() const noexcept;
    std::uint64_t memoryRevision() const noexcept;          // bump on every Memory/Panel change
    void applyImage(const MemoryImage&) noexcept;           // stateLoad / memoryReset: R-STATE-2, F-9
                                                            // memoryAccess: replace only (N-13 item 3)
    void beginBlock(const SequencerBlockInput&) noexcept;   // sample 0: mode, trackgroup, sync, tempo, transport
    void handlePanelEvent(const PanelEvent&) noexcept;      // already in R-GEN-2 order
    void handleMidi(const std::uint8_t* data, int size) noexcept;   // raw bytes, buffer order
    ControlFrame processSample(SequencerSampleProbes* probesOrNull) noexcept;  // Tick + edges, then ++time
    void fillState(SequencerState&) const noexcept;         // per-block state Probes (N-8)
    void fillLeds(LedArray&) const noexcept;                // 21 LEDs at the current sample time
    std::int64_t sampleTime() const noexcept;               // samples since time zero
};
```

- Internal structure is the Seq agent's choice (suggested: `seq/Clock` for R-CLK-1..4 including the
  host Tick grid, `seq/EdgeScheduler` for Service Tick edges and R-SEQ-14 discards, `seq/PanelRules`,
  `seq/Playback`, `seq/TrackRules`, `seq/Leds`, `seq/MidiInput`), all under `source/seq/` and listed in
  `VTB3_SEQ_SOURCES`.
- Mutate Memory/Panel state only through `editMemory()` / `editPanel()` (they bump the revision used
  by the snapshot copy).
- The playing flag of the previous processed block (R-CLK-2) survives `prepare`.
- `SequencerState::heldControls` must keep reporting held controls (AC-E-28.1 uses it).
- Placeholder now: Memory, Panel state, images and held-control tracking are real; no rules, no Clock,
  no MIDI, LEDs all off, Mode follows the `mode` parameter.

### 2c. Engine (shared by the processor and the test controller)

`engine/Engine.h`: `Engine::process(const EngineBlock&)` runs one block:

1. sample 0: `voice.setParameters(...)`, `seq.beginBlock(...)` (parameters before Panel events, R-GEN-1);
   events whose sequence number is below that of a pending image, then the image (N-14);
2. for each sample i: Panel events with offset i (sorted by `orderPanelEvents`, R-GEN-2), MIDI events
   at i (buffer order), Hooks (`Instrumentation::hooksForSample`), `seq.processSample()` (Tick action
   then scheduled edges), `voice.process()`, outputs (main channels = `main`; CV/Gate bus = CV x 0.1,
   GATE / 12), `Instrumentation::recordSample(ProbeFrame)`.

The processor reads parameters and the play-head (R-CLK-3 availability rule in
`VTB3AudioProcessor::readTransport`), drains the queues, calls the engine, publishes the snapshot and
silences the outputs for `processBlockBypassed` (R-OUT-4). There are no block-sized buffers, so any
block size works in one pass (N-1, DECISIONS D-9).

### 2d. Threading (N-14)

| Path | Mechanism |
|---|---|
| Panel events, message thread to audio thread | `PanelEventQueue` (SPSC, 256 + reserve, E-28 rules); applied at their `sampleOffset` (editor: 0) |
| Memory images (state load, Memory Reset, test Memory access) | `TripleBuffer<MemoryImage>` mailbox, applied at the next block's sample 0; producers serialised by `nonAudioMutex` |
| Snapshot, audio thread to readers | `TripleBuffer<Snapshot>` published after every block; readers serialised by `nonAudioMutex` |
| Pending image | kept by the processor until `Snapshot::appliedImageSeq` acknowledges it; `getStateInformation` and `copySnapshot` read it meanwhile |
| Not prepared (before first prepare, after `releaseResources`) | events and images act on the Engine directly on the calling thread; queued items are applied in `prepareToPlay`/`releaseResources` |

The audio thread never takes `nonAudioMutex`. Events and images share one sequence counter.

### 2e. Probes (N-8) and Hooks H1..H4 (N-13)

`Instrumentation` (core/Instrumentation.h) is installed with `VTB3AudioProcessor::setInstrumentation()`
or `TestController::setInstrumentation()`. When null (always, in the plugin binaries) the engine pays
one pointer test per sample. Per-sample Probes come as `ProbeFrame {sampleTime, seq, voice, mainOut,
cvBus, gateBus}`; per-block Probes as `Snapshot::state` (`SequencerState`) and `Snapshot::leds`.
`tests/support/ProbeRecorder.h` records frames into pre-reserved storage and drives Hooks through a
`std::function<void(int64 sampleTime, VoiceHooks&)>`.

### 2f. Test controller (N-13)

`tests/support/TestController.h` renders the real processor through the harness `OfflineRenderer`
(default Fresh: 48 kHz, blocks of 64, stereo main, CV/Gate enabled). Input is scheduled at absolute
sample positions and delivered inside the block that contains it with the right `sampleOffset`, through
`PanelInput` (same path as the editor): `press` (down, up 240 samples later), `hold`, `release`, `latch`,
`unlatch`, `keyDown/keyUp`, `loseFocus`, `openOverlay`, `closeEditor`, `noteOn/noteOff/midi`.
`setParameter` takes effect at the next block start (`now()`). Memory access: `editMemory`,
`writePattern`, `writeMeasure`, `setDcMeasure`, `setSegnoMeasure`, `pattern`, `memory`, `panel`.
Also `confirmMemoryReset`, `setEditorScale`, `reprepare`, `playHead()` (scripted host transport),
`state()`, `leds()`, `snapshot()`. `tests/support/Fixtures.h` parses the spec's pattern notation
(`parsePattern("Cs G / N N")`) and holds the Appendix D fixtures and Test Memory;
`tests/support/Measure.h` has the B.2 measurement helpers (tested in `MeasureTests.cpp`).

### 2g. State (R-STATE)

`state/StateCodec`: root = `apvts.copyState()` + `stateVersion=1` + child `VTB3Memory` with attributes
`format`, `p00..p63` (34 bytes each, base64), `t1..t7` (196 bytes), `panel` (6 bytes), `editorScale`.
Load: unparseable, foreign root, version > 1, or any invalid/incomplete `VTB3Memory` changes nothing;
without `VTB3Memory` only parameters load; otherwise parameters go to the APVTS and Memory goes as a
`stateLoad` image. The editor scale is held by the processor (atomic), not by the audio thread.

### 2h. Panel editor (slice 11)

`source/editor/`: `PanelEditor` (AudioProcessorEditor, base 1200 x 584, aspect-locked 50..200 %),
`PanelLayout` (positions), `KnobControl`, `RotaryControl`, `SwitchControl`, `KeyButton`, `LedView`,
`ContextMenu`/`AboutOverlay`/`ResetOverlay`, `KeyMap` (5.2 table). Controls never take focus; the
editor forwards pointer and key transitions to `processor.getPanelInput()`, uses an injectable
key-state query and a repaint observer (N-13 item 10), and repaints changed LED regions from
`processor.copySnapshot()` on a 30 Hz timer. Until then the generic editor is used.

## 3. Parallel work streams

| Stream | Source files | Test files | Shared edit points |
|---|---|---|---|
| Voice | `source/dsp/**` | `tests/Voice*Tests.cpp` | `VTB3_DSP_SOURCES` in `plugins/VTB3/CMakeLists.txt` (own block) |
| Seq | `source/seq/**` | `tests/Seq*Tests.cpp`, `tests/EdgeCaseTests.cpp` | `VTB3_SEQ_SOURCES` (own block) |
| Core / MIDI-IO / Panel / Flows | `source/engine`, `state`, `core`, `editor`, processor | the rest | `core/*Interface.h` (change only by agreement) |

Both streams only append to their own CMake list; test files already exist and are registered.

## 4. Acceptance criteria (all 196 of spec 13)

The planned name's AC ID prefix is binding; the text after it may be shortened. Status: done = a
passing test exists that covers the whole criterion.

| AC | Test file (`plugins/VTB3/tests/`) | Planned test name | Owner | Status |
|---|---|---|---|---|
| AC-R-GEN-1.1 | EditorTests.cpp | `AC-R-GEN-1.1 Given the real editor (N-13 item 10) and the plugin rendering blocks of 64, ...` | Panel | planned (slice 11) |
| AC-R-GEN-2.1 | SeqGestureTests.cpp | `AC-R-GEN-2.1 Given Pattern Write, Stopped, when FUNCTION and K9 are pressed on the same ...` | Seq | planned (slice 7) |
| AC-R-KEY-1.1 | SeqGestureTests.cpp | `AC-R-KEY-1.1 Given Pattern Play and Running, when PITCH MODE is held and the F Note Key ...` | Seq | planned (slice 7) |
| AC-R-KEY-2.1 | SeqGestureTests.cpp | `AC-R-KEY-2.1 Given Pattern Write, Stopped, when FUNCTION is held, K9 pressed 5 times, ...` | Seq | planned (slice 7) |
| AC-R-KEY-2.2 | SeqGestureTests.cpp | `AC-R-KEY-2.2 Given Pattern Write, Stopped, when FUNCTION is held, K0 pressed and then PITCH ...` | Seq | planned (slice 7) |
| AC-R-KEY-3.1 | SeqGestureTests.cpp | `AC-R-KEY-3.1 Given Pattern Play, Stopped, when Pattern Keys 2 and 4 are held and 3 is ...` | Seq | planned (slice 7) |
| AC-R-MODE-1.1 | SeqModeRunTests.cpp | `AC-R-MODE-1.1 Given Fresh and Running, when mode is set to Track Play and then to Pattern ...` | Seq | planned (slice 6) |
| AC-R-MODE-2.1 | SeqModeRunTests.cpp | `AC-R-MODE-2.1 Given Pattern Write in Pitch Submode with pointer 3 and the A Note Key held ...` | Seq | planned (slice 6) |
| AC-R-MODE-3.1 | SeqModeRunTests.cpp | `AC-R-MODE-3.1 Given Fresh and Running in Group I, when trackgroup is set to 7, then Pattern ...` | Seq | planned (slice 6) |
| AC-R-SEL-1.1 | SeqModeRunTests.cpp | `AC-R-SEL-1.1 Given Stopped in Pattern Play, when trackgroup is 1, 2, 3, 4, 5, 6, 7 in turn, ...` | Seq | planned (slice 6) |
| AC-R-SEL-2.1 | SeqModeRunTests.cpp | `AC-R-SEL-2.1 Given Fresh, when K200 is pressed, then Section B is selected, the K200 LED is ...` | Seq | planned (slice 6) |
| AC-R-SEL-3.1 | SeqModeRunTests.cpp | `AC-R-SEL-3.1 Given Fresh with Chain 1 to 2 selected and Shift 5, when Pattern Key 3 is ...` | Seq | planned (slice 6) |
| AC-R-RUN-1.1 | SeqModeRunTests.cpp | `AC-R-RUN-1.1 Given Fresh, when RUN/STOP is pressed, then the RUN LED is lit and the first ...` | Seq | planned (slice 6) |
| AC-R-RUN-1.2 | SeqModeRunTests.cpp | `AC-R-RUN-1.2 Given Pattern Write in Pitch Submode, when RUN/STOP is pressed, then the ...` | Seq | planned (slice 6) |
| AC-R-RUN-2.1 | SeqModeRunTests.cpp | `AC-R-RUN-2.1 Given Fresh and Running 30 ms into Step 1, when RUN/STOP is pressed at sample ...` | Seq | planned (slice 6) |
| AC-R-RUN-3.1 | MidiTests.cpp | `AC-R-RUN-3.1 Given Stopped with MIDI note 36 held and sounding, when RUN/STOP is pressed, ...` | MIDI/IO | planned (slice 9) |
| AC-R-CLK-1.1 | SeqClockTests.cpp | `AC-R-CLK-1.1 Given Fresh at tempo 40, 120 and 300, when Running, then the first Tick is 10 ...` | Seq | planned (slice 6 (internal), 9 (host)) |
| AC-R-CLK-1.2 | SeqClockTests.cpp | `AC-R-CLK-1.2 Given Running at tempo 120, when tempo is set to 240 at a block boundary 500 ...` | Seq | planned (slice 6 (internal), 9 (host)) |
| AC-R-CLK-1.3 | SeqClockTests.cpp | `AC-R-CLK-1.3 Given 44.1 kHz and tempo 120 (Tick 918.75 samples), when Running, then Tick ...` | Seq | planned (slice 6 (internal), 9 (host)) |
| AC-R-CLK-2.1 | SeqClockTests.cpp | `AC-R-CLK-2.1 Given Fresh with sync Host and a host play-head at 100 BPM, transport starting ...` | Seq | planned (slice 6 (internal), 9 (host)) |
| AC-R-CLK-2.2 | SeqClockTests.cpp | `AC-R-CLK-2.2 Given as before but starting at position 0.01 quarter note, then the first ...` | Seq | planned (slice 6 (internal), 9 (host)) |
| AC-R-CLK-2.3 | SeqClockTests.cpp | `AC-R-CLK-2.3 Given sync Host at 100 BPM, block size 64, Running from position 0, when the ...` | Seq | planned (slice 6 (internal), 9 (host)) |
| AC-R-CLK-2.4 | SeqClockTests.cpp | `AC-R-CLK-2.4 Given sync Host, transport playing and Running, when a state is loaded, then ...` | Seq | planned (slice 6 (internal), 9 (host)) |
| AC-R-CLK-2.5 | SeqClockTests.cpp | `AC-R-CLK-2.5 Given sync Host at 120 BPM with a host loop from 4.0 back to 0.0 quarter notes ...` | Seq | planned (slice 6 (internal), 9 (host)) |
| AC-R-CLK-2.6 | SeqClockTests.cpp | `AC-R-CLK-2.6 Given sync Host, transport playing from position 0 at 120 BPM rising linearly ...` | Seq | planned (slice 6 (internal), 9 (host)) |
| AC-R-CLK-3.1 | SeqClockTests.cpp | `AC-R-CLK-3.1 Given sync Host and (a) no play-head, (b) a play-head that reports only time ...` | Seq | planned (slice 6 (internal), 9 (host)) |
| AC-R-CLK-3.2 | SeqClockTests.cpp | `AC-R-CLK-3.2 Given sync Host and Running on a playing transport with a position, when a ...` | Seq | planned (slice 6 (internal), 9 (host)) |
| AC-R-CLK-4.1 | SeqClockTests.cpp | `AC-R-CLK-4.1 Given Running with sync Internal, when sync is set to Host at a block ...` | Seq | planned (slice 6 (internal), 9 (host)) |
| AC-R-SEQ-1.1 | SeqPlaybackTests.cpp | `AC-R-SEQ-1.1 Given a 16-Step Sixteenth Pattern and a 12-Step Triplet Pattern at tempo 120, ...` | Seq | planned (slice 6) |
| AC-R-SEQ-1.2 | SeqPlaybackTests.cpp | `AC-R-SEQ-1.2 Given sync Host with the transport starting at 2.5 quarter notes, then Step ...` | Seq | planned (slice 6) |
| AC-R-SEQ-2.1 | SeqPlaybackTests.cpp | `AC-R-SEQ-2.1 Given C D E F / N N R N played, then the CV targets are 2.000, 2.167, ...` | Seq | planned (slice 6) |
| AC-R-SEQ-3.1 | SeqPlaybackTests.cpp | `AC-R-SEQ-3.1 Given single-Note Patterns C, A, C', C-, C'+ played, then the Latched CV is ...` | Seq | planned (slice 6) |
| AC-R-SEQ-4.1 | SeqPlaybackTests.cpp | `AC-R-SEQ-4.1 Given C D / N N played, then each Note has its own CPU Gate rising edge in the ...` | Seq | planned (slice 6) |
| AC-R-SEQ-5.1 | SeqPlaybackTests.cpp | `AC-R-SEQ-5.1 Given C / N T T played, then there is one CPU Gate pulse, rising in the ...` | Seq | planned (slice 6) |
| AC-R-SEQ-5.2 | SeqPlaybackTests.cpp | `AC-R-SEQ-5.2 Given C / N R T played, then the gate is off through Steps 2 to 16.` | Seq | planned (slice 6) |
| AC-R-SEQ-6.1 | SeqPlaybackTests.cpp | `AC-R-SEQ-6.1 Given C / N played in Sixteenth mode, then CPU Gate falls in the off-window of ...` | Seq | planned (slice 6) |
| AC-R-SEQ-7.1 | SeqPlaybackTests.cpp | `AC-R-SEQ-7.1 Given Cs G / N N played, then CPU Gate stays on from Step 1 to the off-window ...` | Seq | planned (slice 6) |
| AC-R-SEQ-7.2 | SeqPlaybackTests.cpp | `AC-R-SEQ-7.2 Given Cs / N played, then CPU Gate falls in the off-window of Tick 3 of Step 1 ...` | Seq | planned (slice 6) |
| AC-R-SEQ-7.3 | SeqPlaybackTests.cpp | `AC-R-SEQ-7.3 Given a 1-Step Pattern Cs / N played for 3 s, then CPU Gate rises once and ...` | Seq | planned (slice 6) |
| AC-R-SEQ-7.4 | SeqPlaybackTests.cpp | `AC-R-SEQ-7.4 Given I-A-2 = 16 Notes on slots all {C} with the Slide flag on slot 16, and ...` | Seq | planned (slice 6) |
| AC-R-SEQ-8.1 | SeqPlaybackTests.cpp | `AC-R-SEQ-8.1 Given Cs Gs E / N N N played, then the Slide Line is on from Step 2's Latch ...` | Seq | planned (slice 6) |
| AC-R-SEQ-9.1 | SeqPlaybackTests.cpp | `AC-R-SEQ-9.1 Given Ca D / N R R N played, then the Accent bit is on from Step 1's Latch ...` | Seq | planned (slice 6) |
| AC-R-SEQ-10.1 | SeqPlaybackTests.cpp | `AC-R-SEQ-10.1 Given a 5-Step Pattern played, then Step 1 of the next pass starts exactly 30 ...` | Seq | planned (slice 6) |
| AC-R-SEQ-11.1 | SeqPlaybackTests.cpp | `AC-R-SEQ-11.1 Given Fresh and Running for 60 s, then every CPU Gate rise lies in the ...` | Seq | planned (slice 6) |
| AC-R-SEQ-12.1 | SeqPlaybackTests.cpp | `AC-R-SEQ-12.1 Given Pattern Write in Pitch Submode, when the A Note Key is held from sample ...` | Seq | planned (slice 6) |
| AC-R-SEQ-13.1 | SeqPlaybackTests.cpp | `AC-R-SEQ-13.1 Given demo Track 1 in Track Play, then Measure 2 Latches 2.417 V on Step 1 ...` | Seq | planned (slice 6) |
| AC-R-SEQ-14.1 | SeqPlaybackTests.cpp | `AC-R-SEQ-14.1 Given Running on a Pattern whose Step 1 is a Note, when RUN/STOP is pressed ...` | Seq | planned (slice 6) |
| AC-R-SEQ-14.2 | SeqPlaybackTests.cpp | `AC-R-SEQ-14.2 Given Stopped in Pitch Submode with Note Key C held, when C is released and D ...` | Seq | planned (slice 6) |
| AC-R-PW-1.1 | SeqPatternWriteTests.cpp | `AC-R-PW-1.1 Given Stopped in Pattern Write, Normal, when Pattern Key 2 is held and Pattern ...` | Seq | planned (slice 7) |
| AC-R-PW-2.1 | SeqPatternWriteTests.cpp | `AC-R-PW-2.1 Given I-A-1 (demo), when Pattern Key 1 is held and CLEAR pressed, then Step ...` | Seq | planned (slice 7) |
| AC-R-PW-3.1 | SeqPatternWriteTests.cpp | `AC-R-PW-3.1 Given a cleared Pattern, when FUNCTION is held, K9 pressed 12 times and ...` | Seq | planned (slice 7) |
| AC-R-PW-3.2 | SeqPatternWriteTests.cpp | `AC-R-PW-3.2 Given a Pattern with time data, when its Step Count is set to 8, then all its ...` | Seq | planned (slice 7) |
| AC-R-PW-3.3 | SeqPatternWriteTests.cpp | `AC-R-PW-3.3 Given Time Submode, when FUNCTION is pressed and kept held, K9 pressed 5 times ...` | Seq | planned (slice 7) |
| AC-R-PW-4.1 | SeqPatternWriteTests.cpp | `AC-R-PW-4.1 Given a cleared Pattern, when FUNCTION is held and K0 pressed, then Step Mode ...` | Seq | planned (slice 7) |
| AC-R-PW-5.1 | SeqPatternWriteTests.cpp | `AC-R-PW-5.1 Given Pitch Submode with pointer 5, when PITCH MODE is pressed, then the ...` | Seq | planned (slice 7) |
| AC-R-PW-6.1 | SeqPatternWriteTests.cpp | `AC-R-PW-6.1 Given Pitch Submode, when C is pressed, then E, then K9 is held while A is ...` | Seq | planned (slice 7) |
| AC-R-PW-6.2 | SeqPatternWriteTests.cpp | `AC-R-PW-6.2 Given a slot with Accent and Slide on, when its pitch is rewritten, then both ...` | Seq | planned (slice 7) |
| AC-R-PW-6.3 | SeqPatternWriteTests.cpp | `AC-R-PW-6.3 Given Pitch Submode, when 17 Note Keys are pressed, then slot 1 holds the ...` | Seq | planned (slice 7) |
| AC-R-PW-6.4 | SeqPatternWriteTests.cpp | `AC-R-PW-6.4 Given Pattern Write with I-A-2 = C / N (Memory access) selected by Pattern Key ...` | Seq | planned (slice 7) |
| AC-R-PW-7.1 | SeqPatternWriteTests.cpp | `AC-R-PW-7.1 Given slots {C}, {E}, {G}, when PITCH MODE is pressed, TAP pressed twice, TAP ...` | Seq | planned (slice 7) |
| AC-R-PW-7.2 | SeqPatternWriteTests.cpp | `AC-R-PW-7.2 Given the first TAP hold of 200 ms on slot {A, Accent}, then CV is 2.750 V, ...` | Seq | planned (slice 7) |
| AC-R-PW-8.1 | SeqPatternWriteTests.cpp | `AC-R-PW-8.1 Given Pitch Submode after entering C, D, E, when BACK is pressed and F is ...` | Seq | planned (slice 7) |
| AC-R-PW-9.1 | SeqPatternWriteTests.cpp | `AC-R-PW-9.1 Given Time Submode after 4 of 16 entries, when FUNCTION is pressed, then the ...` | Seq | planned (slice 7) |
| AC-R-PW-10.1 | SeqPatternWriteTests.cpp | `AC-R-PW-10.1 Given a cleared Pattern in Time Submode, when K9 K0 K0 K100 are pressed, then ...` | Seq | planned (slice 7) |
| AC-R-PW-11.1 | SeqPatternWriteTests.cpp | `AC-R-PW-11.1 Given Step Count 12 in Time Submode, when 12 entries are made, then while the ...` | Seq | planned (slice 7) |
| AC-R-PW-12.1 | SeqPatternWriteTests.cpp | `AC-R-PW-12.1 Given time data N T R..., when in Time Submode TAP is pressed three times, ...` | Seq | planned (slice 7) |
| AC-R-PW-13.1 | SeqPatternWriteTests.cpp | `AC-R-PW-13.1 Given Pattern Write and Running, when PITCH MODE, TIME MODE, BACK, K9, K200, ...` | Seq | planned (slice 7) |
| AC-R-PW-14.1 | SeqPatternWriteTests.cpp | `AC-R-PW-14.1 Given Shift 9 set in Pattern Play, when the Mode becomes Pattern Write (no ...` | Seq | planned (slice 7) |
| AC-R-TAPW-1.1 | SeqTapWriteTests.cpp | `AC-R-TAPW-1.1 Given the demo Pattern Running in Pattern Write, when CLEAR is pressed 30 ms ...` | Seq | planned (slice 7) |
| AC-R-TAPW-2.1 | SeqTapWriteTests.cpp | `AC-R-TAPW-2.1 Given tap writing armed on a 16-Step Sixteenth Pattern and no taps, then ...` | Seq | planned (slice 7) |
| AC-R-TAPW-2.2 | SeqTapWriteTests.cpp | `AC-R-TAPW-2.2 Given tap writing armed and no taps yet on a Sixteenth Pattern, when TAP is ...` | Seq | planned (slice 7) |
| AC-R-TAPW-3.1 | SeqTapWriteTests.cpp | `AC-R-TAPW-3.1 Given slots C, E, G and CLEAR pressed during Step 9 of the pass before, when ...` | Seq | planned (slice 7) |
| AC-R-TAPW-4.1 | SeqTapWriteTests.cpp | `AC-R-TAPW-4.1 Given armed, when TAP goes down 15 ms after Step 1's Tick 0 and up at Step 3's ...` | Seq | planned (slice 7) |
| AC-R-TAPW-5.1 | SeqTapWriteTests.cpp | `AC-R-TAPW-5.1 Given armed and the first tap 10 ms before the end of a pass, then the target ...` | Seq | planned (slice 7) |
| AC-R-TAPW-6.1 | SeqTapWriteTests.cpp | `AC-R-TAPW-6.1 Given a completed recording pass, then no click occurs afterwards, further TAP ...` | Seq | planned (slice 7) |
| AC-R-TAPW-7.1 | SeqTapWriteTests.cpp | `AC-R-TAPW-7.1 Given the demo Pattern Running in Pattern Write and CLEAR pressed, when no TAP ...` | Seq | planned (slice 7) |
| AC-R-PP-1.1 | SeqPatternPlayTests.cpp | `AC-R-PP-1.1 Given Shift 3 set while Stopped and Running, when Pattern Key 2 is pressed ...` | Seq | planned (slice 6) |
| AC-R-PP-1.2 | SeqPatternPlayTests.cpp | `AC-R-PP-1.2 Given I-A-1 Running, when Pattern Key 3 is pressed during Step 3 and PITCH ...` | Seq | planned (slice 6) |
| AC-R-PP-2.1 | SeqPatternPlayTests.cpp | `AC-R-PP-2.1 Given Stopped, when Pattern Key 1 is held and Pattern Key 3 pressed, then ...` | Seq | planned (slice 6) |
| AC-R-PP-2.2 | SeqPatternPlayTests.cpp | `AC-R-PP-2.2 Given a Chain 1 to 2 Running, when Pattern Key 4 is pressed during Pattern 1, ...` | Seq | planned (slice 6) |
| AC-R-PP-3.1 | SeqPatternPlayTests.cpp | `AC-R-PP-3.1 Given I-A-1 Running, when K200 is pressed, then I-B-1 starts when the pass ...` | Seq | planned (slice 6) |
| AC-R-PP-4.1 | SeqPatternPlayTests.cpp | `AC-R-PP-4.1 Given Stopped, when PITCH MODE is held and F pressed, then the Shift is 5, ...` | Seq | planned (slice 6) |
| AC-R-PP-5.1 | SeqPatternPlayTests.cpp | `AC-R-PP-5.1 Given Stopped with Shift 9 and tuning 0, when TAP is held for 500 ms, then the ...` | Seq | planned (slice 6) |
| AC-R-PP-5.2 | SeqPatternPlayTests.cpp | `AC-R-PP-5.2 Given the tuning tone sounding with Shift 0 (TAP held), when PITCH MODE is ...` | Seq | planned (slice 6) |
| AC-R-PP-6.1 | SeqPatternPlayTests.cpp | `AC-R-PP-6.1 Given Pattern Play Stopped with I-A-1 selected and Shift 0, when CLEAR, TIME ...` | Seq | planned (slice 6) |
| AC-R-TR-1.1 | SeqTrackTests.cpp | `AC-R-TR-1.1 Given Track Play, Stopped, current Measure 2, when CLEAR is pressed, then the ...` | Seq | planned (slice 8) |
| AC-R-TR-2.1 | SeqTrackTests.cpp | `AC-R-TR-2.1 Given Track Write, Stopped, when FUNCTION is held and K100, 3, 1 are pressed, ...` | Seq | planned (slice 8) |
| AC-R-TR-3.1 | SeqTrackTests.cpp | `AC-R-TR-3.1 Given Track Write on Track 7, when 64 is entered and FUNCTION released, then ...` | Seq | planned (slice 8) |
| AC-R-TR-4.1 | SeqTrackTests.cpp | `AC-R-TR-4.1 Given Track Play Running in Measure 2, when FUNCTION is held, then among the ...` | Seq | planned (slice 8) |
| AC-R-TR-5.1 | SeqTrackTests.cpp | `AC-R-TR-5.1 Given demo Track 1 in Track Play, Stopped at Measure 2, when PITCH MODE is ...` | Seq | planned (slice 8) |
| AC-R-TR-6.1 | SeqTrackTests.cpp | `AC-R-TR-6.1 Given Track 1 with D.C. Measure 12 and Segno Measure 5 (Memory access), ...` | Seq | planned (slice 8) |
| AC-R-TR-7.1 | SeqTrackTests.cpp | `AC-R-TR-7.1 Given Track Play Running in Measure 2 Step 7, when stopped and started again, ...` | Seq | planned (slice 8) |
| AC-R-TR-8.1 | SeqTrackTests.cpp | `AC-R-TR-8.1 Given Track Write, Stopped, current Measure 100 on Track 1, when trackgroup is ...` | Seq | planned (slice 8) |
| AC-R-TR-9.1 | SeqTrackTests.cpp | `AC-R-TR-9.1 Given Track Write, Stopped, when a Pattern Key, K200, TAP and PITCH MODE + G ...` | Seq | planned (slice 8) |
| AC-R-TW-1.1 | SeqTrackTests.cpp | `AC-R-TW-1.1 Given demo Track 1 in Track Write at Measure 1, when Running for 3 passes, ...` | Seq | planned (slice 8) |
| AC-R-TW-2.1 | SeqTrackTests.cpp | `AC-R-TW-2.1 Given that state, when Pattern Key 2 is pressed during Step 3, then I-A-2 ...` | Seq | planned (slice 8) |
| AC-R-TW-3.1 | SeqTrackTests.cpp | `AC-R-TW-3.1 Given that state with candidate A-2 looping, when PITCH MODE is held and G ...` | Seq | planned (slice 8) |
| AC-R-TW-4.1 | SeqTrackTests.cpp | `AC-R-TW-4.1 Given candidate A-2 Shift 7 at Measure 1, when TAP is pressed, then Measure 1 ...` | Seq | planned (slice 8) |
| AC-R-TW-4.2 | SeqTrackTests.cpp | `AC-R-TW-4.2 Given a candidate Chain 1 to 3 with Shift 2 at Measure 4, when TAP is pressed, ...` | Seq | planned (slice 8) |
| AC-R-TW-4.3 | SeqTrackTests.cpp | `AC-R-TW-4.3 Given Track 7 at Measure 64, when TAP is pressed, then the current Measure is ...` | Seq | planned (slice 8) |
| AC-R-TW-5.1 | SeqTrackTests.cpp | `AC-R-TW-5.1 Given Running at Measure 4 with a candidate, when CLEAR then TAP are pressed, ...` | Seq | planned (slice 8) |
| AC-R-TW-6.1 | SeqTrackTests.cpp | `AC-R-TW-6.1 Given Running at Measure 3, when BACK is pressed, then the Segno Measure is 3.` | Seq | planned (slice 8) |
| AC-R-TW-7.1 | SeqTrackTests.cpp | `AC-R-TW-7.1 Given Measures 1 to 4 = A-1, A-2, A-3, A-4 with D.C. Measure 4 and Segno ...` | Seq | planned (slice 8) |
| AC-R-TW-8.1 | SeqTrackTests.cpp | `AC-R-TW-8.1 Given Measures 1 to 4 = A-1, A-2, A-3, A-4 with D.C. Measure 4, current ...` | Seq | planned (slice 8) |
| AC-R-TP-1.1 | SeqTrackTests.cpp | `AC-R-TP-1.1 Given demo Track 1 in Track Play, when Running, then the Measures play 1, 2, ...` | Seq | planned (slice 8) |
| AC-R-TP-2.1 | SeqTrackTests.cpp | `AC-R-TP-2.1 Given Track Play Running, when Pattern Key 3, K200, BACK, TIME MODE and CLEAR ...` | Seq | planned (slice 8) |
| AC-R-TP-3.1 | SeqTrackTests.cpp | `AC-R-TP-3.1 Given Track 1 Running in Measure 1, when trackgroup is set to 3, then Measure ...` | Seq | planned (slice 8) |
| AC-R-TP-4.1 | SeqTrackTests.cpp | `AC-R-TP-4.1 Given a 4-Measure Track with Segno Measure 2, Running, when TAP is pressed in ...` | Seq | planned (slice 8) |
| AC-R-TP-4.2 | SeqTrackTests.cpp | `AC-R-TP-4.2 Given a pending Track change, when TAP is pressed, then no D.S. jump happens. ...` | Seq | planned (slice 8) |
| AC-R-TP-5.1 | SeqTrackTests.cpp | `AC-R-TP-5.1 Given demo Track 1 in Track Play, Running and Stopped, when PITCH MODE is held ...` | Seq | planned (slice 8) |
| AC-R-LED-1.1 | SeqLedTests.cpp | `AC-R-LED-1.1 The RUN LED is lit exactly while Running (checked across AC-R-RUN-1.1).` | Seq | planned (slice 6 to 8) |
| AC-R-LED-0.1 | SeqLedTests.cpp | `AC-R-LED-0.1 Given Track Write, Stopped, demo Track 1, when FUNCTION, CLEAR and PITCH MODE ...` | Seq | planned (slice 6 to 8) |
| AC-R-LED-2.1 | SeqLedTests.cpp | `AC-R-LED-2.1 Given Pattern Write, then the LEDs NORMAL MODE, PITCH MODE, TIME MODE are lit ...` | Seq | planned (slice 6 to 8) |
| AC-R-LED-3.1 | SeqLedTests.cpp | `AC-R-LED-3.1 Given Fresh, then LED 1 flashes, the K100 LED is steady and all other Key LEDs ...` | Seq | planned (slice 6 to 8) |
| AC-R-LED-4.1 | SeqLedTests.cpp | `AC-R-LED-4.1 Given Fresh, then LED 1 is on during [0, 250) ms and off during [250, 500) ms ...` | Seq | planned (slice 6 to 8) |
| AC-R-LED-5.1 | SeqLedTests.cpp | `AC-R-LED-5.1 Given Pattern Write, I-A-2 written as all slots {C, no flags} through Memory ...` | Seq | planned (slice 6 to 8) |
| AC-R-LED-6.1 | SeqLedTests.cpp | `AC-R-LED-6.1 Given Time Submode, when K0 is pressed, then only the K0 LED is lit among the ...` | Seq | planned (slice 6 to 8) |
| AC-R-LED-7.1 | SeqLedTests.cpp | `AC-R-LED-7.1 Given the values 131, 55, 101, 10, 7, 100 on the number display, then the LEDs ...` | Seq | planned (slice 6 to 8) |
| AC-R-LED-8.1 | SeqLedTests.cpp | `AC-R-LED-8.1 Given demo Track 1 in Track Play Running, then LED 1 flashes and K100 is ...` | Seq | planned (slice 6 to 8) |
| AC-R-LED-9.1 | SeqLedTests.cpp | `AC-R-LED-9.1 Given Pattern Write, Stopped, when FUNCTION is held and K9 pressed, then the ...` | Seq | planned (slice 6 to 8) |
| AC-R-LED-10.1 | SeqLedTests.cpp | `AC-R-LED-10.1 Given Track Write Running with candidate A-2 Shift 7, when PITCH MODE is held, ...` | Seq | planned (slice 6 to 8) |
| AC-R-MIDI-1.1 | MidiTests.cpp | `AC-R-MIDI-1.1 Given Fresh and Stopped, when note-on 45 velocity 80 arrives at sample 1000 ...` | MIDI/IO | planned (slice 9) |
| AC-R-MIDI-1.2 | MidiTests.cpp | `AC-R-MIDI-1.2 Given Stopped and MIDI note 36 held for 100 ms, when note-off 36 and note-on ...` | MIDI/IO | planned (slice 9) |
| AC-R-MIDI-2.1 | MidiTests.cpp | `AC-R-MIDI-2.1 Given note 36 held, when note-on 48 arrives, then there is no gate edge, the ...` | MIDI/IO | planned (slice 9) |
| AC-R-MIDI-3.1 | MidiTests.cpp | `AC-R-MIDI-3.1 Given notes 36 then 48 held, when note-off 48 arrives, then CV glides back ...` | MIDI/IO | planned (slice 9) |
| AC-R-MIDI-4.1 | MidiTests.cpp | `AC-R-MIDI-4.1 Given Running, when note-on 60 arrives, then CV, gate and Memory are ...` | MIDI/IO | planned (slice 9) |
| AC-R-MIDI-5.1 | MidiTests.cpp | `AC-R-MIDI-5.1 Given Pitch Submode and MIDI note 36 held, when the A Note Key is pressed, ...` | MIDI/IO | planned (slice 9) |
| AC-R-MIDI-6.1 | MidiTests.cpp | `AC-R-MIDI-6.1 Given two held MIDI notes, when CC 123 arrives, then the gate goes off on that ...` | MIDI/IO | planned (slice 9) |
| AC-R-OUT-1.1 | MidiTests.cpp | `AC-R-OUT-1.1 Given a stereo main bus, then both channels are identical sample for sample; ...` | MIDI/IO | planned (slice 9) |
| AC-R-OUT-2.1 | MidiTests.cpp | `AC-R-OUT-2.1 Given the CV/Gate bus enabled and C held in Pitch Submode, then channel 1 is ...` | MIDI/IO | planned (slice 9) |
| AC-R-OUT-3.1 | VTB3Tests.cpp | `AC-R-OUT-3.1 The reported latency is 0 at 44.1, 48 and 96 kHz.` | Core | done |
| AC-R-OUT-4.1 | MidiTests.cpp | `AC-R-OUT-4.1 Given sync Host and Running on a playing transport, when 1 s is rendered ...` | MIDI/IO | planned (slice 9) |
| AC-R-PAR-1.1 | VoiceOutputTests.cpp | `AC-R-PAR-1.1 Given a held C Note with Hook H4 applied 100 ms after the trigger, when volume ...` | Voice | done (Voice branch) |
| AC-R-PAR-1.2 | VTB3Tests.cpp | `AC-R-PAR-1.2 The parameter list has exactly the 12 IDs of 4.5 in that order with those ...` | Core | done |
| AC-R-PAR-1.3 | VoiceOutputTests.cpp | `AC-R-PAR-1.3 Given a held C Note, when waveform changes from Saw to Square at a block ...` | Voice | done (Voice branch) |
| AC-R-STATE-1.1 | StateTests.cpp | `AC-R-STATE-1.1 Given an instance with edited Patterns in two Groups, an edited Track, D.C. ...` | Core | done |
| AC-R-STATE-2.1 | StateTests.cpp | `AC-R-STATE-2.1 Given (a) Running in Pattern Play with RUN/STOP latched, and separately (b) ...` | Core + Seq | partial: random/foreign/newer and parameters-only parts done; Running, latched, sounding parts need the sequencer (slice 10) |
| AC-R-STATE-2.2 | StateTests.cpp | `AC-R-STATE-2.2 Given edited Memory, when a VTB3 state of version 1 is loaded whose VTB3Memory ...` | Core | done |
| AC-R-V-1.1 | VoicePitchTests.cpp | `AC-R-V-1.1 Given tuning 0 and Notes at CV 1.000, 2.000, 2.750, 4.000, 5.000 V, then the ...` | Voice | done (Voice branch) |
| AC-R-V-2.1 | VoicePitchTests.cpp | `AC-R-V-2.1 Given a slide start from 2.000 V to 3.000 V, then CV is 2.631 V 22.0 ms after ...` | Voice | done (Voice branch) |
| AC-R-V-3.1 | VoicePitchTests.cpp | `AC-R-V-3.1 Given Saw at CV 2.750 V, then the SAW Probe has maximum 10.85 V and minimum ...` | Voice | done (Voice branch) |
| AC-R-V-4.1 | VoicePitchTests.cpp | `AC-R-V-4.1 Given Square at CV 1, 2, 3, 4, 5 V, then the fraction of each period for which ...` | Voice | done (Voice branch) |
| AC-R-V-5.1 | VoiceFilterTests.cpp | `AC-R-V-5.1 Given Calibration settings and a C Note, then the ring period measured per B.2 ...` | Voice | done (Voice branch) |
| AC-R-V-6.1 | VoiceFilterTests.cpp | `AC-R-V-6.1 Given the same with cutoff 0 and 1, then the ring frequency is 220 Hz and 2090 ...` | Voice | done (Voice branch) |
| AC-R-V-6.2 | VoiceFilterTests.cpp | `AC-R-V-6.2 Given Calibration settings but envmod 1, Hook H4 applied on the sample where ...` | Voice | done (Voice branch) |
| AC-R-V-7.1 | VoiceFilterTests.cpp | `AC-R-V-7.1 Given Calibration settings, then the ring decay rate measured per B.2 is 2.45 ...` | Voice | done (Voice branch) |
| AC-R-V-8.1 | VoiceFilterTests.cpp | `AC-R-V-8.1 Given resonance 0, envmod 0, cutoff 0.5 and Hook H1 driving 1 mV sines, then ...` | Voice | done (Voice branch) |
| AC-R-V-9.1 | VoiceFilterTests.cpp | `AC-R-V-9.1 Given cutoff 0.5 and a held Note without Accent at decay 1, then log2 of the ...` | Voice | done (Voice branch) |
| AC-R-V-10.1 | VoiceEnvelopeTests.cpp | `AC-R-V-10.1 Given a held Note without Accent, then the ENV Probe exceeds 9.5 V within 1.2 ...` | Voice | done (Voice branch) |
| AC-R-V-11.1 | VoiceEnvelopeTests.cpp | `AC-R-V-11.1 Given a Note held for 6 s without Accent, then the I_ctl Probe peaks at 48 uA ...` | Voice | done (Voice branch) |
| AC-R-V-12.1 | VoiceEnvelopeTests.cpp | `AC-R-V-12.1 Given a Note without Accent, then the output first exceeds 1 % of its peak in ...` | Voice | done (Voice branch) |
| AC-R-V-13.1 | VoiceEnvelopeTests.cpp | `AC-R-V-13.1 Given Cs G / N N played at tempo 120, then from 20 ms after Step 1's trigger ...` | Voice | done (Voice branch) |
| AC-R-V-14.1 | VoiceEnvelopeTests.cpp | `AC-R-V-14.1 Given resonance 0, envmod 0, cutoff 1, decay 0.5, volume 0.3 and two C Notes ...` | Voice | done (Voice branch) |
| AC-R-V-15.1 | VoiceEnvelopeTests.cpp | `AC-R-V-15.1 Given an Accented Note at accent 1, envmod 0, decay 1, then the I_f Probe peak ...` | Voice | done (Voice branch) |
| AC-R-V-16.1 | VoiceFilterTests.cpp | `AC-R-V-16.1 Given resonance 0 and Hook H3 driving a 10 mV sine at VCFOUT, then the v3 ...` | Voice | done (Voice branch) |
| AC-R-V-17.1 | VoiceOutputTests.cpp | `AC-R-V-17.1 Given an Accented C Note at accent 1, volume 1, cutoff 1, then the MIXOUT ...` | Voice | done (Voice branch; plugin-level re-check after sequencer integration) |
| AC-R-V-18.1 | VoiceOutputTests.cpp | `AC-R-V-18.1 Given the demo Pattern Running and rendered for 4 s twice, then the outputs ...` | Voice | done (Voice branch; plugin-level re-check after sequencer integration) |
| AC-R-V-19.1 | VoiceOutputTests.cpp | `AC-R-V-19.1 AC-R-V-1.1 to AC-R-V-16.1 pass at 44.1, 48 and 96 kHz.` | Voice | done (Voice branch) |
| AC-R-V-20.1 | VoiceOutputTests.cpp | `AC-R-V-20.1 Given a Note sounding, when the plugin is re-prepared at 96 kHz, then the ...` | Voice | done (Voice branch; plugin-level re-check after sequencer integration) |
| AC-N-1.1 | VoiceOutputTests.cpp | `AC-N-1.1 Given 192 kHz, the demo Pattern Running 2 s with seeded random block sizes 1 ...` | Voice | done (Voice branch; plugin-level re-check after sequencer integration) |
| AC-N-2.1 | NonFunctionalTests.cpp | `AC-N-2.1 The two renders of N-2 each finish within 2.0 s. The test is a hidden Catch2 ...` | Core | registered (`perf`, Release); passes with placeholders; re-verify (slice 12) |
| AC-N-3.1 | NonFunctionalTests.cpp | `AC-N-3.1 During the first render of N-2, no heap allocation happens inside processBlock ...` | Core | passes with placeholders; must stay green (slice 12) |
| AC-N-4.1 | VoiceOutputTests.cpp | `AC-N-4.1 Given Square, cutoff 1, envmod 1, resonance 0 at 44.1 kHz and a Note at CV ...` | Voice | done (Voice branch) |
| AC-N-5.1 | CTest `pluginval: VTB3 VST3/LV2` | `AC-N-5.1 The template's pluginval tests pass for VTB3.` | Hardening | partial: pluginval passes; ID-named CTest alias planned (slice 12) |
| AC-N-7.1 | EditorTests.cpp | `AC-N-7.1 The editor constructs within 500 ms (Release) and paints one frame into an ...` | Panel | planned (slice 11) |
| AC-N-7.2 | EditorTests.cpp | `AC-N-7.2 The editor's refresh timer interval is between 16.7 ms and 33 ms; after an LED ...` | Panel | planned (slice 11) |
| AC-N-7.3 | EditorTests.cpp | `AC-N-7.3 Given the editor without a display and its key-state query reporting the key ...` | Panel | planned (slice 11) |
| AC-N-9.1 | StateTests.cpp | `AC-N-9.1 Given every Pattern and Measure at non-default values, the saved state is at ...` | Core | done |
| AC-N-10.1 | VoiceOutputTests.cpp | `AC-N-10.1 Given 1 s at block size 1 with random parameter values every block, then 9 s ...` | Voice | done (Voice branch; plugin-level re-check after sequencer integration) |
| AC-N-14.1 | StateTests.cpp | `AC-N-14.1 Given an instance that was never prepared, setStateInformation with an edited ...` | Core | done |
| AC-E-2.1 | EdgeCaseTests.cpp | `AC-E-2.1 Given Test Memory with I-A-2 all Rest selected and Running, when Pattern Key 1 ...` | Seq | planned (slice 6 to 8) |
| AC-E-3.1 | EdgeCaseTests.cpp | `AC-E-3.1 Given C D / N N N N played, then Steps 3 and 4 Latch 2.000 V.` | Seq | planned (slice 6 to 8) |
| AC-E-7.1 | EdgeCaseTests.cpp | `AC-E-7.1 Given I-A-1 = the first and I-A-2 = the second Pattern of D-9, Chain 1 to 2 ...` | Seq | planned (slice 6 to 8) |
| AC-E-8.1 | EdgeCaseTests.cpp | `AC-E-8.1 Given a Pitch Entry {C, Down, Up} played, then 1.000 V is Latched. In Pitch ...` | Seq | planned (slice 6 to 8) |
| AC-E-14.1 | EdgeCaseTests.cpp | `AC-E-14.1 Given Track Write on Track 1 at current Measure 65, Running, when Pattern Key ...` | Seq | planned (slice 6 to 8) |
| AC-E-15.1 | EdgeCaseTests.cpp | `AC-E-15.1 Given Track Write Running, when CLEAR and TAP are pressed at Measure 3 and ...` | Seq | planned (slice 6 to 8) |
| AC-E-18.1 | EdgeCaseTests.cpp | `AC-E-18.1 Given PITCH MODE latched in Pattern Play, Stopped, when mode is set to Track ...` | Seq | planned (slice 6 to 8) |
| AC-E-19.1 | EdgeCaseTests.cpp | `AC-E-19.1 Given TAP latched in Pattern Play, Stopped, tuning tone sounding, when the ...` | Seq | planned (slice 7) |
| AC-E-20.1 | EdgeCaseTests.cpp | `AC-E-20.1 Given Sync Host at 20 and at 999 BPM, then a 16-Step pass lasts 12.000 s and ...` | Seq | planned (slice 9) |
| AC-E-21.1 | EdgeCaseTests.cpp | `AC-E-21.1 Given Sync Host, C / N T T played, when the host tempo changes from 100 to 200 ...` | Seq | planned (slice 9) |
| AC-E-22.1 | EdgeCaseTests.cpp | `AC-E-22.1 Given Running, when the plugin is re-prepared at another sample rate, then the ...` | Seq | planned (slice 6) |
| AC-E-24.1 | EdgeCaseTests.cpp | `AC-E-24.1 Given two instances, when Pattern Clear is applied to I-A-1 in one, then the ...` | Seq | planned (slice 6 to 8) |
| AC-E-28.1 | EngineTests.cpp | `AC-E-28.1 Given a prepared instance whose processBlock is not called and Note Key C held ...` | Core | done |
| AC-E-29.1 | EdgeCaseTests.cpp | `AC-E-29.1 Given I-A-1 Running in Pattern Play with Shift 5 set while Stopped, when ...` | Seq | planned (slice 6 to 8) |
| AC-F-1.1 | FlowTests.cpp | `AC-F-1.1 Following F-1 on Pattern I-A-2 (TRACK/GROUP 1, K100, Pattern Key 2) with ...` | Flows | planned (slice 11, after slices 6 to 8) |
| AC-F-2.1 | FlowTests.cpp | `AC-F-2.1 Given D-4 written without Accent or Slide flags (Memory access), following F-2 ...` | Flows | planned (slice 11, after slices 6 to 8) |
| AC-F-3.1 | FlowTests.cpp | `AC-F-3.1 Given slots holding the pitches of D-3, following F-3 (RUN/STOP; CLEAR during ...` | Flows | planned (slice 11, after slices 6 to 8) |
| AC-F-4.1 | FlowTests.cpp | `AC-F-4.1 Given Test Memory, when Pattern Key 1 is held and 2 pressed, RUN/STOP pressed, ...` | Flows | planned (slice 11, after slices 6 to 8) |
| AC-F-5.1 | FlowTests.cpp | `AC-F-5.1 Following F-5, then 220.0 Hz within 2 cents at tuning 0, and higher when ...` | Flows | planned (slice 11, after slices 6 to 8) |
| AC-F-6.1 | FlowTests.cpp | `AC-F-6.1 Given I-A-1 = D-1 and I-A-2 = D-2, following F-6 with fixture D-10 (Measures ...` | Flows | planned (slice 11, after slices 6 to 8) |
| AC-F-7.1 | FlowTests.cpp | `AC-F-7.1 Following F-7 on that Track, then Measures play 1, 2, 3, 4, 1 with Step 1 CV ...` | Flows | planned (slice 11, after slices 6 to 8) |
| AC-F-8.1 | FlowTests.cpp | `AC-F-8.1 Given Track 1 = A-1, A-2, A-3, A-4, A-5 (Shift 0), D.C. 5, Segno 1, Track ...` | Flows | planned (slice 11, after slices 6 to 8) |
| AC-F-9.1 | FlowTests.cpp | `AC-F-9.1 Given edited Memory, when Reset Memory is confirmed through the controller, ...` | Seq | planned (slice 10) |
| AC-F-9.2 | FlowTests.cpp | `AC-F-9.2 Given Pattern Write, Pitch Submode with pitch pointer 5, when Reset Memory is ...` | Seq | planned (slice 10) |
| AC-F-10.1 | MidiTests.cpp | `AC-F-10.1 Given Stopped, when note-on 36 at sample 0, note-on 43 at 4800, note-off 36 at ...` | MIDI/IO | planned (slice 9) |
| AC-F-11.1 | StateTests.cpp | `AC-F-11.1 Covered by AC-R-STATE-1.1 and AC-R-STATE-2.1 run through the plugin's ...` | Core + Seq | planned (slice 10) |

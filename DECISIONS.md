# VBX-3 decisions

Decisions taken while implementing `docs/vbx3/SPEC.md` (normative). Each entry: what, why, spec section.
Later agents append entries with the next free number; entries are not renumbered.

## D-1 Branch name
**What:** Work is committed on `claude/project-thread-hgqux4`, not on `vbx3` as KICKOFF says. Pull requests
target `develop`.
**Why:** The execution environment mandates this branch name and the project owner's git workflow merges into
`develop`. The content of the work is unaffected.
**Spec:** KICKOFF "Repository rules".

## D-2 Panel editor deferred (superseded by D-P-1)
**What:** Until the Panel slice, `createEditor()` returns `juce::GenericAudioProcessorEditor`.
`JUCE_EDITOR_WANTS_KEYBOARD_FOCUS` is already set. The editor scale (R-UI-9) is held by the processor as an
atomic (`setEditorScale`/`getEditorScale`, clamped to 50..200 %) so state save/load is final now.
**Why:** The first slice is the foundation; the Panel editor has its own slice (PLAN slice 10).
**Spec:** 10 (Panel), R-UI-9, R-STATE-1.

## D-3 Which states are rejected
**What:** A state is rejected as a whole (parameters, Memory, Panel state and editor scale unchanged) if it does
not parse, has a root type other than `VBX3`, has a `stateVersion` above 1, or has a `VBX3Memory` child that is
present but invalid (see D-5). A state without `VBX3Memory` loads the parameters only (Memory, Panel state,
Running state, Submode, holds, latches and held MIDI notes unchanged). A state without a version attribute
(version 0) loads like version 1.
**Why:** R-STATE-2 requires this and requires the deviation from the template rule (FIXED_DECISIONS: load the
known part of a newer state) to be recorded. A future version may change the meaning of the Memory encoding,
so a partial load could corrupt patterns silently. Unversioned states pass through the template's migration
path for older versions, which for VBX-3 has no steps.
**Spec:** R-STATE-2, AC-R-STATE-2.1, AC-R-STATE-2.2, G-33; template `docs/FIXED_DECISIONS.md`.

## D-4 Own state writer instead of `tmpl::saveVersionedState`
**What:** `state/StateCodec.cpp` writes the `VBX3` XML itself (same layout as the template: root type, attribute
`stateVersion`, APVTS children) and adds one child element `VBX3Memory`. The template helper is not extended.
**Why:** The template helper cannot carry an extra child nor express the reject-newer rule (D-3), and template
files must stay generic. Fresh history per ADDING_A_PLUGIN section 3: version 1, no migration code.
**Spec:** R-STATE-1, R-STATE-2; ADDING_A_PLUGIN section 3.

## D-5 Memory encoding in the state
**What:** `VBX3Memory` attributes: `format="1"`; `p00`..`p63` (Pattern index group*16 + section*8 + number-1),
each base64 of 34 bytes (step mode, step count, 16 time entries, 16 packed pitch entries); `t1`..`t7` base64
of 196 bytes (64 Measures x 3 bytes plus 4 bytes of track data such as the DC and Segno markers, see `StateCodec.cpp`); `panel` base64 of 6 bytes
(selected section, selected pattern, chain end, current Measure, Pattern Play shift); `editorScale` as a decimal
with 3 places. Decoding is strict: any missing attribute, wrong length, out-of-range value (see
`isValid` in `seq/Memory.h`) rejects the whole state (D-3).
**Why:** Compact, deterministic, byte-exact round trip (AC-R-STATE-1.1) and cheap validation; no partially
loaded Memory.
**Spec:** 4.1 to 4.4, R-STATE-1.

## D-6 Image mailbox: newest image wins
**What:** State load, Memory Reset and test Memory access each produce a `MemoryImage` with a sequence number
from the same counter as Panel events. Only one pending image is kept; a newer one replaces an unapplied older
one. A `memoryAccess` image never downgrades a pending `stateLoad`/`memoryReset` kind (the reset semantics of
those kinds are kept).
**Why:** N-14 requires lock-free hand-over without allocation on the audio thread; the newest image fully
defines Memory and Panel state, so older unapplied images have no observable effect.
**Spec:** N-14, R-STATE-1, 7.0 (Memory Reset).

## D-7 Ordering of events and images inside one block
**What:** The audio thread drains the event queue at the block start. Events with a sequence number lower than
the pending image's are applied at sample 0 before the image, whatever their sample offset; the image is
applied next; events with higher sequence numbers follow at their sample offsets, ordered per R-GEN-2
(`engine/EventOrder.cpp`).
**Why:** Sequence order is the user's order; an image replaces the whole state, so an older event applied after
it would act on the wrong Memory.
**Spec:** N-14, R-GEN-2.

## D-8 Event queue capacity
**What:** 256 slots for events of any kind (press, release, cancel-release) plus room for 2 x 24 releases (304
slots). A press is dropped when 256 events of any kind are waiting, and its matching release is dropped with it;
the release of a queued press is never dropped. Each block drains the whole queue.
**Why:** Releases must never be lost (a lost release leaves a key held); bounded memory per REALTIME_RULES.
**Spec:** N-14, E-28, 7.1 (holds).

## D-9 Per-sample engine; host blocks above 8192 samples as sub-blocks (corrected by QA)
**What:** `Engine::process` runs sequencer and Voice once per sample and owns no block-sized buffers. A host block
longer than 8192 samples is processed as consecutive sub-blocks of at most 8192 samples (N-1): before each later
sub-block the sequencer's block-start step (`Sequencer::beginBlock`) runs again with the same parameters and, under
a playing host transport, the position advanced by the samples already processed (ppqStart + i x bpm / (60 fs)),
which R-CLK-2 sees as continuous play. Panel events and an image belong to the host block's sample 0 (test
controller events keep their sample offsets), parameter changes reach the Voice once at sample 0, and MIDI
timestamps keep their positions in the host block.
**Why:** N-1 states the sub-block rule. The earlier version processed any block in one pass and argued that
splitting would break jump detection; deriving the sub-block position from the block's own position keeps
R-CLK-2 continuous. Tests `AC-R-V-18.1 (plugin)` and `AC-N-1.1 (plugin)` show that host blocks above 8192
samples (Internal and Host sync, 48 and 192 kHz) give the same output as 8192-sample blocks.
**Spec:** N-1, R-CLK-2, R-GEN-1.

## D-10 Queued items at prepare and release
**What:** `prepareToPlay` and `releaseResources` take the non-audio mutex and apply pending events and images
directly to the engine. Before the first `prepareToPlay`, pushes are applied directly as well.
**Why:** No audio callback runs at those times, so queued items would otherwise wait for the next block or be
lost; tests and hosts may change state before playback starts.
**Spec:** N-14.

## D-11 Performance test only in Release
**What:** `VBX3Tests: AC-N-2.1 perf` is registered with `CONFIGURATIONS Release` and label `perf`. With the Ninja
single-config preset it runs only with `ctest --preset linux-release -C Release -L perf`; plain `ctest` skips it.
It is not built under sanitizers.
**Why:** Timing limits are meaningless in Debug or ASan builds.
**Spec:** N-2, AC-N-2.1.

## D-12 Parameter text parsing
**What:** `getValueForText` accepts the text the parameter displays and a bare number: optional leading `+`,
number parsed with `std::from_chars`, optional unit (case-insensitive, optional space). Choices match the choice
name case-insensitively or the 1-based index. Unparseable text returns the current value (no change).
**Why:** Spec 4.5 fixes the display text; the round trip `text -> value -> text` must be exact, and hosts
sometimes send bare numbers. Returning the current value is the documented JUCE behaviour for "no change".
**Spec:** 4.5.

## D-13 Tail length
**What:** `getTailLengthSeconds()` returns 5.0.
**Why:** Upper bound for the longest decay plus filter ring at maximum resonance; zero would let hosts cut
release tails.
**Spec:** R-OUT-1, Appendix A (envelopes).

## D-14 Bus names
**What:** Output buses are named `Main` (stereo by default, mono allowed) and `CV/Gate` (stereo, disabled by
default; left = CV, right = Gate). No input bus. Any other layout is rejected.
**Spec:** R-OUT-2.

## D-15 Instrumentation semantics
**What:** `Instrumentation::hooksForSample` is called once per sample only when an instrumentation is installed;
the `VoiceHooks` struct is reset to "no hook" before each call. `ProbeFrame::sampleTime` counts samples since the
last `prepareToPlay`. Probe values are `float`. Installing or removing goes through an atomic pointer; with no
instrumentation the cost is one atomic acquire load per block.
**Why:** N-8 and N-13 ask for probes and hooks at zero cost when unused.
**Spec:** N-8, N-13 (H1 to H4).

## D-16 Panel input reset from other threads
**What:** When a reset of `PanelInput` (held keys, latches) is requested from a non-message thread, the processor
sets an atomic flag that `getPanelInput()` applies on the next access, instead of `MessageManager::callAsync`.
**Why:** `callAsync` capturing `this` outlived the processor in pluginval (heap corruption in LV2).
**Spec:** N-14.

## D-17 Test Memory access and the Panel state (corrected by QA)
**What:** The test controller's Memory access sends an image of kind `memoryAccess`. `TestController::editMemory`
replaces the Panel state only if the test's edit changed it (`writeMemoryForTesting(memory, panel)`); otherwise
the image replaces Memory only (`writeMemoryForTesting(memory)`) and the sequencer keeps its Panel state, so
Panel events still in the queue are not undone by a Panel state copied from an older snapshot. An access
replacing a pending state load or Memory Reset keeps that image's kind and Panel state (D-6). For every image
kind, R-TR-8 then applies: a current Measure outside 1..Run-on Limit of the Track whose Measures are read
(the effective Track after a load, the playing Track for an access) becomes 1, so it never indexes past the
Track's Run-on range.
**Why:** One image type, one application path; matches state load. The earlier version replaced the Panel state
from a possibly stale snapshot and skipped R-TR-8 for test images.
**Spec:** N-13, N-14, R-TR-8, R-STATE-2.

## D-18 Deferred ADDING_A_PLUGIN test (done: D-M-6)
**What:** The "note start is sample-accurate" test of ADDING_A_PLUGIN section 4 is deferred to the MIDI slice
(AC-R-MIDI-*), since VBX-3 does not play MIDI notes in the foundation.
**Spec:** ADDING_A_PLUGIN section 4, R-MIDI.

## D-19 Voice/sequencer boundary
**What:** The sequencer emits one `ControlFrame` per sample (latched DAC code, Accent bit, CPU Gate, Slide line,
Latch event). Everything analog from the slide circuit and pitch CV onward (gate conditioning, envelopes, filter,
VCA, output, CV/Gate bus values) belongs to `dsp::Voice`. The DAC voltage is `(code + 1) / 12` V
(`dacVolts`).
**Why:** Lets the Voice and the sequencer be built and tested in parallel with no shared code but one header.
**Spec:** Appendix A/B, R-V-*, 7.x.

## D-V-1 Voice numerical method
**What:** The A.9 gate, trigger, MEG and VEG network and the A.7/A.8 cutoff and accent networks run at the host
rate (trapezoidal rule, Newton per block of unknowns, block Gauss-Seidel between the three A.9 blocks). The VCO,
the A.5 shaper, the ladder with its full resonance loop, the VCA and the mixer run at the internal rate
host x round(192 kHz / host) (4x at 44.1/48, 2x at 88.2/96, 1x at 176.4/192), trapezoidal rule with Newton on
y1..y4 per internal sample, then a Kaiser-window FIR decimator (100 dB, pass band to 20 kHz) and the output
high-pass at the host rate. The saw reset and the SQR step the shaper produces at that reset are band-limited
with a 2-point polyBLEP (sub-sample reset time, step height taken from the shaper), as A.12 suggests; the
band-limiting behind the ladder's input pair is D-ALIAS-2. I_f is
interpolated to the internal rate in the log domain, I_ctl linearly. Probes of internal-rate nodes are the
value at the internal sample that coincides with the host sample (N-8). Newton loops stop early once the update
is below 3e-5 (ladder, normalised states) or 2e-6 V (A.9), with first-order correction of the nonlinear terms.
VQ9 is computed as VREF/2 + 0.60 V (3.2667 V; the table rounds it to 3.27 V).
**Why:** Meets every R-V criterion at 44.1, 48 and 96 kHz, N-4 at -80.7 dB (-92.0 dB with D-ALIAS-2) and N-2
with margin (Voice alone 0.75 to 0.80 s for 10 s of the demo Pattern).
**Spec:** 14, A.12, N-2, N-4, N-8.

## D-V-2 B.1 trimmer constants
**What:** TM3 and G_RES are stored per internal rate in `source/dsp/Trimmers.h`: 176.4 kHz TM3 103888.4 ohm,
G_RES 0.77164; 192 kHz TM3 103892.5 ohm, G_RES 0.77171. Other internal rates use the nearest set (N-1). They
were solved with the B.2 ring procedures at Calibration settings (alternating secant solves until both move by
less than 0.01 %); the hidden test `VBX3 Voice: solve the B.1 trimmers TM3 and G_RES` (`[.calibrate]`)
reproduces them.
**Spec:** B.1, B.2, R-V-5, R-V-7, N-1.

## D-V-3 GATE leakage on the CV/Gate bus
**What:** The Ebers-Moll model leaves a reverse leakage of about 2 I_S through Q36 at rest, about 0.4 nV at
GATE. The GATE Probe reports the model value; the CV/Gate bus value (`VoiceOutput::gateVolts`) is 0 while GATE
is at or below 1 uV.
**Why:** GATE OUT is GATE through 1 k and a diode (Appendix C); the bus must read exactly 0 V without a Note
(foundation test "silence without notes", R-OUT-2). Nothing in the circuit model changes.
**Spec:** R-OUT-2, A.9, Appendix C.

## D-V-4 N-4 harmonic reference
**What:** AC-N-4.1 excludes the bins within 3 Hz of k x f0 where f0 is the fundamental measured from the SAW
Probe over the analysis window (B.2 procedure), and separately checks f0 = 523.25 Hz within 2 cents
(measured 523.252 Hz).
**Why:** N-4 says "a harmonic of the fundamental"; R-V-1 allows 2 cents, which is up to 23 Hz at the 38th
harmonic, so a fixed 523.25 Hz grid could misclassify harmonics. With the measured f0 the check is exact.
**Spec:** N-4, AC-N-4.1, R-V-1.

## D-V-5 Voice tests without the sequencer, and their plugin-level variants
**What:** The Voice ACs drive `vbx3::Voice` directly (`tests/VoiceRig.h`). "The demo Pattern Running" is the
demo Pattern's ControlFrame stream synthesised by `PatternScript` at 120 BPM (Ticks at run start + 10 ms,
Latch/gate-on 1.0 ms and gate-off 2.35 ms after the Service Tick, slides and ties per R-SEQ-5..8); MIDI-held
Notes are Latch and CPU Gate on the same sample. AC-R-V-19.1 runs each R-V check as its own test case at 44.1 and
96 kHz (48 kHz is the R-V tests themselves; R-V-6's envmod part runs at all three rates in AC-R-V-6.2). A hidden
`[.perf]` test times the Voice alone on the synthesised demo. These Voice-only tests stay. Since the sequencer
is integrated, the criteria whose Given is a played Pattern or the demo Pattern Running also have plugin-level
variants (`tests/VoicePluginTests.cpp`, tag `[plugin]`) that play through `TestController` and the processor
with the real sequencer: AC-R-V-13.1 (Cs G / N N at 120 BPM), AC-R-V-15.1 (the 130 BPM part), AC-R-V-17.1
(new instance, volume 0 before prepare, demo 4 s), AC-R-V-18.1 (repeat bit-identical; harness block sizes,
and host blocks above 8192, versus 8192) and AC-N-1.1 (192 kHz, seeded random sizes 1..8192 and up to 60000,
Internal and Host sync). AC-N-10.1 and AC-R-V-20.1 had plugin-level variants already.
**Spec:** 13 (Voice criteria), R-V-19, N-1, N-2, N-10.

## D-S-1 Tick time used for edge scheduling
**What:** With the Internal clock a Tick's cause time is its exact (fractional) time per 7.2; with the Host clock
it is the sample on which the Tick takes effect. Service Tick edges (R-SEQ-11/12) are computed from that time.
**Why:** Simplest reading of the time model for both clock sources; host Ticks are sample-quantized by R-CLK-2.
**Spec:** 7.2, R-CLK-2, R-SEQ-11, R-SEQ-12.

## D-S-2 Shared sequencer test helpers
**What:** `tests/SeqTestSupport.h` (header-only) holds the sequencer probe recorder, timing windows and common
gestures (Test Memory write, Pattern Play start) used by all `Seq*Tests.cpp` and `EdgeCaseTests.cpp`.
**Why:** One definition of the time windows of 13 for all sequencer ACs.
**Spec:** 13.

## D-S-3 Voice-dependent assertions while the Voice is a placeholder (retired)
**What:** Retired by QA: the Voice is integrated, so AC-R-PP-5.1 now requires a sounding main output and checks
the fundamentals and the Voice CV Probe (3.750 V within 1 mV at Shift 9) unconditionally. No test skips.
**Spec:** AC-R-PP-5.1.

## D-S-4 R-TR-8 on every change of the effective position
**What:** Whenever the effective trackgroup/Track changes (in any Mode, Running or Stopped), the playing Track
follows it, and the current Measure becomes 1 only if it exceeds the new Track's Run-on Limit (R-TR-8);
otherwise it is kept.
**Why:** Simplest consistent rule; the spec lists the effect without restricting it to one Mode.
**Spec:** R-TR-8.

## D-S-5 Track Write shift gesture on an effective candidate
**What:** In Track Write, a shift gesture whose target candidate is already the effective candidate changes only
the Shift, applied at the next Pattern start.
**Why:** Matches Pattern Play's pending-shift behaviour (R-PP-*).
**Spec:** R-TW-*.

## D-S-6 Cancel-release of the R-PW-11 key
**What:** When the key that started an R-PW-11 pending return is released by a gesture cancel, the pending return is
discarded and the Submode stays.
**Spec:** R-PW-11, R-GEN-3.

## D-S-7 Host drift with two Tick candidates on sample 0
**What:** If the drift correction of R-CLK-2 (d > 0) and the regular grid both put a Tick on sample 0 of a block,
one Tick is emitted.
**Spec:** R-CLK-2.

## D-S-8 Panel sound start with CPU Gate on
**What:** A Panel sound start turns CPU Gate off on the press sample whenever it is on, then follows the Service
Tick schedule for Latch and gate on.
**Spec:** R-SEQ-11, R-SEQ-14.

## D-S-9 Pattern Clear ends the Chain
**What:** Pattern Clear ends a Chain and resets Shift as R-SEL-3 does.
**Spec:** R-SEL-3, R-PW-*.

## D-S-10 Now-playing Probes while Stopped
**What:** While Stopped the now-playing state Probes report none; between run start and the first Tick they report
the Pattern about to play with Step 0.
**Spec:** N-13, 7.4.

## D-S-11 TAP cancel-release during tap writing (corrected by QA)
**What:** A cancel-release of TAP during tap writing acts on the tap Note like a normal TAP release (R-TAPW-4):
the Note ends at the later of the TAP release and the release of the last Pattern Key held since before it;
a Pattern Key still held keeps the Note on and writes Ties. It does nothing else (R-KEY-2). The earlier entry
(the cancel-release ended the Note at once, ignoring held Pattern Keys) contradicted R-TAPW-4 and is withdrawn.
**Why:** R-KEY-2 limits a cancel-release to ending sounds; ending a Note that R-TAPW-4 still sustains is not one
of its effects. Test: `VBX3 tap write: a cancel-release of TAP keeps the tap Note that a held Pattern Key sustains`.
**Spec:** R-TAPW-4, R-KEY-2.

## D-S-12 Track Play TAP while another trackgroup is shown
**What:** In Track Play, TAP is ignored while the selected trackgroup differs from the playing Track's.
**Spec:** R-TP-*.

## D-I-1 Fundamental window of AC-R-PP-5.1
**What:** AC-R-PP-5.1 holds TAP for 500 ms, shorter than the 1.2 s that the B.2 fundamental procedure needs
(1.0 s starting 0.2 s after the Note start). The test applies the B.2 method (SAW Probe rising through
8.225 V, interpolated) over the part of the window that exists: 0.2 s after the Note start to the TAP release.
**Why:** B.2 names the SAW-based value for the output's fundamental; a zero-crossing estimate on the
high-passed, filtered main output is biased by about 3 cents and is not the procedure the spec defines.
**Spec:** AC-R-PP-5.1, B.2.

## D-M-1 Gate off that starts the 2.0 ms wait of R-MIDI-1
**What:** The CPU Gate off that delays a MIDI gate on is the last sample on which the CPU Gate output went
from on to off, whatever caused it (MIDI note-off, Panel sound end, Stop, state load, a gate off earlier on the
same sample). The gate on takes effect on the first sample at or after that off + 2.0 ms; at exactly 2.0 ms
it is immediate. A CPU Gate that was turned on and off again within one sample (never output) is no gate off.
After a prepare or re-prepare there is no earlier gate off (time zero restarts, E-22).
**Why:** R-MIDI-1 speaks of the CPU Gate edge the Voice sees; its purpose is a separate Trigger per Note, so
only an off that was output matters.
**Spec:** R-MIDI-1, A-41, E-22.

## D-M-2 Legato and note-off during the 2.0 ms wait
**What:** A slide start (R-MIDI-2, R-MIDI-3) while the delayed MIDI gate on is pending Latches at once and keeps
the pending gate on. A note-off of the last held note (or CC 120/123) during the wait discards the pending gate
on (R-SEQ-14 a), so that Note gets no gate at all.
**Why:** The slide start does not take over CPU Gate (no gate edge); R-SEQ-14 a lists R-MIDI-3 and R-MIDI-6.
**Spec:** R-MIDI-1..3, R-MIDI-6, R-SEQ-14.

## D-M-3 MIDI while Running, and Panel-sound ownership
**What:** Note-ons are ignored from the run-start sample on (including the 10 ms before the first Tick). Note-offs
and CC 120/123 while Running find no held note and do nothing. Note-ons are also ignored while a tap Note counts
as on (only possible while Running). Every Panel sound or tap Note start releases held MIDI notes. A change of
`mode`, `trackgroup` or `sync` while Stopped leaves held MIDI notes sounding (R-MODE-2 ends Panel sounds only);
a host transport start releases them (R-RUN-3).
**Why:** Simplest reading of R-MIDI-4, R-MIDI-5 and R-SEQ-14 ("a Panel sound or tap Note counts as on").
**Spec:** R-MIDI-4, R-MIDI-5, R-RUN-3, R-MODE-2, R-SEQ-14.

## D-M-4 Defensive MIDI note start with CPU Gate on
**What:** If a first MIDI note-on (no other MIDI note held) finds CPU Gate on, the gate goes off on that sample
and comes on again per D-M-1 (2.0 ms later), like a retrigger. With the rules as implemented this does not occur
(Stopped, no Panel sound on, no MIDI note held means CPU Gate is off).
**Spec:** R-MIDI-1, R-SEQ-14 b.

## D-M-5 MIDI message parsing
**What:** Only complete 3-byte channel messages are read: note-on (0x9n, velocity 0 = note-off), note-off
(0x8n, release velocity ignored), control change 120 and 123 with any value. Everything else, including
SysEx, real-time and system common messages, is ignored (E-25). MIDI events whose timestamp lies outside the
block take effect on its first (negative) or last (beyond the end) sample, in buffer order.
**Spec:** 7.11, E-25, R-GEN-2.

## D-M-6 Sample-accurate note start test for VBX-3
**What:** The template test "note start at its MIDI timestamp" (D-18) asserts that the Latch and the CPU Gate rise
on the timestamp's sample (44.1/48/96 kHz; blocks of 512, 1 and the odd sizes; timestamps 0 to 1000), that the
GATE channel of the CV/Gate bus is exactly 0 before it, and that the main output is within 1e-6 of 0 before it
and above 1e-3 within 20 ms after it. It does not require the first non-zero output sample to equal the
timestamp: in the circuit model the A.9 network delays GATE above 1 uV (the bus threshold of D-V-3) by about
1.9 ms after the CPU Gate edge.
**Spec:** ADDING_A_PLUGIN section 4, R-MIDI-1, A.9.

## D-M-7 Fundamental window of AC-R-MIDI-1.1
**What:** The note of AC-R-MIDI-1.1 lasts 19000 samples (396 ms), shorter than the 1.2 s of the B.2 procedure. As
in D-I-1, the B.2 method (SAW Probe through 8.225 V) is applied from 0.2 s after the Note start to the note-off.
**Spec:** AC-R-MIDI-1.1, B.2.

## D-M-8 Extra checks in the MIDI/IO tests
**What:** AC-R-OUT-4.1 also requires the second (unbypassed) second to equal the reference render sample for
sample; AC-N-3.1 also counts allocations during the second render of N-2 (MIDI note, then Stopped); the
plugin-level AC-R-V-20.1 variant requires the MIDI note to sound before the re-prepare.
**Why:** They show that bypass processes everything as processBlock does, that MIDI handling does not allocate,
and that the re-prepare variant tests a sounding Note.
**Spec:** R-OUT-4, N-3, R-V-20.

## D-M-9 ID-named CTest entry for AC-N-5.1
**What:** `plugins/VBX3/CMakeLists.txt` makes `pluginval: VBX3 VST3` and `pluginval: VBX3 LV2` the setup of a CTest
fixture and adds `VBX3: AC-N-5.1 the template's pluginval tests pass for VBX3` (label `pluginval`) that requires
it. Running the entry runs pluginval once per format; if either fails, the entry is reported "Not Run" and
counted as failed. `cmake/AddTemplatePlugin.cmake` and `cmake/Testing.cmake` are unchanged.
**Spec:** N-5, AC-N-5.1; KICKOFF repository rules.
## D-P-1 Panel editor replaces the generic editor; focus handling
**What:** `createEditor()` returns `vbx3::editor::PanelEditor` (D-2 is superseded). The editor wants keyboard
focus, takes it once when it first becomes showing (`parentHierarchyChanged`, `visibilityChanged`, or the first
timer callback that finds it showing) and on every mouse-down on the Panel. Focus requests and the focus query go
through injectable handlers (default `grabKeyboardFocus()` and `hasKeyboardFocus(true)`); editor tests inject both,
because a component that is not on the desktop cannot hold JUCE's keyboard focus without a display.
**Why:** Spec 5.2 focus rules; N-13 item 10 requires editor tests without a display.
**Spec:** 5.2, N-13 item 10, AC-N-7.3.

## D-P-2 One transform for the scale; drag distances in base pixels
**What:** The whole face (1200 x 584 base coordinates) is one component scaled by an `AffineTransform`; the scale
is the window width / 1200. Resize limits 600 x 292 to 2400 x 1168, fixed aspect ratio 1200/584, JUCE's corner
resizer. Every resize after construction writes the scale to the processor (clamped 50..200 %, not stepped);
opening the editor does not change it. Knob drag distances (200 px, 2000 px with Shift) and the Rotary's 40 px per
position are measured in base pixels, so on screen they scale with the editor.
**Why:** Simplest way to keep every position, hit area and legend of 5.1 proportional; spec 5.2 states the
distances at 100 % scale.
**Spec:** 5.1, 5.2, 4.4, 14 (editor scale steps).

## D-P-3 Wheel notches and mouse buttons
**What:** Each mouse-wheel event with a non-zero vertical delta is one notch (direction from the sign, honouring
`isReversed`; smooth-scroll deltas are not accumulated). Only the primary button makes a pointer hold or turns a
Knob, Rotary or switch; Shift-click and secondary click (JUCE `isPopupMenu`) latch a Key or Button; any button
removes an existing latch; other buttons do nothing.
**Why:** Spec 5.2 gives the step per notch but not how to count notches across platforms.
**Spec:** 5.2.

## D-P-4 Rotary pointer operation and MODE layout
**What:** A mouse-down outside an 8 px hub selects the position whose direction is nearest to the click (so clicking
a position legend selects it); a drag then moves from that position by whole 40 px steps (truncated toward zero),
up = clockwise = higher position. TRACK/GROUP positions 1..7 lie from -135 to +135 degrees; MODE positions lie on the
left from -150 to -30 degrees, so bottom to top (PATTERN WRITE ... TRACK WRITE) is clockwise.
**Spec:** 5.1, 5.2.

## D-P-5 Computer-key tracking
**What:** The editor tracks the 24 mapped key codes (upper-case letters, digits, space, tab) by querying the
key-state function on every `keyStateChanged` and `keyPressed`; only transitions count, so auto-repeat does nothing.
A key-down while Ctrl, Cmd or Alt is down, or while an overlay is open, is inactive: it holds nothing and its key-up
does nothing. `keyPressed` consumes Space and Tab always and mapped keys when no Ctrl, Cmd or Alt is down; with an
overlay open, Esc closes About, Esc and Return cancel Reset Memory.
**Why:** Spec 5.2 and 5.3 (keys still down at overlay close act only after a new press).
**Spec:** 5.2, 5.3, AC-N-7.3.

## D-P-6 Accessibility actions
**What:** The press action of a Key or Button sends a pointer press and, on the first refresh whose snapshot shows
a larger `appliedEventSeq` than at the press (the block that applied the press has been processed), the release.
It is ignored while the control is already held or an overlay is open. Knobs and Rotaries expose a ranged value
interface in plain parameter units (gesture around each set). Switches offer toggle and press actions (both
toggle), which the spec does not list but which a toggle needs.
**Spec:** 5.2.

## D-P-7 Refresh and drawn state
**What:** The refresh timer runs every 25 ms (40 Hz). Each refresh copies the snapshot and compares, against what
was last drawn: the 21 LED states (the full `LedState`, so a flash phase change counts), held and latched state of
the 24 Keys and Buttons (from `PanelInput`, which also reflects resets after state load or Memory Reset), and the
parameter values of Knobs, Rotaries and switches (Rotaries are drawn at the parameter value, 4.5). Only changed
regions are repainted and reported to the repaint observer in base coordinates. User actions run the same diff at
once without copying the snapshot. The drawn state is initialised in the constructor, so the first callback marks
only real changes.
**Spec:** N-7, N-13 item 10, AC-N-7.2.

## D-P-8 Overlays and the context menu
**What:** About and Reset Memory are permanent, hidden children of the face, shown on demand (never deleted inside
their own mouse callbacks); only one is open at a time. Opening one sends `PanelInput::overlayOpened()`. While one is
open, every Panel component ignores pointer input. The popup menu itself releases nothing (spec 5.3 names only the
overlays). Reset confirms with `processor.resetMemory()` (the controller's `confirmMemoryReset` path); Cancel, Esc,
Return and closing the editor change nothing. Editor tests check the menu items through
`PanelEditor::createContextMenu()` and act through `menuItemChosen()` and the overlay buttons' `onClick`, since a
popup window cannot be shown without a display.
**Spec:** 5.3, F-9, KICKOFF step 4.

## D-P-9 Panel sizes and drawing not given by the spec
**What:** K9, K0, K100, K200 are 48 x 40 px keys (the spec sizes only Note Keys and Buttons); TAP is 80 x 56 px
("large"); the rear-strip legends without a control get a jack circle; the time, triplet, saw, square and segno
symbols are simple vector paths; the legend bands are white on black.
**Spec:** 5.1, 11, 14 (exact drawing is the implementer's).

## D-P-10 Flow test inputs
**What:** Consecutive Panel presses in the AC-F tests are 20 ms apart (each a 5 ms press). AC-F-7.1 writes the D-10
Track through Memory access (its Given is "that Track"); AC-F-6.1 builds it through Panel presses. AC-F-5.1 holds TAP
for 1.3 s and measures the B.2 SAW-based fundamental over 1.0 s from 0.2 s after the Note start; "higher" is checked
as more than 50 cents above the centred value (+0.1 `tuning` is +70 cents).
**Spec:** 13 (Flows), B.2.
## D-Q-1 Open editor follows a loaded editor scale
**What:** The refresh timer compares the processor's editor scale with the one the editor last applied or wrote.
When they differ (a state load, R-STATE-2), the editor resizes to the new scale; this resize does not write the
scale back, so a scale that maps to no whole pixel size (for example 133.333 %) is kept exactly. A resize by the
user writes the scale as before (D-P-2).
**Why:** R-STATE-2: "an open editor resizes to the loaded editor scale". The state load may run on any thread, so
the message-thread timer applies it (within one refresh interval).
**Spec:** R-STATE-2, R-UI-9, N-7.

## D-Q-2 Computer keys across a focus change
**What:** On focus loss the editor cancel-releases key holds (`PanelInput::focusLost`), then clears the keys' down
state in `PanelInput` without an event and marks every key track inactive. On focus gain every track is set to
the key's current state (down per the key-state query, inactive): a key that went up while the focus was away
acts on its next press; a key still down acts only after it has been released and pressed again.
**Why:** Key-up events go to another component while the editor has no focus; without the resync the next press
of such a key looked like auto-repeat and was lost.
**Spec:** 5.2, R-KEY-2.

## D-Q-3 Window of the B.2 sine level
**What:** The sine-level measurement (R-V-8, R-V-16) picks the smallest whole cycle count c whose window fills at
least max(0.5 s, 4 periods), sets N = round(c fs / f) and measures at c fs / N, so the test frequency moves by at
most 0.5 / N (below 0.01 %); the test asserts that the move is below 0.1 %. The earlier helper rounded the
frequency to the 2 Hz grid of a fixed 0.5 s window (up to 2 % at 50 Hz), against B.2. Measured afterwards
(48 kHz): f3 51.79 Hz, 6.812 Hz/uA; v3 corners 71.51 Hz and 155.08 Hz (`docs/vbx3/voice-measurements.md`).
**Spec:** B.2 "Level of a sine", R-V-8, R-V-16.

## D-Q-4 Peak window of the 130 BPM part of AC-R-V-15.1
**What:** For the three Accented Notes at 130 BPM, each Note's I_f peak is the maximum from its trigger to the next
Note's trigger; the third Note's window is the B.2 default (300 ms after its trigger). The accent-0 check takes
the spread as max - min of the three peaks in octaves (log2), which must be at most 0.02.
**Why:** Spec conflict: B.2 defines "peak" as the maximum in the 300 ms after the trigger "unless stated", but at
130 BPM the Sixteenth Steps are 115 ms apart, so a 300 ms window of the first Note would contain the (higher,
accumulated) peaks of Notes 2 and 3, and "the I_f peak of the third is at least 0.3 octave above that of the
first" could never hold. The window that ends at the next trigger is the only one that measures each Note's
own peak, which is what R-V-15 describes (accumulation on C13).
**Spec:** R-V-15, AC-R-V-15.1, B.2 "Peaks".

## D-Q-5 Non-finite guard in the Voice
**What:** `Voice::process` adds, once per host sample, the output and the filter (ladder, VCFOUT, RESW of the last
internal sample), envelope (ENV, GATE, CE, I_VEG), cutoff (I_f, V_C13, I_acc), CV and interpolation states and
tests the sum with `std::isfinite`. If it is not finite, every Voice state restarts at the DC operating point of
A.13 at the current parameter targets (smoothers snapped; no allocation) and that sample outputs 0. In normal
operation nothing else changes: a 10 s plugin render of the demo at resonance, accent and envmod 1 with the odd
harness block sizes is bit-identical with and without the guard. Test: `VBX3 Voice: N-10 guard ...` (Hook H1
forces v_in to NaN or infinity).
**Why:** N-10 forbids NaN or infinity at the output in every case; the circuit model cannot produce them from
finite inputs, but a guard costs one addition chain per sample and makes recovery deterministic.
**Spec:** N-10, A.13, R-V-18.

## D-H-1 Demo render
**What:** `docs/vbx3/demo.wav` is written by the hidden test `VBX3: render the demo content to docs/vbx3/demo.wav`
(`tests/DemoRenderTests.cpp`, tag `[.demo]`; `VBX3Tests "[.demo]"`). A fresh instance (all defaults, sync Internal,
tempo 120) with the CV/Gate bus disabled (its Fresh default, R-OUT-2) and a stereo main bus at 48 kHz in blocks of
64 gets RUN/STOP on sample 0 and renders 8 bars of the demo Pattern I-A-1 in Pattern Play: 16 s plus the 10 ms
before the first Tick (R-CLK-1), 768480 samples. The main output is written as 16-bit stereo with
`juce::WavAudioFormat` without extra gain or normalisation, since the R-OUT-1 scale (1.0 = 6.5 V) is the WAV full
scale; the test requires every sample within +-1 and every bar to sound (peak 0.197). The output path is compiled
into that one test file (`VBX3_DEMO_WAV_PATH`, the source tree); `VBX3_DEMO_WAV` overrides it.
**Why:** KICKOFF step 6 asks for a reproducible listening reference rendered through the harness; a hidden test keeps
it out of the `unit` label and out of every CTest run.
**Spec:** 15 (demo content), R-OUT-1, R-CLK-1; KICKOFF "How to work" step 6.

## D-UI-1 Hardware look of the Panel
**What:** On the owner's request the Panel is restyled after a photo of a real Unit, evoking it without copying
its artwork: brushed silver face and a darker recessed keypad tray with outlined sub-panels, silver knurled Knobs,
bar-grip Rotaries, silver push-button caps on white and black key columns, domed LEDs, black legend bands with
orange Pattern numbers. Layout changes for that look: the six tone Knobs form a compact group (pitch 112 px)
between two engraved lines; the rear-socket legends (small triangles instead of jack circles), WAVEFORM and
SYNC IN move into the tone row left of the group, the product name `VBX-3` right of it; the middle row gets the
descriptive legend `Bass Synthesizer` / `Pattern & Track Sequencer` where the name was; the black Note Keys sit
66 px higher (y 404) with their LEDs on the black column above them, so the white keys' caps stay clear of them.
Key sizes, the 1200 x 584 face and all behaviour are unchanged. Held means the cap is drawn 10 % darker. No Roland
logo, model name, "Bass Line" logotype or "Computer Controlled" wording is used. A hidden test
(`[.screenshot]`) paints the editor into PNG files; `docs/vbx3/panel.png` is its 100 % output.
**Why:** Owner request ("get that look into the VTB3 without copying it all too close"). Supersedes the flat
drawing of D-P-9 and the old section 11 wording, which the spec now reflects.
**Spec:** 5.1, 11, 12, 14 (exact drawing is the implementer's).

## D-R-1 Product renamed from VTB3 to VBX-3
**What:** The product is called `VBX-3` (Panel name, About text, host-visible plugin name). Code and file names
use `VBX3`, since a hyphen is not valid in C++ or CMake identifiers: target and binaries `VBX3` (`VBX3.vst3`,
`VBX3.lv2`), directories `plugins/VBX3/` and `docs/vbx3/`, namespace `vbx3`, `VBX3AudioProcessor`, test
executable `VBX3Tests`, state type `VBX3` with child `VBX3Memory`, plugin code `Vbx3`. With the target name the
bundle ID, LV2 URI and CLAP ID change too.
**Why:** Owner request: "VTB3" was considered too close to the TB-303 trademark. All host-visible IDs change
with it (docs/FIXED_DECISIONS.md) and nothing reads the old ones: VBX-3 has not been released, so no user project
or preset depends on them. Host projects or states saved with a VTB3 test build do not load into VBX-3.
In the same step the template's placeholder vendor settings were replaced for the 0.1.0 pre-release: company
`Marco Funk`, manufacturer code `Wz4d`, bundle ID prefix `io.github.wiz4rd-de`, website `https://github.com/wiz4rd-de/VBX-3`,
LV2 URI prefix `https://github.com/wiz4rd-de` (the owner has no domain; the GitHub account is the namespace the owner
controls, and an LV2 URI is only an identifier, so it stays valid if the repository is renamed). `add_template_plugin`
now builds bundle ID, CLAP ID and LV2 URI from the lower-case target name (`io.github.wiz4rd-de.vbx3`,
`https://github.com/wiz4rd-de/vbx3`). From the first release on, all of these but the website are fixed.
AudioPluginsCore v1.0.0 builds these IDs from the target name as it is (`…VBX3`), so `cmake/PluginIds.cmake`
replaces the core's `add_template_plugin()` with a copy that lower-cases the name, until the core does it itself.
**Spec:** none (naming only); the spec documents were updated to the new name.

## D-ALIAS-1 Template aliasing check with VBX-3's own limit
**What:** `tests/AliasingTests.cpp` runs the template's aliasing check (AudioPluginsCore `tmpl_test/Aliasing.h`) through
the processor: notes 53, 64 and 76, Saw and Square, `cutoff` 1, `envmod` 0, `resonance` 0, at 44.1, 48 and 96 kHz, the
envelopes frozen 50 ms after the note-on (Hook H4, as in AC-N-4.1). The check sums all non-harmonic power up to
Nyquist relative to the fundamental. Measured: -105.9 dB (Square, note 76, 44.1 kHz, worst) to -135.0 dB
(`docs/vbx3/voice-measurements.md`). The limit is -100 dB, stricter than the template default of -90 dB.
**Why:** The limit sits between the measured values and what is left when a part of the band-limiting of D-ALIAS-2 is
lost, so it detects each of them: -96 dB without the split of the shaper step at the saturation corner, -68 dB
without the turn-on edge, -72 dB (Saw) without the input pair. Until D-ALIAS-2 the limit was -65 dB (measured then:
-67.5 dB, Square, note 76, 44.1 kHz).
Note 53 replaces note 52: the aliases of a note lie at the distance of the internal rate from its nearest harmonic,
around every harmonic. For note 52 at 192 kHz that distance is 8 Hz, inside the 8 bins on either side of a harmonic
that the measurement counts as the harmonic, so at 48 kHz this case read -116.8 dB while notes 64 and 76 read -78 and
-72 dB. For notes 53, 64 and 76 the distance is 39.7 Hz or more at all three rates.
**Spec:** N-4, A.12; template README "Tests" (aliasing threshold).

## D-ALIAS-2 Band-limiting behind the filter's input pair
**What:** Three additions in `source/dsp` (Oscillator, Voice, Filter), none of which changes a circuit equation or a
component value:
1. The oscillator keeps a continuous-time description of SAW and SQR over the two internal sample intervals around
   its output instant: smooth pieces, SAW linear in time, SQR following the base drive of Q8 before saturation and
   the saturation current after it. `Oscillator::bandLimitedTanh` integrates the tanh of an affine function of SAW
   and SQR over them with the kernel of the 2-point polyBLEP (a triangle of +-1 internal sample), by 5-point
   Gauss-Legendre quadrature per piece, over ln I_F on the edge where Q8 turns on.
2. On the two internal samples around every saw reset and, while the Square is audible, on the samples of that
   turn-on edge, the Voice gives the ladder's input pair the VCFIN without the polyBLEP and adds the difference
   between that kernel average and the tanh of the plain value to the pair's output (`inputPairCorrection` of
   `LadderFilter::process`). C17's state and the feedback voltage count as constant over the kernel. On all other
   samples the path is as before.
3. A shaper step that contains the corner where Q8 enters or leaves saturation is redone as a step to the corner
   and a step from it (the corner is where the base drive meets the drive that gives I_Csat; two passes).
**Why:** The template check read -67.5 to -82 dB (D-ALIAS-1), and the investigation of 2026-12-20 attributed that by
difference renders to three sources, here for note 76 at 44.1 kHz: the input pair's tanh of the polyBLEP'd reset step,
which is not the band-limited tanh of the step (-71.3 dB, all of the Saw's aliasing); the turn-on edge of SQR, which
carried no band-limiting at all (-67.9 dB, the Square's aliasing; G-28 only names the step at the reset); and the
trapezoidal step across the saturation corner (-99.8 dB). Measured alternatives do not reach -90 dB: twice the
internal rate alone gives -78 dB at about +54 % CPU, the Saw is still at -89 dB at 32x, and a deeper or steeper
decimator, linear VCA or mixer stages and tighter solver tolerances change nothing.
Result: -105.9 dB or better in all 18 cases of the check and for every note from 24 to 76 at 44.1, 48 and 96 kHz;
AC-N-4.1 improves from -80.7 to -92.0 dB. Cost: 4.8 to 5.0 % more instructions in the Voice with Saw and 8.4 to
9.4 % with Square (callgrind, notes 40, 64 and 76 at 48 kHz); N-2 times are in `docs/vbx3/voice-measurements.md`.
Effect on the sound: harmonic levels move by at most 0.02 dB (Saw) and 0.12 dB (Square) at the settings of the
check, and by up to 0.55 dB above 15 kHz with the Square and the filter fully open (measured on the prototype of
this change). 42 of the 245 printed Voice measurements change in their 4th to 6th digit; the B.1 solve gives TM3
103888.0 and 103894.6 ohm against 103888.4 and 103894.7 before, so the stored trimmers (D-V-2) stay.
Not covered: what is left lies mostly between 20 kHz and Nyquist, where harmonics just above Nyquist fold back
through the decimator's transition band (its stop band starts at host rate - 20 kHz). With `envmod` 1 that sets the
template figure at -62 to -71 dB; AC-N-4.1 does not count it because N-4 ends at 20 kHz. A stop band from Nyquist
would need about twice the taps and delay. With `resonance` 1 the figure is -67 to -87 dB; its source is not
identified.
**Spec:** N-4, A.12, G-28.

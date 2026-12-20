# VBX-3: Product Spec

Virtual Roland TB-303 Bass Line as an audio plugin, built on the `wiz4rd-de/AudioPluginsTemplate` repository.

Status of this document: normative. The six research reports in `research/` (service manual analog and digital extraction, owner's manual transcription parts 1 and 2, web literature on circuits and on the sequencer) are informative background with page references and source URLs. Where a report and this spec differ, this spec wins.

How facts are labelled in this spec:

| Tag | Meaning |
|---|---|
| [SM p.N] | Read from the Roland TB-303 Service Notes (1st ed. Feb 1982, 3rd printing 1986), PDF page N |
| [OM p.N] | Read from the Roland TB-303 Owner's Manual ('81 DEC), page N |
| [MEAS] | Published measurement of a real unit or an x0xb0x clone (source named in Appendix E) |
| [DERIVED] | Computed from schematic values; formula given |
| [ASSUMED A-n] | A decision made for this product where the sources are silent or disagree; listed in Appendix F |

Nothing in this spec was measured on hardware by the authors. Appendix F lists every assumption and every known unknown.

Revision 2 (2026-12-18) closed every open point found by a five-pass review (two implementers, walkthrough, consistency, circuit model, template fit). A final three-pass review (sequencer rules, walkthrough and boundaries, circuit re-simulation and template fit) added G-29 to G-34 and the owner's answers on Chains, Shift and Pattern Write (G-4, G-8). Appendix G lists the decisions taken in that revision. Where a published target and the normative circuit model disagree, this revision states the value the model produces and keeps the published figure as information only.

Words such as "about", "near" or "roughly" appear only in explanations. They describe consequences of the model and are never targets or parameters. Every target has a number and a tolerance.

## 1. Overview

VBX-3 is a software instrument that reproduces the Roland TB-303 Bass Line (1981/82): its monophonic analog voice (sawtooth/square VCO, 4-pole diode ladder filter, envelope generators, accent and slide circuits, VCA, output stage) as a component-level circuit model using the service-manual component values, and its complete front panel and sequencer (64 patterns, 7 tracks, pitch/time/tap writing, pattern and track play) with the same button procedures and LED behaviour as described in the owner's manual.

It is for musicians and producers who want the instrument inside a DAW or as a standalone application. The core loop: the user programs patterns on the panel exactly as on the hardware, starts the sequencer (from the panel or from the host transport), and shapes the sound with the six tone knobs while it plays.

VBX-3 emulates one nominal unit: factory-calibrated per the service notes, at 27 °C, with fresh batteries, no component spread, no noise, no drift.

## 2. Glossary

| Term | Definition |
|---|---|
| Unit | The emulated hardware instrument as a whole |
| Voice | The analog sound-generating circuit of the Unit (Appendix A) |
| Panel | The emulated front panel: Knobs, Rotaries, Keys, Buttons and LEDs |
| Knob | A continuous Panel control backed by a plugin parameter |
| Rotary | One of the two stepped selectors: MODE Rotary (4 positions) and TRACK/GROUP Rotary (7 positions) |
| Note Key | One of the 13 keys C, C#, D, D#, E, F, F#, G, G#, A, A#, B, C' (C' is the upper C). Semitone value 0..12 |
| Pattern Key | One of the 8 white Note Keys in its role as selector 1..8 (C=1, D=2, E=3, F=4, G=5, A=6, B=7, C'=8) |
| Block | Pattern Keys 1..4 (Block 1) or 5..8 (Block 2) |
| K9, K0, K100, K200 | The four keys right of the Note Keys. Roles: K9 = DOWN / Note / STEP / digit 9. K0 = UP / Tie / triplet / digit 0. K100 = ACCENT / Rest / Section A / hundreds 1. K200 = SLIDE / Section B / hundreds 2 |
| Button | CLEAR (panel legend D.C. / BAR RESET / PATTERN CLEAR), RUN/STOP, PITCH MODE, FUNCTION, TIME MODE, BACK, TAP |
| Hold | A Key or Button is physically down. "Hold X + press Y" means Y goes down while X is down |
| LED | One of 21 indicators: one per Note Key (13), one each above K9, K0, K100, K200, plus PITCH MODE, NORMAL MODE, TIME MODE and RUN |
| Mode | Position of the MODE Rotary: Pattern Write, Pattern Play, Track Play, Track Write |
| Submode | In Pattern Write only: Normal, Pitch, Time. Every other Mode is always in Normal |
| Group | Pattern Group I, II, III or IV |
| Section | Pattern Section A or B |
| Pattern | One of 64 memory positions addressed by Group, Section and number 1..8, written like "II-A-3" |
| Step | The time unit inside a Pattern: one sixteenth note (Step Mode Sixteenth) or one triplet eighth (Step Mode Triplet) |
| Step Count | Number of Steps a Pattern plays: 1..16 (Sixteenth) or 1..15 (Triplet) |
| Time Entry | The stored value of one Step: Note, Tie or Rest |
| Pitch Entry | One element of a Pattern's 16-slot pitch list: Note Key, Down flag, Up flag, Accent flag, Slide flag |
| Note | The sound started by a Note Time Entry; it takes the next Pitch Entry and lasts through the following Tie entries |
| Chain | 2 to 4 consecutive Patterns of one Block played in ascending order as a loop |
| Shift | Transposition of a whole Pattern upward by 0..12 semitones, named by the Note Key that sets it (C = 0 ... C' = 12) |
| Track | One of 7 sequences of Measures, selected by the TRACK/GROUP Rotary |
| Measure | One element of a Track: a Pattern reference (Section, number) and a Shift |
| D.C. Measure | The last Measure of a Track; play returns to Measure 1 after it |
| Segno Measure | The Measure a D.S. jump goes to |
| Run-on Limit | Maximum Measures of a Track including spill into following Tracks: 256 for Tracks 1..4, 192 for Track 5, 128 for Track 6, 64 for Track 7 |
| Clock | The 24-pulses-per-quarter-note timing signal that drives the sequencer |
| Tick | One Clock pulse. A Sixteenth Step is 6 Ticks, a Triplet Step is 8 Ticks |
| Service Tick | The emulated CPU's free-running 1.8 ms timer on which gate and latch edges are issued |
| CPU Gate | The gate signal as issued by the emulated CPU (logic level) |
| GATE | The analog gate node after the gate conditioning circuit (0 V / +12 V with shaped edges) |
| CV | The pitch control voltage at the CV buffer output, 1 V per octave, after the slide circuit |
| Latch | The instant at which a new pitch code and accent bit become active in the Voice |
| Slide Line | The control signal that connects the slide capacitor so that CV glides to a newly latched pitch |
| MEG | Main envelope generator (filter and accent envelope) |
| VEG | Volume envelope generator (VCA envelope) |
| Running / Stopped | State of the sequencer |
| Sync Source | Internal (panel tempo and RUN/STOP) or Host (host tempo and transport) |
| Memory | All Patterns and Tracks plus their markers |
| Probe | A named internal signal or state of the Voice or sequencer that automated tests can read (N-8) |
| Hook | A test-only input that replaces or freezes an internal signal of the Voice (N-13) |
| Memory access | Test-only direct read and write of Patterns, Measures and Track markers without Panel presses (N-13) |
| Note Step, Tie Step, Rest Step | A Step whose Time Entry is Note, Tie or Rest |
| Pass | One play of a Pattern's Step Count Steps from Step 1 |
| Run start | The sample on which the sequencer becomes Running |
| Trigger | A CPU Gate rising edge (it fires the MEG and VEG through the trigger circuit, A.9) |
| CV target | V_DAC of the Latched DAC code, (code + 1) / 12 V |
| Section key | K100 (Section A) or K200 (Section B) |
| Modifier | FUNCTION or PITCH MODE while held |
| Selection | The Pattern or Chain, Section and Shift that Pattern Play plays |
| Pending | A selection, Shift, Track change or D.S. request that has been made while Running and waits for a boundary to take effect |
| Candidate | In Track Write: the Pattern or Chain, Section and Shift chosen for the current Measure but not yet written |
| D.C. arm | In Track Write: the request, made with CLEAR, that the next TAP also sets the D.C. Measure |
| Playing Track | The Track the sequencer reads in Track Play. Equal to `trackgroup` except while a Track change is pending |
| Pitch pointer, step pointer | 0-based write positions in Pitch and Time Submode. Pointer p addresses slot (or Step) p + 1 |
| Slot | One of the 16 Pitch Entries of a Pattern, numbered 1..16 |
| Panel sound | A sound started from the Panel while Stopped: Pitch Submode key (R-PW-6), Pitch Submode TAP (R-PW-7), tuning tone (R-PP-5) |
| Gesture | The presses made during one hold of FUNCTION, of TAP in Pitch Submode, or of a control that started a Panel sound (R-KEY-2) |
| Display | The set of Key LEDs (13 Note Key LEDs plus K9, K0, K100, K200) and what they show |

## 3. Actors & Access

- One local user per plugin instance. No accounts, no roles, no network access, no sharing features.
- Every plugin instance has its own independent Memory and Panel state.
- The host application is a second actor: it supplies audio callbacks, tempo and transport, parameter automation, MIDI notes, and saves and restores plugin state.

## 4. Data Model

### 4.1 Pattern (64 instances)

| Field | Type | Range | Default after Memory Reset |
|---|---|---|---|
| stepMode | enum | Sixteenth, Triplet | Sixteenth |
| stepCount | integer | 1..16 (Sixteenth), 1..15 (Triplet) | 16 |
| time[16] | enum per Step | Note, Tie, Rest | all Rest |
| pitch[16] | Pitch Entry per slot | see 4.2 | all {C, no flags} |

Only `time[0..stepCount-1]` are played. Pitch Entries are never erased by Pattern Clear, only overwritten [OM p.36, p.44].

### 4.2 Pitch Entry

| Field | Type | Range |
|---|---|---|
| key | integer | 0..12 (C..C') |
| down | boolean | Down flag (one octave lower) |
| up | boolean | Up flag (one octave higher) |
| accent | boolean | |
| slide | boolean | glide from this Note into the next Note |

Semitone value of a Pitch Entry: `key - 12` if down is set (also when both flags are set [ASSUMED A-1]), `key + 12` if only up is set, else `key`.

### 4.3 Track memory

One linear array of 448 Measures (7 Tracks x 64). Track T (1..7) starts at array index (T-1)*64. A Track may run on into the following Tracks' Measures up to its Run-on Limit [OM p.66].

| Field | Type | Range | Default after Memory Reset |
|---|---|---|---|
| measure.section | enum | A, B | A |
| measure.number | integer | 1..8 | 1 |
| measure.shift | integer | 0..12 | 0 |
| track[T].dcMeasure | integer | 1..RunOnLimit(T) | 1 |
| track[T].segnoMeasure | integer | 1..RunOnLimit(T) | 1 |

Group of a Track: Tracks 1, 2 use Group I; 3, 4 use II; 5, 6 use III; 7 uses IV. The Group is fixed by the playing Track (R-TR-8, R-TP-3), also while the Track runs on into other Tracks [OM p.65, p.66].

### 4.4 Panel state (saved with the plugin state)

| Field | Range | Default |
|---|---|---|
| selected Section | A, B | A |
| selected Pattern number | 1..8 | 1 |
| selected Chain end | none, or a Pattern number 2..8 in the same Block and greater than the selected Pattern number | none |
| current Measure number (per plugin, not per Track) | 1..256 | 1 |
| Shift in Pattern Play | 0..12 | 0 |
| editor scale | 50..200 % | 100 % |

The selected Section, Pattern, Chain and Shift belong to Pattern Write and Pattern Play. Track Write and Track Play never read or change them (R-TW-2). Pending selections, the candidate, the D.C. arm, pointers, counters and held or latched controls are not Panel state: they are never saved and are cleared by a state load.

### 4.5 Parameters (host-automatable)

Order and IDs are fixed (template rule: never rename, reorder or change ranges after release). All have version hint 1.

| # | ID | Name | Type and range | Default | Meaning |
|---|---|---|---|---|---|
| 1 | `tuning` | Tuning | float -1..+1 | 0 | TUNING Knob; linear in pitch, -700..+700 cents [SM p.1] [ASSUMED A-2] |
| 2 | `cutoff` | Cutoff Freq | float 0..1 | 0.5 | CUT OFF FREQ Knob rotation |
| 3 | `resonance` | Resonance | float 0..1 | 0.5 | RESONANCE Knob rotation (both gangs) |
| 4 | `envmod` | Env Mod | float 0..1 | 0.5 | ENV MOD Knob rotation |
| 5 | `decay` | Decay | float 0..1 | 0.5 | DECAY Knob rotation |
| 6 | `accent` | Accent | float 0..1 | 0.5 | ACCENT Knob rotation |
| 7 | `volume` | Volume | float 0..1 | 0.8 | VOLUME Knob rotation. 0 is silence; there is no power-off position |
| 8 | `waveform` | Waveform | choice: Saw, Square | Saw | WAVEFORM switch |
| 9 | `tempo` | Tempo | float 40..300 BPM, `juce::NormalisableRange<float>(40, 300)` with `setSkewForCentre(120)`, continuous | 120 | TEMPO Knob, used with Sync Source Internal |
| 10 | `sync` | Sync | choice: Internal, Host | Internal | Sync Source (replaces the DIN SYNC IN jack). Internal is the Unit with no DIN plug inserted |
| 11 | `mode` | Mode | choice: Pattern Write, Pattern Play, Track Play, Track Write | Pattern Play | MODE Rotary |
| 12 | `trackgroup` | Track/Group | integer 1..7 | 1 | TRACK/GROUP Rotary |

Knob rotation 0..1 maps to potentiometer wiper position through the taper laws in Appendix A.2. Memory, Panel state and button presses are not parameters. `mode` and `trackgroup` hold the Rotary positions; the effective Mode and Group can lag behind them (R-MODE-1, R-MODE-3), and the Rotaries are always drawn at the parameter value.

Parameter value text shown to the host: parameters 2 to 7 as a whole percentage ("50 %"), `tuning` as signed cents with no decimals ("+0 ct", "-700 ct"), `tempo` with one decimal ("120.0 BPM"), choices by their names, `trackgroup` as the number. Text typed in the host is accepted with or without its unit and parsed as the shown number ("50" = 50 %, "-350" = -350 ct, "120" = 120.0 BPM, a choice by its name, case-insensitive); text that does not parse leaves the value unchanged.

### 4.6 Deletion and reset

- Pattern Clear (R-PW-2) resets one Pattern's time data, Step Mode and Step Count. It keeps its Pitch Entries. No undo.
- Tracks cannot be cleared, only overwritten (as on the Unit).
- Memory Reset (flow F-9) restores every default in 4.1 to 4.4 except the editor scale, and then loads the demo content of section 15. Parameters are not changed. It requires confirmation. No undo.

## 5. Screens

VBX-3 has one window: the plugin editor showing the Panel. There are no loading or error screens; the editor is fully usable as soon as it opens.

### 5.1 Editor window

- Base size 1200 x 584 px (the Unit's 300 x 146 mm face at 4 px/mm). Resizable by dragging a corner, aspect ratio locked, scale 50 % to 200 %. The chosen scale is saved with the plugin state.
- Contents, arranged in the Unit's layout [OM p.8 to p.17, SM p.1]:

| Row | Left to right |
|---|---|
| Tone row, left | Rear-socket legend `MIX IN`. `WAVEFORM` with a two-position slide switch (saw symbol left, square symbol right), `SYNC IN` with a two-position switch labelled `INT` / `HOST` (this replaces the DIN socket) |
| Tone row | Six small Knobs with 11 tick marks each, framed by two engraved lines: `TUNING`, `CUT OFF FREQ`, `RESONANCE`, `ENV MOD`, `DECAY`, `ACCENT` |
| Tone row, right | Rear-socket legends `CV`, `GATE`, `HEADPHONE`, `OUTPUT`, `DC 9V`. Product name `VBX-3` |
| Middle row | Large `TEMPO` Knob (`SLOW` at left end, `FAST` at right end). `TRACK / PATT. GROUP` Rotary with positions 1..7 and group marks I (1, 2), II (3, 4), III (5, 6), IV (7). `MODE` Rotary with positions, bottom to top, PATTERN WRITE, PATTERN PLAY, TRACK PLAY, TRACK WRITE. Descriptive legend `Bass Synthesizer` / `Pattern & Track Sequencer`. Large `VOLUME` Knob (`MAX` at right end) |
| Key row, left block | CLEAR Button under the legends `D.C.`, `BAR RESET`, `PATTERN CLEAR`. RUN LED with RUN/STOP Button |
| Key row, mode block | PITCH MODE Button with LED. FUNCTION Button with NORMAL MODE LED and the small legend `BAR` |
| Key row, keyboard | 13 Note Keys laid out as one piano octave on white and black columns, each with an LED, note names on a black band above. Under the white keys `PATTERN 1..8` on a black band. `DEL` at C#, `INS` at D# |
| Key row, right block | TIME MODE Button with LED. K9, K0, K100, K200, each with an LED, with legends in three bands: time symbols (filled note, tied note, rest); `TRANSPOSE DOWN`, `UP`, `ACCENT`, `SLIDE`; `STEP` / 9, triplet symbol / 0, `A` / 100, `B` / 200 with `PATT. SECTION`. BACK Button with segno symbol. Large TAP Button with `D.S.` above and `WRITE/NEXT` below |

- Sizes at 100 % scale: small Knobs 48 px diameter, TEMPO and VOLUME Knobs 80 px, Rotaries 64 px, Note Keys 56 x 84 px (white) and 40 x 56 px (black), Buttons 48 x 32 px, LEDs 10 px diameter. Positions follow the Unit's layout in the owner's manual drawings (pages 8 to 17); they are not tested beyond AC-N-7.1.
- The names "Roland" and "TB-303", Roland logos and the "Bass Line" logotype do not appear anywhere in the product (section 12). The only exception is the disclaimer sentence of the About overlay (5.3).
- States: there is no empty or overflow state. All text is fixed English legends.

### 5.2 Operating the Panel with a pointer and keyboard

The Unit's procedures need several controls held at once, so:

- A control is held while at least one of these is true: the primary pointer button went down on it and is still down (also if the pointer leaves the control), it is latched, or its computer key is down. The press of the control is the moment this combined state becomes true, the release the moment it becomes false. Rules of section 7 see only these press and release edges.
- Shift-click or secondary-click on a Key or Button that is not latched latches it. Any click on a latched control removes the latch on mouse-down and does not count as a pointer hold, so the control is released then unless a computer key holds it. A latched control shows a 2 px highlight ring (#E0241B).
- Knobs: vertical drag (200 px for full travel at 100 % scale; with Shift held, 2000 px), mouse wheel in steps of 0.01 of the normalised range per notch, double-click resets to the default; dragging up and wheel up turn clockwise (higher value). Rotaries: click a position, drag vertically (40 px per position) or one position per wheel notch, up turning clockwise. The WAVEFORM and SYNC IN switches toggle on click.
- While the editor has keyboard focus, computer keys act as Holds. Keys match by character, case-insensitive, only while no Ctrl, Cmd or Alt key is down at the key-down; Shift is ignored for matching (Shift+9 still matches 9); a held key is released only by its own key-up, whatever modifiers change meanwhile. A key-down transition is a press and a key-up transition a release; operating-system auto-repeat is ignored (key state is tracked through `keyStateChanged` and `KeyPress::isKeyCurrentlyDown`). The editor consumes Space and Tab, so Tab does not move the focus. Some hosts take Space or Tab before the plugin sees them; this is accepted, and the pointer always works:

| Computer key | Control |
|---|---|
| A W S E D F T G Y H U J K | Note Keys C C# D D# E F F# G G# A A# B C' |
| 9, 0, O, P | K9, K0, K100, K200 |
| Space | RUN/STOP |
| Tab | TAP |
| Z, X, C, V, B | CLEAR, PITCH MODE, FUNCTION, TIME MODE, BACK |

- When the editor loses keyboard focus or closes, every control held by a computer key is released (a cancel-release, R-KEY-2).
- The editor takes keyboard focus when it opens and on every mouse-down on the Panel; no Knob, Rotary, switch, Key or Button ever takes keyboard focus itself, so clicking a control never moves the focus away from the editor.
- Every Knob, Rotary, switch, Key and Button has an accessible name and a non-null JUCE accessibility handler (JUCE exposes them to the operating system on macOS and Windows; JUCE 8 has no Linux backend). Names: the Knob and Rotary legends as printed (`TUNING`, `CUT OFF FREQ`, `RESONANCE`, `ENV MOD`, `DECAY`, `ACCENT`, `TEMPO`, `VOLUME`, `TRACK / PATT. GROUP`, `MODE`), `WAVEFORM`, `SYNC IN`, the Button names of the glossary (`CLEAR`, `RUN/STOP`, `PITCH MODE`, `FUNCTION`, `TIME MODE`, `BACK`, `TAP`), Note Keys by note name (`C`, `C#`, ..., `B`, `C'`), and `DOWN / NOTE / STEP 9`, `UP / TIE / TRIPLET 0`, `ACCENT / REST / A 100`, `SLIDE / B 200` for K9, K0, K100, K200. Keys and Buttons offer an accessibility press action, which is a press followed by a release one processed block later; Knobs and Rotaries offer value get and set.

### 5.3 Context menu

Secondary-click on the product name `VBX-3` opens a `juce::PopupMenu` (shown asynchronously, never modal) with two items: `Reset Memory...` (flow F-9) and `About VBX-3`. About shows an in-editor overlay (a child component of the editor, not a separate window) with the text "VBX-3 <version>" and "Independent emulation. Not affiliated with or endorsed by Roland Corporation.", closed by a click anywhere or Esc. Opening an overlay releases every control held by the pointer or a computer key as a cancel-release (R-KEY-2); latches stay. While an overlay is open, the Panel underneath takes no pointer or key input; a mapped key still down when the overlay closes acts only after it has been released and pressed again.

## 6. Flows

Every flow below uses only the rules of section 7; rule IDs are given in brackets. "LED n" means the LED of Pattern Key n. The flows assume Sync Internal (the default). With Sync Host, starting and stopping the host transport replaces the RUN/STOP presses (R-CLK-2).

### F-1 Write a Pattern, step method [OM p.9 to p.17]

1. Sequencer Stopped. Set MODE to Pattern Write, TRACK/GROUP to the wanted Group, press K100 or K200 for the Section, press a Pattern Key [R-SEL-1..3].
2. Hold the Pattern Key and press CLEAR: the Pattern is cleared [R-PW-2].
3. If the Step Count is not 16: hold FUNCTION and press K9 once per Step, release FUNCTION [R-PW-3]. For triplets: hold FUNCTION and press K0 [R-PW-4].
4. Press PITCH MODE. Press Note Keys in playing order, holding K9 or K0 for octave down or up [R-PW-5, R-PW-6]. Each press sounds. Press BACK to step back one entry [R-PW-8]. Press FUNCTION to return to Normal [R-PW-9].
5. Press TIME MODE. Press K9 (Note), K0 (Tie) or K100 (Rest) once per Step [R-PW-10]. After the last Step the Submode returns to Normal by itself [R-PW-11].
6. Press RUN/STOP: the Pattern loops. Press again: it stops at once [R-RUN-1, R-RUN-2].
- Interrupt behaviour: leaving Pitch or Time Submode with FUNCTION at any point keeps everything entered so far. Turning the MODE Rotary while in Pitch or Time Submode returns to Normal first [R-MODE-2].

### F-2 Check a Pattern; add Accent and Slide [OM p.13, p.16, p.40 to p.44]

1. Stopped, Pattern Write, Pattern selected. Press PITCH MODE.
2. Press TAP: the next Pitch Entry sounds while TAP is down and its LEDs show [R-PW-7].
3. While holding TAP, press K100 to toggle Accent, K200 to toggle Slide, K9 or K0 to toggle Down or Up. Release TAP to move to the next entry.
4. Press FUNCTION when done.
5. To check time data: press TIME MODE, then TAP once per Step; each press shows that Step's entry on the LED of K9, K0 or K100 [R-PW-12].

### F-3 Write time data by tapping [OM p.35 to p.37, p.55, p.63]

1. Pattern Write, pitches already written. Press RUN/STOP. (From Pitch or Time Submode this first returns to Normal, R-RUN-3, as in the owner's manual procedure on p.35.)
2. Press CLEAR: the time data is erased and the metronome starts [R-TAPW-1, R-TAPW-2].
3. Tap TAP in time. Hold any Pattern Key while tapping to sustain each Note to the next tap [R-TAPW-3..5].
4. When the Pattern pass in which the first tap fell ends, tap writing ends and the Pattern loops with the new time data [R-TAPW-6].
5. Pressing CLEAR again at any time while Running restarts from step 2.

### F-4 Play Patterns live [OM p.47 to p.49, p.58 to p.61]

1. Stopped. MODE to Pattern Play, choose Group, Section and Pattern. For a Chain, hold the lowest Pattern Key and press the highest one of the same Block [R-PP-2].
2. Press RUN/STOP (Sync Internal) or start the host transport (Sync Host).
3. While Running: press another Pattern Key, Chain or Section key; it takes over when the current Pattern or Chain ends [R-PP-1, R-PP-3]. Hold PITCH MODE and press a Note Key to Shift from the next Pattern start [R-PP-4].
4. Stop: playing stops at once.

### F-5 Tune [OM p.33]

1. Stopped, Pattern Play. Hold PITCH MODE and press the A Note Key. Release.
2. Press TAP: the tuning tone sounds while TAP is down: A at 220 Hz with the TUNING Knob centred [R-PP-5].
3. Turn TUNING.

### F-6 Write a Track [OM p.22 to p.31, p.64 to p.66]

1. Stopped. MODE to Track Write, TRACK/GROUP to the Track. Press CLEAR (bar reset to Measure 1) [R-TR-1].
2. Press RUN/STOP: the Pattern stored in the current Measure loops [R-TW-1].
3. Press a Pattern Key (and Section key if needed) to choose the Pattern for this Measure; optionally hold PITCH MODE and press a Note Key to Shift it [R-TW-2, R-TW-3].
4. On the last Measure only: press CLEAR to arm D.C. [R-TW-5].
5. Press TAP: the Measure is written and the sequencer moves to the next Measure [R-TW-4].
6. Repeat 3 to 5. Press RUN/STOP when finished.
- Interrupt behaviour: stopping before TAP discards the candidate of the current Measure; Measures already written stay.

### F-7 Play a Track [OM p.31, p.67 to p.71]

1. Stopped. MODE to Track Play, TRACK/GROUP to the Track, press CLEAR.
2. Press RUN/STOP or start the host transport: Measures play from the current Measure to the D.C. Measure, then from Measure 1 again [R-TP-1].
3. While Running: turning TRACK/GROUP changes Track after the D.C. Measure [R-TP-3]; TAP requests a D.S. jump [R-TP-4]; holding FUNCTION shows the Measure number [R-TR-4]; holding PITCH MODE shows the Shift [R-TR-5].

### F-8 Edit a Track [OM p.69 to p.73]

1. Stopped, Track Write or Track Play. Hold FUNCTION, press the digits of a Measure number, release FUNCTION [R-TR-2, R-TR-3].
2. Track Write only: hold FUNCTION and press C# (DEL) to delete the current Measure [R-TW-7], or D# (INS) to insert a Measure before it [R-TW-8]; then continue as in F-6 from step 2 to fill the inserted Measure. As in the owner's manual, steps 1 and 2 can be one FUNCTION hold: digits, then C# or D#; the entered number is applied first [R-TW-7].
3. Track Write, Running: press BACK to set the Segno Measure to the current Measure [R-TW-6].
4. Stopped: hold FUNCTION and press CLEAR to display the D.C. Measure number; hold FUNCTION and press BACK to display the Segno Measure number [R-TR-6].

### F-9 Reset Memory

1. Choose `Reset Memory...` in the context menu.
2. An in-editor overlay (a child component of the editor, not a separate window, never a modal loop) shows: title "Reset Memory", text "Erase all 64 patterns and 7 tracks of this instance and load the demo pattern? This cannot be undone.", buttons `Cancel` (default, also Esc and Return) and `Reset`.
3. `Reset`: the sequencer stops (R-RUN-2), held and latched controls are released as cancel-releases (R-KEY-2), Memory and Panel state take the values of section 15 (editor scale unchanged), parameters are unchanged; the Submode becomes Normal and every pending item, gesture, candidate, arm and pointer of 4.4 is cleared, as on a state load. `Cancel`, Esc or closing the editor: Memory, Panel state and parameters do not change (closing the editor still releases controls per R-KEY-2).

### F-10 Play the Voice from MIDI (extension, not on the Unit)

1. Sequencer Stopped. Send MIDI notes: the Voice plays them as defined in R-MIDI-1..4.

### F-11 Host session

1. The host saves the plugin state: parameters, Memory, Panel state and editor scale are stored [R-STATE-1].
2. The host restores it: all of these return; the sequencer is Stopped in Normal Submode [R-STATE-2].

## 7. Rules

Conventions: "ignored" means no state change, no sound, no LED change. Unless a rule says otherwise, a press of a control that no rule covers in the current Mode, Submode and Running state is ignored, and a release does nothing. "Mode" in a rule means the effective Mode (R-MODE-1). All rules in 7.4 and 7.5 apply only in Pattern Write and act on the selected Pattern of the current Group and Section.

### 7.0 Events, Holds and gestures

- **R-GEN-1** Event timing. Panel press and release events from the editor and from computer keys are passed to the audio thread through a lock-free queue (N-14) and take effect on sample 0 of the next processed block. The UI-independent controller that tests use (N-13) accepts events with an explicit sample offset inside a block; every rule refers to the sample on which an event takes effect. Parameter changes take effect at block boundaries (sample 0 of the block, before Panel events of that sample) unless R-PAR-1 smooths them.
- **R-GEN-2** Several events on the same sample: all presses first, in the order FUNCTION, PITCH MODE, K9, K0, K100, K200, TAP, Note Keys low to high, CLEAR, TIME MODE, BACK, RUN/STOP; then all releases in the same order. Two events of the same control on one sample keep their queue order instead. MIDI events of that sample come after the Panel events, in buffer order. After all events of a sample come its Tick action and then the scheduled edges of that sample (R-SEQ-11, R-SEQ-12), except edges discarded by an event of that sample (R-SEQ-14).
- **R-KEY-1** Modifier priority. While FUNCTION is held, Pattern Keys, other Note Keys, K9, K0, K100, K200 act only per R-PW-3, R-PW-4, R-TR-2, R-TW-7 and R-TW-8, or are ignored. While PITCH MODE is held and FUNCTION is not, Note Keys act only per R-PP-4 or R-TW-3, or are ignored, and K9, K0, K100, K200 are ignored (Pitch Submode entry by the PITCH MODE press itself is R-PW-5). Neither Modifier ever triggers R-SEL-2, R-SEL-3, R-PP-1, R-PP-2, R-PP-3 or R-TW-2. If both are held, FUNCTION governs. PITCH MODE and TIME MODE pressed while FUNCTION is held act per R-PW-5 and R-PW-10 where those apply; the Submode change cancels the FUNCTION gesture (R-KEY-2).
- **R-KEY-2** Gestures. A gesture is the presses made during one hold of FUNCTION (Step Count counter, triplet, Measure number entry, DEL, INS), of TAP in Pitch Submode (flag edits), or of a control that started a Panel sound. A gesture starts with the press of the held control (FUNCTION, TAP, or the control that started the Panel sound) and belongs to the effective Mode, Submode and Running state on that press sample. If any of these changes before the release, the gesture is cancelled: the K9 counter and any Measure-number entry not yet applied are discarded, and the release does nothing except end a Panel sound the gesture started, if it is still on (CPU Gate off per R-SEQ-12). Changes a rule already applied during the gesture stay (R-PW-4, R-PW-7 flag edits, R-TW-7, R-TW-8 and the Measure number they applied). Releases caused by closing the editor, losing keyboard focus, opening an overlay (5.3), loading a state or Memory Reset are cancel-releases: they end Panel sounds and do nothing else. A control released by a cancel-release stays released, and is drawn released, until its pointer button or key goes up and is pressed again. Latches are removed on editor close, state load and Memory Reset, and kept on Mode changes.
- **R-KEY-3** Pattern Key sets. When a Pattern Key is pressed while no Modifier is held, S is the set of all Pattern Keys held at that moment, including the new one. If S has one key, the result is that Pattern. If S lies in one Block, the result is the Chain from min(S) to max(S) (a single Pattern if they are equal). If S spans both Blocks, the result is Pattern min(S) alone [OM p.60]. Releasing Pattern Keys never changes a selection (R-TAPW-4 uses held Pattern Keys separately). Pattern Write uses only the newly pressed key (R-PW-1).

### 7.1 Mode, selection, run

- **R-MODE-1** A change of the `mode` parameter while Running is deferred: the effective Mode changes at the moment the sequencer becomes Stopped, to the parameter's value at that moment [ASSUMED A-3; OM p.38 forbids the action]. While Stopped, the effective Mode follows `mode` on the sample the change takes effect.
- **R-MODE-2** Any change of the effective Mode sets the Submode to Normal, ends any Panel sound (CPU Gate off per R-SEQ-12), cancels gestures (R-KEY-2), discards the candidate and the D.C. arm, and disarms tap writing. Holds and latches stay.
- **R-MODE-3** A change of `trackgroup` while Running is deferred until Stopped, except in Track Play (R-TP-3) [OM p.48]. The effective Track/Group position equals `trackgroup` while Stopped; while Running it keeps the value it had at the run start, except in Track Play, where it is the playing Track (R-TP-3). R-SEL-1, R-TR-8, 4.3 and the Group Probe use the effective position.
- **R-SEL-1** In Pattern Write and Pattern Play the Group is I for effective Track/Group position 1 or 2, II for 3 or 4, III for 5 or 6, IV for 7 [OM p.11]. In Track Write and Track Play the Group is that of the Track (4.3).
- **R-SEL-2** Stopped, Pattern Write (Normal) or Pattern Play, no Modifier held: pressing K100 selects Section A, K200 selects Section B, at once. The selected Pattern number and Chain are kept; the Pattern Play Shift becomes 0 [OM p.48].
- **R-SEL-3** Stopped, Pattern Write (Normal) or Pattern Play, no Modifier held: pressing a Pattern Key selects the result of R-KEY-3 (Pattern Play) or that Pattern (Pattern Write, R-PW-1) at once. A single Pattern ends any Chain. The Pattern Play Shift becomes 0.
- **R-RUN-1** With Sync Source Internal (or Host without transport position, R-CLK-3), pressing RUN/STOP toggles between Stopped and Running, in every Mode and Submode [SM p.4: RUN/STOP drives a flip-flop the CPU cannot block]. With Sync Host and a transport position, RUN/STOP is ignored.
- **R-RUN-2** Becoming Stopped takes effect on the same audio sample: CPU Gate off, Slide Line off, Step position back to Step 1, a Chain back to its first Pattern, tap writing disarmed and the metronome off, the Track Write candidate and the D.C. arm discarded, a pending D.S. discarded. Pending items are then applied at once: a pending Pattern Play selection, Section or Shift becomes the selection; a pending Track change takes effect with current Measure 1 [OM p.67]; a deferred `mode` or `trackgroup` change takes effect (R-MODE-1, R-MODE-3). The current Measure stays as last set (R-TR-7), also when R-TW-4 has advanced it and its content had not started sounding.
- **R-RUN-3** Whenever the sequencer becomes Running, in every Mode, any Panel sound ends with CPU Gate off on that sample, and in Pattern Write a Pitch or Time Submode first becomes Normal (as by R-PW-9) [OM p.35 steps 1 and 2]. The later release of the control that started the sound does nothing. Becoming Running also releases all held MIDI notes (R-MIDI-4).

### 7.2 Clock

Time model: sample i of the plugin has time t = i / fs, counted from time zero (the first sample after the plugin is prepared or re-prepared). All instants in this spec are continuous times; an event "at time t" takes effect on the first sample whose time is at or after t. Rounding never accumulates.

- **R-CLK-1** Sync Internal: Tick n of a run (n = 0, 1, 2, ...) is at t_run + 10 ms + the sum of the n preceding Tick intervals, where t_run is the time of the run start sample. A Tick interval is 60 / (24 x `tempo`) seconds, with `tempo` read at the Tick that starts the interval; a tempo change therefore takes effect from the next Tick [SM p.4, DERIVED start one-shot].
- **R-CLK-2** Sync Host (when the host supplies a transport position, R-CLK-3):
  - A transport start is a block whose play-head reports playing while the previous processed block reported not playing (or it is the first block this instance has processed since it was created). The playing flag is recorded for every processed block, whatever `sync` is and across re-prepares; a block without a transport position (R-CLK-3) counts as not playing; a block of 0 samples is not a processed block. The sequencer becomes Running on sample 0 of a transport-start block and Stopped on sample 0 of the first block that reports not playing.
  - After a Stop forced while the host is playing (R-CLK-4, R-STATE-2, E-22, F-9), the sequencer stays Stopped until the next transport start [OM p.77: do not start again after stopping halfway].
  - Ticks: let e be the previous processed block's end position (its p_0 + n x bpm / (60 x fs), n its length). For each Running block with reported ppqStart and bpm: Let d = ppqStart - e. If |d| <= 1e-6 quarter note (continuous play), p_0 = e. Otherwise p_0 = ppqStart, and if 1e-6 < |d| < 1/48 quarter note (drift from a host tempo ramp or rounding, not a jump) the Tick grid continues seamlessly: if d > 0, a Tick occurs on sample 0 for an integer m with 24 e - 1e-7 <= m < 24 ppqStart - 1e-7, if there is one; if d < 0, no Tick occurs in this block for an m whose Tick already occurred in the previous block. A larger |d| (loop, locate) and the first block of a run are jumps. p_i = p_0 + i x bpm / (60 x fs) for i = 0..n. A Tick occurs on sample i when an integer m satisfies 24 p_i - 1e-7 <= m < 24 p_{i+1} - 1e-7. Nothing else creates or suppresses Ticks, except that no Tick occurs in a block whose reported bpm is below 1 or above 999 (E-20). A position jump (loop, locate) therefore creates no Tick by itself and does not reset the sequencer, and a loop that lands exactly on a 1/24 boundary yields exactly one Tick there.
  - `tempo` is ignored; the 10 ms start delay does not apply.
- **R-CLK-3** The host supplies no transport position when `getPlayHead()` is null, when `getPosition()` is empty, or when the returned `PositionInfo` lacks either `getPpqPosition()` or `getBpm()`. The JUCE Standalone always installs a play-head of the last kind. In such a block, Sync Host behaves exactly as Sync Internal (RUN/STOP and `tempo` work). A ppq or bpm value that is not finite counts as missing. If the availability of a transport position changes while Running, the sequencer becomes Stopped on sample 0 of that block; if that block is also a transport start (R-CLK-2), the sequencer then becomes Running on the same sample.
- **R-CLK-4** Changing `sync` while Running makes the sequencer Stopped on the sample the change takes effect [ASSUMED A-5].

### 7.3 Sequencer playback

- **R-SEQ-1** A Sixteenth Step lasts 6 Ticks, a Triplet Step 8 Ticks [MEAS Schmidt]. There is no swing. Tick 0 of a Step is the Tick on which it starts. In both Sync Sources the first Tick of a run is Tick 0 of Step 1; Steps are counted from it and are never aligned to the host's beat or bar position.
- **R-SEQ-2** Pairing: a pitch counter is set to 0 at each Pattern start. Each Note Time Entry plays `pitch[counter mod 16]` and then increments the counter. Tie and Rest entries use no Pitch Entry [OM p.39].
- **R-SEQ-3** DAC code of a Note = 23 + semitone value of its Pitch Entry + Shift in effect (R-SEQ-13). CV target = (code + 1) / 12 volts [SM p.5]. So C = 2.000 V, A = 2.750 V, C' = 3.000 V, C with Down = 1.000 V, C' with Up = 4.000 V, C' with Up and Shift 12 = 5.000 V. The code range is 11..59; it never leaves 0..63.
- **R-SEQ-4** Note start, at Tick 0 of a Note Step: the DAC code and the Accent flag are Latched. If the gate is being held by a slide (R-SEQ-7) this is a slide start: no gate edge, Slide Line on. Otherwise Slide Line off and CPU Gate on.
- **R-SEQ-5** Tie: the sounding Note continues through the Step. A Tie when no Note is sounding (after a Rest) is played as a Rest [ASSUMED A-6].
- **R-SEQ-6** Gate off: the last Step of a Note is its Note Step or its last consecutive Tie Step. CPU Gate goes off at Tick 3 of that Step in Step Mode Sixteenth and at Tick 5 in Step Mode Triplet [MEAS Schmidt, antto; ASSUMED A-7 against Whittle's 3.5 Ticks].
- **R-SEQ-7** Slide: if the Note's Pitch Entry has the Slide flag and the Step after the Note's last Step is a Note Step, R-SEQ-6 is skipped and the gate is held into that next Note. The "Step after" may be Step 1 of the next Pattern to be played, including the same Pattern looping, the next Chain member or the next Measure [OM p.63]. If, at Tick 0 of that following Step, it turns out not to be a Note Step (the selection changed in between), CPU Gate goes off per R-SEQ-11 for that Tick.
- **R-SEQ-8** The Slide Line stays on from a slide start until the next Note start that is not a slide start, or until Stopped. Two slid Notes of equal pitch sound as one tied Note [OM p.44].
- **R-SEQ-9** The Accent bit stays as Latched until the next Latch, also after the gate has gone off [MEAS Schmidt].
- **R-SEQ-10** After the last Step of a Pattern the next Pattern to play starts on the following Tick.
- **R-SEQ-11** Edge timing: Service Tick k is at time k x 1.8 ms from time zero (free-running, unrelated to the Clock) [SM p.6]. A Latch or CPU Gate on that belongs to a Tick at time t takes effect at s + 1.0 ms, where s is the first Service Tick time at or after t. A CPU Gate off takes effect at s + 2.35 ms. A Latch and a gate on of the same Note happen on the same sample, Latch first [MEAS Schmidt: 0.8 to 3.3 ms and 2.25 to 5.45 ms; ASSUMED A-8 for the fixed offsets]. A Slide Line change that belongs to a Note start (R-SEQ-4, R-TAPW-2, R-TAPW-3, R-SEQ-12) takes effect on the sample of that Note's Latch. Exceptions that act on the Tick sample itself: R-RUN-2 and R-TAPW-6.
- **R-SEQ-12** Panel sounds (R-PW-6, R-PW-7, R-PP-5) and tap Notes (R-TAPW-3): Latch and CPU Gate on take effect 1.0 ms after the first Service Tick at or after the press, CPU Gate off 2.35 ms after the first Service Tick at or after the release. Slide Line off. There is one Panel sound at a time: a new Panel sound while one is on turns CPU Gate off on the press sample, then Latches its pitch and Accent and turns CPU Gate on 1.0 ms after the first Service Tick at or after the press (a retrigger); the sound ends only when the control that started the current sound is released.
- **R-SEQ-13** Shift in effect: in Pattern Play the Pattern Play Shift (R-PP-4); in Pattern Write always 0, for playback, auditions, tap Notes and the metronome (R-PW-14); in Track Write the Shift of what is looping (candidate or stored Measure); in Track Play the Shift of the Measure now playing.
- **R-SEQ-14** Scheduled edges. A Latch, CPU Gate on, CPU Gate off or Slide Line change scheduled for a later sample (R-SEQ-7, R-SEQ-11, R-SEQ-12, R-PW-7, R-TAPW-2, R-MIDI-1) that has not yet taken effect is discarded (a) when a rule turns CPU Gate off on the sample of its cause (R-RUN-2, R-RUN-3, R-TAPW-1, R-TAPW-2, R-TAPW-3, R-TAPW-6, the retrigger of R-SEQ-12, R-MIDI-3, R-MIDI-6, R-STATE-2, E-22, F-9), and (b) when a new Panel sound, tap Note or MIDI note start takes over CPU Gate: every scheduled edge of the earlier sound, including its pending CPU Gate off, is discarded. Edges scheduled by the discarding event itself are kept. A Panel sound or tap Note counts as on, for R-SEQ-12, R-TAPW-2 and R-MIDI-5, from its press sample until its CPU Gate off has taken effect [ASSUMED A-40].

### 7.4 Pattern Write

- **R-PW-1** Stopped, Normal: selection works per R-SEL-1..3 with the newly pressed Pattern Key only; a Chain cannot be formed, played or shown in Pattern Write. A Chain selected in Pattern Play is kept in Panel state but ignored here: the selected Pattern (its first member) is used. Returning to Pattern Play restores it unless R-SEL-3 ended it.
- **R-PW-2** Pattern Clear: Stopped, Normal, no Modifier held: hold Pattern Key n and press CLEAR: Pattern n of the current Group and Section gets Step Mode Sixteenth, Step Count 16 and all Time Entries Rest; its Pitch Entries stay; it becomes the selected Pattern [OM p.11, p.53]. If several Pattern Keys are held, n is the most recently pressed one. CLEAR alone is ignored.
- **R-PW-3** Step Count: a FUNCTION hold whose press happened while Stopped in Pattern Write, Normal Submode, counts K9 presses, starting at 0. When FUNCTION is released with counter >= 1, Step Count = min(counter, 16 or 15 by Step Mode) and all Time Entries become Rest [OM p.56; ASSUMED A-9 for clearing]. A FUNCTION press that leaves Pitch or Time Submode (R-PW-9) starts no counter; K9 and K0 are ignored for the rest of that hold.
- **R-PW-4** Triplet: in a FUNCTION hold as in R-PW-3, pressing K0 sets Step Mode Triplet, Step Count 12 and all Time Entries Rest at once [OM p.54]. K9 presses before or after it in the same hold are counted, and on release R-PW-3 applies with the Triplet limit 15. Only Pattern Clear returns a Pattern to Sixteenth [OM p.63].
- **R-PW-5** Stopped, Pattern Write: pressing PITCH MODE enters Pitch Submode with the pitch pointer at 0 (also when already in Pitch Submode, and from Time Submode). Ignored while TAP is held in Pitch Submode.
- **R-PW-6** Stopped, Pitch Submode, TAP not held: pressing a Note Key writes `pitch[pointer] = {key, down = K9 held, up = K0 held, accent off, slide off}`, sounds that pitch (no Shift, no Accent) as a Panel sound while the key is held (R-SEQ-12), then sets pointer = (pointer + 1) mod 16 [OM p.12, p.20, p.44; ASSUMED A-10 for the wrap]. As on the original firmware, the press also sets the Pattern Play Shift to the key's value 0..12 (Down and Up flags ignored); it is heard only in Pattern Play, until a Pattern or Section selection resets it (R-SEL-2, R-SEL-3, R-PP-1) [ASSUMED A-32; Lemus ROM emulation: "the pattern plays transposed by the last note key pressed unless the pattern is reselected"; OM troubleshooting p.45: shift "used for the previous pattern"].
- **R-PW-7** Stopped, Pitch Submode: pressing TAP sounds `pitch[pointer]` with its Accent bit as a Panel sound while TAP is held. While TAP is held, K100 toggles its Accent flag, K200 its Slide flag, K9 its Down flag, K0 its Up flag; a change of Down, Up or Accent re-Latches the DAC code and Accent bit 1.0 ms after the first Service Tick at or after the press, without a gate edge. Note Keys, BACK, PITCH MODE and TIME MODE are ignored while TAP is held. Releasing TAP ends the sound and sets pointer = (pointer + 1) mod 16 [OM p.41 to p.43].
- **R-PW-8** BACK in Pitch or Time Submode moves the pointer back by 1, not below 0, makes no sound and changes no data [OM p.13; ASSUMED A-11 for Time].
- **R-PW-9** FUNCTION pressed in Pitch or Time Submode returns to Normal. Everything written stays.
- **R-PW-10** Stopped, Pattern Write: pressing TIME MODE enters Time Submode with the step pointer at 0 (also when already in Time Submode, and from Pitch Submode). K9 writes Note, K0 writes Tie, K100 writes Rest to `time[pointer]`, then pointer + 1. A Tie written at pointer 0 is stored as Note [OM p.63]. No sound is made and CV does not change [OM p.15, p.79].
- **R-PW-11** When the step pointer reaches Step Count, the Submode returns to Normal on the release of the key (K9, K0, K100 or TAP) whose press moved it there, so that entry's LED stays visible while the key is down [OM p.15, p.54]. Until that release, K9, K0, K100, TAP and BACK are ignored; no data is ever written at pointer >= Step Count. If the Submode or effective Mode changes before that release (PITCH MODE, TIME MODE, FUNCTION, RUN/STOP, `mode`), the pending return is discarded and the release does nothing.
- **R-PW-12** Time Submode: pressing TAP shows `time[pointer]` per R-LED-6 and sets pointer + 1, with R-PW-11 applied on the TAP release [OM p.16].
- **R-PW-13** Running in Pattern Write: the selected Pattern loops. Only RUN/STOP, CLEAR (R-TAPW-1), TAP (R-TAPW-3, only while tap writing is armed) and Pattern Keys as sustain keys (R-TAPW-4, only while armed) act; every other control, including Pattern Keys as selectors, Section keys and FUNCTION gestures, is ignored [ASSUMED A-12].
- **R-PW-14** In Pattern Write the Shift in effect is always 0, for playback, auditions, tap Notes and the metronome. The Pattern Play Shift (including the value R-PW-6 leaves in it) is kept and applies again in Pattern Play [OM p.79: a Pattern spans 1 to 4 V; the manual's Pattern Write procedures play the Pattern untransposed].

### 7.5 Tap writing

- **R-TAPW-1** Running, Pattern Write: pressing CLEAR sets all Time Entries of the selected Pattern to Rest, turns CPU Gate off on the press sample, and arms tap writing with tap counter 0 and no recording pass yet [OM p.36, p.37]. Pressing CLEAR again while armed or after the recording pass does the same again.
- **R-TAPW-2** Metronome, while armed: at Tick 0 of every second Step starting with Step 1 (Sixteenth) or every third Step starting with Step 1 (Triplet) a click is played: Latch DAC code 35 on Step 1 and 47 on the other Steps, no Accent, Slide Line off, CPU Gate on per R-SEQ-11 for Tick 0 and off per R-SEQ-11 for Tick 1 of that Step [OM p.36, p.55, p.56 for the spacing and the lower first click; ASSUMED A-13 for pitch and length]. A tap Note is sounding from its TAP press sample until its CPU Gate goes off. No click is played on a Step at whose Tick 0 a tap Note is sounding. A TAP press that stores a Note while a click is pending or sounding (from the click's Tick 0 until its CPU Gate off) ends the click: any click Latch or gate edge not yet taken effect is discarded, CPU Gate goes off on the press sample if it is on, and the tap Note Latches and turns CPU Gate on per R-SEQ-12, so it has its own Trigger.
- **R-TAPW-3** A TAP press targets the Step whose Tick 0 time is nearest to the press (the later one on a tie; past the last Step means Step 1 of the next pass). The target is decided on the press sample; the next Step's Tick 0 time is predicted from the last Tick and the Tick interval in force at the press (before the first Tick of the run the target is Step 1) (Sync Internal: current `tempo`; Sync Host: the current block's bpm), assuming no later change. If no recording pass is set yet, the pass containing the target Step becomes the recording pass (R-TAPW-5). A target outside the recording pass, or a Step that already received a tap, is ignored (no store, no sound). Otherwise the press stores Note in the target Step, Latches `pitch[tap counter mod 16]` with its Accent flag (Slide flag not applied, Slide Line off), turns CPU Gate on per R-SEQ-12 and increments the tap counter. If a tap Note is still sounding, its CPU Gate goes off on the press sample and on again per R-SEQ-12.
- **R-TAPW-4** At Tick 0 of each later Step of the recording pass before the next tapped Step: if, on that Tick's sample after its events (R-GEN-2), TAP is still held since the last tap, or a Pattern Key held since before TAP was released is still held, the Step is stored as Tie and the Note continues; otherwise it stays Rest. The tap Note's CPU Gate goes off per R-SEQ-12 at the later of the TAP release and the release of the last held Pattern Key; a Pattern Key pressed after the Note has ended does nothing [OM p.37, p.63].
- **R-TAPW-5** The recording pass is the Pattern pass that contains the target Step of the first tap after arming.
- **R-TAPW-6** When the recording pass ends (Tick 0 of Step 1 of the next pass), a tap Note still sounding ends with CPU Gate off on that Tick's sample, tap writing disarms, the metronome stops, and Step 1 plays from Memory per R-SEQ-4 and R-SEQ-11. Holding TAP or Pattern Keys has no further effect.
- **R-TAPW-7** While tap writing is armed (from the CLEAR press until the recording pass ends), the Time Entries of the selected Pattern are not played: Notes start only by TAP and continue only by R-TAPW-4; the metronome is the only other sound. Steps, Ticks and pass ends advance normally.

### 7.6 Pattern Play

- **R-PP-1** Running, no Modifier held: pressing Pattern Keys makes the result of R-KEY-3 the pending selection {Pattern or Chain, Section}, with the pending selection's Section if one exists, else the Section now playing; a Section key (R-PP-3) sets its Section, taking the Pattern or Chain from the pending selection if one exists, else from the playing selection (the whole Chain if a Chain plays); the latest gesture wins. A pending selection takes effect at the end of the pass of the current Pattern or, while a Chain plays, only at the end of the Chain's last member [OM p.48; p.59: "the pattern does not change until the series of patterns finish"]. When it takes effect the Shift becomes 0 ("changing to a different pattern removes the shift", OM p.48), unless a Shift gesture (R-PP-4) was made after the selection gesture; then that Shift applies [ASSUMED A-29].
- **R-PP-2** Chains: formed by R-KEY-3, 2 to 4 consecutive Patterns of one Block played in ascending order as a loop [OM p.60; ASSUMED A-14 for the cross-Block case]. Stopped: selected at once (R-SEL-3). Running: pending per R-PP-1.
- **R-PP-3** Running, no Modifier held: pressing K100 or K200 sets the pending selection's Section to that key's Section per R-PP-1 (also when it equals the playing Section, which then only resets the Shift when it takes effect).
- **R-PP-4** Shift: holding PITCH MODE and pressing a Note Key sets the Shift to that key's value 0..12. Stopped: at once. Running: the Shift is pending and takes effect at the next Pattern start, including the start of the next member of a playing Chain, and stays for every Pattern that follows until a selection takes effect (R-PP-1) [OM p.48: "the shifted pattern will be played from the first note of the next measure"; p.59: "when shifting, both patterns are shifted"].
- **R-PP-5** Tuning tone: Stopped, Pattern Play, no Modifier held: pressing TAP sounds DAC code 35 + Shift, no Accent, as a Panel sound while TAP is held (3.000 V for Shift 0). With Shift 9 and TUNING centred this is 220 Hz [OM p.33, p.88]. The tone's DAC code is fixed on the TAP press; a Shift or selection change while TAP is held does not re-Latch it.
- **R-PP-6** In Pattern Play, CLEAR, TIME MODE, BACK and FUNCTION (and K9, K0 without PITCH MODE) are ignored, and TAP is ignored while Running [OM p.49].

### 7.7 Tracks, common to Track Write and Track Play

- **R-TR-1** Bar reset: Stopped, FUNCTION not held: pressing CLEAR sets the current Measure to 1 [OM p.24].
- **R-TR-2** Measure number entry: Stopped, during a FUNCTION hold whose press happened in Track Write or Track Play while Stopped: K100 sets hundreds = 1, K200 sets hundreds = 2; a digit press d (Pattern Keys = 1..8, K9 = 9, K0 = 0) sets low = (low x 10 + d) mod 100. Hundreds and low start at 0 when FUNCTION goes down, and any of these presses is an entry press. Value = hundreds x 100 + low. Examples: K100, 3, 1 gives 131; 5, 5 gives 55; K100, 1 gives 101; 1, K0 gives 10; 1, 2, 3 gives 23 [OM p.69].
- **R-TR-3** When FUNCTION is released after at least one entry press, the current Measure becomes the value if it is valid, otherwise nothing changes. Valid: 1..Run-on Limit in Track Write, 1..D.C. Measure in Track Play. Running, FUNCTION only shows the display (R-TR-4); entry presses are ignored.
- **R-TR-4** While FUNCTION is held, Stopped or Running, the Display shows a Measure number per R-LED-7: the value being entered once an entry press was made, else the current Measure number; after a C# or D# has applied an entry (R-TW-7, R-TW-8), the current Measure number until the next entry press [OM p.73].
- **R-TR-5** While PITCH MODE is held, the Display shows a Shift per R-LED-10 and the PITCH MODE LED is lit [OM p.29, p.73].
- **R-TR-6** Stopped: while FUNCTION and CLEAR are both held the Display shows the D.C. Measure number; while FUNCTION and BACK are both held, the Segno Measure number; if CLEAR and BACK are both held, the one pressed last decides. Nothing is changed. This takes precedence over R-TR-4 and R-TR-1 [OM p.73].
- **R-TR-7** Becoming Stopped keeps the current Measure number; the next run starts at Step 1 of that Measure [OM p.32].
- **R-TR-8** All Track rules refer to the playing Track (glossary). Stopped, and in Track Write while Running, the playing Track is the effective Track/Group position (R-MODE-3). Whenever a Track change takes effect (Stopped, at Stop, or at the D.C. boundary of R-TP-3) and the current Measure exceeds the new Track's Run-on Limit, the current Measure becomes 1.
- **R-TR-9** In Track Write and Track Play while Stopped, Note Keys, K9, K0, K100, K200, TAP and BACK pressed without FUNCTION are ignored. PITCH MODE + Note Key is ignored as well; PITCH MODE only shows the Display (R-TR-5).

### 7.8 Track Write

- **R-TW-1** Running: what is looping is the candidate if one has taken effect, else the stored Pattern of the current Measure with its stored Section and Shift. Measures do not advance by themselves [OM p.24, p.64].
- **R-TW-2** Running, no Modifier held: pressing Pattern Keys creates or replaces the candidate with the result of R-KEY-3, in the candidate's Section if one exists, else the current Measure's stored Section, with Shift 0. Pressing K100 or K200 sets the candidate's Section and its Shift becomes 0; if there is no candidate, it creates one from the current Measure's stored Pattern number in that Section with Shift 0. A candidate takes effect (starts looping) at the end of the pass of the single Pattern now sounding, also inside a Chain [OM p.25]. The Track modes never change the Panel state's selected Section, Pattern, Chain or Shift.
- **R-TW-3** Running: holding PITCH MODE and pressing a Note Key sets the candidate's Shift (creating a candidate from the current Measure's stored Pattern and Section if there is none), audible from the next Pattern start [OM p.26].
- **R-TW-4** Running: pressing TAP (WRITE/NEXT): if a candidate exists it is written to the current Measure m; a Chain of n Patterns is written to Measures m..m+n-1 with the same Section and Shift [OM p.64, p.65]. Measure numbers past the Run-on Limit wrap to 1, 2, ... [OM p.66]. If D.C. is armed, the D.C. Measure becomes the last Measure just written, or m if there was no candidate. Then the candidate and the arm are cleared and the current Measure becomes the Measure after the last one written (m + 1 without a candidate), wrapping to 1 past the Run-on Limit. The new current Measure's stored Pattern starts looping at the end of the pass of the single Pattern now sounding. From the TAP press on, every rule that refers to the current Measure (CLEAR, BACK, FUNCTION display, a further TAP) uses the new number, while the old content sounds until the pass ends. Several TAPs within one pass each advance the Measure.
- **R-TW-5** Running: pressing CLEAR arms D.C. [OM p.28]. The arm is discarded by R-RUN-2 and R-MODE-2.
- **R-TW-6** Running: pressing BACK sets the Segno Measure to the current Measure at once [OM p.70].
- **R-TW-7** Delete: Stopped, while FUNCTION is held, press C#. If entry presses were made in this FUNCTION hold, the entered value first becomes the current Measure per R-TR-3 (if it is invalid, the C# press is ignored) and the entry ends, so the FUNCTION release changes nothing more. Further digit or Section-key presses in the same FUNCTION hold start a new entry with hundreds = 0 and low = 0, applied by a further C# or D# or at the FUNCTION release per R-TR-3. Then: if current Measure < D.C. Measure, the Measures after it up to the D.C. Measure move one position earlier, the D.C. Measure number decreases by 1, and the Measure slot after the new D.C. Measure keeps its old content. Otherwise ignored. The Segno Measure number does not change [OM p.71, p.72].
- **R-TW-8** Insert: Stopped, while FUNCTION is held, press D#, with the same first step as R-TW-7. Then: if current Measure <= D.C. Measure and D.C. Measure < Run-on Limit, the Measures from the current one to the D.C. Measure move one position later, the current Measure keeps its number and holds a copy of the Measure that was there, and the D.C. Measure number increases by 1. Otherwise ignored. The Segno Measure number does not change [OM p.72, p.73].

### 7.9 Track Play

- **R-TP-1** Running: each Measure plays its Pattern once with its Section and Shift, then the next Measure; after the D.C. Measure play continues at Measure 1 [OM p.31, p.65]. If the current Measure is beyond the D.C. Measure when the run starts, it becomes 1. While Running, the current Measure is the Measure now playing.
- **R-TP-2** Pattern Keys, K9, K0, K100, K200 and BACK pressed without FUNCTION, and TIME MODE, are ignored in Track Play; CLEAR is ignored while Running.
- **R-TP-3** Running: while `trackgroup` differs from the playing Track, a Track change is pending. The playing Track plays through its D.C. Measure, then `trackgroup`'s value at that moment becomes the playing Track and starts at its Measure 1 with its Group [OM p.67]. Turning back to the playing Track before then cancels the change.
- **R-TP-4** D.S.: Running, no Track change pending: pressing TAP makes play continue at the Segno Measure after the current Measure ends, also from the D.C. Measure and also when the Segno Measure lies ahead [OM p.71]. A Segno Measure beyond the D.C. Measure counts as Measure 1. A second TAP before the jump changes nothing. TAP is ignored while a Track change is pending, and a Track change made while a D.S. is pending cancels the D.S.
- **R-TP-5** In Track Play, Running or Stopped, the PITCH MODE + Note Key gesture changes nothing.

### 7.10 LEDs

- **R-LED-0** The Display is decided by the first matching line of this list; every Key LED it does not name is off:
  1. Track Write or Track Play, Stopped, FUNCTION and CLEAR held, or FUNCTION and BACK held: R-TR-6. If CLEAR and BACK are both held, the one pressed last decides.
  2. Track Write or Track Play, FUNCTION held: R-TR-4.
  3. Pattern Play, Track Write or Track Play, PITCH MODE held: R-LED-10.
  4. Pattern Write, Pitch Submode: R-LED-5. Time Submode: R-LED-6.
  5. Pattern Write, Normal, Stopped, FUNCTION held: R-LED-3 plus R-LED-9.
  6. Pattern Write or Pattern Play: R-LED-3. Track Write or Track Play: R-LED-8.
- **R-LED-1** RUN LED: lit while Running.
- **R-LED-2** NORMAL MODE LED lit in Normal Submode (always outside Pattern Write); PITCH MODE LED lit in Pitch Submode and while PITCH MODE is held in Pattern Play, Track Play or Track Write; TIME MODE LED lit in Time Submode.
- **R-LED-3** Normal display in Pattern Write and Pattern Play: the Section LED (K100 for A, K200 for B) of the Pattern now playing (Stopped: of the selection) is steady. The LED of the Pattern now playing flashes (Stopped: the selected Pattern, which is the first member of a Chain). In Pattern Play the other members of a playing or selected Chain are steady, and the Pattern LEDs of a pending selection are steady whatever its Section; a pending Section lights nothing until it takes effect. When one LED is both flashing and steady, it flashes [OM p.8, p.59].
- **R-LED-4** Flash timing: Stopped: on for 250 ms, off for 250 ms, starting in the on phase at time zero and again on each sample the sequencer becomes Stopped. Running: on from the run start through Tick 11, off during Ticks 12..23, and so on in groups of 24 Ticks, Tick 0 being the first Tick of the run [ASSUMED A-15].
- **R-LED-5** Pitch Submode: all Key LEDs are off on entry. After R-PW-6, and from the TAP press of R-PW-7 on, the LEDs show that Pitch Entry (updated by flag edits) until the next entry action: its Note Key LED, K9 for Down, K0 for Up, K100 for Accent, K200 for Slide, all steady [OM p.19, p.43]. After BACK they show the entry at the new pointer - 1, or all off at pointer 0.
- **R-LED-6** Time Submode: all Key LEDs off on entry; after each write or TAP, only the LED of K9, K0 or K100 for that Time Entry as stored is lit, steady, until the next one [OM p.15]. After BACK they show the entry at the new pointer - 1, or all off at pointer 0.
- **R-LED-7** Number display: hundreds 1 or 2 lights K100 or K200 steady; a tens digit other than 0 lights its digit LED steady; the units digit LED flashes (digit LEDs: 1..8 the Pattern Key LEDs, 9 the K9 LED, 0 the K0 LED). If the tens digit is shown and equals the units digit, that LED alternates 500 ms steady and 500 ms flashing. A tens digit of 0 and a hundreds digit of 0 are not shown. Flashing here is 250 ms on, 250 ms off, and the 500 ms alternation starts steady; both run from time zero on the sample clock [OM p.69; ASSUMED A-16 for zeros and timing].
- **R-LED-8** Normal display in Track Write and Track Play: as R-LED-3 for the Pattern and Section now sounding (Stopped: the current Measure's stored Pattern and Section). In Track Write, a candidate that has not yet taken effect shows its Pattern LED(s) steady; once it loops, a Chain candidate is shown as in R-LED-3 [OM p.25, p.31].
- **R-LED-9** While FUNCTION is held in Pattern Write (R-PW-3 hold), the K9 LED is lit, steady, from the first K9 press and the K0 LED from a K0 press until FUNCTION is released [OM p.54, p.56].
- **R-LED-10** Shift display: only the Note Key LED of a Shift is lit, steady (C for 0). The Shift shown is, by precedence: one set by a Note Key during this PITCH MODE hold; in Pattern Play the pending Shift if one exists, else the Shift in effect; in Track Write the candidate's Shift if a candidate exists, else the current Measure's stored Shift; in Track Play the Shift of the Measure now playing (Stopped: the current Measure) [OM p.26 step 10, p.29 to p.33].

### 7.11 MIDI (extension)

- **R-MIDI-1** Stopped: a MIDI note-on with note number n from 13 to 76 and velocity >= 1 on any channel Latches DAC code n - 13 (note 36 = C at 2.000 V, 65.41 Hz; note 45 = 110 Hz) and Accent = (velocity >= 100), Slide Line off, and turns CPU Gate on, on the sample of the event, with no Service Tick delay; but if CPU Gate went off less than 2.0 ms earlier (including on the same sample, as when a note-off and the next note-on touch), CPU Gate on takes effect 2.0 ms after that CPU Gate off, so the new Note gets its own gate edge and Trigger [ASSUMED A-41]. Other note numbers are ignored. A note-on with velocity 0 is a note-off. A note-on for a note number already held is ignored. Channels are ignored throughout 7.11: a note-off on any channel releases that note number.
- **R-MIDI-2** A note-on while another MIDI note is held is a slide start (R-SEQ-4): no gate edge, Slide Line on.
- **R-MIDI-3** A note-off of the sounding note while other notes are held makes the most recently pressed held note the target as a slide start (its own velocity sets the Accent bit). A note-off of a held note that is not sounding only removes it. A note-off of the last held note turns CPU Gate off on that sample; the Slide Line stays as it is (R-SEQ-8).
- **R-MIDI-4** While Running, MIDI notes are ignored. Becoming Running releases all held MIDI notes. MIDI events never change Memory.
- **R-MIDI-5** Panel sounds win: a Panel sound start releases all held MIDI notes (the Panel sound's own retrigger rule R-SEQ-12 applies), and MIDI note-ons are ignored while a Panel sound is on.
- **R-MIDI-6** "All Notes Off" (CC 123) and "All Sound Off" (CC 120) on any channel release all held MIDI notes: CPU Gate off on that sample if a MIDI note was sounding. Every other MIDI message is ignored.

### 7.12 Outputs, parameters, state

- **R-OUT-1** Main output bus: mono or stereo. Stereo carries the identical signal on both channels. Scale: 1.0 = 6.5 V at the Unit's OUTPUT jack without load [ASSUMED A-17].
- **R-OUT-2** Optional second output bus "CV/Gate" (stereo): channel 1 = CV in volts x 0.1; channel 2 = GATE in volts / 12. It is disabled by default where the format has a notion of enabled buses (VST3, Standalone); the AU and LV2 wrappers always enable it, so the processor fills it whenever it is present. Accepted layouts: main mono or stereo, CV/Gate disabled or stereo, no input bus. There is no audio input (MIX IN is out of scope).
- **R-OUT-3** Latency reported to the host is 0 samples. Service Tick delays are part of the emulated timing and are not compensated.
- **R-OUT-4** Bypass: when the host bypasses VBX-3 through the plugin's bypass (JUCE `processBlockBypassed`), VBX-3 processes Panel events, MIDI, the sequencer and the Voice exactly as in `processBlock` and publishes the snapshot, then sets every channel of both output buses to 0. A host that bypasses by not calling the processor is covered by E-28.
- **R-PAR-1** Parameters 1 to 7 are smoothed by a one-pole smoother with a 5 ms time constant applied to the parameter value (Knob rotation) before the taper of A.2; the smoothed values are Probes. `waveform` changes with a 5 ms linear equal-gain crossfade of the filter input: VCFIN = (1 - g) x SAW + g x SQR with g ramping between 0 and 1, both nodes always computed. `tempo`, `sync`, `mode` and `trackgroup` are not smoothed. On construction and on every prepare each smoother is set to the current parameter value without a ramp.
- **R-STATE-1** The saved plugin state holds all parameters, the Memory (4.1 to 4.3), the Panel state (4.4, including the editor scale) and the template's state type `VBX3` with state version 1. The state uses the format `tmpl::saveVersionedState` produces (root = `apvts.copyState()` with `stateVersion` 1) plus one child element `VBX3Memory` appended to that copied root before `copyXmlToBinary`. Implement this either by adding an optional `std::function<void(juce::ValueTree&)>` parameter to `tmpl::saveVersionedState` (default empty, so existing callers and `TemplateSharedTests` are unchanged) or by an equivalent local function in `plugins/VBX3/`. Memory and Panel state are encoded compactly inside `VBX3Memory` (for example one base64 attribute per Pattern and per Track) so that N-9 holds.
- **R-STATE-2** Loading a state restores all of these and leaves the sequencer Stopped (R-RUN-2; with Sync Host it stays Stopped until the next transport start), Submode Normal, all controls released as cancel-releases and unlatched (R-KEY-2), held MIDI notes released and CPU Gate off on the load sample; the Voice then decays naturally. A state without the Memory element (for example from a parameters-only preset) loads the parameters only: Memory, Panel state, Running state, Submode, holds, latches and held MIDI notes are unchanged, and resulting `mode`, `trackgroup` and `sync` changes act per R-MODE-1, R-MODE-3 and R-CLK-4. On load the data is decoded with `getXmlFromBinary`. A state that is not parseable, has a root type other than `VBX3`, or has `stateVersion` above 1 changes nothing; this deliberately departs from the template's load-from-newer rule in `docs/FIXED_DECISIONS.md` (record it in `DECISIONS.md`). Otherwise the `VBX3Memory` child is removed from the tree and the remaining tree goes to the APVTS (`apvts.replaceState`, after the template's migration steps for older versions), so the APVTS tree never holds Memory. A state whose `VBX3Memory` child is present but cannot be decoded completely, or holds any value outside the ranges and constraints of 4.1 to 4.4 (including an editor scale outside 50..200 %), is rejected as a whole and changes nothing. After a successful load R-TR-8 applies to the loaded current Measure, and an open editor resizes to the loaded editor scale.

### 7.13 Voice (sound) rules

The Voice is implemented as the circuit model of Appendix A. The rules below are the externally checkable behaviour of that model with the nominal values and virtual trimmer settings of Appendix B. "Calibration settings" means: `cutoff` 0.5, `resonance` 1, `envmod` 0, `decay` 0, `accent` 0, Saw, `tuning` 0. Where a figure is marked "model", it is what the Appendix A equations produce (computed during the spec review, see Appendix G); the published source figure is given for information. Measurement procedures are in Appendix B.2.

- **R-V-1** Pitch: VCO frequency = 110 Hz x 2^(CV - 2.75 + 700 x `tuning` / 1200), within 2 cents at `tuning` 0 and within 5 cents at other `tuning` values, for CV from 1.000 to 5.000 V [SM p.5, p.7]. Nothing but CV and `tuning` changes the pitch; the filter has no key tracking.
- **R-V-2** Slide: while the Slide Line is on, CV approaches the Latched target exponentially with time constant 22.07 ms (100.3 k x 0.22 uF), the same for any interval. With the Slide Line off, CV reaches a new target within 0.2 ms [SM p.5; MEAS Whittle].
- **R-V-3** Saw: a falling ramp at the SAW node from 10.85 V to 5.60 V, each within 0.3 V; linearity error of the ramp below 1 % of 5.25 V; the reset of the internal (oversampled) signal is shorter than 20 us, and on the host-rate SAW Probe each reset rises from below 6.0 V to above 10.5 V within at most 3 samples [SM p.5 sketch 12 V / 5.5 V; Lemus SPICE values chosen, ASSUMED A-18].
- **R-V-4** Square: produced by the Q8 shaper model of A.5 from the saw, not by a comparator. Low level 5.33 V within 0.05 V; high level maximum between 8.0 and 9.0 V (model 8.46 to 8.82 V); the high level droops: at CV 1 V it falls by at least 0.3 V between 10 % and 90 % of the high interval; the fraction of the period during which SQR is above 6.9 V falls with rising pitch: 60 % at CV 1 V, 52 % at 2 V, 48 % at 3 V, 43 % at 4 V, 37 % at 5 V, each within 5 points (model 58.0, 51.3, 48.6, 43.3, 37.8 %) [SM p.5; Lemus SPICE; MEAS antto 43 to 49 % mid-range].
- **R-V-5** Filter calibration: at Calibration settings with a C Note (CV 2.000 V), the filter rings at 500 Hz (period 2.00 ms) within 3 % [SM p.7: 2 ms +/- 0.5 ms]. TM3 is solved to give this (Appendix B).
- **R-V-6** Cutoff range: at Calibration settings but `cutoff` 0, the ring frequency is 220 Hz; at `cutoff` 1 it is 2090 Hz; each within 10 % (model 230 Hz and 2010 Hz). With `envmod` 1, Hook H4 applied on the sample where ENV peaks and then the ring excitation of B.2, the ring frequency divided by the I_f Probe value is 63 Hz per uA within 5 % at every sample rate of R-V-19 (model 62.9 Hz per uA at 118 uA, about 7.4 kHz) [DERIVED from A.7 with the taper of A.2; MEAS Whittle "about 2.5 kHz typical maximum", a1k0n 2395 Hz].
- **R-V-7** Resonance: the filter never sustains oscillation without input at any setting. Ring decay rate: 2.45 dB/ms within 0.5 dB/ms at Calibration settings (G_RES is solved to give this); between 3.0 and 5.0 dB/ms at Calibration settings with `cutoff` 1 (model 4.0); between 1.6 and 2.6 dB/ms with `cutoff` 0 (model 2.35) [Lemus SPICE of the schematic gives 2.45 and 1.8; the model cannot give 1.8 at `cutoff` 1 without oscillating, ASSUMED A-19]. At `resonance` 0 there is no ringing: overshoot of the LADDER Probe on a step below 1 dB.
- **R-V-8** Filter slope: at `resonance` 0, from the filter input (Hook H1) to the LADDER Probe, with f3 the frequency at which the gain is 3.01 dB below its 1 Hz value: the attenuation from 64 x f3 to 128 x f3 is 23.3 dB within 1.0 dB, and from 16 x f3 to 32 x f3 it is 17.5 dB within 1.0 dB; at `cutoff` 0.5, f3 divided by the I_f Probe value is 6.81 Hz per uA within 3 % (51.4 Hz at the model's 7.55 uA) [DERIVED A.6: the asymptote is 24 dB per octave; the four poles are widely spread, MEAS/DERIVED Stinchcombe].
- **R-V-9** Env Mod: with `cutoff` 0.5, the filter control current I_f moves by 0.89 octave between MEG peak and MEG rest at `envmod` 0 and by 5.3 octaves at `envmod` 1, each within 10 %; raising `envmod` from 0 to 1 lowers the resting I_f by 1.48 octaves within 15 % [SM p.8; DERIVED A.7].
- **R-V-10** MEG: the ENV Probe exceeds 9.5 V within 1.2 ms of the trigger and peaks between 9.6 and 10.2 V (model 10.0 V); the time from the peak to 1.0 V is 0.18 s at `decay` 0 and 2.5 s at `decay` 1, each within 15 %; on a Note with Accent it is 0.18 s within 15 % at every `decay` setting [SM p.5 prints 200 ms and 2.5 s; DERIVED A.9 with the diode-string floor]. At rest ENV is 0 V: CE creeps below 1.17 V within 0.5 s (`decay` 0) to 5 s (`decay` 1) after a Note.
- **R-V-11** VEG: on a held Note without Accent the VCA control current I_ctl peaks at 48 uA within 15 % and first falls below 1 % of that peak between 4.2 and 5.0 s after the trigger (model 4.61 s) [DERIVED A.9; MEAS Whittle "3 to 4 s"].
- **R-V-12** Note edges: the output first exceeds 1 % of its later peak between 3 and 7 ms after CPU Gate on [MEAS Whittle 4 ms typical; SPICE 5.3 to 7 ms]. After CPU Gate off on a Note without Accent, I_ctl stays above 90 % of its value at the gate-off sample for at least 3.0 ms and first falls below 10 % of it between 7 and 14 ms after the gate-off sample (model 3.8 to 4.7 ms and 9.8 to 10.7 ms) [MEAS Whittle 8 ms + 8 ms, informative].
- **R-V-13** No retrigger: a slide start triggers neither MEG nor VEG.
- **R-V-14** Accent loudness: on C Notes (CV 2.000 V), `resonance` 0, `envmod` 0, `cutoff` 1, `decay` 0.5, `volume` 0.3, the peak output level of an Accented Note exceeds that of the same Note without Accent by 4.1 dB within 1.5 dB at `accent` 0.5 (model 4.2) and by 9.0 to 14.0 dB at `accent` 1 (model 12.0; Lemus SPICE 9.0); at `accent` 0 the difference is below 0.5 dB [ASSUMED A-20].
- **R-V-15** Accent sweep: on an Accented Note the cutoff gets an extra rise through the network of A.8. At `resonance` 0 the rise follows the MEG directly (I_f peak within 5 ms of the ENV peak). At `resonance` 1 it is smoothed: its I_f peak comes 25 to 80 ms after the trigger (model 34 ms). At `resonance` 1 and `accent` 1 with Accented Notes on consecutive Sixteenth Steps at 130 BPM, the I_f peak of the third Note is higher than that of the first by at least 0.3 octave (model 0.43; accumulation on C13) [SM p.5; MEAS Whittle].
- **R-V-16** Low end: the VCA input branches are first-order high-passes at 71.6 Hz (filter output branch) and 156 Hz (resonance wiper branch), each corner frequency (where v3 is 3.01 dB below its 2 kHz level) within 3 % [DERIVED A.10].
- **R-V-17** Output: the mixer stage clips per A.11 (MIXOUT clamped to 0.2 V .. 11.6 V); every output sample is within +/- 1.8. With `volume` 0 held from the DC operating point (A.13), the output is within 1e-6 of zero.
- **R-V-18** Determinism: the same event sequence and parameter values produce bit-identical output on repeated renders, and the same output within 1e-6 for any partition of the render into blocks of 1 to 8192 samples.
- **R-V-19** Sample rates: R-V-1 to R-V-16 hold at host sample rates 44.1, 48 and 96 kHz.
- **R-V-20** Initial state: on prepare and re-prepare (E-22) every Voice state starts at the DC operating point of A.13. Memory Reset and state loads do not reset Voice states.

## 8. Edge Cases

| # | Case | Behaviour |
|---|---|---|
| E-1 | Step Count 1 | The Pattern is one Step long. With a slid Note on it and Note on Step 1, the gate never drops while it loops (R-SEQ-7) |
| E-2 | Pattern with only Rests | Plays silence for its full length; pending selections still wait for its end |
| E-3 | More Note Steps than Pitch Entries written | The remaining Notes play whatever the pitch slots hold: {C, no flags} after Memory Reset, older data otherwise; past 16 Notes the slots repeat from slot 1 (R-SEQ-2) [OM p.13] |
| E-4 | Fewer Note Steps than Pitch Entries | Surplus Pitch Entries are not played and stay stored |
| E-5 | Tie directly after a Rest, or as Step 1 | After a Rest: plays as Rest (R-SEQ-5). As Step 1: cannot be entered from the Panel (R-PW-10); if present through Memory access it always plays as a Rest; Ties never extend a Note across a Pattern boundary |
| E-6 | Slide into a Rest | Normal gate off; no glide [OM p.44] |
| E-7 | Slide on the last Note of a Pattern | Holds into Step 1 of whatever plays next if that is a Note Step [OM p.63] |
| E-8 | Down and Up flags both set | One octave down [ASSUMED A-1]. Entering both (K9 and K0 held during a Note Key press) stores both |
| E-9 | More than 16 K9 presses while FUNCTION is held | Step Count 16 (15 in Triplet) |
| E-10 | FUNCTION released with no K9 or K0 press | Nothing changes |
| E-11 | 17th pitch entered in Pitch Submode | Overwrites slot 1 (pointer wraps) |
| E-12 | Measure number 0, or beyond the valid range | Ignored (R-TR-3) |
| E-13 | Track written to its Run-on Limit | The next TAP moves to Measure 1 and overwrites from there [OM p.66] |
| E-14 | Run-on Track overlapping another Track | Both Tracks read and write the same Measures; no protection, as on the Unit [OM p.73] |
| E-15 | D.C. set more than once | The last one set is the only one (single value per Track) [OM p.65] |
| E-16 | Segno Measure after an insert or delete | Keeps its number and therefore points at different content [OM p.72] |
| E-17 | Several events on the same audio sample | Processed per R-GEN-2 |
| E-18 | Mode Rotary turned while keys are held or latched | Holds and latches stay; gestures in progress are cancelled (R-KEY-2); rules of the new Mode apply to later presses only |
| E-19 | Editor closed or keyboard focus lost while controls are held or latched | Focus loss: keyboard Holds are released as cancel-releases (R-KEY-2); pointer Holds and latches stay. Close: keyboard and pointer Holds are released as cancel-releases and latches are removed |
| E-20 | Host tempo outside 40..300 BPM with Sync Host | Followed as given, from 1 to 999 BPM; outside that range Ticks stop until the tempo returns into it |
| E-21 | Host tempo change or loop jump mid-Pattern | Ticks follow the host position (R-CLK-2); a Note that is sounding ends at its own gate-off Tick |
| E-22 | Sample rate or block size change (plugin re-prepared) | Sequencer becomes Stopped; held MIDI notes are released and Panel controls are released as cancel-releases and unlatched, as on a state load (R-STATE-2), without changing Memory; CPU Gate is off; time zero restarts; the Voice restarts from the DC operating point (A.13); Memory and Panel state stay. Every `prepareToPlay` call after the first is a re-prepare, whether or not the sample rate or block size changed |
| E-23 | State loaded while Running | Sequencer becomes Stopped first (R-STATE-2) |
| E-24 | Several plugin instances | Fully independent Memory and state |
| E-25 | MIDI note outside 13..76, or any other MIDI message | Ignored, except CC 120 and CC 123 (R-MIDI-6) |
| E-26 | Parameter automated at audio rate, any values | Output stays finite and within +/- 2.0; no crash |
| E-27 | Text input, emoji, RTL, time zones, network failure, concurrent editing | Not applicable: no text entry, no clock time, no network, single user |
| E-28 | Host stops calling `processBlock` while the editor is open | Panel events wait in the queue (capacity 256 events, with one further slot reserved per control for releases; when the 256 are full, new presses are dropped together with their later releases, and the release of a queued press is never dropped) and LEDs freeze until processing resumes; this is accepted. Before the first `prepareToPlay`, and between `releaseResources` and the next `prepareToPlay`, Panel events, state loads and Memory Reset act on Memory directly on the message thread (N-14) |
| E-29 | Pattern Key pressed in Pattern Play while the same Pattern plays | Becomes pending as usual; at the boundary the Pattern restarts with Shift 0 |

## 9. Non-Functional Requirements

| ID | Requirement |
|---|---|
| N-1 | Host sample rates 44.1 kHz to 192 kHz; block sizes 1 to 8192 samples, changing from block to block. A block of 0 samples changes nothing. A larger block is processed as consecutive sub-blocks of at most 8192 samples, with Panel events on its sample 0. Other sample rates are processed with the B.1 constants of the nearest supported rate |
| N-2 | Speed: rendering 10 s of the demo Pattern (Running in Pattern Play) at 48 kHz with 64-sample blocks takes at most 2.0 s of wall-clock time in a Release build (`linux-release`) on the build machine; on CI that is the GitHub-hosted ubuntu-24.04 runner inside the template's Docker image. Rendering 200 ms of one C Note followed by 10 s Stopped also takes at most 2.0 s |
| N-3 | The audio thread follows the template's `docs/REALTIME_RULES.md`: no allocation, lock, I/O or waiting in `processBlock` or anything it calls |
| N-4 | Aliasing: Square, CV 5.000 V, `cutoff` 1, `envmod` 1, `resonance` 0, at 44.1 kHz, measured per AC-N-4.1: every spectral component between 20 Hz and 20 kHz that is not within 3 Hz of a harmonic of the fundamental is at least 60 dB below the strongest harmonic |
| N-5 | pluginval at strictness 10 passes for VST3 on every platform, LV2 on Linux and AU on macOS (template CTest label `pluginval` and `scripts/validate-au-macos.sh`) |
| N-6 | Formats and platforms as the template builds them: VST3 and Standalone on Ubuntu 24.04, macOS 11 or later (universal binary) and Windows 10 or later; AU on macOS; LV2 on Linux. CLAP only with `TEMPLATE_ENABLE_CLAP=ON`, untested |
| N-7 | Editor: constructs within 500 ms (Release); an LED or control change in the snapshot (N-14) is repainted within 50 ms; at most 60 repaints per second (a 30 Hz or faster timer that repaints only changed regions) |
| N-8 | Probes (test observation): the DSP and sequencer expose to test code, per sample: CV; DAC code; Latch event (true on the sample a Latch takes effect); CPU Gate; GATE; Slide Line; Accent bit; Tick event (true on a Tick's sample) with the Tick index inside the Step; SAW; SQR; VCFIN; LADDER (2 V_T x y4, before C25/C27); VCFOUT; RESW; ENV; CE; I_f; V_C13; I_VEG; I_ACC; I_ctl; v3; MIXOUT; the smoothed values of parameters 1 to 7; the 21 LED states (off, steady, flashing-on, flashing-off). Per block (state after the block, and on request at any event sample through the controller): Running; effective Mode; Submode; Group; selected Section, Pattern and Chain; Pattern Play Shift; pending selection; pending Shift; pitch pointer; step pointer; tap-writing armed flag, recording pass and tap counter; Pattern now playing (Group, Section, number) and Step number; current Measure; playing Track; candidate; D.C. arm; pending Track change; pending D.S.; Measure-entry value; held and latched controls; held MIDI notes; Memory contents. Probes of nodes computed at an oversampled rate report the node's value at the oversampled instant that coincides with the host sample (plain subsampling, no decimation filter); Hooks H1 and H3 take host-rate test signals, held or interpolated to the internal rate. Probes are reached through a runtime hook that costs nothing when unset (for example a recorder pointer set by tests before rendering, with storage allocated before the render), or by testing the DSP and sequencer classes directly; the plugin binaries and the test executable link the same compiled code |
| N-9 | Saved state is at most 64 KiB with every Pattern and Measure at non-default values, and loads within 50 ms |
| N-10 | No NaN or infinity ever reaches the output; denormal numbers do not raise CPU use (N-2 second render) |
| N-11 | User interface language: English only |
| N-12 | Unit tests also pass under AddressSanitizer and UBSan (template preset `linux-asan`). The `perf` tests (AC-N-2.1) are not registered in sanitizer or Debug builds |
| N-13 | Test stimuli, for test code only, through a UI-independent controller that drives the same code paths as the editor: (1) press and release of every Key and Button at a stated sample offset inside a block, also several on one sample (R-GEN-2); latch and unlatch; (2) parameter changes at block boundaries; (3) Memory access: read and write of any Pattern, Measure, D.C. Measure and Segno Measure without Panel presses; (4) Hook H1: replace v_in (the filter input after C17, A.6) by a test signal; (5) Hook H2: hold VCFIN at a stated constant voltage; (6) Hook H3: replace VCFOUT by a test signal at every point that reads it (resonance pot and VCA input); the resonance loop is then open and v_fb is computed from the test signal; (7) Hook H4: freeze CE and CV42 at their current values; (8) Memory Reset as confirmed in F-9 step 3; (9) setting the editor scale held in Panel state; (10) editor tests: the real editor constructed without a display (AC-N-7.1), pointer input delivered by calling the target component's `mouseDown`/`mouseUp` with a synthesised `juce::MouseEvent`, key input by `keyPressed`/`keyStateChanged` with an injectable key-state query, editor close by deleting the editor; the editor reports each `repaint(Rectangle)` call to an injectable test observer |
| N-14 | Threading: the sequencer owns the live Memory and Panel state on the audio thread. Panel events reach it through a `tmpl::SpscQueue` of trivially copyable event records. After each block the audio thread publishes a snapshot (Memory, Panel state, LED states, the state Probes of N-8) through a lock-free double buffer; the editor and `getStateInformation()` read the latest snapshot. `setStateInformation()` and Memory Reset send a complete Memory and Panel image through a second lock-free queue, applied at the next block start. `setStateInformation()` and Memory Reset also keep the image as the pending image: until the audio thread has applied it (acknowledged by a sequence number published with the snapshot), `getStateInformation()` and the editor read the pending image instead of the snapshot. While the processor is not prepared (E-28), these calls act on the Memory directly. `getStateInformation()` and `setStateInformation()` may be called from any non-audio thread and never wait for the audio thread. Pushes to the image queue come only from non-audio threads and are serialised by a lock that the audio thread never takes. Panel events and images carry one shared sequence number, and the audio thread applies them in that order |

## 10. External Services

None. VBX-3 uses no network, no accounts, no files outside the host's state mechanism, and no credentials. The original CPU's mask ROM is not used: the sequencer is a behavioural re-implementation of sections 6 and 7.

## 11. Visual Direction

- A vector drawing that evokes the Unit's hardware look without copying its artwork: a brushed silver face (#CFCFCB mid tone, a little lighter at the top) above a slightly darker, recessed keypad tray (#BDBDB8) divided into outlined sub-panels; engraved lines framing the tone Knobs and separating the tone row from the middle row; black legends (#111111); white-on-black legend bands where the Unit has them, with the Pattern numbers and the Section letters in orange (#F0601E).
- Knobs are silver with a knurled skirt, a domed cap and a dark pointer line, 11 tick marks; TEMPO and VOLUME are larger. Rotaries are a silver disc with a bar-shaped grip in a dark recess. The two switches are ribbed silver sliders in a dark slot.
- Every Key and Button is a silver push-button cap (#CBCBC7 mid tone, dark edge, lit from above). Note Keys stand on white (#EBEBE6) and black (#1A1A1A) columns, as on the Unit; the black keys sit higher, clear of the white keys' caps. Red LEDs (#E0241B lit, #5A1512 unlit) are domed lenses in a dark bezel. A flashing LED is drawn lit in its on phase and unlit in its off phase.
- Procedural shading only (gradients, a fine brushed grain, small drop shadows); no bitmap textures, no animations other than LED states.
- A Key or Button that is held has its cap drawn 10 % darker; a latched one also shows the 2 px ring of 5.2.
- One appearance only (no dark mode). Text is a bold sans-serif (the JUCE default sans-serif typeface), legends in capitals as on the Unit.
- Reference: the Unit's panel drawings in the owner's manual, pages 8 to 17. The look follows a photo of a real Unit; no Roland logo, `TB-303` or `Bass Line` logotype, or `Computer Controlled` wording is used (section 12).

## 12. Out of Scope

- MIX IN audio input, headphone amplifier, DC input, batteries, power switch and the battery-low flashing of the RUN LED.
- DIN sync as an electrical interface (pins 4 and 5, remote D.S. from a TR-606); Sync Host replaces it.
- Running the original CPU ROM, emulating the key scan matrix, the RAM chips or the undefined behaviours of the firmware (improper operation after changing Mode while running, random Memory after power loss).
- Unit-to-unit variation, component tolerances, temperature drift, ageing, hiss, hum and LED-current buzz, VCA offset thump.
- Any feature the Unit does not have, except those defined here: MIDI note input with velocity Accent and CC 120/123 (7.11), CV/Gate output bus, host sync, the Memory Reset and About items (5.3, F-9), demo content (15), control latching and computer-key control (5.2), editor scaling and accessibility names (5.1, 5.2). In particular: no pattern randomiser, no swing, no extra waveforms, no overdrive, no Devil Fish modifications, no preset browser, no pattern import or export, no MIDI output, no MIDI learn, no parameter for pattern selection, no tooltips, no undo.
- Roland trademarks, logos and artwork.
- Installers, code signing, notarisation, AAX.

## 13. Acceptance Criteria

### Common terms

- **Fresh**: a new plugin instance with the defaults of 4.1 to 4.5 (so `sync` Internal, `tempo` 120) and the demo content of section 15, prepared at 48 kHz with block size 64 at time zero, Stopped, Mode Pattern Play, main bus stereo, CV/Gate bus enabled. At `tempo` 120 a Tick is 20.833 ms (1000 samples) and a Sixteenth Step 125 ms (6000 samples).
- **Test Memory**: Fresh plus, written through Memory access: I-A-2 = D-2 (Step 1 Latches 1.750 V), I-A-3 = D-7 (2.583 V), I-B-1 = D-6 (3.000 V), II-A-1 = the first Pattern of D-9 (1.333 V). Used by the Pattern Play, Tracks and LEDs groups unless a criterion writes other content. Which Pattern plays is asserted with the now-playing Probe and with the CV of the Step 1 Latch.
- Every criterion starts from Fresh. A Given changes only what it names. Unless a Given names a Mode, the Mode is that of the rule's section: Pattern Write for 7.4 and 7.5, Pattern Play for 7.0 to 7.3 and 7.6, Track Write for 7.8, Track Play for 7.7 and 7.9.
- **Press X**: X goes down at the stated sample and up 240 samples (5 ms) later. **Hold X**: X goes down and stays down until the stated release. Presses are sent through the controller of N-13.
- **Pattern notation** "pitches / time": the time list sets Time Entries from Step 1. N = Note, T = Tie, R = Rest. When the Step Count is not stated it is 16 and Steps not listed are R; "..." only marks this padding. "N T x 8" means the group repeated 8 times. Pitches fill slots from slot 1; other slots keep {C, no flags}. Pitch suffixes: `-` Down, `+` Up, `a` Accent, `s` Slide. Measures are written "A-1" (Section, number) with "Shift n" if not 0. "Pattern P is played" means: written into I-A-2 through Memory access, selected with Pattern Key 2 while Stopped in Pattern Play, then RUN/STOP pressed.
- **Run start**: the sample on which the sequencer becomes Running. **Tick j of Step s** in the first pass, Sync Internal: run start + 10 ms + ((s - 1) x Ticks per Step + j) x Tick length; read from the Tick event Probe. With Sync Host: the sample on which R-CLK-2 produces that Tick. **During Step s**: Tick 0 of Step s plus half a Step. **End of a pass**: Tick 0 of Step 1 of the next pass. **Trigger**: a CPU Gate rising edge.
- **On-window**: 1.0 ms to 2.8 ms after a Tick time; **off-window**: 2.35 ms to 4.15 ms after a Tick time; both inclusive and widened by 1 sample on each side.
- **Default tolerances** where a criterion gives none: times within 1 sample, voltages within 1 mV, currents within 1 %.
- Voice measurements use the procedures of Appendix B.2. Every criterion is implemented as an automated test whose name contains its ID.
- Wall-clock limits ("within 50 ms", "(Release)") are asserted only in builds with `NDEBUG` defined and without sanitizers; in other builds the same tests check behaviour only.

### Events, Holds and gestures

- **AC-R-GEN-1.1** Given the real editor (N-13 item 10) and the plugin rendering blocks of 64, when the TAP Button receives mouse-down while Stopped in Pattern Play, then the tuning tone's Latch happens 1.0 ms after the first Service Tick at or after sample 0 of the next processed block.
- **AC-R-GEN-2.1** Given Pattern Write, Stopped, when FUNCTION and K9 are pressed on the same sample, then the K9 press counts toward the Step Count. Given Pattern Write, Stopped, FUNCTION held and K9 pressed 3 times, when FUNCTION is released and K9 pressed on the same sample, then the Step Count is 4 (presses before releases).
- **AC-R-KEY-1.1** Given Pattern Play and Running, when PITCH MODE is held and the F Note Key pressed, then no Pattern becomes pending (Pattern 4 does not start) and the Shift 5 becomes pending. Given Track Write and Running, when FUNCTION is held and Pattern Key 2 pressed, then no candidate exists.
- **AC-R-KEY-2.1** Given Pattern Write, Stopped, when FUNCTION is held, K9 pressed 5 times, RUN/STOP pressed and FUNCTION released, then the Step Count and the Time Entries are unchanged. Given Pattern Write, Stopped, FUNCTION latched and K9 pressed 5 times, when the editor is closed, then the Step Count and the Time Entries are unchanged.
- **AC-R-KEY-2.2** Given Pattern Write, Stopped, when FUNCTION is held, K0 pressed and then PITCH MODE pressed before FUNCTION is released, then the selected Pattern stays Triplet with Step Count 12 and the Submode is Pitch.
- **AC-R-KEY-3.1** Given Pattern Play, Stopped, when Pattern Keys 2 and 4 are held and 3 is pressed, then Chain 2 to 4 is selected; when Pattern Keys 7, 1 are held in that order and 2 pressed, then Pattern 1 alone is selected; releasing all keys changes nothing.

### Mode, selection, run, clock

- **AC-R-MODE-1.1** Given Fresh and Running, when `mode` is set to Track Play and then to Pattern Write, then I-A-1 keeps playing and the effective Mode stays Pattern Play; when RUN/STOP is pressed, then the effective Mode is Pattern Write.
- **AC-R-MODE-2.1** Given Pattern Write in Pitch Submode with pointer 3 and the A Note Key held (sounding), when `mode` changes to Pattern Play and back, then the Submode is Normal, the NORMAL MODE LED is lit, and CPU Gate went off 2.35 ms after the first Service Tick at or after the first change; releasing A afterwards changes nothing.
- **AC-R-MODE-3.1** Given Fresh and Running in Group I, when `trackgroup` is set to 7, then Pattern I-A-1 keeps looping; after RUN/STOP the Group is IV.
- **AC-R-SEL-1.1** Given Stopped in Pattern Play, when `trackgroup` is 1, 2, 3, 4, 5, 6, 7 in turn, then the Group is I, I, II, II, III, III, IV.
- **AC-R-SEL-2.1** Given Fresh, when K200 is pressed, then Section B is selected, the K200 LED is steady and the K100 LED is off. Given Chain 1 to 2 selected and Shift 5, when K200 is pressed, then the selection is Chain B-1 to B-2 and the Shift is 0.
- **AC-R-SEL-3.1** Given Fresh with Chain 1 to 2 selected and Shift 5, when Pattern Key 3 is pressed, then Pattern I-A-3 is selected, no Chain exists, LED 3 flashes and the Shift is 0.
- **AC-R-RUN-1.1** Given Fresh, when RUN/STOP is pressed, then the RUN LED is lit and the first Note's CPU Gate rises in the on-window of Step 1's Tick 0; when pressed again the RUN LED is off.
- **AC-R-RUN-1.2** Given Pattern Write in Pitch Submode, when RUN/STOP is pressed, then the sequencer is Running and the Submode is Normal. The same from Time Submode.
- **AC-R-RUN-2.1** Given Fresh and Running 30 ms into Step 1, when RUN/STOP is pressed at sample k, then CPU Gate and the Slide Line are off from sample k; when RUN/STOP is pressed again, then play starts at Step 1. Given Test Memory, Chain 1 to 2 running and stopped during Pattern 2, then the next run starts with Pattern 1. Given Running I-A-1 with Pattern Key 2 pressed (pending), when stopped, then Pattern 2 is selected at once.
- **AC-R-RUN-3.1** Given Stopped with MIDI note 36 held and sounding, when RUN/STOP is pressed, then the held MIDI note is released and CPU Gate is off on the run start sample until Step 1's gate on.
- **AC-R-CLK-1.1** Given Fresh at `tempo` 40, 120 and 300, when Running, then the first Tick is 10 ms after the run start and successive Step 1 Tick times of the looping Pattern are 6.000 s, 2.000 s and 0.800 s apart, within 1 sample.
- **AC-R-CLK-1.2** Given Running at `tempo` 120, when `tempo` is set to 240 at a block boundary 500 samples after a Tick, then that Tick interval still lasts 20.833 ms and the next lasts 10.417 ms, each within 1 sample.
- **AC-R-CLK-1.3** Given 44.1 kHz and `tempo` 120 (Tick 918.75 samples), when Running, then Tick 960 of the run occurs within 1 sample of run start + 10 ms + 20.000 s.
- **AC-R-CLK-2.1** Given Fresh with `sync` Host and a host play-head at 100 BPM, transport starting at position 0, then the sequencer is Running from the first sample of that block, Step 1's Tick is on that sample and Step 2's Tick is 150 ms later; pressing RUN/STOP and changing `tempo` change nothing; when the transport stops, the sequencer is Stopped on sample 0 of that block.
- **AC-R-CLK-2.2** Given as before but starting at position 0.01 quarter note, then the first Tick is at position 1/24 quarter note, within 1 sample.
- **AC-R-CLK-2.3** Given `sync` Host at 100 BPM, block size 64, Running from position 0, when the position reported at the first block boundary after Step 5's Tick 3 is 4.0 quarter notes lower than the continuous position, then no Tick occurs at the jump, Step 5 receives exactly 6 Ticks, and every Tick interval, including the one spanning the jump, is 25.000 ms within 1 sample.
- **AC-R-CLK-2.4** Given `sync` Host, transport playing and Running, when a state is loaded, then the sequencer is Stopped and stays Stopped for the next 2 s of playing transport; after the transport stops and starts again, it is Running.
- **AC-R-CLK-2.5** Given `sync` Host at 120 BPM with a host loop from 4.0 back to 0.0 quarter notes at a block boundary, then exactly one Tick occurs on the first sample after the loop.
- **AC-R-CLK-2.6** Given `sync` Host, transport playing from position 0 at 120 BPM rising linearly to 180 BPM over 8 s, block size 512, each block reporting the exact position of the ramp at its start and the bpm at its start, when 8 s are rendered, then every Step receives exactly 6 Ticks and exactly one Tick occurs for every integer m from 0 to the last m below 24 x the final position.
- **AC-R-CLK-3.1** Given `sync` Host and (a) no play-head, (b) a play-head that reports only time in samples (as the JUCE Standalone does), when RUN/STOP is pressed, then the sequencer runs at `tempo` with the same Tick times as with `sync` Internal.
- **AC-R-CLK-3.2** Given `sync` Host and Running on a playing transport with a position, when a block reports no ppq position, then the sequencer is Stopped on sample 0 of that block; when a later block reports playing with a position, the sequencer is Running on its sample 0.
- **AC-R-CLK-4.1** Given Running with `sync` Internal, when `sync` is set to Host at a block boundary, then the sequencer is Stopped on that sample.

### Sequencer playback

- **AC-R-SEQ-1.1** Given a 16-Step Sixteenth Pattern and a 12-Step Triplet Pattern at `tempo` 120, when each loops, then one pass lasts 2.000 s in both cases (16 x 6 and 12 x 8 Ticks).
- **AC-R-SEQ-1.2** Given `sync` Host with the transport starting at 2.5 quarter notes, then Step 1's Tick 0 is on the first sample of the run and Step 2's Tick 0 is 6 Ticks later.
- **AC-R-SEQ-2.1** Given C D E F / N N R N played, then the CV targets are 2.000, 2.167, (unchanged), 2.333 V on Steps 1, 2, 3, 4 and DAC code 28 (F) is never Latched.
- **AC-R-SEQ-3.1** Given single-Note Patterns C, A, C', C-, C'+ played, then the Latched CV is 2.000, 2.750, 3.000, 1.000, 4.000 V; with Shift 12 set in Pattern Play on C'+ it is 5.000 V.
- **AC-R-SEQ-4.1** Given C D / N N played, then each Note has its own CPU Gate rising edge in the on-window of its Step, the Slide Line stays off, and each Latch is on the same sample as the gate rise.
- **AC-R-SEQ-5.1** Given C / N T T played, then there is one CPU Gate pulse, rising in the on-window of Step 1 and falling in the off-window of Tick 3 of Step 3.
- **AC-R-SEQ-5.2** Given C / N R T played, then the gate is off through Steps 2 to 16.
- **AC-R-SEQ-6.1** Given C / N played in Sixteenth mode, then CPU Gate falls in the off-window of Tick 3 of Step 1 (62.5 ms after the Step's Tick 0). Given the same in a 12-Step Triplet Pattern, then it falls in the off-window of Tick 5 (104.17 ms).
- **AC-R-SEQ-7.1** Given Cs G / N N played, then CPU Gate stays on from Step 1 to the off-window of Tick 3 of Step 2, the Slide Line goes on at Step 2's Latch, and G is Latched in the on-window of Step 2.
- **AC-R-SEQ-7.2** Given Cs / N played, then CPU Gate falls in the off-window of Tick 3 of Step 1 and the Slide Line never goes on.
- **AC-R-SEQ-7.3** Given a 1-Step Pattern Cs / N played for 3 s, then CPU Gate rises once and never falls.
- **AC-R-SEQ-7.4** Given I-A-2 = 16 Notes on slots all {C} with the Slide flag on slot 16, and I-A-3 all Rest, looping in Pattern Play, when Pattern Key 3 is pressed 5 ms before the end of the pass, then CPU Gate falls in the off-window of Tick 0 of Pattern 3's Step 1.
- **AC-R-SEQ-8.1** Given Cs Gs E / N N N played, then the Slide Line is on from Step 2's Latch until Step 1's Latch of the next pass. Given Cs C / N N, then CV and CPU Gate are identical sample for sample to C / N T.
- **AC-R-SEQ-9.1** Given Ca D / N R R N played, then the Accent bit is on from Step 1's Latch until Step 4's Latch, including while the gate is off.
- **AC-R-SEQ-10.1** Given a 5-Step Pattern played, then Step 1 of the next pass starts exactly 30 Ticks after the previous Step 1.
- **AC-R-SEQ-11.1** Given Fresh and Running for 60 s, then every CPU Gate rise lies in the on-window and every fall in the off-window of its Tick, every edge lies 1.0 ms or 2.35 ms after a multiple of 1.8 ms from time zero (within 1 sample), and the Tick-to-rise offsets, rounded to 0.1 ms, take at least 8 distinct values spanning at least 1.4 ms.
- **AC-R-SEQ-12.1** Given Pattern Write in Pitch Submode, when the A Note Key is held from sample t to t + 300 ms, then CPU Gate rises 1.0 ms after the first Service Tick at or after t and falls 2.35 ms after the first Service Tick at or after t + 300 ms, and the Slide Line is off. Given C held and E pressed while C is held, then CPU Gate goes off on E's press sample and on again 1.0 ms after the first Service Tick at or after E's press; releasing C changes nothing; releasing E ends the sound.
- **AC-R-SEQ-13.1** Given demo Track 1 in Track Play, then Measure 2 Latches 2.417 V on Step 1 (its stored Shift 5); given Track Write at Measure 1 with candidate A-1 Shift 3, then from the next pass Step 1 Latches 2.250 V. (Pattern Play and Pattern Write: AC-R-PP-4.1, AC-R-PW-14.1.)
- **AC-R-SEQ-14.1** Given Running on a Pattern whose Step 1 is a Note, when RUN/STOP is pressed 0.5 ms after a Step 1 Tick 0, then CPU Gate is off from the press sample and stays off for 1 s; when RUN/STOP is pressed again, CPU Gate rises in the on-window of the new run's Step 1 Tick 0.
- **AC-R-SEQ-14.2** Given Stopped in Pitch Submode with Note Key C held, when C is released and D pressed 1.0 ms later, then CPU Gate goes off on the D press sample (if it was on), rises 1.0 ms after the first Service Tick at or after the D press, and stays on until D is released.

### Pattern Write

- **AC-R-PW-1.1** Given Stopped in Pattern Write, Normal, when Pattern Key 2 is held and Pattern Key 4 pressed, then no Chain exists and Pattern 4 is selected. Given Chain 1 to 2 selected in Pattern Play, when the Mode becomes Pattern Write, then LED 1 flashes, LED 2 is off, and on return to Pattern Play the Chain is shown again.
- **AC-R-PW-2.1** Given I-A-1 (demo), when Pattern Key 1 is held and CLEAR pressed, then Step Count is 16, Step Mode Sixteenth, all Time Entries Rest and the 12 demo Pitch Entries are unchanged. Given CLEAR pressed alone, then nothing changes. Given Pattern Keys 2 and 3 held (3 pressed last) with time data in both, when CLEAR is pressed, then only Pattern 3 is cleared and selected.
- **AC-R-PW-3.1** Given a cleared Pattern, when FUNCTION is held, K9 pressed 12 times and FUNCTION released, then Step Count is 12. With 20 presses it is 16. With no press nothing changes.
- **AC-R-PW-3.2** Given a Pattern with time data, when its Step Count is set to 8, then all its Time Entries are Rest.
- **AC-R-PW-3.3** Given Time Submode, when FUNCTION is pressed and kept held, K9 pressed 5 times and FUNCTION released, then the Submode is Normal and the Step Count and Time Entries are unchanged.
- **AC-R-PW-4.1** Given a cleared Pattern, when FUNCTION is held and K0 pressed, then Step Mode is Triplet and Step Count 12; when FUNCTION + K9 x 20 follows, Step Count is 15; after Pattern Clear it is Sixteenth and 16.
- **AC-R-PW-5.1** Given Pitch Submode with pointer 5, when PITCH MODE is pressed, then the pointer is 0 and the PITCH MODE LED is lit.
- **AC-R-PW-6.1** Given Pitch Submode, when C is pressed, then E, then K9 is held while A is pressed, then K0 is held while D# is pressed, then slots 1 to 4 hold {C}, {E}, {A, Down}, {D#, Up}, each with Accent and Slide off, and the CV targets during the presses are 2.000, 2.333, 1.750, 3.250 V.
- **AC-R-PW-6.2** Given a slot with Accent and Slide on, when its pitch is rewritten, then both flags are off.
- **AC-R-PW-6.3** Given Pitch Submode, when 17 Note Keys are pressed, then slot 1 holds the 17th.
- **AC-R-PW-6.4** Given Pattern Write with I-A-2 = C / N (Memory access) selected by Pattern Key 2, when PITCH MODE and then the G Note Key are pressed and RUN/STOP is pressed, then Step 1 Latches 2.583 V (slot 1 is now G; no Shift in Pattern Write). After stopping and setting `mode` to Pattern Play without a selection, the next run Latches 3.167 V (Shift 7 left by the last Note Key); after pressing Pattern Key 2 and running again, 2.583 V.
- **AC-R-PW-7.1** Given slots {C}, {E}, {G}, when PITCH MODE is pressed, TAP pressed twice, TAP held, K100 pressed, K200 pressed and TAP released, then slot 3 has Accent and Slide on, slots 1 and 2 are unchanged, and the pointer is 3. When BACK is pressed, TAP held and K100 pressed, then slot 3 has Accent off. While TAP is held, a Note Key press changes nothing.
- **AC-R-PW-7.2** Given the first TAP hold of 200 ms on slot {A, Accent}, then CV is 2.750 V, the Accent bit is on and CPU Gate is on for the hold with R-SEQ-12 timing. When K9 is pressed during the hold, then the DAC code becomes 20 with a Latch event 1.0 ms after the first Service Tick at or after the K9 press, CV is within 1 mV of 1.750 V 0.2 ms after that Latch, and CPU Gate has no edge.
- **AC-R-PW-8.1** Given Pitch Submode after entering C, D, E, when BACK is pressed and F is pressed, then slot 3 holds F; right after BACK the LEDs show slot 2 ({D}). BACK at pointer 0 leaves it at 0 with all Key LEDs off. Given Time Submode after 3 entries, when BACK and K100 are pressed, then Step 3 is Rest.
- **AC-R-PW-9.1** Given Time Submode after 4 of 16 entries, when FUNCTION is pressed, then the Submode is Normal, Steps 1 to 4 hold the entries and Steps 5 to 16 are unchanged.
- **AC-R-PW-10.1** Given a cleared Pattern in Time Submode, when K9 K0 K0 K100 are pressed, then Steps 1 to 4 are Note, Tie, Tie, Rest, the output is silent and CV does not change. Given K0 pressed first, then Step 1 is Note and the K9 LED is lit.
- **AC-R-PW-11.1** Given Step Count 12 in Time Submode, when 12 entries are made, then while the 12th key is down the TIME MODE LED and that entry's LED are lit, and after its release the Submode is Normal and the NORMAL MODE LED is lit.
- **AC-R-PW-12.1** Given time data N T R..., when in Time Submode TAP is pressed three times, then the LEDs of K9, K0, K100 light in that order, one at a time, with no sound; after the release of the 16th TAP press the Submode is Normal.
- **AC-R-PW-13.1** Given Pattern Write and Running, when PITCH MODE, TIME MODE, BACK, K9, K200, the A Note Key, Pattern Key 3, TAP and FUNCTION + K9 are pressed, then Memory, Submode, selection and playback are unchanged.
- **AC-R-PW-14.1** Given Shift 9 set in Pattern Play, when the Mode becomes Pattern Write (no Pattern or Section key pressed) and RUN/STOP is pressed, then Step 1 Latches 2.000 V; after stopping and returning to Pattern Play, the next run Latches 2.750 V.

### Tap writing

- **AC-R-TAPW-1.1** Given the demo Pattern Running in Pattern Write, when CLEAR is pressed 30 ms after Step 1's Tick 0, then all its Time Entries are Rest, CPU Gate is off on that sample, the Pitch Entries are unchanged, and until a TAP the only Latches are metronome clicks (DAC codes 35 and 47).
- **AC-R-TAPW-2.1** Given tap writing armed on a 16-Step Sixteenth Pattern and no taps, then clicks occur on Steps 1, 3, 5, ..., 15 with CV 3.000 V on Step 1 and 4.000 V on the others, each with CPU Gate on per R-SEQ-11 at Tick 0 and off per R-SEQ-11 at Tick 1. Given a 12-Step Triplet Pattern, then clicks occur on Steps 1, 4, 7, 10. Given a 12-Step Sixteenth Pattern, then 6 clicks per pass.
- **AC-R-TAPW-2.2** Given tap writing armed and no taps yet on a Sixteenth Pattern, when TAP is pressed 1 ms after Step 3's Tick 0 (a click Step), then no Latch of DAC code 47 occurs after the press, and the next CPU Gate rising edge is 1.0 ms after the first Service Tick at or after the press, with the CV of `pitch[0]`.
- **AC-R-TAPW-3.1** Given slots C, E, G and CLEAR pressed during Step 9 of the pass before, when TAP is pressed 20 ms after Step 1's Tick 0, 50 ms before Step 5's Tick 0 and exactly midway between the Tick 0 times of Steps 9 and 10, then Steps 1, 5 and 10 are Note, all other Steps are Rest, and C, E, G were Latched in that order (besides clicks). A further TAP 10 ms after Step 10's Tick 0 changes nothing.
- **AC-R-TAPW-4.1** Given armed, when TAP goes down 15 ms after Step 1's Tick 0 and up at Step 3's Tick 0 + 62.5 ms with no Pattern Key held, then Steps 1 to 3 are Note, Tie, Tie and Steps 4 to 16 Rest, and CPU Gate falls 2.35 ms after the first Service Tick at or after the release. Given Pattern Key 1 held from before arming until after the recording pass ends, and TAP presses 15 ms after Step 1's and Step 5's Tick 0, then Steps 1 to 8 are N T T T N T T T and Steps 9 to 16 are T, CPU Gate goes off on the sample of the next pass's Step 1 Tick 0, and Step 1 then rises again in the on-window.
- **AC-R-TAPW-5.1** Given armed and the first tap 10 ms before the end of a pass, then the target is Step 1 of the following pass and that pass is the recording pass.
- **AC-R-TAPW-6.1** Given a completed recording pass, then no click occurs afterwards, further TAP presses change nothing, and the Pattern loops with the stored time data.
- **AC-R-TAPW-7.1** Given the demo Pattern Running in Pattern Write and CLEAR pressed, when no TAP follows for two passes, then no DAC code other than 35 and 47 is Latched and CPU Gate is on only during clicks.

### Pattern Play (Test Memory)

- **AC-R-PP-1.1** Given Shift 3 set while Stopped and Running, when Pattern Key 2 is pressed during Step 5, then I-A-1 finishes its 16 Steps, I-A-2 starts on the next Tick and its Step 1 Latches 1.750 V (Shift 0).
- **AC-R-PP-1.2** Given I-A-1 Running, when Pattern Key 3 is pressed during Step 3 and PITCH MODE + G during Step 5, then I-A-3 starts at the end of the pass and Latches 3.167 V (Shift 7). Given the two gestures in the other order, then it Latches 2.583 V (Shift 0).
- **AC-R-PP-2.1** Given Stopped, when Pattern Key 1 is held and Pattern Key 3 pressed, then playing gives the order 1, 2, 3, 1, 2, 3 (Step 1 Latches 2.000, 1.750, 2.583 V); the LED of the playing Pattern flashes and the other two are steady. Keys 3 then 1 give the same. Keys 3 and 6 give Pattern 3 only.
- **AC-R-PP-2.2** Given a Chain 1 to 2 Running, when Pattern Key 4 is pressed during Pattern 1, then Pattern 2 still plays and Pattern 4 starts after it.
- **AC-R-PP-3.1** Given I-A-1 Running, when K200 is pressed, then I-B-1 starts when the pass ends (Step 1 Latches 3.000 V), the K100 LED stays steady until then and the K200 LED is steady from then.
- **AC-R-PP-4.1** Given Stopped, when PITCH MODE is held and F pressed, then the Shift is 5, during the hold the PITCH MODE, NORMAL MODE and F LEDs are lit and all other Key LEDs are off, and playing I-A-1 Latches 2.417 V on Step 1. Given Running, the same gesture changes CV only from the next pass. Given Chain 1 to 2 Running, the same gesture during Pattern 1 shifts Pattern 2 of the same Chain pass (2.167 V) and every Pattern after it (Pattern 1 next: 2.417 V). Given Chain 1 to 2 Running, when Pattern Key 3 and then PITCH MODE + G are pressed during Pattern 1, then Pattern 2 Latches 2.333 V and Pattern 3 then starts with Shift 7 (3.167 V).
- **AC-R-PP-5.1** Given Stopped with Shift 9 and `tuning` 0, when TAP is held for 500 ms, then the output's fundamental is 220.0 Hz within 2 cents and CV is 3.750 V; for each Shift 0 to 12 the fundamental equals fixture D-11 within 2 cents.
- **AC-R-PP-5.2** Given the tuning tone sounding with Shift 0 (TAP held), when PITCH MODE is held and D pressed, then the CV stays 3.000 V until TAP is released.
- **AC-R-PP-6.1** Given Pattern Play Stopped with I-A-1 selected and Shift 0, when CLEAR, TIME MODE, BACK, FUNCTION, FUNCTION + K9 and Pattern Key 1 + CLEAR are pressed, then Memory, selection, Shift and LEDs are unchanged and no sound is made. Given Running, when TAP is pressed, then nothing changes.

### Tracks (Test Memory)

- **AC-R-TR-1.1** Given Track Play, Stopped, current Measure 2, when CLEAR is pressed, then the current Measure is 1.
- **AC-R-TR-2.1** Given Track Write, Stopped, when FUNCTION is held and K100, 3, 1 are pressed, then the value shown is 131; with 5, 5 it is 55; with K100, 1 it is 101; with 1, K0 it is 10; with 1, 2, 3 it is 23.
- **AC-R-TR-3.1** Given Track Write on Track 7, when 64 is entered and FUNCTION released, then the current Measure is 64; when 65 or 0 is entered, it stays. Given Track Play on Track 1 (D.C. Measure 2), when 3 is entered, it stays.
- **AC-R-TR-4.1** Given Track Play Running in Measure 2, when FUNCTION is held, then among the 17 Key LEDs only LED 2 is active and it flashes; in Measure 1 only LED 1, flashing.
- **AC-R-TR-5.1** Given demo Track 1 in Track Play, Stopped at Measure 2, when PITCH MODE is held, then the F and PITCH MODE LEDs are lit and all other Key LEDs are off; at Measure 1 the C LED.
- **AC-R-TR-6.1** Given Track 1 with D.C. Measure 12 and Segno Measure 5 (Memory access), Stopped, current Measure 3, when FUNCTION is held and then CLEAR is pressed and held, then the display shows 12 (LED 1 steady, LED 2 flashing) and the current Measure stays 3; FUNCTION + BACK shows 5 (LED 5 flashing).
- **AC-R-TR-7.1** Given Track Play Running in Measure 2 Step 7, when stopped and started again, then play starts at Measure 2 Step 1.
- **AC-R-TR-8.1** Given Track Write, Stopped, current Measure 100 on Track 1, when `trackgroup` is set to 7, then the current Measure is 1.
- **AC-R-TR-9.1** Given Track Write, Stopped, when a Pattern Key, K200, TAP and PITCH MODE + G are pressed, then Memory, current Measure and Panel state are unchanged.
- **AC-R-TW-1.1** Given demo Track 1 in Track Write at Measure 1, when Running for 3 passes, then I-A-1 with Shift 0 plays all 3 passes and the current Measure stays 1.
- **AC-R-TW-2.1** Given that state, when Pattern Key 2 is pressed during Step 3, then I-A-2 starts when the pass ends (1.750 V) and Measure 1's stored content is still A-1. Given that state, when K200 is pressed, then B-1 with Shift 0 starts when the pass ends (3.000 V) and the Panel state's selected Section is still A. Given Measure 1 stored as B-3, when Pattern Key 1 is pressed, then the candidate is B-1.
- **AC-R-TW-3.1** Given that state with candidate A-2 looping, when PITCH MODE is held and G pressed, then from the next pass Step 1 Latches 2.333 V and Memory is unchanged.
- **AC-R-TW-4.1** Given candidate A-2 Shift 7 at Measure 1, when TAP is pressed, then Measure 1 = A-2 Shift 7, the current Measure is 2, and Measure 2's stored A-1 Shift 5 plays from the next pass (2.417 V). When TAP is pressed again during that pass with no candidate, then Measure 2 is unchanged and the current Measure is 3.
- **AC-R-TW-4.2** Given a candidate Chain 1 to 3 with Shift 2 at Measure 4, when TAP is pressed, then Measures 4, 5, 6 = A-1, A-2, A-3, each with Shift 2, and the current Measure is 7.
- **AC-R-TW-4.3** Given Track 7 at Measure 64, when TAP is pressed, then the current Measure is 1. Given Track 7 at Measure 63 with a candidate Chain 1 to 3, when TAP is pressed, then Measures 63, 64, 1 = A-1, A-2, A-3 and the current Measure is 2.
- **AC-R-TW-5.1** Given Running at Measure 4 with a candidate, when CLEAR then TAP are pressed, then the D.C. Measure is 4 and the current Measure is 5. When stopped between CLEAR and TAP, then the D.C. Measure is unchanged, also after RUN/STOP and TAP.
- **AC-R-TW-6.1** Given Running at Measure 3, when BACK is pressed, then the Segno Measure is 3.
- **AC-R-TW-7.1** Given Measures 1 to 4 = A-1, A-2, A-3, A-4 with D.C. Measure 4 and Segno Measure 3, current Measure 2, Stopped, when FUNCTION is held and C# pressed, then Measures 1 to 3 = A-1, A-3, A-4, Measure 4 still holds A-4, the D.C. Measure is 3 and the Segno Measure is 3. With current Measure 4 nothing changes. Given the first state and FUNCTION held, 3 pressed, then C#: Measures 1 to 3 = A-1, A-2, A-4 and the current Measure is 3.
- **AC-R-TW-8.1** Given Measures 1 to 4 = A-1, A-2, A-3, A-4 with D.C. Measure 4, current Measure 2, when FUNCTION is held and D# pressed, then Measures 1 to 5 = A-1, A-2, A-2, A-3, A-4 with D.C. Measure 5 and current Measure 2. Given Track 7 with D.C. Measure 64, nothing changes.
- **AC-R-TP-1.1** Given demo Track 1 in Track Play, when Running, then the Measures play 1, 2, 1, 2 with Step 1 CV targets 2.000 V and 2.417 V, each Measure lasting 2.000 s.
- **AC-R-TP-2.1** Given Track Play Running, when Pattern Key 3, K200, BACK, TIME MODE and CLEAR are pressed, then playback and Memory are unchanged.
- **AC-R-TP-3.1** Given Track 1 Running in Measure 1, when `trackgroup` is set to 3, then Measure 2 of Track 1 plays and then Measure 1 of Track 3 with Group II (Step 1 Latches 1.333 V). Given `trackgroup` set to 3 and back to 1 before the D.C. Measure ends, then Track 1 continues at Measure 1. Given `trackgroup` set to 3 and the sequencer stopped before the D.C. Measure ends, then the playing Track is 3 and the current Measure is 1.
- **AC-R-TP-4.1** Given a 4-Measure Track with Segno Measure 2, Running, when TAP is pressed in Measure 3, then the order is 3, 2, 3, 4, 1; pressed in Measure 4 (the D.C. Measure): 4, 2; pressed in Measure 1: 1, 2. Given Segno Measure 6, when TAP is pressed in Measure 2, then the order is 2, 1.
- **AC-R-TP-4.2** Given a pending Track change, when TAP is pressed, then no D.S. jump happens. Given a pending D.S., when `trackgroup` changes, then the D.S. is cancelled.
- **AC-R-TP-5.1** Given demo Track 1 in Track Play, Running and Stopped, when PITCH MODE is held and G pressed, then Memory and playback are unchanged.

### LEDs (Test Memory)

- **AC-R-LED-1.1** The RUN LED is lit exactly while Running (checked across AC-R-RUN-1.1).
- **AC-R-LED-0.1** Given Track Write, Stopped, demo Track 1, when FUNCTION, CLEAR and PITCH MODE are all held, then the Display shows the D.C. Measure number 2 (LED 2 flashing) and nothing else; when CLEAR is released, it shows the current Measure 1; when FUNCTION is released, it shows the Shift display (C LED).
- **AC-R-LED-2.1** Given Pattern Write, then the LEDs NORMAL MODE, PITCH MODE, TIME MODE are lit one at a time following the Submode; given Pattern Play with PITCH MODE held, both NORMAL MODE and PITCH MODE are lit; given Pattern Write Running with PITCH MODE held, only NORMAL MODE is lit.
- **AC-R-LED-3.1** Given Fresh, then LED 1 flashes, the K100 LED is steady and all other Key LEDs are off. Given I-A-1 Running, when Pattern Key 3 is pressed, then LED 3 is steady and LED 1 flashes until the end of the pass. Given I-A-1 Running, when K200 is pressed, then LED 1 flashes, K100 stays steady and K200 is off until the end of the pass.
- **AC-R-LED-4.1** Given Fresh, then LED 1 is on during [0, 250) ms and off during [250, 500) ms from time zero, within 1 sample. Given Running at `tempo` 120, then it is on from the run start until 250 ms after the first Tick and then off for 250 ms, repeating every 500 ms. When stopped at an arbitrary sample, then it is on for the next 250 ms.
- **AC-R-LED-5.1** Given Pattern Write, I-A-2 written as all slots {C, no flags} through Memory access and selected, Pitch Submode: when K9 is held and A pressed, then exactly the A and K9 Key LEDs are lit and stay lit after release until the next entry; on entering Pitch Submode all Key LEDs are off. When TAP is then held (slot 2, {C}) and K100 and K200 are pressed, then exactly the C, K100 and K200 Key LEDs are lit.
- **AC-R-LED-6.1** Given Time Submode, when K0 is pressed, then only the K0 LED is lit among the Key LEDs.
- **AC-R-LED-7.1** Given the values 131, 55, 101, 10, 7, 100 on the number display, then the LEDs are: 131: K100 steady, 3 steady, 1 flashing; 55: LED 5 alternating 500 ms steady and 500 ms flashing; 101: K100 steady, 1 flashing; 10: 1 steady, K0 flashing; 7: 7 flashing; 100: K100 steady, K0 flashing. All flashing is 250 ms on and 250 ms off from time zero.
- **AC-R-LED-8.1** Given demo Track 1 in Track Play Running, then LED 1 flashes and K100 is steady in both Measures. Given Track Write Running at Measure 1, when Pattern Key 2 is pressed, then LED 2 is steady and LED 1 flashes until the end of the pass, then LED 2 flashes.
- **AC-R-LED-9.1** Given Pattern Write, Stopped, when FUNCTION is held and K9 pressed, then the K9 LED is lit until FUNCTION is released and LED 1 keeps flashing.
- **AC-R-LED-10.1** Given Track Write Running with candidate A-2 Shift 7, when PITCH MODE is held, then only the G LED is lit among the Key LEDs; without a candidate at demo Measure 2, the F LED.

### MIDI, outputs, parameters, state

- **AC-R-MIDI-1.1** Given Fresh and Stopped, when note-on 45 velocity 80 arrives at sample 1000 and note-off at sample 20000, then CV is 2.750 V, CPU Gate is on for samples 1000 to 19999 and off from 20000, the Accent bit is off, and the output's fundamental is 110.0 Hz within 2 cents. With velocity 100 the Accent bit is on. Notes 12 and 77 produce nothing. A note-on with velocity 0 acts as a note-off.
- **AC-R-MIDI-1.2** Given Stopped and MIDI note 36 held for 100 ms, when note-off 36 and note-on 43 (velocity 80) arrive on the same sample, then CPU Gate falls on that sample, DAC code 30 is Latched on that sample, the Slide Line is off, and CPU Gate rises 2.0 ms later.
- **AC-R-MIDI-2.1** Given note 36 held, when note-on 48 arrives, then there is no gate edge, the Slide Line is on and CV glides from 2.000 V toward 3.000 V.
- **AC-R-MIDI-3.1** Given notes 36 then 48 held, when note-off 48 arrives, then CV glides back toward 2.000 V with the gate on; when note-off 36 arrives, the gate goes off on that sample. Given notes 36, 40, 43 held, when note-off 40 arrives, then CV and the gate do not change.
- **AC-R-MIDI-4.1** Given Running, when note-on 60 arrives, then CV, gate and Memory are unaffected.
- **AC-R-MIDI-5.1** Given Pitch Submode and MIDI note 36 held, when the A Note Key is pressed, then the MIDI note is released and the Panel sound of A starts per R-SEQ-12; a note-on 40 while A is held changes nothing.
- **AC-R-MIDI-6.1** Given two held MIDI notes, when CC 123 arrives, then the gate goes off on that sample; the same for CC 120. Program change, pitch bend and CC 1 change nothing.
- **AC-R-OUT-1.1** Given a stereo main bus, then both channels are identical sample for sample; given a mono main bus, the single channel equals them. Given no notes and Stopped for 1 s after prepare, the output is within 1e-6 of zero.
- **AC-R-OUT-2.1** Given the CV/Gate bus enabled and C held in Pitch Submode, then channel 1 is 0.2000 within 1e-4 and channel 2 is below 0.01 before the CPU Gate rising edge and reaches 0.95 or more within 8.0 ms after it. Given layouts with an input bus, a mono CV/Gate bus or a 5.1 main bus, then `isBusesLayoutSupported` is false; mono main with CV/Gate disabled and stereo main with stereo CV/Gate are true.
- **AC-R-OUT-3.1** The reported latency is 0 at 44.1, 48 and 96 kHz.
- **AC-R-OUT-4.1** Given `sync` Host and Running on a playing transport, when 1 s is rendered through `processBlockBypassed` and then 1 s through `processBlock`, then every bypassed output sample is 0 and the Tick times equal those of the same render without bypass.
- **AC-R-PAR-1.1** Given a held C Note with Hook H4 applied 100 ms after the trigger, when `volume` jumps from 0.2 to 1 at a block boundary, then the smoothed `volume` Probe is 0.7057 within 0.005 at 5 ms after the boundary, and no sample-to-sample step of the output exceeds 3 times the largest step of the same signal settled at `volume` 1.
- **AC-R-PAR-1.2** The parameter list has exactly the 12 IDs of 4.5 in that order with those ranges, defaults and version hint 1; `tempo` at normalised 0.5 is 120 BPM within 0.01; the value texts follow 4.5 ("50 %", "+0 ct", "120.0 BPM").
- **AC-R-PAR-1.3** Given a held C Note, when `waveform` changes from Saw to Square at a block boundary, then the VCFIN Probe equals (1 - g) x SAW + g x SQR within 1 mV with g rising linearly from 0 to 1 over 5 ms (within 1 sample).
- **AC-R-STATE-1.1** Given an instance with edited Patterns in two Groups, an edited Track, D.C. and Segno Measures, Section B, Chain 5 to 7, Shift 4, current Measure 9, all parameters at non-default values and editor scale 150 %, when the state is saved and loaded into a new instance, then every one of these values is equal, the state carries type `VBX3` and version 1, and a second save produces identical bytes.
- **AC-R-STATE-2.1** Given (a) Running in Pattern Play with RUN/STOP latched, and separately (b) Stopped in Pattern Write, Pitch Submode, with the A Note Key latched and sounding, when a state saved from a Fresh instance is loaded, then the sequencer is Stopped, the Submode is Normal, no control is held or latched, CPU Gate is off on the load sample, and the output stays below 1e-3 from 500 ms later on. Given 1 kB of random bytes, the state of the template's ExampleSynth, or a VBX-3 state with version 2, nothing changes. Given a state produced by the plugin's own `getStateInformation` with the Memory element removed (a test helper does this), the parameters load and Memory and Panel state are unchanged.
- **AC-R-STATE-2.2** Given edited Memory, when a `VBX3` state of version 1 is loaded whose `VBX3Memory` has (a) one Pattern attribute truncated, (b) a D.C. Measure of 300, then parameters, Memory and Panel state are unchanged.

### Voice

Voice criteria use Probes, Hooks and the CV/Gate bus; "a Note at CV x" means MIDI note 12x + 12 held (CV 2.000 V = note 36), unless a Pitch Submode key is named; "a C Note" is a Note at CV 2.000 V. Unless stated, all parameters are at their defaults.

- **AC-R-V-1.1** Given `tuning` 0 and Notes at CV 1.000, 2.000, 2.750, 4.000, 5.000 V, then the fundamental is 32.70, 65.41, 110.00, 261.63, 523.25 Hz within 2 cents. Given `tuning` +1 and -1 at 2.750 V, then 164.81 Hz and 73.42 Hz within 5 cents. Given `cutoff` swept from 0 to 1 over 1 s during a Note, the fundamental does not move by more than 1 cent.
- **AC-R-V-2.1** Given a slide start from 2.000 V to 3.000 V, then CV is 2.631 V 22.0 ms after the Latch, within 0.015 V, and 2.950 V after 66 ms, within 0.01 V. Given a slide from 2.000 to 2.167 V, then 63.2 % of the interval is covered after 22.07 ms within 0.5 ms. Given a Note start that is not a slide start, CV is within 1 mV of the target 0.2 ms after the Latch.
- **AC-R-V-3.1** Given Saw at CV 2.750 V, then the SAW Probe has maximum 10.85 V and minimum 5.60 V within 0.3 V, falls monotonically between resets, deviates from a straight-line fit between resets by less than 1 % of 5.25 V (excluding 3 samples after each reset), and each reset rises from below 6.0 V to above 10.5 V within at most 3 samples.
- **AC-R-V-4.1** Given Square at CV 1, 2, 3, 4, 5 V, then the fraction of each period for which the SQR Probe is above 6.9 V is 60, 52, 48, 43, 37 % within 5 points; the minimum is 5.33 V within 0.05 V and the maximum between 8.0 and 9.0 V; at CV 1 V, SQR at 10 % of the high interval exceeds SQR at 90 % of it by at least 0.3 V. Measured over 1 s starting 0.5 s after the Note start, so the 50 ms settling of A.5 is over.
- **AC-R-V-5.1** Given Calibration settings and a C Note, then the ring period measured per B.2 is 2.00 ms within 3 %.
- **AC-R-V-6.1** Given the same with `cutoff` 0 and 1, then the ring frequency is 220 Hz and 2090 Hz within 10 %.
- **AC-R-V-6.2** Given Calibration settings but `envmod` 1, Hook H4 applied on the sample where ENV peaks after the trigger and then the ring excitation of B.2, then the ring frequency divided by the I_f Probe value at the reset sample is 63 Hz per uA within 5 %, at 44.1, 48 and 96 kHz.
- **AC-R-V-7.1** Given Calibration settings, then the ring decay rate measured per B.2 is 2.45 dB/ms within 0.5 dB/ms; with `cutoff` 1 it is between 3.0 and 5.0 dB/ms; with `cutoff` 0 between 1.6 and 2.6 dB/ms. Given each of the 27 combinations of `cutoff`, `envmod`, `accent` in {0, 0.5, 1} with `resonance` 1, the B.2 stability test passes. Given `resonance` 0, `envmod` 0 and a 10 mV step applied through Hook H1, the LADDER Probe overshoots its final value by less than 1 dB.
- **AC-R-V-8.1** Given `resonance` 0, `envmod` 0, `cutoff` 0.5 and Hook H1 driving 1 mV sines, then f3 (the -3.01 dB frequency of LADDER relative to 1 Hz) divided by the I_f Probe value is 6.81 Hz per uA within 3 %, the attenuation from 64 x f3 to 128 x f3 is 23.3 dB within 1.0 dB and from 16 x f3 to 32 x f3 is 17.5 dB within 1.0 dB. Amplitudes by single-bin DFT over an integer number of periods after 0.5 s settling.
- **AC-R-V-9.1** Given `cutoff` 0.5 and a held Note without Accent at `decay` 1, then log2 of the ratio of the I_f Probe at the MEG peak to its value 10 s later is 0.89 at `envmod` 0 and 5.3 at `envmod` 1 within 10 %, and the value 10 s later at `envmod` 1 is 1.48 octaves below that at `envmod` 0 within 15 %.
- **AC-R-V-10.1** Given a held Note without Accent, then the ENV Probe exceeds 9.5 V within 1.2 ms of the trigger, peaks between 9.6 and 10.2 V, and falls from its peak to 1.0 V in 0.18 s at `decay` 0 and 2.5 s at `decay` 1, within 15 %. Given a Note with Accent at `decay` 1, then 0.18 s within 15 %. 6 s after a Note at `decay` 1, ENV is 0 V.
- **AC-R-V-11.1** Given a Note held for 6 s without Accent, then the I_ctl Probe peaks at 48 uA within 15 % and first falls below 1 % of its peak between 4.2 and 5.0 s after the trigger.
- **AC-R-V-12.1** Given a Note without Accent, then the output first exceeds 1 % of its peak in the Note between 3 and 7 ms after CPU Gate on. Given CPU Gate off 500 ms into the Note, then I_ctl stays above 90 % of its value at the gate-off sample for at least 3.0 ms and first falls below 10 % of it between 7 and 14 ms after the gate-off sample.
- **AC-R-V-13.1** Given Cs G / N N played at `tempo` 120, then from 20 ms after Step 1's trigger until Step 2's CPU Gate falling edge, the ENV Probe never rises by more than 1 mV from one sample to the next, and I_ctl never rises by more than 1 % of its value 20 ms after the trigger.
- **AC-R-V-14.1** Given `resonance` 0, `envmod` 0, `cutoff` 1, `decay` 0.5, `volume` 0.3 and two C Notes held 300 ms each, 1 s apart, the second Accented, with peak = max |output| in the 300 ms after each trigger, then the second peak exceeds the first by less than 0.5 dB at `accent` 0, by 4.1 dB within 1.5 dB at `accent` 0.5, and by 9.0 to 14.0 dB at `accent` 1.
- **AC-R-V-15.1** Given an Accented Note at `accent` 1, `envmod` 0, `decay` 1, then the I_f Probe peak (maximum in the 300 ms after the trigger) lies within 5 ms of the ENV peak at `resonance` 0 and between 25 and 80 ms after the trigger at `resonance` 1. Given three Accented C Notes on consecutive Sixteenth Steps at `tempo` 130, `resonance` 1, `accent` 1, `envmod` 0, then the I_f peak of the third is at least 0.3 octave above that of the first; given `accent` 0, then the three peaks are equal within 0.02 octave.
- **AC-R-V-16.1** Given `resonance` 0 and Hook H3 driving a 10 mV sine at VCFOUT, then the v3 Probe is 3.01 dB below its 2 kHz level at 71.6 Hz within 3 %. Given `resonance` 1, then v3(`resonance` 1) - v3(`resonance` 0) is 3.01 dB below its 2 kHz level at 156 Hz within 3 %, and at 2 kHz it is 2.17 times v3(`resonance` 0) within 10 %.
- **AC-R-V-17.1** Given an Accented C Note at `accent` 1, `volume` 1, `cutoff` 1, then the MIXOUT Probe reaches 0.2 V within 0.05 V and never goes below 0.2 V, and every output sample is within +/- 1.8. Given a new instance with `volume` 0 set before prepare and the demo Pattern Running for 4 s, then every output sample is within 1e-6 of zero.
- **AC-R-V-18.1** Given the demo Pattern Running and rendered for 4 s twice, then the outputs are bit-identical. Given the harness's block sizes {1, 17, 333, 64, 7, 512, 129} cycling versus constant 8192-sample blocks, then the outputs differ by at most 1e-6.
- **AC-R-V-19.1** AC-R-V-1.1 to AC-R-V-16.1 pass at 44.1, 48 and 96 kHz.
- **AC-R-V-20.1** Given a Note sounding, when the plugin is re-prepared at 96 kHz, then the output is within 1e-6 of zero for the first 100 ms after the re-prepare.

### Non-functional and edge cases

- **AC-N-1.1** Given 192 kHz, the demo Pattern Running 2 s with seeded random block sizes 1 to 8192 versus constant 8192-sample blocks, then the outputs differ by at most 1e-6.
- **AC-N-2.1** The two renders of N-2 each finish within 2.0 s. The test is a hidden Catch2 test tagged `[.perf]` (so the `unit` discovery skips it), registered by `plugins/VBX3/CMakeLists.txt` with CTest label `perf` and `RUN_SERIAL`, only for Release builds without sanitizers: `add_test(... CONFIGURATIONS Release)` inside `if(TEMPLATE_BUILD_TESTS AND NOT TEMPLATE_ENABLE_SANITIZERS)`, so multi-config generators run it only in Release.
- **AC-N-3.1** During the first render of N-2, no heap allocation happens inside `processBlock` (counted by a global `operator new` replacement in the test executable that counts only while a thread-local flag set around `processBlock` is on). Every form of `operator new` and `operator delete` (plain, array, nothrow, sized, aligned) is replaced by a malloc/free-based version, and the flag is set by a test subclass of the processor that overrides `processBlock`.
- **AC-N-4.1** Given Square, `cutoff` 1, `envmod` 1, `resonance` 0 at 44.1 kHz and a Note at CV 5.000 V held from t = 0, with Hook H4 applied 50 ms after the trigger, then in the 65536 samples starting at 1.0 s, analysed with a Blackman-Harris window, every component between 20 Hz and 20 kHz not within 3 Hz of k x 523.25 Hz is at least 60 dB below the strongest harmonic.
- **AC-N-5.1** The template's pluginval tests pass for VBX-3.
- **AC-N-7.1** The editor constructs within 500 ms (Release) and paints one frame into an `Image` at 50 %, 100 % and 200 % scale without exception or crash in the `linux-release` and `linux-asan` builds, without a display; the scale is restored after the state is saved and loaded.
- **AC-N-7.2** The editor's refresh timer interval is between 16.7 ms and 33 ms; after an LED state change in the snapshot, the next timer callback marks that LED's region for repaint, and a callback with no change marks nothing (observed through the repaint observer of N-13).
- **AC-N-7.3** Given the editor without a display and its key-state query reporting the key mapped to Note Key C as down, when `keyStateChanged` is called three times while it stays down, then exactly one press of C occurs; when the editor then loses focus, C is released as a cancel-release. After a mouse-down on a Note Key, the editor has keyboard focus. When the About overlay opens while TAP is held by the pointer, TAP is released as a cancel-release, and a mouse-down on a Note Key while the overlay is open causes no press.
- **AC-N-9.1** Given every Pattern and Measure at non-default values, the saved state is at most 65 536 bytes and loads in at most 50 ms (Release).
- **AC-N-10.1** Given 1 s at block size 1 with random parameter values every block, then 9 s at seeded random block sizes 1 to 8192 with random values per block, and random Panel presses at random sample offsets, then every output sample is finite and within +/- 2.0.
- **AC-N-14.1** Given an instance that was never prepared, `setStateInformation` with an edited state followed by `getStateInformation` returns that state, and both calls return within 50 ms without any `processBlock` call.
- **AC-E-2.1** Given Test Memory with I-A-2 all Rest selected and Running, when Pattern Key 1 is pressed during Step 2, then CPU Gate stays off until I-A-1 starts; I-A-1 starts (now-playing Probe) on the Tick at I-A-2's Step 1 Tick 0 + 2.000 s, and its Step 1 Latch of 2.000 V lies in the on-window of that Tick.
- **AC-E-3.1** Given C D / N N N N played, then Steps 3 and 4 Latch 2.000 V.
- **AC-E-7.1** Given I-A-1 = the first and I-A-2 = the second Pattern of D-9, Chain 1 to 2 Running, then CPU Gate stays on from Pattern 1's Step 15 into Pattern 2's Step 1, the Slide Line goes on at that Latch and CV glides from 1.333 V toward 1.750 V; at the Pattern 2 to Pattern 1 boundary there is a new rising edge.
- **AC-E-8.1** Given a Pitch Entry {C, Down, Up} played, then 1.000 V is Latched. In Pitch Submode with K9 and K0 both held while C is pressed, both flags are stored.
- **AC-E-14.1** Given Track Write on Track 1 at current Measure 65, Running, when Pattern Key 3 then TAP are pressed, then the Track array index 64 (Track 2's Measure 1) holds A-3.
- **AC-E-15.1** Given Track Write Running, when CLEAR and TAP are pressed at Measure 3 and later CLEAR and TAP at Measure 5, then the D.C. Measure is 5.
- **AC-E-18.1** Given PITCH MODE latched in Pattern Play, Stopped, when `mode` is set to Track Play, then PITCH MODE is still latched and the C and PITCH MODE LEDs are lit (demo Measure 1).
- **AC-E-19.1** Given TAP latched in Pattern Play, Stopped, tuning tone sounding, when the editor is closed, then CPU Gate falls per R-SEQ-12 and TAP is no longer latched.
- **AC-E-20.1** Given Sync Host at 20 and at 999 BPM, then a 16-Step pass lasts 12.000 s and 0.2402 s.
- **AC-E-21.1** Given Sync Host, C / N T T played, when the host tempo changes from 100 to 200 BPM during Step 3, then the gate falls in the off-window of Tick 3 of Step 3 as produced by R-CLK-2.
- **AC-E-22.1** Given Running, when the plugin is re-prepared at another sample rate, then the sequencer is Stopped and Memory is unchanged.
- **AC-E-24.1** Given two instances, when Pattern Clear is applied to I-A-1 in one, then the other's Memory still equals the demo content.
- **AC-E-28.1** Given a prepared instance whose `processBlock` is not called and Note Key C held through the controller, when 300 further press and release pairs of TAP are queued and then C is released, then once processing resumes C is released.
- **AC-E-29.1** Given I-A-1 Running in Pattern Play with Shift 5 set while Stopped, when Pattern Key 1 is pressed, then at the end of the pass I-A-1 restarts and Step 1 Latches 2.000 V.

### Flows

- **AC-F-1.1** Following F-1 on Pattern I-A-2 (TRACK/GROUP 1, K100, Pattern Key 2) with fixture D-1 through Panel presses only, then the stored Pattern equals the fixture and playing gives gates starting on Steps 1, 7, 13 with CV 2.000, 2.333, 2.583 V.
- **AC-F-2.1** Given D-4 written without Accent or Slide flags (Memory access), following F-2 (PITCH MODE; TAP twice; hold TAP, K100, release; hold TAP, K200, release; FUNCTION), then Accent is on Pitch Entry 3 and Slide on Pitch Entry 4 only, and time-check TAPs (TIME MODE, then 16 TAPs) show the 16 Time Entries of D-4 in order.
- **AC-F-3.1** Given slots holding the pitches of D-3, following F-3 (RUN/STOP; CLEAR during Step 9; Pattern Key 1 held throughout the next pass; TAP presses 15 ms after the Tick 0 of each Note Step of D-3), then the stored time data equals fixture D-3.
- **AC-F-4.1** Given Test Memory, when Pattern Key 1 is held and 2 pressed, RUN/STOP pressed, Pattern Key 3 pressed during the first pass of Pattern 1, PITCH MODE + G during the first pass of Pattern 3, and RUN/STOP during the third pass of Pattern 3, then Step 1 Latches in order: 2.000 V (Pattern 1), 1.750 V (Pattern 2), 2.583 V (Pattern 3), 3.167 V (Pattern 3, Shift 7), 3.167 V, and play stops on the press sample.
- **AC-F-5.1** Following F-5, then 220.0 Hz within 2 cents at `tuning` 0, and higher when `tuning` is raised.
- **AC-F-6.1** Given I-A-1 = D-1 and I-A-2 = D-2, following F-6 with fixture D-10 (Measures A-1, A-2, A-2 Shift 5, A-1 Shift 7 with D.C.) through Panel presses only, then Track 1 holds those 4 Measures with D.C. Measure 4.
- **AC-F-7.1** Following F-7 on that Track, then Measures play 1, 2, 3, 4, 1 with Step 1 CV 2.000, 1.750, 2.167, 2.583, 2.000 V and the LEDs of Pattern Keys 1, 2, 2, 1, 1 flash in turn.
- **AC-F-8.1** Given Track 1 = A-1, A-2, A-3, A-4, A-5 (Shift 0), D.C. 5, Segno 1, Track Write, Stopped, when (1) FUNCTION held, Pattern Key 3, released; (2) FUNCTION held, C#, released; (3) FUNCTION held, D#, released; (4) RUN/STOP, Pattern Key 3, TAP, BACK, RUN/STOP, then after (2) the Track is A-1, A-2, A-4, A-5 with D.C. 4; after (3) A-1, A-2, A-4, A-4, A-5 with D.C. 5; at the end A-1, A-2, A-3, A-4, A-5 with D.C. 5, Segno 4 and current Measure 4. Doing (1) and (2) in one FUNCTION hold (3, then C#) gives the same result as (1) and (2).
- **AC-F-9.1** Given edited Memory, when Reset Memory is confirmed through the controller, then Memory equals the demo content, the sequencer is Stopped and the editor scale is unchanged; when cancelled, nothing changes.
- **AC-F-9.2** Given Pattern Write, Pitch Submode with pitch pointer 5, when Reset Memory is confirmed, then the Submode is Normal and the pitch pointer is 0.
- **AC-F-10.1** Given Stopped, when note-on 36 at sample 0, note-on 43 at 4800, note-off 36 at 9600, note-off 43 at 14400, note-on 48 at 24000 and note-off 48 at 28800 arrive (velocity 64), then CPU Gate rises only at 0 and 24000 and falls only at 14400 and 28800; the Slide Line is on from 4800 to 24000; DAC code 23 is Latched at 0, 30 at 4800, 35 at 24000; the Accent bit stays off.
- **AC-F-11.1** Covered by AC-R-STATE-1.1 and AC-R-STATE-2.1 run through the plugin's `getStateInformation` and `setStateInformation`.

## 14. Implementer's Latitude

The following are deliberately left to the implementer:

- Internal architecture, class and file names inside `plugins/VBX3/`, and whether shared code goes into `shared/include/tmpl/`.
- Numerical methods: integration scheme, solver, iteration counts, oversampling factors, anti-aliasing technique, decimation filters, lookup tables, use of SIMD. The rules of 7.13 and N-2, N-4 are the constraints. Appendix A.12 gives non-binding guidance.
- Simplifications of Appendix A that change no rule of 7.13 by more than a quarter of its tolerance (for example ignoring the 100 ohm rail filters or pot loading below 1 %; the coupling high-passes, C17, C56 and C59 among them, are kept as written).
- Computing the A.9 network by its exact rest solution while CPU Gate, TRIG and the envelope nodes are idle; how a `waveform` crossfade continues when `waveform` flips again mid-ramp (it stays continuous); whether editor scale changes move in steps.
- How virtual trimmers are solved (offline constants or at start-up), provided Appendix B's targets are met at every sample rate of R-V-19.
- Exact drawing of Knobs, keys, switches, the latch ring and legends, and exact pixel positions, within sections 5.1 and 11.
- The compact serialisation format of Memory inside the plugin state, within R-STATE-1 and N-9.
- Test helper design, including the probe recorder of N-8, the controller of N-13, and the host play-head stub for the template's `OfflineRenderer`: it is updated before each `processBlock()` from a script of events {sample position: playing, bpm, ppq, time signature, jump} and can also report a position without ppq or BPM (R-CLK-3).
- The lock-free mechanisms of N-14 (queue capacities other than E-28's 256, double buffer layout).
- Compiler optimisation `-O1` for the `VBX3` and `VBX3Tests` targets when `TEMPLATE_ENABLE_SANITIZERS` is on, set in `plugins/VBX3/CMakeLists.txt`, if the sanitizer run is otherwise too slow.
- Behaviour of the Standalone application's own settings window and options menu (JUCE default: it restores the last state on the next launch and offers its own save, load and reset items).
- Anything in the template outside `plugins/VBX3/` stays as it is unless a change is needed to build or test VBX-3; the two example plugins stay.

## 15. Delivery

- Repository: a repository created from `wiz4rd-de/AudioPluginsTemplate`. VBX-3 is added with `scripts/new-plugin.sh VBX3 Vbx3 instrument` and lives in `plugins/VBX3/` (`source/`, `tests/`, `CMakeLists.txt` with `add_template_plugin(VBX3 PRODUCT_NAME "VBX3" VERSION 0.1.0 PLUGIN_CODE Vbx3 TYPE instrument ...)`). State type `VBX3`, state version 1. Manufacturer placeholders in the top-level `CMakeLists.txt` and the `LICENSE` file are the owner's decisions and are not changed.
- This spec and the research reports are stored in `docs/vbx3/SPEC.md` and `docs/vbx3/research/`.
- Build and test: `scripts/docker-build.sh` (Docker) or `cmake --workflow --preset linux-release` (native; `macos-release`, `windows-release` on those systems). Unit tests: `ctest --preset linux-release -L unit`. The test executable is `VBX3Tests`.
- Run: the Standalone at `build/linux-release/plugins/VBX3/VBX3_artefacts/Release/Standalone/VBX3` (macOS `.../Standalone/VBX3.app`, Windows `...\Standalone\VBX3.exe`); plugins under `.../VST3/` and `.../LV2/` (macOS also `.../AU/`).
- Template settings that VBX-3 overrides inside `plugins/VBX3/CMakeLists.txt` only: after `add_template_plugin(...)`, `set_target_properties(VBX3 PROPERTIES JUCE_EDITOR_WANTS_KEYBOARD_FOCUS TRUE)`, because the template passes `EDITOR_WANTS_KEYBOARD_FOCUS FALSE` (`cmake/AddTemplatePlugin.cmake`) and the computer-key map of 5.2 needs focus in VST3 and AU hosts on macOS. The `perf` test registration of AC-N-2.1. Every new source file is listed in `SOURCES` of `add_template_plugin`, every test file in `template_add_plugin_tests` (the template compiles them with warnings as errors).
- The ExampleSynth tests that `new-plugin.sh` copies to `plugins/VBX3/tests/VBX3Tests.cpp` are replaced by VBX-3 equivalents of the tests listed in `docs/ADDING_A_PLUGIN.md` section 4.
- Content after Memory Reset and in a new instance (demo content), everything else at the defaults of section 4:

Pattern I-A-1, Step Mode Sixteenth, Step Count 16:

| Step | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Time | Note | Note | Note | Rest | Note | Note | Tie | Note | Note | Rest | Note | Note | Note | Tie | Note | Note |
| Pitch slot | 1 | 2 | 3 | | 4 | 5 | | 6 | 7 | | 8 | 9 | 10 | | 11 | 12 |
| Key | C | C | C | | D# | C | | C' | A# | | C | G | C | | C' | D# |
| Flags | | Down | | | | Accent | | Slide | | | Down, Accent | | | | Accent, Slide | Up |

Pitch slots 13 to 16 hold {C, no flags}. Track 1: Measure 1 = A-1 Shift 0, Measure 2 = A-1 Shift 5 (F), D.C. Measure 2, Segno Measure 1.

## Appendix A. Circuit model of the Voice (normative)

All designators and values are from the service notes schematic [SM p.5] unless tagged otherwise. `research/sm-analog.md` holds the full netlist, the net table and the reading uncertainties. Voltages are absolute (referred to ground) unless called "ac".

Notation used throughout this appendix:

- HP_f(u) is a first-order RC high-pass with corner f: state z with dz/dt = 2 pi f (u - z), output u - z. States inside the resonance loop are part of the loop's zero-delay solve.
- "limited to", max(), min() and clamp() are hard clamps.
- D_ser(v, R) is defined in A.8; V_D(i) = n V_T ln(1 + i / I_S) with the diode model of A.1.
- Values called "model values" are what these equations produce with the Appendix B trimmer settings, computed during the spec review (Appendix G). They are checks, not parameters.

### A.1 Constants and device models

| Symbol | Value | Basis |
|---|---|---|
| V_T | 25.85 mV (300 K) | fixed temperature |
| VREF | 5.333 V | reference rail (16/3 V) |
| V12 | 11.85 V = VREF x (1 + 2.2k/1.8k) | "12 V" rail [DERIVED] |
| VQ9 | 3.27 V = VREF/2 + 0.60 | cutoff converter bias [DERIVED] |
| Small-signal BJT (2SC536F, 2SA733P, 2SC1583, 2SC2291) | I_C = I_S (exp(V_BE/V_T) - 1), I_S = 2.2e-14 A (0.60 V at 0.27 mA); beta 300 NPN, 200 PNP; V_CEsat 0.1 V | [ASSUMED A-21] |
| Q21 beta | 230 | sets the in-loop high-pass at 88 Hz [ASSUMED A-22] |
| Signal diodes (all Voice diodes are silicon) | I = I_S (exp(V/(n V_T)) - 1), I_S = 2.5e-9 A, n = 1.9 (0.63 V at 1 mA) | [ASSUMED A-23] |
| 4066 switch on-resistance | 300 ohm | [ASSUMED] |
| Switching transistors Q32, Q36, Q38 | Ebers-Moll transport model with the I_S and forward betas above, reverse beta 1 (A.9) | [ASSUMED A-21] |
| Q37 | ideal switch: GN = 0.1 V while CPU Gate is high, open otherwise | [ASSUMED A-21] |

### A.2 Potentiometer laws

Rotation theta is the parameter value 0..1; w is the wiper position as a fraction of the track resistance from the counter-clockwise end (schematic pin 1) [ASSUMED A-24].

- B (linear): w = theta. Used by TUNING, RESONANCE (both gangs, 50 k each), ACCENT (50 k).
- A (audio): w = 0.30 theta for theta <= 0.5; w = 0.15 + 1.70 (theta - 0.5) above. Used by CUT OFF FREQ (50 k), ENV MOD (50 k), DECAY (1 M), VOLUME (50 k).
- A loaded wiper has source resistance R_pot w (1 - w) when both ends are driven from low impedance.

### A.3 Pitch CV, DAC and slide

- DAC: 6-bit R-2R ladder of 200 k 0.1 % resistors referenced to VREF, terminator returned to VREF: V_DAC = (code + 1)/12 V, output resistance 100 k.
- Slide: C35 = 0.22 uF. Slide Line on: C35 hangs on the DAC node, so dCV/dt = (V_DAC - CV)/(100.3 k x 0.22 uF). Slide Line off: C35 follows the buffer output and CV = V_DAC.
- Buffer IC11b is a unity follower; CV is clamped to 0..VREF by D30/D31.
- The same CV feeds the CV/Gate bus and the VCO.

### A.4 VCO core

- Exponential converter (Q26 pair, servo IC11a, R100 560 ohm PTC, R106 27 k + TM5, R103 220 k, R102 100 k, TM4 47 k): modelled as ideal and perfectly temperature-compensated, calibrated per the service procedure, giving R-V-1. The TUNING pot (VR2 50 k B through R118 100 k) is modelled as a linear pitch offset of +/- 700 cents. (The schematic values as read give about +/- 976 cents; the service specification says about +/- 700, the owner's manual +/- 500: A-2.)
- Integrator C33 = 0.01 uF is discharged by the converter current (falling ramp) and recharged by the Q24/Q25/Q27 switch; Q28 (2SK30) buffers it. Model: SAW(t) = 10.85 V - 5.25 V x phase, phase rising 0 to 1 at the VCO frequency, with a band-limited upward reset (R-V-3).

### A.5 Square shaper (Q8)

Components: R35 100 k from SAW to base B, in parallel with the series branch C10 0.01 uF + R34 10 k; emitter E to V12 through R45 22 k and to ground through C11 1 uF; collector to VREF through R36 10 k. Output SQR = collector.

States: V_E (C11) and V_C10. With V_EB = V_E - V_B:

```
I_F   = I_S (exp(V_EB / V_T) - 1)
I_C   = min(I_F, (V_E - 0.1 - VREF) / R36)          saturation when the collector reaches the emitter
I_B   = I_F / beta_PNP + (I_F - I_C)                excess current flows out of the base when saturated
0     = (SAW - V_B)/R35 + (SAW - V_C10 - V_B)/R34 + I_B      (solve for V_B)
dV_E/dt   = ((V12 - V_E)/R45 - I_C - I_B) / C11
dV_C10/dt = (SAW - V_C10 - V_B) / (R34 C10)
SQR   = VREF + R36 I_C
```

The emitter capacitor makes the switching threshold float, which gives the pitch-dependent duty cycle, the drooping top and the 50 ms settling after a pitch step. Loading of SQR by the filter input (220 k) is neglected.

### A.6 Filter (diode ladder, Q12 to Q22)

Input: VCFIN (the selected waveform, crossfaded per R-PAR-1) through R62 220 k and C17 1 uF onto R70 2.2 k: v_in = 0.0099 x HP_0.72Hz(VCFIN). The saw arrives at about 52 mV peak to peak. Hook H1 (N-13) replaces v_in.

Ladder: Q12 (2SC1583) differential pair, tail current I_f from A.7 through R69 2.2 k; four pairs of diode-connected transistors with differential capacitors C18 = 0.018 uF (bottom) and C19 = C24 = C26 = 0.033 uF; top pair Q22 with common bases.

Orientation: "left" is the Q12 column whose base receives v_in (the R70 side), "right" the column whose base receives v_fb (the R98 side). y_i = (V_right - V_left) / (2 V_T) across C18, C19, C24, C26 for i = 1..4, and x = (v_in - v_fb) / (2 V_T). With this orientation the DC gain from x to y4 is +1:

```
dy1/dt = I_f/(4 V_T C18) * (tanh(x)       - tanh(y1 - y2))
dy2/dt = I_f/(4 V_T C19) * (tanh(y1 - y2) - tanh(y2 - y3))
dy3/dt = I_f/(4 V_T C24) * (tanh(y2 - y3) - tanh(y3 - y4))
dy4/dt = I_f/(4 V_T C26) * (tanh(y3 - y4) - tanh(y4))
LADDER = 2 V_T * y4                                   (Probe, N-8)
```

Linearised with C18 approximately C/2 this is 1/(8u^4 + 32u^3 + 40u^2 + 16u + 1 + k) with u = s 2 V_T C / I_f; it would oscillate at k = 17 at f = I_f/(2 sqrt(2) 2 pi V_T C), 66 Hz per uA [Stinchcombe; Zavalishin]. I_f is limited to 0.65 mA (hard clamp, A.7).

Output amplifier: C25 couples the left top node into the right base of Q21 and C27 the right top node into the left base, so the output pair sees -y4. Each base sees R_in = 100 k || r_pi with r_pi = beta V_T / 0.27 mA = 22.0 k (beta 230), a first-order high-pass at 88 Hz inside the resonance loop. Q21 has tail current 0.54 mA (Q20, R108 2.2 k), collector loads R110, R111 = 22 k to V12, emitter follower Q19:

```
y4h    = HP_88Hz(-y4)
V_col  = max(V12 - 5.94 V * (1 + tanh(y4h)), 3.1 V)          5.94 V = 22 k x 0.27 mA
VCFOUT = HP_3.2Hz(V_col - 0.6 V)                              C14 1 uF into the 50 k resonance pot
```

(The scan prints R110, R111 as 2.2 k; 22 k is the later printing's and the x0xb0x value and the only one that gives the loop gain a resonant filter needs: U-3.) Small-signal check: VCFOUT = +114.9 x LADDER in the passband of the high-passes. Hook H3 (N-13) replaces VCFOUT at every point that reads it.

Resonance feedback: RESONANCE gang A (50 k B) from VCFOUT to ground, wiper RESW = rho' x VCFOUT with rho' = w / (1 + 50k w (1 - w) / 50.5k) (loading by the two 100 k paths). RESW through C15 1 uF, R67 2.2 k, follower Q18 (bias R99 100 k), C23 1 uF, R97 10 k onto R98 2.2 k at the right base of Q12:

```
v_fb = G_RES * 0.180 * HP_13Hz(HP_1.5Hz(RESW))
```

G_RES is the virtual resonance trimmer of Appendix B (it stands for the loop-gain losses that the ideal equations omit). With the orientation above, v_fb is in phase with v_in in the passband and subtracts from it: the feedback is negative, with loop gain k = 20.68 x G_RES x rho'. All linearised poles lie in the left half-plane for G_RES < 0.826 at every I_f up to 0.65 mA. The loop, including the in-loop high-pass states, is solved without a unit delay.

### A.7 Cutoff control (Q9, Q10, Q11)

```
V_w3  = VQ9 + (V12 - VQ9) * (10k + 50k * A(cutoff)) / 60k           CUT OFF FREQ pot: top at V12, bottom through R47 10 k to VQ9
V_w5  = VQ9 + (ENV - VQ9) * (10k + 50k * A(envmod)) / 60k           ENV MOD pot: top at ENV, bottom through R61 10 k to VQ9
V_B10 = (VQ9/R71 + V_w5/R63 + V_W/R72) / (1/R71 + 1/R63 + 1/R72)    R71 2.2 k, R63 220 k, R72 100 k; V_W from A.8
I_1   = max(V_w3 - V_B10 - 0.60 V, 0) / (R73 + TM3)                 R73 100 k, TM3 470 k trimmer
I_f   = min(I_1 * exp((V_B10 - VQ9) / V_T), 0.65 mA)
```

A(x) is the A taper of A.2. So the CUT OFF FREQ Knob sets a current linearly (the A taper makes it close to exponential, span 9.56 : 1), while the envelope and the accent sweep act exponentially: 9.7 mV per volt at the ENV MOD wiper (0.54 octave per volt) and 21.3 mV per volt at the gang-B wiper V_W (1.19 octaves per volt). Because ENV rests at 0 V, below VQ9, turning ENV MOD up lowers the resting cutoff [SM p.8]. Model values at Calibration with TM3 = 105 k: I_f = 3.30, 7.55 and 31.6 uA at `cutoff` 0, 0.5 and 1.

### A.8 Accent switch, accent pot and accent sweep network

- Accent bit on: switch D (300 ohm) connects ENV to the top of the ACCENT pot (VR7 50 k B, bottom grounded) and switch C (300 ohm) shorts the DECAY pot. Accent bit off: the pot top floats.
- ACW is the pot wiper, as a Thevenin source with w7 = w(`accent`): Accent bit on: V_oc = w7 x ENV x 50k / 50.3k, R_s = (50k w7) x (50k (1 - w7) + 300) / 50.3k. Accent bit off: V_oc = 0, R_s = 50k w7.
- VCA branch: ACW through R119 47 k to node A1; C36 0.033 uF from A1 to ground; A1 through R120 22 k and a diode into the VCA control pin (A.10).
- Sweep branch: ACW through diode D24 and R46 47 k to pin 1 of RESONANCE gang B (50 k B); pin 3 of gang B to C13 1 uF to ground; the wiper (fraction w4 = w(`resonance`) from pin 1) through R72 100 k to B10 (A.7).
- D_ser(v, R) denotes the current i >= 0 that solves i = I_S (exp((v - i R) / (n V_T)) - 1) with the diode model of A.1 (i = 0 for v <= 0).
- Equations, with R_a = 50k w4 (pin 1 to wiper), R_b = 50k (1 - w4) (wiper to pin 3), V_W the wiper node and V_C13 the state:

```
i_D    = D_ser(V_ACW - V_W, R46 + R_a)                         D24 current; pin 1 has no other connection
V_ACW  = V_oc - R_s * (i_D + (V_ACW - V_A1) / R119)
w4 < 0.999:  0 = i_D + (V_C13 - V_W)/R_b - (V_W - V_B10)/R72  and  C13 dV_C13/dt = (V_W - V_C13)/R_b
w4 >= 0.999: V_W = V_C13  and  C13 dV_C13/dt = i_D - (V_C13 - V_B10)/R72
```

  V_ACW, V_W, V_B10, i_D and I_ACC (A.10) are solved together at every step.
- C13 has no other discharge path than through the pot, R72 and R71 to VQ9, so it idles at V_B10, close to VQ9. At `resonance` 0 the wiper sits at the R46 end and the sweep is a near-direct copy of the accent voltage; at `resonance` 1 it sits on C13 and the sweep is integrated (charge time constant about 50 ms through 97 k against 102 k, discharge about 100 ms) and accumulates over closely spaced Accents. D24 conducts only when ACW exceeds the node voltage by a diode drop, so low ACCENT settings give no sweep. Model values at `accent` 1, `cutoff` 0.5, `envmod` 0: at `resonance` 0, I_f at the ENV peak is 3.9 octaves above its rest value (3.0 octaves from the sweep alone); at `resonance` 1 the I_f peak is 1.8 octaves above rest, 34 ms after the trigger.

### A.9 Gate conditioning, trigger and envelopes

Switching transistors Q32, Q36, Q38 use the Ebers-Moll transport model with the A.1 saturation currents and forward betas and reverse beta 1: I_F = I_S (exp(V_BE/V_T) - 1), I_R = I_S (exp(V_BC/V_T) - 1), I_C = I_F - I_R (1 + 1/beta_R), I_B = I_F/beta_F + I_R/beta_R (junction polarities mirrored for the PNP Q36, Q38). Q37 is an ideal switch: while CPU Gate is high, node GN is held at 0.1 V; while it is low, Q37 conducts nothing.

Gate conditioning (Q36, node GATE):

```
C72 dV_C72/dt = -V_C72/R142 - I_B36 + (V_B36 - V_GN)/R143        V_C72 = V12 - V_B36; R142, R143 10 k; C72 10 uF
V_E36 = V12 - R147 I_E36                                            R147 22 ohm
GATE  = R145 * (I_C36 - I_GATE_LOAD),  I_GATE_LOAD = I_VEG          R145 10 k; R137/D34 (GATE OUT) unloaded
```

Trigger (Q38, node TRIG): C54 0.047 uF between GN and node M; R148 10 k between M and the Q38 base node B38; R149 10 k from V12 to B38; Q38 emitter to V12 through R150 22 ohm (C55 ignored); collector = TRIG with R151 22 k to ground.

```
C54 d(V_M - V_GN)/dt = (V_B38 - V_M)/R148
0 = (V12 - V_B38)/R149 + I_B38 - (V_B38 - V_M)/R148
I_C38 = TRIG/R151 + i_D37 + i_D36
```

While Q37 is off, V_GN is the node of R143 and C54 alone and is solved algebraically from their currents. Results of the model: GATE rises 5.3 ms after CPU Gate on (I_ctl exceeds 1 % of its peak at 5.1 ms); TRIG reaches 11.6 to 11.8 V for 1.37 ms after each CPU Gate rising edge and never without one; after CPU Gate off, Q36 keeps conducting while C54 recharges through R143, R148 and R149 (1.4 ms), then C72 discharges through R142, so I_ctl falls below 90 % 3.8 to 4.7 ms and below 10 % 9.8 to 10.7 ms after gate off. This click-free note end must come out of the simulated circuit (R-V-12) [MEAS Whittle: 8 ms hold and 8 ms fall, informative].

MEG (node CE): C62 1 uF is charged by TRIG through D37 and R152 100 ohm, i_D37 = D_ser(TRIG - CE, R152). It is discharged through R138 68 k plus the DECAY pot as a rheostat (1 M x A(`decay`); 300 ohm while the Accent bit is on) into the diode string D28, D27 to node Mdl and D26 from Mdl to ground; R117 22 k from VREF to Mdl. With I_dis the discharge current: CE - I_dis (R138 + R_decay) - 2 V_D(I_dis) = V_Mdl and V_D(I_dis + (VREF - V_Mdl)/R117) = V_Mdl, V_D(i) = n V_T ln(1 + i/I_S); C62 dCE/dt = i_D37 - I_dis. The Darlington Q41, Q40 buffers it: ENV = max(CE - 1.17 V, 0). Model values: peak CE 11.2 V, ENV 10.0 V; decay time constant 68 ms to 1.068 s; ENV falls from its peak to 1.0 V in 0.178 s (`decay` 0) and 2.49 s (`decay` 1); as the diode-string current vanishes, CE keeps creeping down (0.77 V 5 s after a Note at `decay` 0), so ENV rests at 0 V. Hook H4 freezes CE.

VEG (node CV42): C42 1 uF is discharged at each trigger by Q32 (collector through R132 100 ohm to CV42, emitter through R130 100 ohm to ground). Q32's base node B32 is driven from TRIG through D36 and R134 22 k and has C41 0.1 uF to ground and no other discharge path, so Q32 stays partly on for more than 100 ms after a trigger. Q32's nodes: V_E32 = R130 x I_E32 and V_C32 = V_CV42 - R132 x I_C32, with its currents from the Ebers-Moll model of A.1 (I_S of A.1 throughout this section). CV42 recharges toward V12 through R123 1.5 M (time constant 1.5 s):

```
C41 dV_B32/dt = D_ser(TRIG - V_B32, R134) - I_B32
C42 dV_CV42/dt = (V12 - V_CV42)/R123 - I_C32 + I_VEG / beta_PNP
I_VEG = max(0, (GATE - V_D(I_VEG) - V_T ln(1 + I_VEG/I_S) - V_CV42) / (R133 + R131))     solved implicitly; R133 2.2 k, R131 220 k
```

The junction drops are 0.48 V (D35) and 0.56 V (Q31) at 48 uA. Model values: C42 is reset to 0.05 V; I_VEG starts at 48 uA, falls below 1 % of that 4.61 s after the trigger, and is zero as soon as GATE has fallen. Q31's saturation while CV42 is below the 1.2 V control pin is ignored. Hook H4 freezes CV42.

### A.10 VCA (BA662A)

```
v3     = (2.2/222.2) * HP_71.6Hz(VCFOUT) + (2.2/102.2) * HP_156Hz(RESW)     C21, C20 0.01 uF with R121 220 k, R122 100 k onto R124 2.2 k
I_ACC  = D_ser(V_A1 - 1.2 V, R120)                                           1.2 V = control pin voltage; R120 22 k
C36 dV_A1/dt = (V_ACW - V_A1)/R119 - I_ACC                                   R119 47 k, C36 0.033 uF
I_ctl  = I_VEG + I_ACC                                                       (Probe)
V_O    = clamp(52.5k * I_ctl * tanh(v3 / (2 V_T)), -4.5 V, +5.7 V)           deviation from the 5.33 V output bias
```

The load is R128 220 k || (R127 47 k + R129 22 k) to the 5.33 V bias. The OTA has no linearising diodes, so its input is a tanh with a 2 V_T scale. The accent current is not gated by GATE: an Accented Note rings on after the gate has closed for as long as the MEG lasts. The second input branch carries the resonance wiper signal at 2.17 times the weight of the first: turning RESONANCE up raises the VCA drive by up to 10 dB, which partly makes up for the filter's passband loss. The BA662's buffer passes V_O at unity gain.

### A.11 Volume, mixer and output

- V_O through C38 1 uF to the VOLUME pot (50 k A, bottom grounded); wiper through C59 1 uF and R155 47 k into the inverting mixer Q34/Q33 with feedback R153 100 k. With A = A(`volume`) (A.2) the gain is g = 100k x A / (47k + 50k x A x (1 - A)) (1.134 at the default 0.8, 2.128 at 1, 0 at 0).
- MIXOUT = clamp(5.4 V - g x HP_3.4Hz(HP_3.2Hz(V_O)), 0.2 V, 11.6 V) [DERIVED; ASSUMED A-25]. MIXOUT is a Probe.
- Output jack: HP_1.6Hz(MIXOUT) (C56 1 uF and R161 1 k into R165 100 k). Plugin sample value = jack voltage / 6.5 V.
- High-pass corners in the whole path [DERIVED]: C17 0.72 Hz, C25/C27 88 Hz (in the loop), C14 3.2 Hz, C15 1.5 Hz and C23 13 Hz (in the loop), C21 71.6 Hz, C20 156 Hz, C38 3.2 Hz, C59 3.4 Hz, C56 1.6 Hz.
- Signal polarity follows the circuit (Q21 and the mixer invert).

### A.12 Numerical guidance (not binding)

Published practice for this filter: integrate the four ladder states with the trapezoidal rule and solve the nonlinear system, including the feedback path, with Newton's method per sample at 4 times the host rate (8 times for the VCO and the shaper), then decimate with a half-band FIR; use a band-limited step (polyBLEP or similar) for the saw reset. The A.5 shaper turns each saw reset into a step of SQR of about 3.3 V within one sample, because the model has no junction capacitances, so band-limiting the saw does not band-limit SQR: at 8x with a polyBLEP saw, SQR aliases reach about -52 dB, and N-4 needs -60 dB. Band-limit the SQR step as well (a polyBLEP or minBLEP residual added to SQR at each saw reset, using the sub-sample reset time and the step height the shaper produces), or run the shaper at 32x or more; use double precision inside the loop; keep filter and envelope states across notes (the loop has slow modes near 8 Hz). Control-rate circuits (A.7 to A.9) may run at the host rate with per-sample interpolation of I_f in the log domain; the A.9 gate and trigger network is stiff (time constants from 0.1 ms to 1.5 s) and needs an implicit method (backward Euler or trapezoidal with Newton) at that rate. See `research/web-analog.md` section 2.8.

### A.13 DC operating point (initial state)

On prepare and re-prepare every Voice state starts at the DC operating point with CPU Gate off, Accent bit off, Slide Line off and CV 2.000 V (DAC code 23): every HP_f state z equals its input (so its output is 0); ladder states y1..y4 = 0; V_C13 = V_B10; CE = 0.75 V (ENV 0 V); V_CV42 = V12 (I_VEG 0); V_C72 = 0, V_C54 = 0, V_B32 = 0 and V_A1 = 0 (V_B32 has no true rest value; after a Note it decays roughly as 1/t, and 0 V is used at prepare); the A.5 shaper states at the values reached after 100 ms of saw at CV 2.000 V (a silent pre-roll at prepare time, outside `processBlock`, or precomputed constants); MIXOUT = 5.4 V. The output is therefore 0 from the first sample.

## Appendix B. Calibration of the nominal unit

### B.1 Virtual trimmers

The virtual trimmers are set as a service technician would set the real ones [SM p.6, p.7]:

| Trimmer | Service procedure | Value in the model |
|---|---|---|
| TM6 (reference) | high C = low C + 1.000 V +/- 3 mV | VREF = 5.3333 V exactly |
| TM5 (VCO width) | 2:1 period between low C and high C | exactly 1 V per octave |
| TM4 (VCO tune) | A key = 110 Hz at TUNING centre | exactly 110.00 Hz at 2.750 V |
| TM3 (VCF) | at Calibration settings, key C: ring period 2 ms +/- 0.5 ms | solved with the B.2 ring-frequency procedure so that R-V-5 gives 2.00 ms; model value about 104 k (expected 95 k to 120 k) |
| TM1 (tempo), TM2 (interrupt clock) | 8 ms Clock period at full TEMPO; 1.8 ms | `tempo` 40..300 as a parameter; Service Tick 1.800 ms |
| G_RES (not a real trimmer) | none | solved with the B.2 decay procedure so that R-V-7 gives 2.45 dB/ms at Calibration settings; model value about 0.77 (expected 0.74 to 0.80; it must stay below 0.82 so the filter never oscillates) |

TM3 and G_RES interact; they are solved together (for example by alternating the two one-dimensional solves until both change by less than 0.1 %). They are solved offline per internal (oversampled) rate and stored as constants; no solve runs inside `prepareToPlay`. R-V-5 and R-V-7 hold at every sample rate of R-V-19; other host rates use the constants of the nearest stored rate (N-1).

### B.2 Measurement procedures

These procedures are used both to solve the trimmers and in the acceptance tests.

- **Fundamental frequency** (R-V-1, AC-R-V-1.1, AC-R-PP-5.1, AC-R-MIDI-1.1, AC-F-5.1): from the SAW Probe, the times at which it rises through 8.225 V at each reset, linearly interpolated between samples, over 1.0 s starting 0.2 s after the Note start; f = (N - 1) / (t_N - t_1). For the output's fundamental use the same SAW-based value; the output and SAW share the VCO.
- **Ring excitation** (R-V-5 to R-V-7): hold a C Note at the stated settings for 1 s; at the next saw reset apply Hook H2, holding VCFIN at 8.225 V (the saw's mean level) from the first host sample after the reset. s(t) = VCFOUT over the record from the Note start to 100 ms after the reset, high-passed by a 4th-order Butterworth at 0.4 x the nominal ring frequency (500 Hz at `cutoff` 0.5, 220 Hz at 0, 2090 Hz at 1, 7500 Hz for the `envmod` 1 case of R-V-6; minimum 60 Hz), applied forward and backward (zero phase).
- **Ring frequency**: the mean interval between rising zero crossings of s from 0.5 ms after the reset over the first 12 periods or 30 ms, whichever ends first; frequency = 1 / interval.
- **Ring decay rate**: the least-squares slope of 20 log10 |s| at successive local extrema of |s|, from the 2nd extremum until the first extremum 40 dB below the first one; reported in dB per ms as a positive number.
- **Stability test** (AC-R-V-7.1, 27 combinations): `resonance` 1, `decay` 0.5, the stated `cutoff`, `envmod`, `accent`; an Accented C Note held 200 ms, Hook H2 applied at 200 ms, holding VCFIN at 8.225 V. Pass: over 1.5 s to 1.7 s after the trigger every |VCFOUT - mean(VCFOUT)| sample is below 1 mV, and the peak-to-peak value of VCFOUT over 1.6 s to 1.7 s does not exceed that over 1.5 s to 1.6 s.
- **Peaks**: "peak" of a Probe is its maximum sample in the 300 ms after the trigger unless stated; "falls to x" is measured from that peak; "first falls below" is the first sample below.
- **Level of a sine** (R-V-8, R-V-16): single-bin DFT over N samples after 0.5 s of settling, with the test frequency f adjusted by less than 0.1 % so that N x f / fs is an integer.

### B.3 Summary of the nominal targets and their status

| Quantity | Target | Status |
|---|---|---|
| Pitch scale | 1 V/oct, A (2.75 V) = 110 Hz, range 32.7 Hz to 523.3 Hz | [SM] |
| Slide time constant | 22.07 ms | [SM DERIVED], [MEAS Whittle: "60 ms" to settle] |
| Saw | 10.85 V to 5.60 V falling | sketch [SM] 12 V / 5.5 V; SPICE and x0xb0x 5.25 to 5.5 V p-p |
| Square | 5.33 V to 8.0..9.0 V; high-time 60 % (1 V) to 37 % (5 V) | [SM] sketch 8 V / 5 V; duty figures from third-party SPICE, disputed (U-5); model agrees within 2 points |
| Filter ring at Calibration settings | 500 Hz | [SM] |
| Filter ring range of the Knob | 220 Hz to 2.09 kHz (model 230 Hz to 2010 Hz) | [DERIVED], pot law assumed; measured units 290 to 2400 Hz (U-6) |
| Filter resonance | damped ring, never self-oscillating; 2.45 dB/ms at Calibration, 3.0 to 5.0 dB/ms at full cutoff (model 4.0) | [MEAS]; 2.45 and 1.8 dB/ms from third-party SPICE (U-4); 1.8 is not reachable without oscillation |
| MEG | ENV peak 10.0 V; 68 ms to 1.07 s time constant; peak to 1.0 V 0.18 s to 2.5 s; Accent 0.18 s; rest 0 V | [SM DERIVED]; printed 200 ms to 2.5 s to 10 % |
| VEG | 48 uA start, below 1 % at 4.6 s | [SM DERIVED, model]; [MEAS Whittle 3 to 4 s] |
| Note start delay, release | 5.3 ms; below 90 % after 3.8 to 4.7 ms, below 10 % after 9.8 to 10.7 ms | [SM DERIVED, model]; [MEAS Whittle 4 ms; 8 ms hold + 8 ms fall] |
| Accent boost | +4.2 dB at half, +12.0 dB at full (model) | third-party SPICE of the schematic 4.1 / 9.0 dB (U-7) |
| Gate length | 3 of 6 Ticks (5 of 8 in Triplet) plus Service Tick offsets | [MEAS Schmidt, antto]; Whittle says 3.5 (U-1) |

## Appendix C. Hardware facts kept for reference (not emulated as such)

- CPU NEC uPD650C-133 (4-bit, 2 KB mask ROM), clocked at about 455 kHz by an IF transformer; a separate RC oscillator interrupts it every 1.8 ms (TM2). Three uPD444C RAMs (3 x 1024 nibbles) hold Memory, powered from the batteries through a diode-OR backup rail [SM p.2, p.4].
- Tempo oscillator: Schmitt-trigger RC with the 1 M TEMPO pot, divided by two; 8 ms Clock period at maximum, which is 312 BPM at 24 pulses per quarter note [SM p.4, p.6]. RUN resets and re-phases the oscillator with a one-shot of about 10 ms.
- DIN SYNC IN: pin 1 run/stop, pin 2 ground (22 ohm), pin 3 Clock, pin 4 tap, pin 5 an unnamed status input; inserting a plug disconnects the internal Clock and run signals, input thresholds about 2.4 V [SM p.4].
- One CPU line (PI1) is both the strobe of the pitch and accent latches (IC9, IC13) and the Slide Line: about 44 us high for a normal Note, held high during a slide [SM p.5 traced; MEAS Schmidt].
- CV OUT is the CV buffer output directly; GATE OUT is GATE through 1 k and a diode: 0 V / +12 V [SM p.1, p.5].
- Key matrix, LED matrix, rotary encoding, power supply: `research/sm-digital.md`.

## Appendix D. Fixtures for tests

Notation as in section 13. All Patterns are Sixteenth with Step Count 16 unless stated. Sources: owner's manual pages given.

| ID | Content | Source |
|---|---|---|
| D-1 | C E G / N T T T T T N T T T T T N T T T | [OM p.9] |
| D-2 | A- C E / N T T T T T N T T T T T N T T T | [OM p.9, p.19] |
| D-3 | C E G A G / N T T T T T N T T T N T N T N T | [OM p.35] |
| D-4 | C C D#a Es G G A G# G / N T N T N T N T N T N T N N N T | [OM p.39] |
| D-5 | C C' C#s D D# D#+ E E+ / N T x 8 | [OM p.39] |
| D-6 | C' C' C C C A#- A# A- A / N N N T R R N N N T N T N T N T | [OM p.39] |
| D-7 | G G-a G-a G- A#- B- / N T N T T T N T T T N T N T N T | [OM p.39] |
| D-8 | Triplet, Step Count 12: C C E E G G A / N T N N T N N T N N T T | [OM p.53] |
| D-9 | Two Patterns for a slide across the boundary. First: E- E- G- A- B- B- A- G- E-s / N T N T N T N T N T N T N N N T. Second: A- A- C D E E D# D C A- / N T N T N T N T N T N N N N N T | [OM p.63] |
| D-10 | Track on Track 1, Group I, with I-A-1 = D-1 and I-A-2 = D-2: Measures A-1; A-2; A-2 Shift 5 (F); A-1 Shift 7 (G), D.C. Measure 4 | [OM p.22] |
| D-11 | Tuning tones with TUNING centred, Shift = key: C 130.81, C# 138.59, D 146.83, D# 155.56, E 164.81, F 174.61, F# 185.00, G 196.00, G# 207.65, A 220.00, A# 233.08, B 246.94, C' 261.63 Hz | [OM p.33] |
| D-12 | CV scale: 1 V = 32.7 Hz (C with Down), 2 V = 65.4 Hz (C key), 3 V = 130.8 Hz (C' key), 4 V = 261.6 Hz (C' with Up), 5 V = 523.2 Hz (with Shift 12) | [OM p.79, p.88] |

More transcribed manual patterns (sample bass lines 1 to 10) are in `research/om-part2.md` section 8.

## Appendix E. Sources

Primary documents: Roland TB-303 Service Notes (first edition 19 Feb 1982, third printing Sep 1986, with correction sheet and 1992 errata); Roland TB-303 Owner's Manual ('81 DEC). Both were read page by page from the scans; extraction reports with page references are `research/sm-analog.md`, `research/sm-digital.md`, `research/om-part1.md`, `research/om-part2.md`.

Published analyses and measurements (URLs and reliability notes in `research/web-analog.md` and `research/web-sequencer.md`):

- Tim Stinchcombe, diode ladder filter analysis and TB-303 filter model (transfer function, 24 dB/oct, coupling-capacitor effects).
- Robin Whittle (Devil Fish): accent circuit description, slide and gate timing, envelope times, bass response, typical maximum resonant frequency.
- Julian Schmidt (Sonic Potions): logic-analyser study of the uPD650C-133 timing (Ticks per Step, gate length, Service Tick latencies, latch strobe).
- antto, mystran, aciddose and others on the KVR Open303 threads: gate ratio from recordings, accent behaviour, square shaper.
- Andy Sloane (a1k0n): cutoff and envelope fits measured on an x0xb0x; the 100 Hz in-loop high-pass.
- Open Music Labs: BA662 reverse engineering. ladyada x0xb0x documentation: VCO levels.
- Robin Schmidt, Open303 (emulation constants; used only for comparison).
- Lemus project documents (2026): schematic transcription cross-check, SPICE results for square duty, resonance decay and accent boost. Self-reported and not independently verified.
- V. Zavalishin, "The Art of VA Filter Design"; W. Pirkle, AN-6; Fontana and Civolani (DAFx-08); Zambon and Fontana (DAFx-11): diode ladder modelling methods (cited second-hand).

## Appendix F. Assumptions and unknowns

### F.1 Assumptions made for this product

| ID | Assumption | Why |
|---|---|---|
| A-1 | Down and Up flags both set play one octave down | Only an anecdotal source; firmware not read |
| A-2 | TUNING range +/- 700 cents, linear in pitch | Service notes say about +/- 700, owner's manual +/- 500, the schematic as read gives +/- 976 (the pot's supply symbol is damaged in the scan) |
| A-3 | Mode and Rotary changes while Running are deferred until Stopped | The manual forbids them and reports improper operation; the firmware's behaviour is undefined |
| A-4 | RUN/STOP works in Pitch and Time Submode and first returns to Normal (R-RUN-3) | The owner's manual tap-write procedure presses RUN/STOP from Pitch Submode (p.35); on the Unit RUN/STOP drives a flip-flop the CPU cannot block |
| A-5 | Changing the Sync Source stops the sequencer | No hardware equivalent other than pulling the plug |
| A-6 | A Tie after a Rest plays as a Rest | Sources disagree on whether the firmware turns the Rest into a Note |
| A-7 | Gate off at Tick 3 (Sixteenth) and Tick 5 (Triplet) | Two measurements (Schmidt 50 to 56 %, antto 50.6 %) against Whittle's 3.5 Ticks (58 %) |
| A-8 | Fixed offsets of 1.0 ms and 2.35 ms after the Service Tick | Middle of Schmidt's measured interrupt-to-edge delays; the phase of the Service Tick is arbitrary on hardware |
| A-9 | Setting Step Count or Triplet clears the time data | Community documentation only |
| A-10 | 16 pitch slots per Pattern, pointer wraps | Sources say 16 usable; behaviour past 16 unknown |
| A-11 | BACK works in Time Submode like in Pitch Submode | The manual describes it for pitch only |
| A-12 | No pitch or time editing while Running; Pattern Keys do not select in Pattern Write while Running | Not described in the manual |
| A-13 | Metronome click pitches (3 V first, 4 V others) and 1-Tick length | The manual gives only "lower first click" and the spacing |
| A-14 | Cross-Block key set selects the lowest Pattern; three or more held keys select min..max; tap quantisation to the nearest Step; taps without sustain record Ties while TAP is held | The manual gives one example or loose wording |
| A-15 | LED flash rates | Not documented |
| A-16 | Number display for zeros and repeated digits | The manual gives three examples and two rules only |
| A-17 | Output scale 6.5 V = 1.0; default `volume` 0.8 | No published absolute level |
| A-18 | Saw levels 10.85 V / 5.60 V | Sketch says 12 V / 5.5 V at a node behind a JFET follower; SPICE and clone measurements agree on about 5.25 V p-p |
| A-19 | Resonance decay targets and the G_RES trimmer | No hardware ring-decay measurement is published; 2.45 dB/ms at Calibration is from a third-party SPICE study; the full-cutoff figure is the model's own (the study's 1.8 dB/ms would need an oscillating loop) |
| A-20 | Accent boost targets | Same origin as A-19; one real-unit comparison within 2 dB; the full-accent window is widened to contain the model value |
| A-21, A-23 | Generic transistor and diode parameters; all Voice diodes silicon | The schematic gives no types per diode; the parts list also contains one germanium type |
| A-22 | Q21 beta 230, giving an 88 Hz in-loop high-pass | Published values 49 to 150 Hz; 92 Hz (Stinchcombe) and about 100 Hz (measured on a clone) are the best supported |
| A-24 | Pot laws: A taper with 15 % at centre, ideal B, no dead zones | Real units show dead zones in the first fifth of travel |
| A-25 | Mixer clip limits and OTA output limits | Derived from rails, no measurement |
| A-26 | New extensions (MIDI notes, Host sync, CV/Gate bus, latching, Memory Reset, demo Pattern) | Needed for a plugin; not on the Unit |
| A-27 | Modifier priority and Pattern Key sets (R-KEY-1, R-KEY-3) | The manual describes each gesture alone; combinations are not described |
| A-28 | Gestures are cancelled by Mode, Submode or Running changes (R-KEY-2) | Avoids destructive releases after a context change; undefined on the Unit |
| A-29 | Pending selection and Shift: the latest gesture wins when both are pending (R-PP-1, R-PP-4) | OM p.48 and p.59 give the single cases only; timing during a Chain follows OM p.59 |
| A-30 | The Track Write candidate uses the displayed Section, and Track modes never change the Pattern-mode selection (R-TW-2) | OM p.25 shows the Section LED following the Measure |
| A-31 | Track Write candidates and new Measures take effect after the single Pattern now sounding, also inside a Chain (R-TW-2, R-TW-4) | Not described |
| A-32 | Pattern Write plays and auditions without Shift; a Pitch Submode Note Key sets the Pattern Play Shift (R-PW-6, R-PW-14) | OM p.79 range table and Pattern Write procedures; the "last key" transposition comes from a ROM emulation (Lemus); whether Pattern Write playback is also transposed on the Unit is not documented |
| A-33 | Sync Host starts only on a transport start and stays Stopped after a forced Stop (R-CLK-2) | OM p.77 "do not start again after stopping halfway" |
| A-34 | Time Submode (entry and TAP check) returns to Normal on the release of the last entry key (R-PW-11) | Keeps the last entry's LED visible as the check on OM p.16 needs |
| A-35 | One Panel sound at a time, retrigger on a new key; Panel sounds win over MIDI notes (R-SEQ-12, R-MIDI-5) | Not described |
| A-36 | Tap writing does not play the Pattern's stored Time Entries while armed (R-TAPW-7) | OM p.37: sound is heard only while pressing TAP |
| A-37 | LED display precedence, Shift display and flash phases (R-LED-0, R-LED-4, R-LED-10) | The manual shows single situations only |
| A-38 | Default `sync` Internal | The Unit without a DIN plug; every flow of the manual uses RUN/STOP |
| A-39 | Ebers-Moll switching transistors, ideal Q37, implicit junction drops in the VEG (A.9) | The schematic gives no transistor data; needed so R-V-12 comes out of the circuit |
| A-40 | Scheduled Latch and gate edges are discarded by an immediate gate-off or a new sound (R-SEQ-14) | Otherwise a gate-on scheduled before a Stop fires after it and the Note hangs; undefined on the Unit, where the CPU cancels its own pending actions |
| A-41 | Touching MIDI notes get a 2.0 ms gate gap (R-MIDI-1) | A gate that falls and rises on one sample gives no Trigger; most DAW clips have touching notes |

### F.2 Known unknowns (cannot be settled without a Unit or its ROM)

| ID | Unknown | Effect if wrong |
|---|---|---|
| U-1 | Exact gate length (3 or 3.5 Ticks) and the Clock duty cycle | Notes 10 ms longer at 120 BPM |
| U-2 | Firmware details: RAM format, behaviour with both octave flags, Tie after Rest, pitch entry past 16, editing while Running, hidden key combinations, key scan rate | Panel edge cases differ from a real Unit |
| U-3 | R110/R111 printed as 2.2 k in the available scan against 22 k elsewhere; C72's role (drawn across Q36's base resistor); the node of test point TP6; duplicate designators C22, D27, R96; TM4 and R102 values partly illegible; the orientation of the ladder capacitors and C25/C27 (A.6 fixes it so that the feedback is negative) | Listed in `research/sm-analog.md` section 12; none changes the model as specified |
| U-4 | How close a real Unit's resonance is to oscillation, and how it varies with cutoff | Squelch intensity at full RESONANCE |
| U-5 | Square duty cycle versus pitch (sources range from 71..45 % to 60..37 %, and their polarity conventions differ) | Square timbre at the extremes of the range |
| U-6 | Real Knob-to-cutoff law and range (pot tapers, dead zones); aged Units are about 5 semitones darker | Knob positions will not match a given Unit |
| U-7 | Accent loudness and early clipping of loud Accents on real Units; an unexplained notch near 260 to 330 Hz on accented low notes | Accent character |
| U-8 | Low-end roll-off: the schematic gives 71.6 Hz, Whittle measured -5 dB at 32 Hz (a 47 Hz pole) | Bass weight |
| U-9 | Absolute output level, noise, temperature and battery effects | Not modelled |
| U-10 | BA662 transconductance law beyond the ideal tanh; JFET spread; saw curvature and reset shape | Fine detail of the waveform |

A measurement session on a real Unit, or reading the ROM dump, would close U-1, U-2, U-4, U-5, U-6, U-7 and U-8; each would change constants in Appendix A or B, not the structure of the model.

## Appendix G. Revision 2 decisions

Revision 2 resolved every ambiguity found by five independent review passes over revision 1. The decisions below change behaviour or targets; everything else in revision 2 only makes revision 1 precise. Each decision is also an assumption in F.1 where it has no source.

| ID | Decision | Where | Reason |
|---|---|---|---|
| G-1 | Default `sync` is Internal (was Host); the Fresh test state no longer needs an exception | 4.5, 13 | Every flow uses RUN/STOP; with Host as default RUN/STOP did nothing in any DAW |
| G-2 | RUN/STOP works in Pitch and Time Submode and returns to Normal first (was ignored) | R-RUN-1, R-RUN-3 | Owner's manual p.35 does exactly this; the Unit cannot block RUN/STOP |
| G-3 | Modifier priority, Pattern Key sets and gesture cancellation are defined | R-KEY-1..3 | Several rules fired on the same press (for example PITCH MODE + F also made Pattern 4 pending) |
| G-4 | As on the original (owner's confirmation): in Pattern Play a pending Pattern or Section change waits for the end of a playing Chain, a Shift takes effect at the next Pattern start, also inside a Chain, and shifts every Pattern after it | R-PP-1..4 | OM p.48, p.59 |
| G-5 | Track Write candidate uses the displayed Section; Track modes never touch the Pattern-mode selection; candidates take effect after the single Pattern now sounding | R-TW-2..4 | Two readings gave different Sections and timings |
| G-6 | Chains written past the Run-on Limit wrap to Measure 1 | R-TW-4 | Out-of-range array index otherwise; OM p.66 |
| G-7 | DEL and INS inside a FUNCTION hold first apply the entered Measure number | R-TW-7, R-TW-8 | The owner's manual procedure keeps FUNCTION held |
| G-8 | As on the original (owner's confirmation): Pattern Write plays without Shift, and the last Note Key pressed in Pitch Submode becomes the Pattern Play Shift until a Pattern is selected (the firmware's "last key" quirk) | R-PW-6, R-PW-14, R-SEQ-13 | OM Pattern Write procedures; Lemus ROM emulation |
| G-9 | Tap writing does not replay stored Time Entries while armed; a sounding tap Note ends at the end of the recording pass | R-TAPW-6, R-TAPW-7 | Two builds would Latch different sequences |
| G-10 | Sync Host is edge-triggered and Ticks are defined per block on half-open ppq intervals; "no transport position" includes the JUCE Standalone's play-head | R-CLK-2, R-CLK-3 | The Standalone would never run; host loops could drop or double Ticks |
| G-11 | Time model in continuous time, Service Tick k at k x 1.8 ms | 7.2, R-SEQ-11 | Sample rounding could accumulate |
| G-12 | LED display precedence, Shift display, flash phases, pending display | 7.10 | Several mode and modifier combinations had no or two rules |
| G-13 | Panel sounds: one at a time, retrigger, win over MIDI | R-SEQ-12, R-MIDI-5 | Undefined overlaps |
| G-14 | Reset and About use in-editor overlays; editor tests run without a display | 5.3, F-9, AC-N-7.1 | Plugins forbid modal loops; the template's tests have no display |
| G-15 | Keyboard focus enabled for VBX-3 in its own CMakeLists; auto-repeat ignored; Space and Tab consumed | 5.2, 15 | The template disables editor key focus, which breaks the key map on macOS |
| G-16 | Test interface: Probes, Hooks H1 to H4, Memory access and a controller with sample-accurate events | N-8, N-13 | About 60 criteria asserted state no Probe exposed |
| G-17 | Threading: audio thread owns Memory; lock-free queues and snapshot; Memory stored beside the APVTS tree | N-14, R-STATE-1 | The template's state helper would drop Memory on a parameters-only load |
| G-18 | Ladder orientation fixed so the resonance feedback is negative | A.6 | Literal revision-1 equations gave positive feedback (latch-up) |
| G-19 | Equations added for the accent sweep network, gate conditioning, trigger, VEG reset, mixer gain and clamps; DC operating point at prepare | A.8 to A.11, A.13 | The implementer would have had to invent them |
| G-20 | Voice targets set to what the normative model produces where the published figures cannot be reached by it: TM3 about 104 k; G_RES 0.74 to 0.80; ring decay at full cutoff 3.0 to 5.0 dB/ms; filter slope figures at the ladder output; ENV rest 0 V and decay 2.5 s; VEG 48 uA and end at 4.2 to 5.0 s; release 3 ms / 7 to 14 ms; accent 9.0 to 14.0 dB at full; square maximum up to 9.0 V; output bound +/- 1.8 | 7.13, B | The build prompt forbids changing component values to hit a target; the revision-1 targets were unreachable or contradictory |
| G-21 | Measurement procedures for ring frequency, decay, stability, fundamental and levels | B.2 | Results depended on the method |
| G-22 | `perf` test registered separately (Release only, serial) | AC-N-2.1 | A wall-clock test inside the unit label fails under ASan |
| G-23 | Parameter smoothing acts on the Knob rotation before the taper; `tempo` is not smoothed | R-PAR-1 | Revision 1's smoothing test contradicted the volume taper, and smoothing `tempo` contradicted AC-R-CLK-1.2 |
| G-24 | AC-R-V-8.1, AC-R-V-13.1, AC-R-PAR-1.1 and AC-R-STATE-2.1 rewritten | 13 | Their revision-1 forms could not pass for any correct implementation |
| G-25 | A TAP press ends a metronome click in progress and gets its own Trigger | R-TAPW-2 | The click's gate-off would otherwise cut the tap Note |
| G-26 | Host Tick detection carries the position across blocks with a 1e-6 quarter-note tolerance | R-CLK-2 | Floating-point rounding at block boundaries dropped or doubled Ticks |
| G-27 | State format: template format plus one `VBX3Memory` child; newer state versions are rejected | R-STATE-1, R-STATE-2 | The template helper cannot carry Memory and would duplicate it |
| G-28 | Square-wave anti-aliasing must band-limit the shaper's step, not only the saw | A.12 | The shaper output aliases at -52 dB with 8x oversampling and a band-limited saw |
| G-29 | Scheduled Latch and gate edges are discarded by an immediate gate-off or a new sound; the Slide Line switches with the Latch | R-SEQ-11, R-SEQ-14 | Without it a Stop or CLEAR just after a Tick leaves a hanging Note, and the ACs already expected the Slide Line on the Latch sample |
| G-30 | Touching MIDI notes retrigger with a 2.0 ms gate gap; overlapping notes slide | R-MIDI-1, R-MIDI-2 | A same-sample gate off/on gives no Trigger, so DAW clips would play legato without slide |
| G-31 | Host bypass keeps the sequencer and Voice running and silences the outputs | R-OUT-4 | Keeps the pattern in phase with the host and avoids a frozen Note on un-bypass |
| G-32 | Host sync: Step 1 starts on the first Tick of a run, never re-aligned to the host's bar; small position drift from tempo ramps is not a jump | R-SEQ-1, R-CLK-2 | Matches DIN-sync behaviour of the original; avoids lost or doubled Ticks under tempo automation |
| G-33 | A state with an invalid Memory part is rejected as a whole | R-STATE-2 | Partial loads or clamping would need guesses and could index out of range on the audio thread |
| G-34 | Ring measurement holds VCFIN at the saw's mean level; VEG end, accent boost and ENV peak targets moved to the model values; cutoff slope and high-cutoff ring tied to I_f | R-V-6, R-V-8, R-V-10, R-V-11, R-V-14, B.2 | Freezing VCFIN at a sample left a DC offset that shifted the ring by 9 %; re-simulation of A.9 gave 4.61 s and 12.0 dB |

The model values in 7.13 and Appendices A and B were computed during the review from the Appendix A equations (linearised filter analysis and stiff ODE simulation of the A.8 and A.9 networks). They are expected values, not inputs; tolerances are wide enough for differences between a careful implementation and that analysis.

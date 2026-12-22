# VBX-3 implementation report

Final report of the VBX-3 build (KICKOFF "Final report"). Specification: [`docs/vbx3/SPEC.md`](docs/vbx3/SPEC.md);
plan and AC-to-test table: [`PLAN.md`](PLAN.md); decisions: [`DECISIONS.md`](DECISIONS.md); Voice measurements:
[`docs/vbx3/voice-measurements.md`](docs/vbx3/voice-measurements.md).

The work is on branch `claude/project-thread-hgqux4` (not `vbx3` as KICKOFF says) and targets `develop`, per
DECISIONS D-1. It is merged into `develop` through a pull request; `main` is updated only when the owner says so.

## 1. What was built

`plugins/VBX3/`, created with `scripts/new-plugin.sh VBX3 Vbx3 instrument`: an instrument plugin (VST3, LV2,
Standalone on Linux; AU on macOS by the template) with

- **Voice** (`source/dsp/`): the normative circuit model of Appendix A, component by component: DAC, slide
  RC and pitch CV, VCO core with saw reset, square shaper Q8, diode ladder Q12..Q22 with its full resonance
  loop and the coupling high-passes, cutoff control Q9..Q11, accent switch and sweep network, gate
  conditioning, trigger, MEG and VEG (Ebers-Moll switches), BA662A VCA, volume, mixer and output stage, with
  the A.13 DC operating point at prepare. Audio-rate parts run at host x round(192 kHz / host) with
  polyBLEP-band-limited saw reset and shaper step, band-limiting behind the filter's input pair (D-ALIAS-2),
  a Kaiser FIR decimator and Newton/trapezoidal solvers (D-V-1). The B.1 virtual trimmers TM3 and G_RES are offline-solved constants per internal rate (D-V-2).
  R-PAR-1 smoothing, waveform crossfade, non-finite guard (D-Q-5).
- **Sequencer** (`source/seq/`): the emulated CPU of section 7: Clock (Internal tempo and Host sync, R-CLK-1..4),
  Service Tick edge scheduling, Memory of 64 Patterns and 7 Tracks, Pattern Write (pitch, time, step method),
  tap writing, Pattern Play with Chains, Sections and Shifts, Track Write and Track Play with D.C./Segno, the
  21 LEDs with their display precedence, MIDI notes (extension 7.11), Memory Reset and the demo content of
  section 15.
- **Engine and processor** (`source/engine/`, `source/state/`, `PluginProcessor`): per-sample driver of sequencer
  and Voice, R-GEN-2 event ordering, lock-free Panel event queue, image mailbox and snapshot (N-14), state
  format with the `VBX3Memory` child (R-STATE-1/2), the 12 parameters of 4.5 with their value texts, main bus
  plus optional CV/Gate bus, bypass (R-OUT-4), sub-blocks for host blocks above 8192 samples (N-1).
- **Panel editor** (`source/editor/`): the 1200 x 584 face of 5.1 and 11, scalable 50..200 %, pointer,
  latch and computer-key holds (5.2), accessibility names and actions, context menu with Reset Memory and
  About overlays (5.3), 40 Hz refresh that repaints only changed regions (N-7).
- **Tests** (`plugins/VBX3/tests/`): every one of the 196 acceptance criteria of section 13 has a passing
  automated test carrying its ID (table in PLAN.md section 4). Test interface of N-8 and N-13: Probes, Hooks
  H1..H4, the UI-independent `TestController`, editor tests without a display, measurement helpers of B.2
  (tested against known signals), and a scripted host play-head added to the harness `OfflineRenderer`.
- **Listening reference**: [`docs/vbx3/demo.wav`](docs/vbx3/demo.wav), see section 4.

## 2. How to build, test and run

Linux (Ubuntu 24.04; `scripts/install-deps.sh` once, or `scripts/docker-build.sh` for the Docker path):

```bash
cmake --workflow --preset linux-release                  # configure, build, unit tests, pluginval
ctest --preset linux-release -L unit                     # unit tests
ctest --preset linux-release -L unit -R '^VBX3Tests: '   # VBX3 unit tests only
ctest --preset linux-release -L pluginval                # pluginval, strictness 10 (VST3, LV2)
ctest --preset linux-release -C Release -L perf          # AC-N-2.1 speed test (Release only)
cmake --preset linux-asan && cmake --build --preset linux-asan && ctest --preset linux-asan -L unit
build/linux-release/plugins/VBX3/VBX3Tests "[.demo]"     # re-render docs/vbx3/demo.wav
VBX3_VOICE_REPORT=1 build/linux-release/plugins/VBX3/VBX3Tests "[voice]"   # print the Voice measurements
build/linux-release/plugins/VBX3/VBX3Tests "[.calibrate]"                  # re-solve TM3 and G_RES
```

Run: Standalone `build/linux-release/plugins/VBX3/VBX3_artefacts/Release/Standalone/VBX3`; plugins
`.../Release/VST3/VBX3.vst3` and `.../Release/LV2/VBX3.lv2` (macOS also `.../AU/`, Standalone `VBX3.app`;
Windows `...\Standalone\VBX3.exe`). The README's VBX-3 section lists the parameters and the computer-key map.

## 3. Test results

All results on this machine (Linux x86_64, 4 cores, GCC, Ninja), branch head of this report.

### 3.1 Full workflow from a clean checkout

`git clone` of the repository into an empty directory, `cmake --workflow --preset linux-release` (JUCE taken
from the existing dependency cache via `TEMPLATE_DEPS_CACHE_DIR`; Catch2 and pluginval fetched as the template
does): configure, build and test all passed, **318 of 318 tests (100 %)**, test time 109 s.

| CTest label | Tests | Passed | Contents |
|---|---|---|---|
| `unit` | 311 | 311 (100 %) | `VBX3Tests` 278, `ExampleSynthTests` 11, `ExampleGainTests` 12, `TemplateSharedTests` 10 |
| `pluginval` | 7 | 7 (100 %) | pluginval strictness 10: VBX-3 VST3 (13.5 s), VBX-3 LV2 (13.1 s), ExampleSynth VST3 and LV2, ExampleGain VST3 and LV2; `VBX3: AC-N-5.1 ...` (fixture entry, D-M-9) |
| `perf` | 1 | 1 (100 %) | `VBX3Tests: AC-N-2.1 perf`, run with `ctest --preset linux-release -C Release -L perf` (not part of the workflow, by design: D-11) |

pluginval per format: **VST3 passed, LV2 passed** (strictness 10, under `xvfb-run`). AU (`scripts/validate-au-macos.sh`)
and the macOS/Windows presets could not be run: no macOS or Windows machine in this environment.

### 3.2 Sanitizers

`cmake --preset linux-asan && cmake --build --preset linux-asan && ctest --preset linux-asan -L unit`
(AddressSanitizer + UBSan, Debug at the default `-O0`, `detect_leaks=1`, `halt_on_error=1`): **311 of 311 unit
tests passed (100 %), no sanitizer finding** (`VBX3Tests` 278, `ExampleSynthTests` 11, `ExampleGainTests` 12,
`TemplateSharedTests` 10; 274 s wall-clock with 4 parallel jobs, longest test 48 s). Nothing needed fixing, and the
`-O1` latitude of spec section 14 was not needed. The hidden demo render also runs clean under the sanitizers and
writes a file byte-identical to the Release one.

The `perf` test is not registered in the sanitizer build (`ctest --preset linux-asan -N -C Release` lists no
`perf` entry), as N-12 and AC-N-2.1 require; registration is `add_test(... CONFIGURATIONS Release)` inside
`if(TEMPLATE_BUILD_TESTS AND NOT TEMPLATE_ENABLE_SANITIZERS)` as AC-N-2.1 prescribes, so a Debug build runs it
only when asked for `-C Release`.

### 3.3 Speed (N-2), Release, 48 kHz, 64-sample blocks

| Render | Limit | Measured (3 runs) |
|---|---|---|
| AC-N-2.1 plugin: 10 s of the demo Pattern Running in Pattern Play | 2.0 s | 0.81 to 0.83 s |
| AC-N-2.1 plugin: 200 ms MIDI C Note, then 10 s Stopped | 2.0 s | 0.64 to 0.65 s |
| Voice alone (`AC-N-2.1 (voice)`), synthesised demo Pattern, 10 s | 2.0 s | 0.83 s |
| Voice alone, 200 ms C Note + 10 s Stopped | 2.0 s | 0.64 s |

These are the times of the first build. The band-limiting added later (D-ALIAS-2) costs about 4 %; current
times are in `docs/vbx3/voice-measurements.md`.

`ctest -C Release -L perf`: 1/1 passed in 2.8 s (both test cases of `[.perf]`). The Stopped render is not
slower than the sounding one, so denormals do not raise CPU use (N-10). Measured on this 4-core machine, not on
the GitHub-hosted runner that N-2 names.

### 3.4 Standalone

`xvfb-run -a timeout 10 build/linux-release/plugins/VBX3/VBX3_artefacts/Release/Standalone/VBX3; echo $?`
prints **124**: the Standalone was still running when the timeout ended it (only the expected ALSA message that
no sound or MIDI device exists). The editor test `VBX3 Panel: with a Fresh instance (sync Internal), RUN/STOP
on the real editor plays the demo content` shows that RUN/STOP on the Panel plays the demo content.

## 4. Demo render

`docs/vbx3/demo.wav` is written by the hidden test `VBX3: render the demo content to docs/vbx3/demo.wav`
(`plugins/VBX3/tests/DemoRenderTests.cpp`, tag `[.demo]`, run with `VBX3Tests "[.demo]"`): a fresh instance
(all defaults, sync Internal, tempo 120, CV/Gate bus disabled), RUN/STOP pressed on sample 0, the demo Pattern
I-A-1 Running in Pattern Play for 8 bars: 16 s plus the 10 ms start delay = 768480 samples, 48 kHz,
16-bit stereo, written with `juce::WavAudioFormat` and read back by the test. The samples are the main output
in the R-OUT-1 scale (1.0 = 6.5 V at the jack) without any further gain: peak 0.197 (-14.1 dBFS), RMS 0.0188,
every bar sounding, both channels identical, no sample beyond +-1. Re-rendering gives a byte-identical file.

## 5. Calibration targets (Appendix B) and Voice criteria

Measured with the Release build; re-run for this report with
`VBX3_VOICE_REPORT=1 build/linux-release/plugins/VBX3/VBX3Tests "[voice]"` (68 test cases, 1110 assertions, all
passed; values identical to `docs/vbx3/voice-measurements.md`, which has the full per-rate table). No criterion
was set to a measured value; all pass as written.

### 5.1 B.1 virtual trimmers

| Trimmer | Target | Value in the model |
|---|---|---|
| TM6 | VREF = 5.3333 V | 16/3 V exactly |
| TM5 | 1 V per octave | exact; 32.703 / 65.406 / 523.25 Hz at 1 / 2 / 5 V |
| TM4 | 110.00 Hz at 2.750 V | 109.999 Hz (48 kHz), 110.000 Hz (44.1, 96 kHz) |
| TM3 | ring 2.00 ms at Calibration settings; about 104 k (95 k to 120 k) | 103888.4 ohm (176.4 kHz internal), 103892.5 ohm (192 kHz) |
| G_RES | 2.45 dB/ms at Calibration; about 0.77 (0.74 to 0.80, below 0.82) | 0.77164 (176.4 kHz), 0.77171 (192 kHz) |
| TM1, TM2 | `tempo` 40..300; Service Tick 1.800 ms | as specified (sequencer) |

### 5.2 B.3 nominal targets (48 kHz)

| Quantity | Target | Measured |
|---|---|---|
| Pitch scale | 1 V/oct, A (2.75 V) = 110 Hz, 32.7 to 523.3 Hz | 32.703, 65.406, 109.999, 261.627, 523.254 Hz |
| Slide time constant | 22.07 ms | 22.066 ms |
| Saw | 10.85 V to 5.60 V | 10.847 V to 5.603 V |
| Square | 5.33 V to 8.0..9.0 V; high time 60 % (1 V) to 37 % (5 V) | 5.333 V to 8.46..8.82 V; 60.0 / 52.7 / 48.3 / 43.6 / 37.7 % |
| Filter ring at Calibration settings | 500 Hz | 500.005 Hz (period 1.99998 ms) |
| Ring range of the Knob | 220 Hz to 2.09 kHz (model 230 to 2010 Hz) | 232.0 Hz to 2026.5 Hz |
| Resonance decay | 2.45 dB/ms; 3.0 to 5.0 at full cutoff | 2.450; 3.858 at cutoff 1; 2.340 at cutoff 0 |
| MEG | peak 10.0 V; peak to 1.0 V 0.18 s to 2.5 s; Accent 0.18 s; rest 0 V | 9.995 V; 0.178 s / 2.507 s; 0.179 s; 0 V |
| VEG | 48 uA, below 1 % at 4.6 s | 48.04 uA, 4.607 s |
| Note start, release | 5.3 ms; below 90 % 3.8..4.7 ms, below 10 % 9.8..10.7 ms | 5.79 ms (output 1 %); 3.92 ms; 10.02 ms |
| Accent boost | +4.2 dB at half, +12.0 dB at full (model) | +4.91 dB, +12.82 dB |
| Gate length | 3 of 6 Ticks (5 of 8 Triplet) plus Service Tick offsets | as specified (AC-R-SEQ-6.1, 11.1) |

### 5.3 R-V acceptance criteria (44.1 / 48 / 96 kHz)

| AC | Quantity | Target | 44.1 kHz | 48 kHz | 96 kHz |
|---|---|---|---|---|---|
| AC-R-V-1.1 | f at CV 1 / 2 / 2.75 / 4 / 5 V | 32.70 / 65.41 / 110.00 / 261.63 / 523.25 Hz +- 2 ct | 32.7027 / 65.4064 / 110.000 / 261.623 / 523.258 | 32.7033 / 65.4061 / 109.999 / 261.627 / 523.254 | 32.7031 / 65.4063 / 110.000 / 261.626 / 523.252 |
| | tuning +1 / -1 at 2.75 V | 164.81 / 73.42 Hz +- 5 ct | 164.815 / 73.417 | 164.814 / 73.416 | 164.814 / 73.416 |
| | pitch change in cutoff sweep | <= 1 ct | 0.082 ct | 0.062 ct | 0.010 ct |
| AC-R-V-2.1 | CV 22.0 ms / 66 ms into 2 -> 3 V slide | 2.631 +- 0.015 / 2.950 +- 0.01 V | 2.63094 / 2.94978 | 2.63102 / 2.94976 | 2.63102 / 2.94976 |
| | 63.2 % time; CV error after a non-slide Latch | 22.07 ms +- 0.5; < 1 mV | 22.066; 0 | 22.066; 0 | 22.066; 0 |
| AC-R-V-3.1 | SAW max / min | 10.85 / 5.60 V +- 0.3 | 10.846 / 5.603 | 10.847 / 5.603 | 10.847 / 5.603 |
| | linearity; reset rise; internal reset | < 1 %; <= 3 samples; < 20 us | 9.1e-6 %; 2; 17.0 us | 8.8e-6 %; 2; 15.6 us | 8.8e-6 %; 2; 15.6 us |
| AC-R-V-4.1 | SQR high fraction at 1..5 V | 60/52/48/43/37 % +- 5 | 60.1/52.7/48.2/43.6/37.7 | 60.0/52.7/48.3/43.6/37.7 | 60.0/52.7/48.3/43.6/37.7 |
| | SQR min / max; droop at 1 V | 5.33 +- 0.05 / 8.0..9.0 V; >= 0.3 V | 5.333 / 8.46..8.82; 0.456 | 5.333 / 8.46..8.82; 0.457 | 5.333 / 8.46..8.82; 0.457 |
| AC-R-V-5.1 | ring period | 2.00 ms +- 3 % | 2.0000 | 1.99998 | 1.99998 |
| AC-R-V-6.1 | ring at cutoff 0 / 1 | 220 / 2090 Hz +- 10 % | 232.0 / 2026.3 | 232.0 / 2026.5 | 232.0 / 2026.5 |
| AC-R-V-6.2 | ring / I_f at envmod 1 | 63 Hz/uA +- 5 % | 62.70 | 62.77 | 62.76 |
| AC-R-V-7.1 | decay at Calibration / cutoff 1 / cutoff 0 | 2.45 +- 0.5 / 3.0..5.0 / 1.6..2.6 dB/ms | 2.450 / 3.860 / 2.339 | 2.450 / 3.858 / 2.340 | 2.449 / 3.859 / 2.340 |
| | 27 stability combinations; overshoot at resonance 0 | pass; < 1 dB | pass; 0 dB | pass; 0 dB | pass; 0 dB |
| AC-R-V-8.1 | f3 / I_f | 6.81 Hz/uA +- 3 % | 6.811 | 6.812 (f3 51.79 Hz) | 6.812 |
| | 64 -> 128 f3; 16 -> 32 f3 | 23.3 +- 1.0; 17.5 +- 1.0 dB | 23.64; 17.51 | 23.58; 17.51 | 23.43; 17.50 |
| AC-R-V-9.1 | I_f span envmod 0 / 1; resting drop | 0.89 / 5.3 oct +- 10 %; 1.48 oct +- 15 % | 0.897 / 5.381; 1.484 | 0.897 / 5.381; 1.484 | 0.897 / 5.380; 1.484 |
| AC-R-V-10.1 | ENV > 9.5 V after trigger; peak | <= 1.2 ms; 9.6..10.2 V | 0.431 ms; 9.995 | 0.417 ms; 9.995 | 0.417 ms; 9.995 |
| | peak to 1.0 V decay 0 / 1 / Accent; ENV after 6 s | 0.18 / 2.5 / 0.18 s +- 15 %; 0 V | 0.178 / 2.507 / 0.179; 0 | 0.178 / 2.507 / 0.179; 0 | 0.178 / 2.507 / 0.179; 0 |
| AC-R-V-11.1 | I_ctl peak; below 1 % | 48 uA +- 15 %; 4.2..5.0 s | 48.04; 4.607 | 48.04; 4.607 | 48.04; 4.607 |
| AC-R-V-12.1 | output > 1 % after gate on | 3..7 ms | 6.12 | 5.79 | 5.46 |
| | I_ctl < 90 % / < 10 % after gate off | >= 3.0 / 7..14 ms | 3.92 / 10.02 | 3.92 / 10.02 | 3.92 / 10.02 |
| AC-R-V-13.1 | largest ENV / I_ctl rise per sample in the slide | <= 1 mV / <= 1 % | -0.43 mV / -0.0012 % | -0.40 mV / -0.0011 % (plugin same) | -0.20 mV / -0.0005 % |
| AC-R-V-14.1 | accent boost at accent 0 / 0.5 / 1 | < 0.5 / 4.1 +- 1.5 / 9..14 dB | -0.18 / 4.91 / 12.83 | -0.18 / 4.91 / 12.82 | -0.18 / 4.91 / 12.81 |
| AC-R-V-15.1 | I_f peak to ENV peak at resonance 0 | <= 5 ms | 0.05 ms | 0.06 ms | 0.07 ms |
| | I_f peak after trigger at resonance 1 | 25..80 ms | 33.56 | 33.56 | 33.57 |
| | third accented peak above first (130 BPM); spread at accent 0 | >= 0.3 oct; <= 0.02 oct | 0.429; 0.0076 | 0.430; 0.0076 (plugin same) | 0.429; 0.0076 |
| AC-R-V-16.1 | v3 corners filter / resonance branch | 71.6 / 156 Hz +- 3 % | 71.51 / 155.07 | 71.51 / 155.08 | 71.51 / 155.07 |
| | resonance / filter branch at 2 kHz | 2.17 +- 10 % | 2.179 | 2.178 | 2.172 |
| AC-R-V-17.1 | MIXOUT minimum; output peak; demo at volume 0 | 0.2 V +- 0.05; <= 1.8; <= 1e-6 | | 0.200 V; 0.798; 0 (plugin 0) | |
| AC-R-V-18.1 | two demo renders; odd blocks vs 8192; host blocks > 8192 | bit-identical; <= 1e-6 | | identical; 0; 0 | |
| AC-R-V-19.1 | every R-V check at 44.1 and 96 kHz | as each criterion | columns 44.1 and 96 kHz of this table | | |
| AC-R-V-20.1 | output 100 ms after re-prepare | <= 1e-6 | | | 0 |

Other measured criteria: AC-R-PAR-1.1 smoothed volume 5 ms after 0.2 -> 1 is 0.7069 (target 0.7057 +- 0.005),
step ratio 0.998 (<= 3); AC-R-PAR-1.3 crossfade error below 0.001 mV; AC-N-1.1 192 kHz random blocks 0
difference; AC-N-4.1 worst non-harmonic component -92.0 dB (limit -60 dB; f0 523.252 Hz); AC-N-10.1 finite,
peak 0.250 (limit 2.0).

## 6. Decisions (DECISIONS.md)

All 61 entries, summarised; the full text (what, why, spec section) is in `DECISIONS.md`.

| ID | Summary |
|---|---|
| D-1 | Branch `claude/project-thread-hgqux4` instead of `vbx3`; pull requests target `develop` |
| D-2 | Generic editor until the Panel slice; editor scale held by the processor (superseded by D-P-1) |
| D-3 | Rejected states: unparseable, foreign root, version above 1, invalid `VBX3Memory`; without `VBX3Memory` parameters only |
| D-4 | Own state writer (template layout plus `VBX3Memory`), template helper unchanged |
| D-5 | `VBX3Memory` encoding: base64 per Pattern and Track, Panel state, editor scale; strict decoding |
| D-6 | Image mailbox keeps only the newest image; access images never downgrade a load or reset |
| D-7 | Events older than a pending image apply before it at sample 0; newer ones at their offsets |
| D-8 | Event queue: 256 slots plus room for releases; releases of queued presses are never dropped |
| D-9 | Per-sample engine; host blocks above 8192 as sub-blocks with continuous host position (corrected by QA) |
| D-10 | Queued events and images are applied in `prepareToPlay` / `releaseResources` |
| D-11 | Perf test only in Release, label `perf`, never with sanitizers |
| D-12 | Parameter text parsing: shown text or bare number, choices by name or index; unparseable text changes nothing |
| D-13 | Tail length 5.0 s |
| D-14 | Bus names `Main` and `CV/Gate`; other layouts rejected |
| D-15 | Instrumentation: hooks reset per sample, Probe time since prepare, one atomic load per block when unused |
| D-16 | Panel input reset from other threads by an atomic flag, not `callAsync` (pluginval LV2 crash) |
| D-17 | Test Memory access replaces the Panel state only if the edit changed it; R-TR-8 for every image kind |
| D-18 | Sample-accurate note start test deferred to the MIDI slice (done in D-M-6) |
| D-19 | Voice/sequencer boundary: one `ControlFrame` per sample; DAC voltage (code + 1) / 12 |
| D-V-1 | Voice numerics: host-rate A.7..A.9 networks, oversampled VCO/shaper/ladder/VCA, polyBLEP, Kaiser decimator |
| D-V-2 | TM3 and G_RES stored per internal rate (176.4 and 192 kHz), solved by the hidden `[.calibrate]` test |
| D-V-3 | GATE leakage of about 0.4 nV reported by the Probe, the CV/Gate bus reads 0 below 1 uV |
| D-V-4 | N-4 harmonics relative to the measured f0 (523.252 Hz) |
| D-V-5 | Voice ACs drive the Voice directly with synthesised ControlFrames; plugin-level variants through the sequencer |
| D-S-1 | Tick cause time: exact time (Internal), effect sample (Host) |
| D-S-2 | Shared sequencer test helpers in `SeqTestSupport.h` |
| D-S-3 | Placeholder-Voice assertions (retired; AC-R-PP-5.1 checks the real Voice) |
| D-S-4 | R-TR-8 on every change of the effective trackgroup/Track |
| D-S-5 | Track Write shift gesture on the effective candidate changes only the Shift |
| D-S-6 | Cancel-release of the R-PW-11 key discards the pending return |
| D-S-7 | One Tick when drift correction and grid both hit sample 0 |
| D-S-8 | Panel sound start turns CPU Gate off on the press sample |
| D-S-9 | Pattern Clear ends the Chain and resets Shift |
| D-S-10 | Now-playing Probes while Stopped report none; Step 0 before the first Tick |
| D-S-11 | TAP cancel-release during tap writing acts like a normal TAP release (corrected by QA) |
| D-S-12 | Track Play TAP ignored while another trackgroup is shown |
| D-I-1 | AC-R-PP-5.1 fundamental over the available 0.3 s window (B.2 method) |
| D-M-1 | The 2.0 ms MIDI gate gap counts from the last output CPU Gate off |
| D-M-2 | Legato during the 2.0 ms wait Latches at once; note-off discards the pending gate |
| D-M-3 | MIDI note-ons ignored while Running; Panel sounds release MIDI notes |
| D-M-4 | Defensive retrigger if a first MIDI note finds CPU Gate on |
| D-M-5 | MIDI parsing: complete 3-byte note and CC 120/123 messages only |
| D-M-6 | Sample-accurate note start test asserts Latch and CPU Gate edges, not the first non-zero output sample |
| D-M-7 | AC-R-MIDI-1.1 fundamental over the available window |
| D-M-8 | Extra checks in AC-R-OUT-4.1, AC-N-3.1 and AC-R-V-20.1 |
| D-M-9 | ID-named CTest entry for AC-N-5.1 as a fixture over the pluginval tests |
| D-P-1 | Panel editor replaces the generic editor; injectable focus handling |
| D-P-2 | One affine transform for the scale; drag distances in base pixels |
| D-P-3 | Wheel notches and mouse buttons |
| D-P-4 | Rotary pointer operation and MODE layout |
| D-P-5 | Computer-key tracking by transitions; modifiers and overlays make a key inactive |
| D-P-6 | Accessibility press action releases after the block that applied the press |
| D-P-7 | 25 ms refresh with a diff of LEDs, holds and parameter values |
| D-P-8 | Permanent hidden overlays; context menu tested through `createContextMenu` / `menuItemChosen` |
| D-P-9 | Sizes and drawing the spec does not give (K9..K200, TAP, symbols) |
| D-P-10 | Flow test inputs: 20 ms between presses; Track fixtures through Memory access or presses |
| D-Q-1 | An open editor follows a loaded editor scale |
| D-Q-2 | Computer keys across a focus change are resynchronised |
| D-Q-3 | B.2 sine level over a whole number of cycles |
| D-Q-4 | Peak window of the 130 BPM part of AC-R-V-15.1 ends at the next trigger (spec conflict) |
| D-Q-5 | Non-finite guard in the Voice restarts from the A.13 DC operating point |
| D-H-1 | Demo render: fresh instance, CV/Gate bus disabled, 16.01 s, R-OUT-1 scale without extra gain |

## 7. Known gaps

- **Listening tests and hand checks in a host were not possible in this environment** (no audio device, no
  display, no DAW). `docs/vbx3/demo.wav` is provided as the listening reference. The Standalone was checked only
  automatically (section 3.4); the editor only through the editor tests without a display.
- Only Linux was built and tested. AU (`scripts/validate-au-macos.sh`), the macOS universal build and Windows
  could not be built or validated here. CLAP is untested (as N-6 allows).
- N-2 was measured on this 4-core machine, not on the GitHub-hosted runner inside the template's Docker image.
- The accessibility handlers are verified to exist and act (tests); JUCE 8 has no Linux accessibility backend,
  so they were not checked with a screen reader.
- **Appendix F unknowns that affected implementation choices** (the model follows the spec's assumption in each
  case; a measurement session on a real unit could change constants, not structure):
  - U-1 (gate length 3 or 3.5 Ticks): implemented A-7, gate off at Tick 3 (Sixteenth) and Tick 5 (Triplet), with
    the A-8 Service Tick offsets 1.0 / 2.35 ms. If 3.5 Ticks is right, Notes are 10 ms short at 120 BPM.
  - U-2 (firmware details): A-1, A-6, A-9, A-10, A-12, A-14, A-27 to A-37 implemented as written; situations the
    spec leaves open were settled in D-S-4 to D-S-12, D-M-1 to D-M-5 and D-17. Panel edge cases may differ
    from a real unit.
  - U-4 (closeness to oscillation): G_RES solved to 0.7716 for 2.45 dB/ms at Calibration settings (A-19); the
    filter never self-oscillates (27 stability combinations pass); squelch intensity at full resonance is
    unverified against hardware.
  - U-5 (square duty cycle): the shaper model gives 60.0 % at 1 V to 37.7 % at 5 V (the spec's 60..37 % range).
  - U-6 (Knob-to-cutoff law): A-24 pot laws without dead zones; ring range 232 Hz to 2026 Hz.
  - U-7 (accent loudness): the model gives +12.8 dB at full accent (A-20 window 9..14 dB); early clipping of loud
    Accents and the 260..330 Hz notch of real units are not modelled.
  - U-8 (low-end roll-off): the schematic's 71.6 Hz pole is modelled (measured 71.51 Hz), not the 47 Hz pole
    measured on one unit.
  - U-9 (absolute level, noise, temperature): A-17 output scale 6.5 V = 1.0; no noise or drift is modelled.
    The demo Pattern peaks at -14 dBFS at the default `volume` 0.8.
  - U-10 (BA662 law, JFET spread, saw curvature): ideal tanh VCA and ideal devices as Appendix A gives them.
  - U-3 (schematic reading doubts): no effect; the model uses the values Appendix A states.

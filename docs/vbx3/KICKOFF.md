Build the VBX-3 plugin specified in `docs/vbx3/SPEC.md`. VBX-3 is a component-level modelled virtual bass line synthesizer with a built-in step sequencer, delivered as an audio plugin (VST3, AU, LV2, Standalone). Work fully autonomously from start to finish. Do not ask questions or wait for confirmation at any point.

## Where you are working

- This repository was created from the template `wiz4rd-de/AudioPluginsTemplate` (JUCE 8, CMake, C++20, Catch2, pluginval).
- The spec is `docs/vbx3/SPEC.md`. Six research reports are in `docs/vbx3/research/`. If these files were handed to you in another place (repository root, an attachment, an upload folder), move them to those paths first and commit them unchanged. If the research reports were not handed to you, continue from the spec alone and note it in `DECISIONS.md`.
- Before writing code, read in full: `docs/vbx3/SPEC.md`, `README.md`, `docs/ADDING_A_PLUGIN.md`, `docs/FIXED_DECISIONS.md`, `docs/REALTIME_RULES.md`, `cmake/AddTemplatePlugin.cmake`, `plugins/ExampleSynth/` and `tests/harness/`.

## Source of truth

- `docs/vbx3/SPEC.md` defines the product. Build exactly what it specifies: no extra features, screens, parameters or settings.
- Appendix A (circuit model) and Appendix B (calibration) are normative. Component values, time constants and targets given there are used as written. Do not replace the circuit model with a generic synthesizer design (for example a generic 4-pole low-pass with a tanh, or ADSR envelopes).
- Section 14 (Implementer's Latitude) lists what is yours to decide. Everything else is decided.
- The research reports explain where values come from. They are background, not requirements. Where a report and the spec differ, the spec wins.
- The template's documents define how the repository works. Where `docs/FIXED_DECISIONS.md` or `docs/REALTIME_RULES.md` conflict with your preference, the template wins. Where they conflict with the spec, follow the spec for product behaviour and the template for tooling, and record the conflict in `DECISIONS.md`.

## When something is unclear

If the spec does not cover a situation, choose the simplest behaviour consistent with the spec's overview, glossary, existing rules and the behaviour of the original hardware as described in the research reports. Record it in `DECISIONS.md` at the repository root (what, why, the spec section it relates to) and continue. Never stop to ask.

Spec Appendix G lists the decisions of the spec's revision 2. Voice targets marked "model" in the spec were computed from the Appendix A equations during the spec review; they are expected values, not inputs. If an acceptance criterion cannot be met as written (for example a numeric target that the normative circuit model does not reach), do not weaken the test silently and do not change component values to hit it. Use the virtual trimmers of Appendix B where the spec allows it. If it still fails, keep the circuit model, set the test to the measured value with the widest tolerance that still detects a regression, and record the original target, the measured value and your analysis in `DECISIONS.md`.

## External services

None. The build needs no credentials, accounts or network services beyond what the template's CMake setup already fetches (JUCE, Catch2, pluginval). If a download fails, retry, then use the template's Docker path, then record the problem in `DECISIONS.md` and continue with everything that does not depend on it.

## Repository rules

- Create the plugin with `scripts/new-plugin.sh VBX3 Vbx3 instrument`. All product code lives in `plugins/VBX3/source/`, all its tests in `plugins/VBX3/tests/`.
- Do not change `LICENSE`, the manufacturer placeholders in the top-level `CMakeLists.txt`, the pinned versions in `cmake/Versions.cmake`, or the example plugins. Do not add third-party dependencies.
- Shared code in `shared/` and the test harness in `tests/harness/` may be extended, not rewritten. The harness has no play-head stub: extend `OfflineRenderer` with an optional play-head that is updated before each `processBlock()` from a script of events (sample position: playing flag, BPM, ppq position, time signature, jump), and that can also report a position without ppq or BPM, as the JUCE Standalone does (spec R-CLK-3). Keep the existing tests passing: `ExampleSynthTests`, `ExampleGainTests` and `TemplateSharedTests`.
- In `plugins/VBX3/CMakeLists.txt`, after `add_template_plugin(...)`, add `set_target_properties(VBX3 PROPERTIES JUCE_EDITOR_WANTS_KEYBOARD_FOCUS TRUE)` (spec 5.2 and 15). Do not change `cmake/AddTemplatePlugin.cmake`.
- List every new source file in `SOURCES` of `add_template_plugin` and every test file in `template_add_plugin_tests`. The template compiles them with warnings as errors.
- `new-plugin.sh` copies the ExampleSynth tests into `plugins/VBX3/tests/VBX3Tests.cpp`. Replace them, in the first slice, with VBX-3 equivalents of the tests listed in `docs/ADDING_A_PLUGIN.md` section 4.
- Probes and Hooks (spec N-8, N-13) are reached at run time through a hook that costs nothing when unset; the plugin binaries and `VBX3Tests` link the same compiled code, so a compile-time switch cannot be used.
- Replace the generic editor that the scaffold generates with the Panel defined in spec sections 5 and 11.
- Keep the DSP and the sequencer free of JUCE GUI dependencies so that they can be tested offline. Follow `docs/REALTIME_RULES.md` on the audio thread: no allocation, no locks, no I/O.
- Use no Roland trademarks, logos, original panel artwork or ROM code anywhere in the product, the code or the documentation shipped with it, except the disclaimer sentence of the About overlay (spec 5.3). The research reports may name the original instrument.
- Commit on a branch named `vbx3`. Use small commits with clear messages. Do not push, open pull requests or publish anything unless the environment you run in tells you to.

## How to work

1. Read the documents listed above. Write `PLAN.md` at the repository root: a task list ordered into vertical slices, each mapped to the rule and AC IDs it satisfies. Suggested order: scaffold and parameters; pitch CV, oscillator and wave shaper; filter; envelopes, accent and amplifier; gate and slide; clock and pattern playback; pattern write and tap write; track write and play; MIDI and Host sync; state and Memory Reset; Panel; hardening.
2. Run `scripts/new-plugin.sh`, then make sure the untouched scaffold builds, passes its tests and passes pluginval before you change it. Use `scripts/docker-build.sh` or `cmake --workflow --preset linux-release` (the `macos-release` or `windows-release` preset on those systems). Natively on Ubuntu 24.04, run `scripts/install-deps.sh` first (it needs sudo and installs xvfb for pluginval). Without Docker and without sudo, record it in `DECISIONS.md` and continue with what builds.
3. Implement slice by slice. After each slice, build, run the unit tests of VBX-3 (`ctest --preset <preset> -L unit -R '^VBX3Tests: '`), fix failures and commit. While you fix a failure, re-run only the failing tests. Run the whole suite before each commit.
4. Implement every acceptance criterion in spec section 13 as an automated Catch2 test in `plugins/VBX3/tests/`, with the AC ID in the test name (for example `TEST_CASE("AC-R-V-7.1 ...")`). Use the fixtures of Appendix D as written. Audio criteria are tested by offline rendering through the harness at 44.1, 48 and 96 kHz and with the harness's odd block sizes where the criterion says so. Sequencer and Panel criteria are tested against the same code paths that the Panel drives: test the Panel logic through the UI-independent controller of spec N-13, and add a small number of tests that create the real editor and send it mouse and key events for the flows of section 6. Unit tests run without a display: build the editor, paint it with `paintEntireComponent()` into an `Image`, and call `mouseDown`, `mouseUp`, `keyPressed` and `keyStateChanged` directly with synthesised events; route key-release detection through an injectable key-state query. Test the context menu and the Reset overlay through the controller. The `perf` test of AC-N-2.1 is registered as the spec describes, outside the `unit` label.
5. Write the measurement helpers that the audio criteria need once (frequency estimate, level, decay slope, spectrum) and reuse them. Test the helpers themselves against known signals.
6. When all slices are done: run the full workflow preset including pluginval, and on macOS also `scripts/validate-au-macos.sh build/macos-release`. Run `linux-asan` (natively on Linux, or `scripts/docker-build.sh linux-asan` on other systems; it is the template's only sanitizer preset) and fix every finding. Check the Standalone automatically: start it under `xvfb-run -a timeout 10 <path>` (no `xvfb-run` on macOS or Windows: start it with a 10 s timeout) and require that it is still running when the timeout ends it. Render the demo content offline through the harness into `docs/vbx3/demo.wav` (8 bars of the demo Pattern Running in Pattern Play, 48 kHz, 16-bit stereo, written with `juce::WavAudioFormat`) as a listening reference. Listening and hand checks in a host are not possible in this environment; say so in `REPORT.md`.
7. Update `README.md` with a short VBX-3 section, written in English (the rest of the template's README is German and stays as it is): what it is, how to build, test and run it, the parameter list, and the computer-key map of the Panel.

## Definition of done

- Every AC in spec section 13 has a passing automated test that carries its ID. `PLAN.md` contains a table of AC ID to test name with no gaps.
- The template's full workflow preset passes from a clean checkout: build, all unit tests (including the template's existing ones) and pluginval at the template's strictness for every format built on your system.
- The address-sanitizer preset passes with no findings.
- The Standalone starts and keeps running under the automated check of step 6; the editor tests show that pressing RUN/STOP on the Panel plays the demo content (Fresh state, `sync` Internal).
- No TODOs, placeholder screens or stubbed features remain. Nothing listed in spec section 12 (Out of Scope) was built.

## Final report

When done, write `REPORT.md` at the repository root: what was built; how to build, test and run it; test results (count and pass rate per label, pluginval result per format, sanitizer result); measured values for the calibration targets of Appendix B and the R-V acceptance criteria next to their targets; every entry in `DECISIONS.md`; and any known gaps, including every unknown from spec Appendix F that affected an implementation choice.

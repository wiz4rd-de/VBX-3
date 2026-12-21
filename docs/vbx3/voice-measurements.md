# VBX-3 Voice: measured values

Measured values of the Voice (Appendix A circuit model, `plugins/VBX3/source/dsp/`) next to the targets of
Appendix B and the Voice acceptance criteria. Measured with the Release build (`linux-release`) by the Voice
tests (`plugins/VBX3/tests/Voice*Tests.cpp`); every value below is printed by
`VBX3_VOICE_REPORT=1 build/linux-release/plugins/VBX3/VBX3Tests "[voice]"`. Procedures are those of B.2
(`tests/VoiceChecks.h`, `tests/support/Measure.h`); the sine levels of R-V-8 and R-V-16 use a window of a whole
number of cycles (at least 0.5 s) with the test frequency adjusted by less than 0.01 % (`integerCycleWindow`). No criterion was set to a measured value; all pass as
written. The Voice-only tests drive the Voice with synthesised ControlFrames (DECISIONS.md D-V-5); the
plugin-level rows below play through the processor with the real sequencer (`tests/VoicePluginTests.cpp`).

## B.1 Virtual trimmers

| Trimmer | Target | Value in the model |
|---|---|---|
| TM6 (reference) | VREF = 5.3333 V exactly | VREF = 16/3 V |
| TM5 (VCO width) | exactly 1 V per octave | exact (A.4); 32.703 / 65.406 / 523.25 Hz at 1 / 2 / 5 V |
| TM4 (VCO tune) | 110.00 Hz at 2.750 V | 109.999 Hz (48 kHz), 110.000 Hz (44.1, 96 kHz) |
| TM3 (VCF) | ring 500 Hz at Calibration settings; about 104 k (95 k to 120 k) | 103888.4 ohm (internal 176.4 kHz), 103892.5 ohm (internal 192 kHz) |
| G_RES | ring decay 2.45 dB/ms; about 0.77 (0.74 to 0.80, below 0.82) | 0.77164 (176.4 kHz), 0.77171 (192 kHz) |
| TM1, TM2 | `tempo` parameter; Service Tick 1.800 ms | sequencer (not the Voice) |

Internal rate = host rate x round(192 kHz / host rate): 44.1 kHz runs at 176.4 kHz, 48 and 96 kHz at 192 kHz.
The solve (`VBX3Tests "[.calibrate]"`) reproduces the stored values: 44.1 kHz TM3 103888.0, G_RES 0.77164,
ring 499.999 Hz, 2.4500 dB/ms; 48 kHz TM3 103894.6, G_RES 0.77171, ring 500.000 Hz, 2.4500 dB/ms. (Before the
band-limiting of D-ALIAS-2 it gave TM3 103888.4 and 103894.7; the stored values were not changed.)

## B.3 Nominal targets

| Quantity | Target | Measured (48 kHz) |
|---|---|---|
| Pitch scale | 1 V/oct, A (2.75 V) = 110 Hz, 32.7 to 523.3 Hz | 32.703, 65.406, 109.999, 261.627, 523.254 Hz |
| Slide time constant | 22.07 ms | 22.066 ms (63.2 % time) |
| Saw | 10.85 V to 5.60 V | 10.847 V to 5.603 V |
| Square | 5.33 V to 8.0..9.0 V; high time 60 % (1 V) to 37 % (5 V) | 5.333 V to 8.46..8.82 V; 60.0, 52.7, 48.3, 43.6, 37.7 % |
| Filter ring at Calibration settings | 500 Hz | 500.005 Hz (period 1.99998 ms) |
| Ring range of the Knob | 220 Hz to 2.09 kHz (model 230 to 2010 Hz) | 232.0 Hz to 2026.5 Hz |
| Resonance decay | 2.45 dB/ms; 3.0 to 5.0 at full cutoff (model 4.0) | 2.450; 3.858 at cutoff 1; 2.340 at cutoff 0 |
| MEG | ENV peak 10.0 V; peak to 1.0 V 0.18 s to 2.5 s; Accent 0.18 s; rest 0 V | 9.995 V; 0.1784 s / 2.5067 s; 0.1791 s; 0 V |
| VEG | 48 uA, below 1 % at 4.6 s | 48.04 uA, 4.607 s |
| Note start, release | 5.3 ms; below 90 % 3.8..4.7 ms, below 10 % 9.8..10.7 ms | 5.79 ms (output 1 %); 3.92 ms; 10.02 ms |
| Accent boost | +4.2 dB at half, +12.0 dB at full (model) | +4.91 dB, +12.82 dB |

## Voice acceptance criteria at 44.1 / 48 / 96 kHz

| AC | Quantity | Target | 44.1 kHz | 48 kHz | 96 kHz |
|---|---|---|---|---|---|
| AC-R-V-1.1 | f at CV 1.000 V | 32.70 Hz +- 2 ct | 32.7027 | 32.7033 | 32.7031 |
| | f at CV 2.000 V | 65.41 Hz +- 2 ct | 65.4064 | 65.4061 | 65.4063 |
| | f at CV 2.750 V | 110.00 Hz +- 2 ct | 110.000 | 109.999 | 110.000 |
| | f at CV 4.000 V | 261.63 Hz +- 2 ct | 261.623 | 261.627 | 261.626 |
| | f at CV 5.000 V | 523.25 Hz +- 2 ct | 523.258 | 523.254 | 523.252 |
| | tuning +1 / -1 at 2.75 V | 164.81 / 73.42 Hz +- 5 ct | 164.815 / 73.417 | 164.814 / 73.416 | 164.814 / 73.416 |
| | pitch change in cutoff sweep | <= 1 ct | 0.082 ct | 0.062 ct | 0.010 ct |
| AC-R-V-2.1 | CV 22.0 ms into 2 -> 3 V slide | 2.631 V +- 0.015 | 2.63094 | 2.63102 | 2.63102 |
| | CV 66 ms into the slide | 2.950 V +- 0.01 | 2.94978 | 2.94976 | 2.94976 |
| | 63.2 % time of 2.000 -> 2.167 V | 22.07 ms +- 0.5 | 22.066 | 22.066 | 22.066 |
| | CV error 0.2 ms after a non-slide Latch | < 1 mV | 0 | 0 | 0 |
| AC-R-V-3.1 | SAW max / min | 10.85 / 5.60 V +- 0.3 | 10.846 / 5.603 | 10.847 / 5.603 | 10.847 / 5.603 |
| | linearity error | < 1 % of 5.25 V | 9.1e-6 % | 8.8e-6 % | 8.8e-6 % |
| | reset rise on the host-rate Probe | <= 3 samples | 2 | 2 | 2 |
| | internal reset duration | < 20 us | 17.0 us | 15.6 us | 15.6 us |
| AC-R-V-4.1 | SQR high fraction at 1/2/3/4/5 V | 60/52/48/43/37 % +- 5 | 60.1/52.7/48.2/43.6/37.7 | 60.0/52.7/48.3/43.6/37.7 | 60.0/52.7/48.3/43.6/37.7 |
| | SQR minimum / maximum | 5.33 +- 0.05 / 8.0..9.0 V | pass | 5.333 / 8.46..8.82 | pass |
| | droop 10 % -> 90 % at 1 V | >= 0.3 V | pass | 0.457 V | pass |
| AC-R-V-5.1 | ring period | 2.00 ms +- 3 % | 2.0000 | 1.99998 | 1.99998 |
| AC-R-V-6.1 | ring at cutoff 0 / 1 | 220 / 2090 Hz +- 10 % | 232.0 / 2026.3 | 232.0 / 2026.5 | 232.0 / 2026.5 |
| AC-R-V-6.2 | ring / I_f at envmod 1 (H4 at ENV peak) | 63 Hz/uA +- 5 % | 62.70 (7435 Hz, 118.58 uA) | 62.77 (7443 Hz, 118.57 uA) | 62.76 (7441 Hz, 118.57 uA) |
| AC-R-V-7.1 | ring decay at Calibration settings | 2.45 +- 0.5 dB/ms | 2.4500 | 2.4500 | 2.4491 |
| | at cutoff 1 / cutoff 0 | 3.0..5.0 / 1.6..2.6 dB/ms | 3.860 / 2.339 | 3.858 / 2.340 | 3.859 / 2.340 |
| | 27 stability combinations | pass | pass | pass | pass |
| | LADDER step overshoot at resonance 0 | < 1 dB | 0 dB | 0 dB | 0 dB |
| AC-R-V-8.1 | f3 / I_f | 6.81 Hz/uA +- 3 % | 6.811 | 6.812 (f3 51.79 Hz) | 6.812 |
| | 64 f3 -> 128 f3 | 23.3 +- 1.0 dB | 23.64 | 23.58 | 23.43 |
| | 16 f3 -> 32 f3 | 17.5 +- 1.0 dB | 17.51 | 17.51 | 17.50 |
| AC-R-V-9.1 | I_f span envmod 0 / 1 | 0.89 / 5.3 oct +- 10 % | 0.897 / 5.381 | 0.897 / 5.381 | 0.897 / 5.380 |
| | resting I_f drop envmod 0 -> 1 | 1.48 oct +- 15 % | 1.484 | 1.484 | 1.484 |
| AC-R-V-10.1 | ENV above 9.5 V after trigger | <= 1.2 ms | 0.431 ms | 0.417 ms | 0.417 ms |
| | ENV peak | 9.6..10.2 V | 9.995 | 9.995 | 9.995 |
| | peak to 1.0 V, decay 0 / 1 | 0.18 / 2.5 s +- 15 % | 0.1784 / 2.5067 | 0.1784 / 2.5067 | 0.1784 / 2.5067 |
| | with Accent at decay 1 | 0.18 s +- 15 % | 0.1791 | 0.1791 | 0.1791 |
| | ENV 6 s after a Note at decay 1 | 0 V | 0 | 0 | 0 |
| AC-R-V-11.1 | I_ctl peak | 48 uA +- 15 % | 48.04 | 48.04 | 48.04 |
| | below 1 % of peak | 4.2..5.0 s | 4.607 | 4.607 | 4.607 |
| AC-R-V-12.1 | output above 1 % after gate on | 3..7 ms | 6.12 | 5.79 | 5.46 |
| | I_ctl below 90 % after gate off | >= 3.0 ms | 3.92 | 3.92 | 3.92 |
| | I_ctl below 10 % after gate off | 7..14 ms | 10.02 | 10.02 | 10.02 |
| AC-R-V-13.1 | largest ENV rise per sample in the slide | <= 1 mV | -0.43 mV (falls) | -0.40 mV (plugin: -0.40 mV) | -0.20 mV |
| | largest I_ctl rise per sample | <= 1 % | -0.0012 % (falls) | -0.0011 % (plugin: -0.0011 %) | -0.0005 % |
| AC-R-V-14.1 | accent boost at accent 0 / 0.5 / 1 | < 0.5 / 4.1 +- 1.5 / 9..14 dB | -0.18 / 4.91 / 12.83 | -0.18 / 4.91 / 12.82 | -0.18 / 4.91 / 12.81 |
| AC-R-V-15.1 | I_f peak to ENV peak at resonance 0 | <= 5 ms | 0.05 ms | 0.06 ms | 0.07 ms |
| | I_f peak after trigger at resonance 1 | 25..80 ms | 33.56 | 33.56 | 33.57 |
| | third accented peak above the first (130 BPM) | >= 0.3 oct | 0.429 | 0.430 (plugin: 0.430) | 0.429 |
| | spread of the three peaks at accent 0 (max - min) | <= 0.02 oct | 0.0076 | 0.0076 (plugin: 0.0076) | 0.0076 |
| AC-R-V-16.1 | v3 corner, filter branch | 71.6 Hz +- 3 % | 71.51 | 71.51 | 71.51 |
| | v3 corner, resonance branch | 156 Hz +- 3 % | 155.07 | 155.08 | 155.07 |
| | resonance branch / filter branch at 2 kHz | 2.17 +- 10 % | 2.179 | 2.178 | 2.172 |

AC-R-V-19.1 is the 44.1 and 96 kHz columns above (one test case per R-V check and rate).

## Output, smoothing, determinism, aliasing

| AC | Quantity | Target | Measured |
|---|---|---|---|
| AC-R-PAR-1.1 | smoothed `volume` 5 ms after 0.2 -> 1 | 0.7057 +- 0.005 | 0.7069 |
| | largest output step after the jump / settled | <= 3 x | 0.998 x |
| AC-R-PAR-1.3 | VCFIN - ((1 - g) SAW + g SQR) | <= 1 mV, g linear over 5 ms within 1 sample | 0.0008 / 0.0005 / 0.0005 mV (44.1 / 48 / 96 kHz); g error < 1 sample |
| AC-R-V-17.1 | MIXOUT minimum (Accented C, accent 1, volume 1, cutoff 1) | 0.2 V +- 0.05, never below | 0.200 V |
| | output peak | <= 1.8 | 0.798 |
| | demo 4 s at volume 0 (Voice-only; plugin: new instance, volume 0 before prepare) | <= 1e-6 | 0; plugin 0 |
| AC-R-V-18.1 | two renders of the demo, 4 s | bit-identical | bit-identical (Voice-only and plugin) |
| | odd block sizes vs 8192 | <= 1e-6 | 0 (Voice-only and plugin) |
| | plugin: host blocks above 8192 (sub-blocks, N-1) vs 8192 | <= 1e-6 | 0 |
| AC-R-V-20.1 | output 100 ms after re-prepare at 96 kHz | <= 1e-6 | 0 |
| AC-N-1.1 | 192 kHz demo 2 s, random blocks vs 8192 | <= 1e-6 | 0 (Voice-only and plugin) |
| | plugin: random host blocks up to 60000; Sync Host with blocks above 8192 | <= 1e-6 | 0; 0 |
| AC-N-4.1 | worst non-harmonic component, 20 Hz..20 kHz | <= -60 dB | -92.0 dB (f0 523.252 Hz) |
| AC-N-10.1 | random parameters and events, 10 s | finite, <= 2.0 | finite, peak 0.250 |

## Aliasing, template check (D-ALIAS-1, D-ALIAS-2)

All non-harmonic power up to Nyquist relative to the fundamental (`tmpl_test/Aliasing.h`, 16384 samples,
7-term Blackman-Harris window), through the processor: held MIDI note, `cutoff` 1, `envmod` 0, `resonance` 0,
envelopes frozen 50 ms after the note-on. Printed by `VBX3Tests "[aliasing]" -s`. Limit: -100 dB.

| Note | Waveform | 44.1 kHz | 48 kHz | 96 kHz |
|---|---|---|---|---|
| 53 (F3) | Saw | -119.3 dB | -132.7 dB | -135.0 dB |
| 53 (F3) | Square | -121.6 dB | -131.5 dB | -131.6 dB |
| 64 (E4) | Saw | -113.7 dB | -115.9 dB | -131.6 dB |
| 64 (E4) | Square | -117.3 dB | -117.3 dB | -123.0 dB |
| 76 (E5) | Saw | -109.0 dB | -109.8 dB | -124.1 dB |
| 76 (E5) | Square | -105.9 dB | -110.8 dB | -114.4 dB |

Before the band-limiting behind the filter's input pair (D-ALIAS-2) the same check read -71.3 dB (Saw) and
-67.5 dB (Square) for note 76 at 44.1 kHz. Every note from 24 to 76 was measured once with a copy of the check
that drives the Voice directly: worst -105.9 dB (44.1 kHz), -107.3 dB (48 kHz), -108.5 dB (96 kHz).

## Speed (N-2), Release, 48 kHz, 64-sample blocks, this 4-core machine

Measured with `ctest --preset linux-release -C Release -L perf` (passes) and `VBX3Tests "[.perf]" -s`, eight runs,
fastest and median. The band-limiting of D-ALIAS-2 costs about 4 % here: the build before it, run alternately in the
same session, gave 0.70 / 0.85 s and 0.71 / 0.76 s for the two demo renders.

| Render | Limit | Measured (fastest / median) |
|---|---|---|
| AC-N-2.1, plugin: 10 s demo Pattern Running (real sequencer and Voice) | 2.0 s | 0.73 / 0.81 s |
| AC-N-2.1, plugin: MIDI C Note 200 ms, then 10 s Stopped | 2.0 s | 0.57 / 0.72 s |
| Voice alone, synthesised demo Pattern, 10 s (`AC-N-2.1 (voice)`, `[.perf]`) | 2.0 s | 0.74 / 0.79 s |
| Voice alone, 200 ms C Note + 10 s Stopped | 2.0 s | 0.57 / 0.66 s |

The Stopped render is not slower than the sounding one, so denormals do not raise CPU use (N-10); flushing of
tiny filter states and `juce::ScopedNoDenormals` in the processor keep it that way.

# Roland TB-303: sequencer, CPU/firmware, timing, sync and product facts

Web research for a replica spec. Compiled 2026-12-18.

## 0. How to read this report

**Confidence labels**

| Label | Meaning |
|---|---|
| MEASURED | Logic-analyser, oscilloscope or audio measurement of a real unit, reported by the person who measured |
| FIRMWARE | Derived from the dumped mask ROM (d650c-133) or from an emulator running it |
| ROLAND | Stated in Roland's owner's manual, service notes or current Roland documentation |
| EXPERT | Stated by a long-standing specialist (Whittle, antto and similar) without a published measurement |
| ANECDOTAL | Forum, tutorial or community claim |
| DERIVED | My own arithmetic or inference from the items above; not stated by any source |

**Limits of this research (important)**

- Every page was read through a fetch tool that returns a model-written digest, not raw text. Wording shown in quotation marks is as relayed by that tool. Verify any quote against the original before it goes into a spec as a citation.
- Direct download (curl) was blocked by the session's network policy, so I could not read PDFs or source code byte-for-byte.
- **Not read:** `dfl/db303` `docs/tb303-sequencer.md` (a behavioural spec of the TB-303 sequencer written from the firmware dump; fetch service rate-limited, then client error). It is the single most relevant document I found and should be read by a person or a later pass. URL: https://github.com/dfl/db303/blob/main/docs/tb303-sequencer.md
- **Not read:** synth-diy.org archive (bot protection), most KVR Open303 thread pages (client error), Gearspace "Investigating behaviour of TB-303's memory" (robots), Mod Wiggler memory-upgrade thread, Scribd copies, Open303 and x0xb0x source files, Sound On Sound "History of Roland".
- The owner's manual was read from an OCR text with errors; some numbers are marked uncertain.
- No source I could read documents the RAM byte/nibble format, the firmware's test modes, or the both-octave-flags encoding at firmware level. Those items are open.

---

## 1. Product facts

| Fact | Value | Source | Confidence |
|---|---|---|---|
| Name | Roland TB-303 Bass Line ("Computer Controlled Bass Line" on the manual cover); TB = Transistor Bass | [Roland 303 Story](https://www.roland.com/us/promos/303day/), [owner's manual scan](https://ia802805.us.archive.org/23/items/synthmanual-roland-tb-303-owners-manual/rolandtb-303ownersmanual_text.pdf) | ROLAND |
| Designer | Tadao Kikumoto (also TR-808 chief engineer, TR-909) | [Wikipedia: Tadao Kikumoto](https://en.wikipedia.org/wiki/Tadao_Kikumoto), [Roland 303 Story](https://www.roland.com/us/promos/303day/) | ROLAND |
| Launch | 1981 per Roland's history page and Wikipedia; 1982 per TB-03 manual, MAME, Zoe Blade; first service notes dated February 1982 | see section 9, item 1 | disputed |
| End of production | 1984 (Wikipedia); "less than two years after launch" (Roland) | [Wikipedia](https://en.wikipedia.org/wiki/Roland_TB-303), [Roland](https://www.roland.com/us/promos/303day/) | disputed |
| Units made | About 10,000 | [Roland 303 Story](https://www.roland.com/us/promos/303day/), [MusicRadar 2024](https://www.musicradar.com/news/what-they-said-about-the-dance-music-defining-roland-tb-303-when-it-came-out-in-1982) | ROLAND |
| Launch price | US$395; UK £215 / £234 / £238 / £185-199 depending on source; about £89 at clearance | [Wikipedia](https://en.wikipedia.org/wiki/Roland_TB-303), [MusicRadar](https://www.musicradar.com/news/what-they-said-about-the-dance-music-defining-roland-tb-303-when-it-came-out-in-1982), [Zoe Blade](https://notebook.zoeblade.com/TB-303.html) | ANECDOTAL |
| Intended use | Bass accompaniment partner to the TR-606, linked by DIN sync | [Roland 303 Story](https://www.roland.com/us/promos/303day/) | ROLAND |
| Dimensions | 300 (W) x 146 (D) x 55 (H) mm | [owner's manual](https://archive.org/stream/synthmanual-roland-tb-303-owners-manual/rolandtb-303ownersmanual_djvu.txt), [service notes](https://www.manualslib.com/manual/3378574/Roland-Tb-303.html) | ROLAND (OCR) |
| Weight | 1.0 kg | same | ROLAND |
| Power | 6 V from four 1.5 V cells (C size per Whittle), or 9 V DC adaptor (BOSS ACA series); 80-120 mA | same; [Devil Fish manual](https://www.firstpr.com.au/rwi/dfish/Devil-Fish-Manual.pdf) | ROLAND |
| Measured idle current | About 85 mA, more when running; 3-4 hours on alkaline cells; CPU specified 4.5-5.5 V and may freeze on low batteries | [Devil Fish manual](https://www.firstpr.com.au/rwi/dfish/Devil-Fish-Manual.pdf) | EXPERT |
| Adaptor polarity hazard | Regulator sits in the negative lead; sharing a 9 V adaptor with another unit can damage it | [Devil Fish manual](https://www.firstpr.com.au/rwi/dfish/Devil-Fish-Manual.pdf) | EXPERT |
| Jacks | DC 9 V in, OUTPUT (1/4 inch, 10 kOhm), HEADPHONE (stereo), MIX IN (1/4 inch, 100 kOhm, unity gain), CV OUT and GATE OUT (mini-jacks), SYNC IN (5-pin DIN) | [owner's manual](https://archive.org/stream/synthmanual-roland-tb-303-owners-manual/rolandtb-303ownersmanual_djvu.txt) | ROLAND |
| Headphone impedance | 8-30 Ohm (one OCR pass reads 80-300; service notes digest reads 30) | same; [service notes](https://www.manualslib.com/manual/3378574/Roland-Tb-303.html) | ROLAND (OCR uncertain) |
| MIX IN behaviour | External signal mixed with the bass to OUTPUT and headphones; does not pass when POWER is off; level set at the source | [owner's manual](https://archive.org/stream/synthmanual-roland-tb-303-owners-manual/rolandtb-303ownersmanual_djvu.txt) | ROLAND |
| Tempo range | 40-300 BPM | owner's manual, service notes | ROLAND |
| Tuning range | OCR unreadable: "+-500 cents" in one pass, "about +-700 cents, perfect fifth" in another | same | uncertain |
| Pitch range | 3 octaves within a pattern, 4 octaves in a track (with key shift) | same | ROLAND |
| Pattern memory | 64 patterns: 4 groups (I-IV) x 2 sections (A, B) x 8; each stores pitch, note length, accent, slide | same | ROLAND |
| Track memory | 7 tracks, 64 measures each, 256 measures maximum when combined; stores pattern order, key shift, D.C. | same | ROLAND |
| Keyboard | 13 keys C to C', 7 white and 5 black plus top C, each with a red LED | [Roland 303 Story](https://www.roland.com/us/promos/303day/) | ROLAND |
| No English manual shipped in the US at first; commercial failure | | [Wikipedia](https://en.wikipedia.org/wiki/Roland_TB-303) | ANECDOTAL |
| Second-life history | Phuture "Acid Tracks" recorded 1985, released 1987 on Trax | [Roland 303 Story](https://www.roland.com/us/promos/303day/) | ROLAND |

---

## 2. CPU and firmware

| Fact | Value | Source | Confidence |
|---|---|---|---|
| CPU | NEC uPD650C-133, 4-bit CMOS mask-ROM microcontroller, uCOM-43 family; same family as TR-606 (uPD650C-128) and TR-808 (uPD650C-085) | [Zoe Blade uPD650](https://notebook.zoeblade.com/UPD650.html), [Schmidt](http://sonic-potions.com/Documentation/Analysis_of_the_D650C-133_CPU_timing.pdf), [MAME driver](https://github.com/mamedev/mame/blob/master/src/mame/roland/roland_tb303.cpp) | FIRMWARE |
| ROM | 2 KB mask ROM. Dump exists: `d650c-133.ic8`, 0x800 (2,048) bytes, CRC32 268a8d8b, SHA1 7a4236b2bc9a5cd4c80c63ca1a193e03becfcb4c | [MAME driver](https://github.com/mamedev/mame/blob/master/src/mame/roland/roland_tb303.cpp), [Lemus guide](https://lemusdev.org/ro-mono-303/guide) | FIRMWARE |
| CPU internal RAM | 96 nibbles | [Zoe Blade uPD650](https://notebook.zoeblade.com/UPD650.html) | ROLAND/NEC data |
| CPU clock | LC oscillator; MAME models 454,545 Hz (2.2 us period); Schmidt quotes a 440 kHz maximum for the part | MAME driver, Schmidt | FIRMWARE / MEASURED |
| External RAM | Three NEC uPD444C 1024 x 4-bit CMOS static RAMs = 3,072 nibbles (1,536 bytes); some boards carry M58981P-45 | [MAME driver](https://github.com/mamedev/mame/blob/master/src/mame/roland/roland_tb303.cpp), [Zoe Blade](https://notebook.zoeblade.com/TB-303.html), [sequencer.de thread](https://www.sequencer.de/synthesizer/threads/tb-303-cmos-memory-backup-batterie-lithium-button-cell.120323/) | FIRMWARE |
| Port use | A, B: multiplexed switch inputs; C: RAM data; D, E, F: RAM address; G: LED data; H: switch/LED multiplex select; I: strobes (RAM write enable, pitch latch); INT input: tempo clock | [MAME driver](https://github.com/mamedev/mame/blob/master/src/mame/roland/roland_tb303.cpp) | FIRMWARE |
| Timer interrupt | Free-running external oscillator, 1.8 ms period (trimmer TM2, spec 1.6-2.0 ms at TP2), not synchronised to the tempo clock | [Schmidt](http://sonic-potions.com/Documentation/Analysis_of_the_D650C-133_CPU_timing.pdf), [Lemus guide](https://lemusdev.org/ro-mono-303/guide), MAME driver | MEASURED / ROLAND |
| Tempo clock | Separate analog oscillator at 24 pulses per quarter note; trimmer TM1 sets 8 ms period (7-9 ms) with TEMPO fully up | [Lemus guide (service-note values)](https://lemusdev.org/ro-mono-303/guide) | ROLAND |
| MAME status | Driver is marked not working and no sound; several LEDs still to do | [MAME driver](https://github.com/mamedev/mame/blob/master/src/mame/roland/roland_tb303.cpp) | FIRMWARE |
| ROM-driven emulators | Lemus ro-mono-303 runs the real ROM on a port of MAME's uCOM-4 core and reports the firmware "1.6 ms lag behind the clock" as plugin latency | [Lemus](https://lemusdev.org/ro-mono-303), [repo](https://github.com/lemus-dev/lemus) | FIRMWARE |
| Replacement CPUs | Sonic Potions / TubeOhm 303 CPU (built from Schmidt's logic-analyser study); OS-303 (Teensy++ 2.0, open source); Quicksilver 303 | [TubeOhm](https://www.tubeohm.com/sp-303cpu.html), [OS-303](https://github.com/djphazer/OS-303) | - |

DERIVED: 8 ms x 24 = 192 ms per quarter note = 312.5 BPM, which agrees with the stated 300 BPM top of the tempo range.

Key and LED scanning: no TB-303 figures were found. Schmidt found "no information ... about the processing times and tasks handled in the TB-303 ISR" and used the TR-808 (ISR about 600 us, handling switches and LEDs) as a model. The MAME driver shows keys and LEDs share one multiplex select port. The practical scan rate is therefore bounded by the 1.8 ms interrupt, but the number of interrupts per full matrix scan is unknown. (Open item.)

---

## 3. Sequencer timing

### 3.1 Clock and step grid

| Item | Value | Source | Confidence |
|---|---|---|---|
| Clock resolution | 24 ppqn, internal and DIN | Schmidt; [Wikipedia DIN sync](https://en.wikipedia.org/wiki/DIN_sync) | MEASURED |
| Normal step (1/16) | 6 clocks | Schmidt; [Whittle](https://www.firstpr.com.au/rwi/dfish/303-slide.html) | MEASURED |
| Triplet-mode step | 8 clocks (three steps per beat) | Schmidt | MEASURED |
| Swing / shuffle | None on the original. The clock is a plain oscillator and no source mentions any shuffle; the TB-03's shuffle is a new feature | [TB-03 manual](https://static.roland.com/assets/media/pdf/TB-03_eng03_W.pdf) | ROLAND (by omission) |
| Tempo range | 40-300 BPM | owner's manual | ROLAND |

### 3.2 Gate length (disputed, see section 9 item 2)

| Claim | Value | Source | Confidence |
|---|---|---|---|
| Schmidt | Normal mode: 6 clocks per step, "3 on, 3 off". Measured duty 49.96 % to 55.8 %. Triplet mode: 8 clocks per step, 5 on, 3 off | [Schmidt](http://sonic-potions.com/Documentation/Analysis_of_the_D650C-133_CPU_timing.pdf) | MEASURED (logic analyser, original CPU) |
| antto | From a 40 BPM recording at 44.1 kHz: step 16,568 samples, note portion about 8,390 samples, ratio about 0.506. States the 7/5 split is a "myth" | [KVR Open303 thread](https://www.kvraudio.com/forum/viewtopic.php?p=4109743) | MEASURED (audio) |
| Whittle | Gate rises at the start of clock pulse 0 and falls halfway through pulse 3: 3.5 clocks on, 2.5 off (58.3 %) | [303-slide.html](https://www.firstpr.com.au/rwi/dfish/303-slide.html) | EXPERT |
| Zoe Blade | 48-tick timebase (both clock edges): note 7 ticks, gap 5 ticks; 12 ticks when sliding; rest 12 ticks | [notebook](https://notebook.zoeblade.com/TB-303.html) | ANECDOTAL (appears to restate Whittle) |
| JC303 PR 53 / 77 | Models gate as 50 % (12 of 24 sub-ticks), with gate-off snapped to the 1.8 ms grid giving roughly 50-56 % | [PR 53](https://github.com/midilab/jc303/pull/53), [PR 77](https://github.com/midilab/jc303/pull/77) | FIRMWARE-informed |

Owner's manual wording: gate time is "set a little shorter than the length of the note on the score" and gate is off during rests. This describes multi-step notes too: a note of N steps holds the gate through the tied steps and releases part-way through its last step (ROLAND).

Suggested reading for the spec (DERIVED): gate-on is acted on at the first interrupt after the rising edge of clock 0; gate-off is acted on at the first interrupt after an edge in the fourth clock of the step. Whether that edge is the rising edge of clock 3 (3.0 clocks) or its falling edge (3.5 clocks at 50 % clock duty) is exactly what the sources disagree on. Schmidt references gate-off latency to the tempo clock's *falling* edge, which would reconcile "3 on 3 off" with Whittle only if the clock's high time is short; the clock duty cycle is not stated in his paper. This needs a measurement or a read of the ROM.

### 3.3 Latency and jitter

| Item | Value | Source | Confidence |
|---|---|---|---|
| Tempo-clock rising edge to gate on | 0.8-3.3 ms, mean 2.06 ms, SD 0.74 ms | Schmidt | MEASURED |
| Interrupt falling edge to gate on | 0.917-1.062 ms | Schmidt | MEASURED |
| Tempo-clock falling edge to gate off | 2.25-5.45 ms, mean 3.51 ms, SD 0.75 ms | Schmidt | MEASURED |
| Interrupt to gate off | about 2.3-2.4 ms | Schmidt | MEASURED |
| Cause | Gate edges are produced in the 1.8 ms interrupt routine, which runs asynchronously to the tempo clock; the result beats against the tempo. No beating when the clock period is a multiple of 1.8 ms (example: 278 interrupts per beat = 119.90 BPM) | Schmidt | MEASURED |
| Firmware lag behind clock | 1.6 ms (as compensated by an emulator running the ROM) | [Lemus](https://lemusdev.org/ro-mono-303) | FIRMWARE |
| Audio onset after gate | Typically about 4 ms (1-5 ms); unaccented note end: about 8 ms at full level then about 8 ms linear fall | [Devil Fish manual](https://www.firstpr.com.au/rwi/dfish/Devil-Fish-Manual.pdf) | EXPERT (analog side; for the other agent) |

### 3.4 Pitch CV and accent latching relative to gate

- The CPU puts the 6-bit note code on its outputs; an external latch transfers the note bits (to the R-2R DAC) and the accent bit when the **slide line is pulsed**. A new pitch or accent only takes effect at that pulse. (Schmidt, MEASURED)
- With no slide, the slide line is active for about 44 us at the start of each new note: this is the latch strobe. During a run of slid notes the slide line is held high and pulled low for about 8.75 us (about 9 us) to latch each new pitch. (Schmidt; restated by mystran on [KVR](https://www.kvraudio.com/forum/viewtopic.php?p=7444782), MEASURED)
- The exact offset between the pitch latch strobe and the gate-on edge is **not given** in any source read. Both are generated in the same interrupt service, so the offset is at most a fraction of the 1.8 ms period. (Open item.)
- CV is present while writing pitches, but not while entering time data (TIME MODE is silent). (owner's manual, ROLAND)

### 3.5 Slide

- The slide flag is stored on step N and means "glide from N into N+1": it is written on the first of the two notes. (owner's manual; Whittle; MusicRadar)
- Gate: "The gate is not turned off if the next note in a sequence has the slide attribute activated" (Schmidt section 4.3, his numbering of "slid" is the note being slid into). The gate stays high across the boundary, so there is no new gate edge, no envelope retrigger. (MEASURED)
- Pitch: the DAC is still loaded with the new pitch at the start of step N+1; the glide is done by the analog slew circuit, switched in by the slide line. (Whittle; Devil Fish manual)
- Slide line timing: goes high at the start of the step being slid into (one 1/16 after the start of the flagged note, even if that note is longer) and stays high until the end of that destination note, which may be several steps long; returns low at the start of the next non-slid step. (Whittle EXPERT, Schmidt MEASURED; the two agree once terminology is aligned)
- The slide line is also high during ties and rests that follow, with no effect on pitch. (Schmidt, MEASURED)
- Slew: fixed RC, exponential, not tempo-dependent, set by about 100 kOhm into 0.22 uF. (Whittle, [Devil Fish manual](https://www.firstpr.com.au/rwi/dfish/Devil-Fish-Manual.pdf) and [synth-diy 1998](https://synth-diy.org/pipermail/synth-diy/1998-April/010281.html), EXPERT.) DERIVED: tau = 22 ms. The often-quoted "about 60 ms" slide time is not contradicted but was not found in a source I could read.
- Same-pitch slide: "If you write a slide between two notes of the same pitch, the result is a 'TIED' note." (owner's manual, ROLAND)

### 3.6 Accent

- The accent bit is latched with the pitch by a flip-flop (IC13) and so spans exactly one full gate on/off cycle of the step. (Schmidt, MEASURED)
- Raw CPU accent output is "high for 2 of the 3 clock pulses" of the gate-on period in normal mode; the latch cleans this up. (Schmidt, MEASURED)
- For ties, rests and consecutive accents the accent stays active until the next unaccented note starts. (Schmidt, MEASURED)
- antto's audio observation: a normal accented note leaves an accent "tail" for the whole length of its step, also when it slides into an unaccented note; a tied (multi-step) accented note shows the tail only until the middle of its last step; the tail can sound with no note playing and ends as soon as the accent signal drops. ([KVR](https://www.kvraudio.com/forum/viewtopic.php?p=4109743), MEASURED audio)
- The accent flip-flop has no power-on reset, so it can power up set. (Devil Fish manual, EXPERT)
- Accent does not affect CV OUT and is not available externally. (owner's manual, ROLAND)

### 3.7 Rests, ties, triplets

- Rest: gate low for the whole step (12 half-clock ticks). CV holds the last pitch (no new latch). (Zoe Blade; owner's manual; DERIVED for CV hold)
- Tie ("sound continues"): gate held through the step; the note ends at the normal gate-off point in its last step. (owner's manual)
- Triplet mode: three steps per beat, 8 clocks per step, gate 5 on / 3 off. Selecting it sets the step count to 12 automatically (4/4 bar); 9 steps is a 3/4 bar; the maximum is 15. Some values (for example sixteenth-note ties) cannot be written. Clearing the pattern is the way back to normal mode. (owner's manual; Schmidt; Lemus guide)

---

## 4. Edge-case behaviour

| Case | Behaviour | Source | Confidence |
|---|---|---|---|
| Slide into a rest | Firmware drops the gate at the normal time ("clock 3") exactly as for an unslid note. The slide line stays high but is inaudible because the note after the rest retriggers without glide. Manual: "if there is a rest between the two notes, the slide effect does not work." | [OS-303 issue 4 (dfl, from ROM dump + Schmidt)](https://github.com/djphazer/OS-303/issues/4); owner's manual | FIRMWARE / ROLAND |
| Slide on the last step | Slides into the first note of the next pattern, or of the same pattern when it loops. "There is no problem having a slide on the last note." | owner's manual; [Lemus guide](https://lemusdev.org/ro-mono-303/guide); [KVR (Mike Janney)](https://www.kvraudio.com/forum/viewtopic.php?p=3989449) | ROLAND / FIRMWARE |
| Slide between equal pitches | Becomes one tied note (no retrigger) | owner's manual | ROLAND |
| Slide + accent on step N | Step N is accented for its whole step; the destination note takes its own accent bit when latched at the boundary, with no gate retrigger | Schmidt; antto | MEASURED |
| Tied note with accent | Accent line held until the next unaccented note; audible accent tail ends mid-way through the last step | Schmidt; antto | MEASURED |
| Tie on step 1 | The original never stores a tie on step 1; when time data is re-entered so that step 1 would be a tie, it becomes a note | [OS-303 issue 4](https://github.com/djphazer/OS-303/issues/4); [Lemus guide](https://lemusdev.org/ro-mono-303/guide) | FIRMWARE |
| Tie entered after a rest | In TIME MODE the firmware overwrites the previous step without checking for a rest, turning the rest into a note (a 2-step tied note), and later pitches shift by one. djphazer disputes that this can be entered at all. | [OS-303 issue 4](https://github.com/djphazer/OS-303/issues/4) | FIRMWARE (disputed) |
| Octave flags | DOWN or UP held while a pitch is entered gives one octave down or up. Top C with DOWN sounds as low (left) C. Both flags set results in transpose down. | owner's manual; [tinyloops app notes](https://www.tinyloops.com/tb303/app_manual.php) | ROLAND / ANECDOTAL |
| Blink = two octaves | TB-03 only (lit = 1 octave, blinking = 2); not an original feature | [TB-03 manual](https://static.roland.com/assets/media/pdf/TB-03_eng03_W.pdf) | ROLAND |
| Key shift | Hold PITCH MODE + key: transposes up by that key's interval above C, 0 to +12 semitones; stored per measure in tracks | owner's manual; Lemus guide | ROLAND |
| DAC clipping above the top | Not documented for the original. An Avalon thread notes the TB-303 can still play the highest C after transposing while some clones and emulations fold it down | [Analogue Heaven thread](https://analogue.bytenoise.co.uk/message/7942ac8c460799e3ea6681f92d7916f8a6fe3be8) | ANECDOTAL |

### Pitch range and CV values

- DAC: 6-bit discrete R-2R, reference 5.333 V, so one code = 1/12 V and the span is 64 semitones (0 to 5.25 V). ([Analogue Heaven](https://analogue.bytenoise.co.uk/message/7942ac8c460799e3ea6681f92d7916f8a6fe3be8), [KVR](https://www.kvraudio.com/forum/viewtopic.php?p=7444782); EXPERT)
- Whittle's mapping (EXPERT, [Devil Fish manual](https://www.firstpr.com.au/rwi/dfish/Devil-Fish-Manual.pdf)): 1 V = the C one octave below the left-hand C key (DOWN); 2 V = left-hand C; 3 V = right-hand C; 4 V = right-hand C with UP; key shift of up to 12 semitones extends the top to 5 V.
- Roland: CV OUT +1 V to +5 V, 1 V/octave; a synth that plays middle C at 8' with +2 V must be set to 32' to match the TB-303. (owner's manual)
- Tuning reference: A key at centre tuning = 110 Hz (service notes via Lemus guide). DERIVED table, 1/12 V per semitone:

| Entry | DAC code (DERIVED) | CV | Pitch at centre tuning |
|---|---|---|---|
| C key + DOWN | 12 | 1.000 V | C1, 32.70 Hz |
| C key | 24 | 2.000 V | C2, 65.41 Hz |
| A key | 33 | 2.750 V | A2, 110.0 Hz |
| C' key (= C key + UP) | 36 | 3.000 V | C3, 130.81 Hz |
| C' key + UP | 48 | 4.000 V | C4, 261.63 Hz |
| C' + UP, key shift +12 | 60 | 5.000 V | C5, 523.25 Hz |

  The code numbers assume code = 12 x volts, which follows from the 5.333 V reference but was not confirmed from the firmware. The CV buffer is non-linear below about 0.4 V, which is consistent with Roland starting the range at 1 V.
- Gate: 0 V off, +12 V on, through a diode and 1 kOhm. (owner's manual; Devil Fish manual)

---

## 5. Memory structure

### 5.1 Patterns

- 64 patterns = groups I, II, III, IV x sections A, B x 8. (ROLAND)
- Each pattern holds a list of pitch entries (note, octave down, octave up, accent, slide) and, separately, a list of per-step time entries (note / tie / rest), plus step count and normal/triplet mode. (ROLAND; MusicRadar; tinyloops)
- Pairing at playback: each "note" time entry consumes the next pitch entry; ties extend the current one; rests consume nothing. Example: pitches C D E F with time Note Note Rest Note plays C, D, rest, E. ([MusicRadar](https://www.musicradar.com/news/producers-guide-roland-tb-303), ANECDOTAL; consistent with manual)
- Count mismatch:
  - Fewer note-steps than pitches: surplus pitches are simply never reached. (DERIVED from the pairing rule)
  - More note-steps (or TAP presses) than pitches written: "you will hear a random selection of notes", meaning whatever data is already in that pattern's pitch area. (owner's manual, ROLAND)
  - Pitch data is never erased, only overwritten; PATTERN CLEAR erases timing only. After memory loss every pattern holds random pitches. tinyloops says "48 random pitches, but only the first 16 are usable"; antto says at most 16 notes are stored. ([tinyloops](https://www.tinyloops.com/tb303/pattern_write.html), [KVR](https://www.kvraudio.com/forum/viewtopic.php?p=3989449); ANECDOTAL, see section 9 item 9)
- Editing rules (ROLAND): rewriting a pitch clears that note's accent and slide; rewriting time data keeps them but re-maps pitches to different steps. Changing step count or normal/triplet clears timing and keeps pitches (tinyloops).
- PATTERN CLEAR: hold the pattern's selector and press PATTERN CLEAR; result is 16 steps, normal mode, timing empty (plays as silence), pitches kept. (owner's manual; Lemus guide)
- Step count: hold FUNCTION and press the STEP key once per step wanted (1-16). (owner's manual)

### 5.2 Tracks

- 7 tracks. Track to pattern-group mapping: tracks 1-2 use group I, 3-4 group II, 5-6 group III, 7 group IV. (TB-03 manual, Lemus guide, tinyloops; ROLAND)
- Each measure stores: pattern (section + number), key shift 0-12. Each track also has one D.C. (last measure) marker and one D.S. "segno" marker. (ROLAND)
- 64 measures per track. Writing past 64 continues silently into the next track's memory, up to 256 measures (four tracks' worth) and never past track 7: so up to 256 measures starting from tracks 1-4, 192 from track 5, 128 from 6, 64 from 7. The pattern group stays that of the starting track. Going past the limit wraps and overwrites the first measures. ([Lemus guide](https://lemusdev.org/ro-mono-303/guide), [tinyloops](https://tinyloops.com/tb303/track_write.html), owner's manual)
- D.C.: one per track, always present (the previous one remains if no new one is set), ignored on bar 1; measures after it are ignored. D.S.: one per track, always present, stays on its bar number through insert/delete; do not place on or after D.C. (owner's manual; tinyloops)
- Tracks cannot be cleared, only overwritten. (Lemus guide)
- Measure numbers are entered and shown on the key LEDs: white keys 1-8, DOWN = 9, UP = 0, ACCENT = 100, SLIDE = 200; most-significant digit first; last digit flashes, earlier digits lit; a repeated digit alternates lit/flashing. (owner's manual; tinyloops)

### 5.3 Physical layout

- IC3 holds groups I and II, IC4 holds groups III and IV, IC5 holds the pattern edit buffer and the tracks. ([sequencer.de thread](https://www.sequencer.de/synthesizer/threads/tb-303-cmos-memory-backup-batterie-lithium-button-cell.120323/), ANECDOTAL from schematic reading)
- DERIVED: 1,024 nibbles per chip / 32 patterns = 32 nibbles (16 bytes) per pattern at most. With 16 time entries and 16 pitch entries this is too small for 6 bits of pitch plus accent and slide per note unless fields are packed, so the on-chip encoding is an open question. The nibble-level format was not found in any source I could read; the db303 document and the ROM itself are where to look.

### 5.4 Power-up, battery backup, factory state

- RAM is kept alive by the main batteries, also with the power switch off. Keep batteries fitted when using an adaptor. Memory survives a battery change completed "within one minute". (owner's manual, ROLAND)
- Write-protect on power-down: a decoder (IC2, 4556) runs from the backup rail and a transistor network holds write-enable inactive. (sequencer.de thread, ANECDOTAL)
- There is no factory pattern set. After memory loss the RAM is random: random patterns and tracks. (tinyloops; sequencer.de; ANECDOTAL)
- Switching on: sequencer stopped, patterns retained. (Lemus guide, FIRMWARE)
- Battery-check LED flashes when cells are low. (owner's manual)

---

## 6. Modes, buttons, quirks

Mode switch: TRACK WRITE, TRACK PLAY, PATTERN PLAY, PATTERN WRITE. Within PATTERN WRITE: NORMAL (FUNCTION), PITCH MODE, TIME MODE.

| Behaviour | Detail | Source | Confidence |
|---|---|---|---|
| Pitch entry | PITCH MODE, then keys in playing order; DOWN/UP held for octave. BACK steps back one note. FUNCTION returns to normal mode. | owner's manual | ROLAND |
| Time entry | TIME MODE, then per step: note (DOWN key), tie (UP key), rest (ACCENT key); no sound; returns to NORMAL automatically after the last step | owner's manual; MusicRadar | ROLAND |
| Accent / slide entry | In PITCH MODE with sequencer stopped: hold WRITE/NEXT (TAP) to hear the current note and press ACCENT or SLIDE (toggle) or DOWN/UP; release to advance | owner's manual; tinyloops | ROLAND |
| Tap write | FUNCTION, RUN/STOP, then PATTERN CLEAR starts a metronome: one click per eighth note (per quarter in triplet mode), low click = step 1. Tap TAP in time; a note lasts while TAP is held. Holding a pattern selector while tapping makes every note sustain to the next (no rests). Taps are quantised; must be within one measure; after the measure the pattern loops. PATTERN CLEAR while running clears timing and keeps pitches. | owner's manual; Lemus guide; [rv0](https://rv0.be/articles/td3-bugs-thoughts/) | ROLAND |
| RUN before time data exists | RUN/STOP does nothing audible until timing has been entered | MusicRadar | ANECDOTAL |
| Mode keys locked while running | NORMAL/PITCH/TIME changes only work while stopped | tinyloops | ANECDOTAL |
| Pattern switching | A newly selected pattern starts at the first step of the next measure; with a chain, only after the whole chain ends | owner's manual | ROLAND |
| Group switching | Pattern group cannot change while running | Lemus guide | FIRMWARE |
| Pattern chaining | Press two selectors together within the same block (1-4 or 5-8): plays all patterns from the lower to the higher number in order and loops (1+3 plays 1, 2, 3). Not across blocks, not descending, no gaps. Indicators flash in turn. Chains of 2-4 patterns. | owner's manual; Lemus guide; tinyloops | ROLAND |
| Transpose in pattern play | Hold PITCH MODE + key shifts the pattern by the interval above C; PITCH MODE alone shows the current shift on the key LEDs. The manual also carries a note saying shift cannot be done in PATTERN PLAY. | owner's manual; Lemus guide | ROLAND (self-contradictory) |
| Last-key transposition quirk | In pattern play the pattern plays transposed by the last note key pressed unless the pattern is reselected | Lemus guide | FIRMWARE |
| Tuning note | Hold PITCH MODE, press A, then TAP: each TAP sounds A. Holding TAP in pattern play gives a sustained pitch. | Lemus guide; tinyloops | FIRMWARE |
| TAP during pattern play | Manual says do not press it | owner's manual | ROLAND |
| Changing mode while running | Manual: stop and press CLEAR/RESET before changing mode "or improper operation may occur". Recovery from a confused state: power off and on, TRACK PLAY, BAR RESET, then change mode. | owner's manual; Lemus guide | ROLAND / FIRMWARE |
| Track play: track selector while running | Takes effect only when the current track reaches D.C.; the new track then starts from bar 1 without a gap | owner's manual; tinyloops | ROLAND |
| Track play: D.S. | Jumps to the segno bar after the current bar; pressed during the D.C. bar it goes to the segno bar, not bar 1; pressed before the segno it skips ahead. tinyloops reports erratic results. | owner's manual; tinyloops | ROLAND |
| Track play: show shift | Hold PITCH MODE to see each bar's key shift on the LEDs | [rv0](https://rv0.be/articles/td3-bugs-thoughts/); tinyloops | ANECDOTAL |
| Track write | BAR RESET, RUN (loops the current bar's pattern), select pattern (and shift), WRITE/NEXT stores and advances; D.C. on the last bar; no step back | owner's manual; tinyloops | ROLAND |
| Insert / delete | FUNCTION + INS (D# key) / DEL (C# key) in TRACK WRITE; D.C. moves with the bars, the segno does not; not at or after D.C. | owner's manual; Lemus guide | ROLAND |
| Chain in track write | A chain may be written; it is stored as individual bars | tinyloops | ANECDOTAL |
| PATTERN CLEAR mid-bar while slaved | In NORMAL mode the sequencer stays in step with the master; in PITCH or TIME mode it restarts from step 1 and loses sync | tinyloops | ANECDOTAL (flagged there as undocumented) |
| Test / diagnostic modes | None found. Neither the service-note digest nor any firmware-based source mentions a power-on key combination. The TB-03's "hold key + power on" reset is a TB-03 feature. | - | open |

---

## 7. DIN sync

| Item | Value | Source | Confidence |
|---|---|---|---|
| Direction | Input only. The DIN socket has a switch contact: inserting a plug disconnects the internal tempo clock and run/stop and substitutes the external signals | [Wikipedia DIN sync](https://en.wikipedia.org/wiki/DIN_sync); Schmidt | MEASURED / ANECDOTAL |
| Unofficial output | A partly inserted plug leaves the internal clock connected, giving a sync output | Wikipedia DIN sync | ANECDOTAL |
| Pin 1 | Run/stop: 0 V stop, +5 V run | Wikipedia DIN sync; Devil Fish manual | EXPERT |
| Pin 2 | Ground (through a 22 Ohm resistor in the TB-303) | Devil Fish manual | EXPERT |
| Pin 3 | Clock, 24 ppqn, 0/+5 V (TTL-compatible), step on the rising edge | Wikipedia DIN sync | EXPERT |
| Pins 4, 5 | Roland convention: 4 = reset/start, 5 = fill-in. The manual says the master can trigger D.S. jumps on the TB-303 (not from a TR-808), which implies one of these pins is read; which one was not confirmed | Wikipedia DIN sync; owner's manual | uncertain |
| Start timing | Roland masters reset the clock on the run rising edge and issue the first clock about 9 ms later (TR-808 service notes) | Wikipedia DIN sync | ROLAND (TR-808) |
| Slaved operation | The TB-303's own RUN/STOP key is disabled; tempo, start and stop come from the master. TEMPO knob has no effect. | [tinyloops](https://www.tinyloops.com/tb303/track_play.html); owner's manual | ROLAND / ANECDOTAL |
| Start position | Starts from the top of the pattern; press CLEAR/RESET (BAR RESET) first so a track starts at bar 1. No continue: restarting after a mid-song stop from the master's STOP/CONTINUE does not stay in sync. | owner's manual | ROLAND |
| Compatible masters listed | TR-606, TR-808, CR-8000, CSQ-600, MC-4, EP-11 | owner's manual | ROLAND |
| Jitter when slaved | Same as internal: gate edges quantised to the 1.8 ms interrupt (section 3.3) | Schmidt | MEASURED |

---

## 8. CV / Gate and audio jacks

| Item | Value | Source | Confidence |
|---|---|---|---|
| CV OUT | 1 V/octave, +1 V to +5 V, mini-jack, op-amp buffered; follows slides (the slewed CV is output) | owner's manual; Devil Fish manual | ROLAND |
| CV OUT, other readings | "+1 V to +6 V" in an OCR of the service notes; the TB-03 reissue outputs -1 V to +7 V | [service notes](https://www.manualslib.com/manual/3378574/Roland-Tb-303.html); [TB-03 manual](https://static.roland.com/assets/media/pdf/TB-03_eng03_W.pdf) | see section 9 |
| GATE OUT | 0 V / +12 V, mini-jack, via diode and 1 kOhm; follows the internal gate including held gates across slides | owner's manual; Devil Fish manual | ROLAND |
| Inputs | No gate, CV-in is not listed in the manual's jack list (Whittle refers to an original CV In socket inside the context of the Devil Fish); no accent or slide inputs | Devil Fish manual | uncertain |
| OUTPUT | 1/4 inch, 10 kOhm | owner's manual | ROLAND |
| HEADPHONE | Stereo jack, 8-30 Ohm phones | owner's manual | ROLAND (OCR) |
| MIX IN | 1/4 inch, 100 kOhm, unity gain to output | owner's manual | ROLAND |

---

## 9. Disagreements between sources

1. **Release year.** Roland's history page, Wikipedia and MusicRadar say 1981. The TB-03 manual, MAME, Zoe Blade and a 1998 synth-diy post say 1982; the first service notes are dated February 1982 and the E&MM first-look review is from 1982. Likely: shown in 1981, shipping from late 1981 or early 1982.
2. **Gate length of a 1/16 step.** Whittle (and Zoe Blade): 3.5 of 6 clocks (58 %). Schmidt's logic-analyser data: nominal 3 of 6, measured 50-56 %. antto's audio measurement: 50.6 %, and he explicitly rejects 7/5. The measured sources favour about 50 % plus interrupt jitter.
3. **Slide into a rest.** Firmware analysis (dfl) and the manual: gate drops at the normal point and no glide is heard. OS-303 (a replacement CPU) held the gate for the full step until this was reported.
4. **Tie after a rest.** dfl: the firmware converts the rest into a note. djphazer: the original does not allow a tie after a rest. tinyloops: "does not make sense".
5. **Triplet step count.** Selecting triplet mode sets 12 steps; maximum is 15. tinyloops and the Lemus guide each quote both numbers in different places.
6. **Transpose in pattern play.** The owner's manual both describes it and says it cannot be done; emulation of the ROM shows it works, with a "last key pressed" side effect.
7. **CV range.** Manual: +1 to +5 V. Service-notes OCR: +1 to +6 V. Whittle: 1-5 V internal, 1-4 V within a pattern. DAC theoretical span 0-5.25 V. One user measured 5 V maximum.
8. **Track capacity.** "7 tracks x 64 measures" versus "256 measures maximum". Resolved by the overflow rule in section 5.2, but the manual's phrasing reads as a contradiction.
9. **Number of pitch entries per pattern.** antto: at most 16 notes. rv0: the TD-3's 16-note cap is "a wrong implementation choice" compared with the original, which lets pitch entry run on. tinyloops: 48 random pitches after power-on, only 16 usable.
10. **CPU details.** Clock 454,545 Hz (MAME) versus 440 kHz maximum (Schmidt). ROM "2000 bytes" (Zoe Blade, from the NEC catalogue) versus 2,048 bytes (dump).
11. **Launch price.** £215, £234, £238 and £185-199 all appear.
12. **Slide line onset wording.** Whittle: slide goes high one 1/16 after the start of the "slid note" (the flagged one). Schmidt: slide goes high at the start of the "slid step" (the destination). Same instant, different naming; spec text must define terms.
13. **Headphone impedance and tuning range.** OCR readings conflict (8-30 vs 80-300 Ohm; +-500 vs +-700 cents). Needs a clean scan.
14. **Slide across a tie / same pitch on clones.** Clones differ (fragmented notes, missing slides); the original always merges into one gate. (rv0 citing antto)

---

## 10. Pattern notation and test fixtures

### 10.1 Community notation

- Roland's manual supplies a "writing table": a row of pitches in playing order and a row of time symbols per step. (owner's manual)
- The common "acid pattern sheet" was designed by Dan Gendreau in 2011 and first distributed via peff.com: a 16-column grid with rows for note name, transpose (up / down), accent (A), slide (S) and time (note, tie, rest), plus knob positions. Described in an Organised Sound paper. ([Cambridge core reader](https://core-cms.cambridgecore.org/core/product/1FE37195243684AD6B6912FAE99E99E0/core-reader))
- Symbols seen: filled circle = note, open circle = tie, dash = rest; U / D = octave up / down; A, S, AS. ([Matrixsynth](https://www.matrixsynth.com/2010/11/november-acid-pattern.html))
- antto's shorthand: PM (pitch mode) list and TM (time mode) list, with G = new note, O = continue, - = rest, and UDAS flags per pitch. ([KVR](https://www.kvraudio.com/forum/viewtopic.php?p=3989449))
- Two notations coexist: "303 style" (pitch list + time list, ties as time data) and "x0xb0x / TB-3 / plugin style" (one row per step, long notes written as same-pitch slides). acidvoice.com publishes each famous pattern in both forms (images only). ([acidvoice](https://www.acidvoice.com/tb_303_famous_patterns_2.php))
- A plain-text exchange format: one step per line, `pitch gate slide accent`, for example `c-3 1 0 1`. ([JonDent blog](https://djjondent.blogspot.com/2020/04/famous-303-bassline-patterns-page-1.html))

### 10.2 Public patterns usable as fixtures

All are community transcriptions, **not verified against the records or a real unit** (ANECDOTAL). Source for all: [JonDent, Famous 303 Bassline Patterns](https://djjondent.blogspot.com/2020/04/famous-303-bassline-patterns-page-1.html). Octave digits are the source's own and do not map to the TB-303's DOWN/base/UP octaves without a decision by the spec author.

**A. Josh Wink, "Higher State of Consciousness"** (134 BPM, square). 16 notes, no ties or rests. Exercises accent on every step and slide chains.

| Step | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Note | G2 | G3 | G2 | G2 | G2 | G2 | B2 | G2 | B2 | G2 | G2 | B2 | G2 | G2 | G2 | B2 |
| Accent | A | A | A | A | A | A | A | A | A | A | A | A | A | A | A | A |
| Slide | S | | S | S | | | | | | S | | | S | S | | |

**B. Fast Eddie, "Acid Thunder"**, given in both notations, which makes it a good test that the tie form and the same-pitch-slide form produce identical gates.

- 303 form, time row: N T N N T T N T T N T N N T N T. Pitch list: D#, F# (accent), E, G (accent), C' , B, D, D#.
- Step form: D#(S) D# F#(A) E(S) E(S) E G(S,A) G(S) G C'(S) C' B D(S) D D#(S) D#.

**C. Phuture, "Acid Tracks"**: 8 notes, all plain notes: B, B, C, C', C, D#, D#, C'. (Octaves, accents and slides not given in text; the paper above notes several competing transcriptions.)

**D. DJ Tim & Misjah, "Access"** (134 BPM, square): steps 1-16: A2, rest, A2, A3, A2 (accent), A2, A2, rest, A2, A2, A3, A2, rest, A2, A2, rest. Exercises rests and the pitch/time pairing.

**E. Hardfloor, "Funalogue"**: four 12-step patterns chained in pairs; exercises step count 12 and chaining. Pattern A first half: A1(S,A) A1(S) A1 A1(S) D3(S) D3 E3(S) E3 E3 G3(S,A) G3 D3.

### 10.3 Synthetic fixtures (DERIVED from the rules above)

These are not from any source; they are minimal cases a test suite should include, with the expected result according to the evidence in sections 3-5.

| Fixture | Data | Expected |
|---|---|---|
| Pairing | Pitches C D E F; time N N R N | C, D, rest, E; F never played |
| Under-filled pitches | Clear RAM to known values, write 2 pitches, time N N N N | Notes 3 and 4 play whatever was already in pitch slots 3 and 4 |
| Tie | Pitch C; time N T T R | One gate from step 1 to the normal gate-off point in step 3 |
| Slide | C (slide), G; time N N | One continuous gate across steps 1-2, pitch latched to G at step 2 start and slewed; gate off at normal point in step 2 |
| Slide into rest | C (slide); time N R | Gate off at the normal point in step 1; no glide |
| Same-pitch slide | C (slide), C; time N N | Identical gate to "C; N T" |
| Wrap slide | 1-step pattern, C (slide) | Gate never drops while looping |
| Accent + tie | C (accent); time N T T | Accent line high for the whole note |
| Octave flags | C' + DOWN; C + UP + DOWN | Same CV as plain C (2.0 V); C one octave down (1.0 V) |
| Triplet | Triplet mode, 12 steps of notes | 8 clocks per step, gate 5 clocks |
| Chain | Hold 1 + 3 | Plays 1, 2, 3, loops |

---

## 11. Table of numeric values

| Quantity | Value | Source | Confidence |
|---|---|---|---|
| Sync / clock resolution | 24 ppqn | Schmidt; Wikipedia DIN sync | MEASURED |
| Clocks per step, normal | 6 | Schmidt; Whittle | MEASURED |
| Clocks per step, triplet | 8 | Schmidt | MEASURED |
| Gate on, normal step | 3 clocks nominal, 49.96-55.8 % measured | Schmidt | MEASURED |
| Gate on, normal step (alt.) | 3.5 clocks = 7/12 | Whittle | EXPERT |
| Gate on, normal step (audio) | 0.506 of a step at 40 BPM | antto | MEASURED |
| Gate on, triplet step | 5 of 8 clocks | Schmidt | MEASURED |
| CPU timer interrupt period | 1.8 ms (1.6-2.0) | Schmidt; service notes | MEASURED / ROLAND |
| Clock rise to gate on | 0.8-3.3 ms, mean 2.06, SD 0.74 | Schmidt | MEASURED |
| Clock fall to gate off | 2.25-5.45 ms, mean 3.51, SD 0.75 | Schmidt | MEASURED |
| Interrupt to gate on | 0.917-1.062 ms | Schmidt | MEASURED |
| Interrupt to gate off | 2.3-2.4 ms | Schmidt | MEASURED |
| Pitch/accent latch strobe | about 44 us per new note; 8.75 us low pulse inside a slide run | Schmidt | MEASURED |
| Firmware lag behind clock | 1.6 ms | Lemus | FIRMWARE |
| Tempo range | 40-300 BPM | owner's manual | ROLAND |
| Tempo clock period at max | 8 ms (7-9) | service notes via Lemus | ROLAND |
| CPU clock | 454,545 Hz modelled; 440 kHz max rating | MAME; Schmidt | FIRMWARE |
| ROM size | 2,048 bytes | MAME; Lemus | FIRMWARE |
| External RAM | 3 x 1024 x 4 bit = 3,072 nibbles | MAME; Zoe Blade | FIRMWARE |
| CPU internal RAM | 96 nibbles | Zoe Blade (NEC catalogue) | documented |
| Patterns | 64 (4 x 2 x 8) | owner's manual | ROLAND |
| Steps per pattern | 1-16 normal; up to 15 triplet (12 default) | owner's manual | ROLAND |
| Chain length | 2-4 patterns within a block of four | owner's manual; tinyloops | ROLAND |
| Tracks | 7; 64 measures each; 256 max contiguous | owner's manual | ROLAND |
| Key shift | 0 to +12 semitones | owner's manual; Lemus | ROLAND |
| DAC | 6 bit, 5.333 V reference, 1/12 V per code | Analogue Heaven; KVR | EXPERT |
| CV OUT | +1 to +5 V, 1 V/oct | owner's manual | ROLAND |
| CV at left C key | 2.0 V (65.41 Hz) | Whittle; owner's manual (32' remark) | EXPERT |
| A key tuning | 110 Hz at centre | service notes via Lemus | ROLAND |
| Gate OUT | 0 / +12 V via diode + 1 kOhm | owner's manual; Whittle | ROLAND |
| Slide slew RC | about 100 kOhm x 0.22 uF (tau = 22 ms, derived) | Whittle | EXPERT |
| DIN levels | 0 / +5 V; pin 1 run, pin 2 gnd (22 Ohm), pin 3 clock | Wikipedia; Whittle | EXPERT |
| DIN start delay (masters) | 9 ms run-to-first-clock | TR-808 service notes via Wikipedia | ROLAND |
| Dimensions / weight | 300 x 146 x 55 mm; 1.0 kg | owner's manual | ROLAND |
| Supply | 6 V (4 x 1.5 V) or DC 9 V; 80-120 mA | owner's manual | ROLAND |
| Memory hold during battery change | 1 minute | owner's manual | ROLAND |
| Units produced | about 10,000 | Roland | ROLAND |

---

## 12. Open items for a follow-up pass

1. Read `dfl/db303/docs/tb303-sequencer.md` and the ROM itself for: RAM format, exact gate-off clock edge, pitch-latch-to-gate order, tie/rest edge cases, behaviour of both octave flags, any hidden key combinations.
2. Clean scan of the owner's manual specification page and the CV/gate figure (gate timing diagram with slide) and Table 1 (CV per note).
3. Service notes: DIN socket wiring (are pins 4/5 connected?), switch-matrix and LED-matrix diagram for scan order.
4. Tempo-clock duty cycle (needed to reconcile Whittle and Schmidt).
5. Key and LED scan rate; minimum key press time.
6. KVR Open303 thread posts by antto and rv0 with recordings (several pages could not be fetched).

---

## 13. Bibliography

Primary / measurement / firmware

- Julian Schmidt, "Analysis of the uPD650C-133 CPU timing" (Sonic Potions). http://sonic-potions.com/Documentation/Analysis_of_the_D650C-133_CPU_timing.pdf
- Robin Whittle, "TB-303 slide and gate timing". https://www.firstpr.com.au/rwi/dfish/303-slide.html
- Robin Whittle, Devil Fish manual. https://www.firstpr.com.au/rwi/dfish/Devil-Fish-Manual.pdf
- MAME driver `roland_tb303.cpp` (hap). https://github.com/mamedev/mame/blob/master/src/mame/roland/roland_tb303.cpp
- Lemus ro-mono-303 (emulator running the ROM): https://lemusdev.org/ro-mono-303 , guide https://lemusdev.org/ro-mono-303/guide , repo https://github.com/lemus-dev/lemus
- OS-303 issue 4, firmware comparison by dfl. https://github.com/djphazer/OS-303/issues/4 ; repo https://github.com/djphazer/OS-303
- JC303 PR 53 and PR 77 (dfl). https://github.com/midilab/jc303/pull/53 , https://github.com/midilab/jc303/pull/77
- dfl/db303 sequencer spec (NOT READ). https://github.com/dfl/db303/blob/main/docs/tb303-sequencer.md
- KVR Open303 thread: antto on gate ratio and accent https://www.kvraudio.com/forum/viewtopic.php?p=4109743 ; pitch/time rules https://www.kvraudio.com/forum/viewtopic.php?p=3989449 ; DAC and latch https://www.kvraudio.com/forum/viewtopic.php?p=7444782

Roland documents

- TB-303 Owner's Manual, OCR text. https://archive.org/stream/synthmanual-roland-tb-303-owners-manual/rolandtb-303ownersmanual_djvu.txt ; PDF https://ia802805.us.archive.org/23/items/synthmanual-roland-tb-303-owners-manual/rolandtb-303ownersmanual_text.pdf
- TB-303 Service Notes (ManualsLib). https://www.manualslib.com/manual/3378574/Roland-Tb-303.html
- TB-03 Owner's Manual. https://static.roland.com/assets/media/pdf/TB-03_eng03_W.pdf
- Roland, "The 303 Story". https://www.roland.com/us/promos/303day/

Reference and community

- Zoe Blade notebook: https://notebook.zoeblade.com/TB-303.html , https://notebook.zoeblade.com/UPD650.html
- Wikipedia: https://en.wikipedia.org/wiki/Roland_TB-303 , https://en.wikipedia.org/wiki/DIN_sync , https://en.wikipedia.org/wiki/Tadao_Kikumoto
- tinyloops "Programming the Roland TB-303": https://www.tinyloops.com/tb303/pattern_write.html , https://www.tinyloops.com/tb303/pattern_play.html , https://tinyloops.com/tb303/track_write.html , https://www.tinyloops.com/tb303/track_play.html , https://www.tinyloops.com/tb303/app_manual.php
- rv0, "Behringer TD-3 bugs and thoughts". https://rv0.be/articles/td3-bugs-thoughts/
- TubeOhm / Sonic Potions 303 CPU. https://www.tubeohm.com/sp-303cpu.html
- Analogue Heaven, "Avalon Bassline query". https://analogue.bytenoise.co.uk/message/7942ac8c460799e3ea6681f92d7916f8a6fe3be8
- sequencer.de, TB-303 memory backup thread. https://www.sequencer.de/synthesizer/threads/tb-303-cmos-memory-backup-batterie-lithium-button-cell.120323/
- sequencer.de wiki, Roland DIN Sync. https://sequencer.de/synth/index.php/Roland_DIN_Sync
- x0xb0x manual, pattern play. https://ladyada.net/make/x0xb0x/manual/patternplay/index.html
- lines forum, "Making acid". https://llllllll.co/t/making-acid-303-techniques/36914
- MusicRadar, producer's guide https://www.musicradar.com/news/producers-guide-roland-tb-303 ; 1982 reception https://www.musicradar.com/news/what-they-said-about-the-dance-music-defining-roland-tb-303-when-it-came-out-in-1982
- Sound On Sound, Syntecno TeeBee review. https://www.soundonsound.com/reviews/syntecno-teebee
- synth-diy 1998 post on the TB sequencer. https://synth-diy.org/pipermail/synth-diy/1998-April/010281.html
- "Acid Patterns" (Organised Sound). https://core-cms.cambridgecore.org/core/product/1FE37195243684AD6B6912FAE99E99E0/core-reader
- Pattern collections: https://djjondent.blogspot.com/2020/04/famous-303-bassline-patterns-page-1.html , https://www.acidvoice.com/tb_303_famous_patterns_2.php , https://www.matrixsynth.com/2010/11/november-acid-pattern.html

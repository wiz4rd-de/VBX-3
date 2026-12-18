# Roland TB-303 Owner's Manual — transcription and analysis, pages 1–46

Source: `/mnt/project-files/TB-303_Owners-Manual.pdf` (92 pages, image-only scan). PDF page N = printed page N (page 1 is the cover; printed numbering starts at "2" on the contents page). All page references below are to both.

Conventions used in this report:

- **Verbatim / near-verbatim** manual text is in quotes or in procedure tables. Obvious typos in the manual are kept and flagged `[sic]`.
- `[inference]` marks my reading of something the manual implies but does not state.
- `[unclear]` marks something I could not read with confidence from the scan.
- The manual refers to controls by circled letters. The legend that defines those letters is NOT in pages 1–46 (it is presumably on the "Procedure Table" appendix / later pages). Letters as used in pages 1–46:

| Letter | Control (as named in the text) | First use |
|---|---|---|
| A | POWER SWITCH/VOLUME CONTROL | p8 |
| B | MODE SELECTOR | p9 |
| C | TRACK/PATTERN GROUP SELECTOR | p10 |
| D | TEMPO control knob | p16 |
| E, F | not referenced in pp1–46 (by elimination: probably tone-control section / tuning) `[inference]` | — |
| G | PITCH MODE indicator (LED) | p12 |
| H | PITCH MODE button | p12 |
| I | CLEAR/RESET button (panel legend: `D.C.` / `BAR RESET` / `PATTERN CLEAR`) | p11 |
| J | BATTERY CHECK/RUN indicator (LED, panel legend `RUN ○ BATTERY`) | p9 |
| K | RUN/STOP button | p16 |
| L | FUNCTION button | p13 |
| M | NORMAL MODE indicator (LED) | p8 |
| N | SELECTOR switches (the whole row of 12 lower switches, incl. keyboard naturals, 9, 0, 100, 200) | p9 |
| O | TIME MODE indicator (LED) | p14 |
| P | TIME MODE button | p14 |
| Q | BACK button (panel legend: a segno-like symbol above `BACK`) | p13 |
| R | TAP button (panel legend `D.S.` above, `WRITE/NEXT` below, `TAP` underneath) | p13 |

Typos in letter references: p28 step 14 says "CLEAR/RESET button (L)" — should be (I). p46 §4 step 1 says "MODE selector (N)" — should be (B). p46 §5 step 3 says "CLEAR/RESET button (K)" — should be (I).

---

## 1. Document structure (p2, Contents)

| Section | Printed page |
|---|---|
| BATTERY REPLACEMENT AND PRECAUTIONS | 2 `[sic — actually p3]` |
| **INTRODUCTION** 1 Bass and the TB-303 | 4 |
| 2 The basic idea behind the TB-303 | 4 |
| **BASIC COURSE** 1 Connection and initial settings | 7 |
| 2 Writing and playing a bass line (Part 1) | 9 |
| **INTERMEDIATE COURSE** 1 The tone control section and tuning | 33 |
| 2 Writing the length of the notes (alternative method) | 35 |
| 3 Writing and playing a bass line (Part 2) | 38 |
| 4 To write your own bass lines | 49 |
| **ADVANCED COURSE** 1 Useful functions of the track | 69 |
| 2 Applied method of the TB-303 | 73 |
| TROUBLE SHOOTING | 81 |
| SOUND RANGE TABLE | 88 |
| SPECIFICATIONS | 89 |

Pages 1–46 therefore cover: cover, contents, notes, introduction, the whole Basic Course, and Intermediate Course sections 1, 2 and most of 3 (up to "B. HOW TO CORRECT", item 5 step 6). Not in this half: step-number setting, triplets, DEL/INS, track advanced functions, sync/CV/gate detail, sound range table, specifications.

The manual repeatedly refers to a separate **"PROCEDURE TABLE"** ("Operate whilst looking at the Procedure Table as an appendix", p9) with named sections `WRITING BASS PATTERNS`, `WRITING THE PITCH`, `CHECKING THE PITCH`, `SELECTING THE STEP MODE`, `SETTING THE STEP NUMBER(S)`, `WRITING THE LENGTH OF NOTE`, `CHECKING THE LENGTH OF NOTE`, `PLAYING A BASS PATTERN`, `WRITING INTO A TRACK`, `PLAYING A BASS LINE`. It is not within pages 1–46; check whether pages 47–92 contain it. A "CHORD SHIFT SCALE" appendix is also referenced (p27).

---

## 2. Important notes, power, battery, memory backup (p3)

**LOCATION**
- "Operating the TB-303 near a neon or fluorescent lamp may cause noise interference. If so, change the angle of the TB-303."
- "Avoid using the TB-303 in excessive heat or humidity or where it may be affected by direct sunlight or dust."

**POWER SUPPLY**
- "When using an AC adaptor, use only a BOSS ACA100 or ACA220, 240 depending on your country's voltage system."

**CLEANING**
- "Use a soft cloth and clean only with a neutral detergent. DO NOT USE SOLVENTS SUCH AS PAINT THINNER."

**BATTERY REPLACEMENT AND PRECAUTIONS**
- "Replace the batteries with a complete set of new batteries when the BATTERY CHECK indicator flashes, signalling a drop in voltage, or if the sound becomes inferior."
- "Replace with four 1.5v dry cell batteries (UM-2)." (Diagram: battery door on underside, "UM-2 × 4". UM-2 = C cells.)
- "The TB-303 features a non-volatile memory, which will retain patterns when switched OFF. It relies on its batteries for a backup circuit to protect these memories."
- "If the batteries are changed within one minute, the memory will hold the DATA."
- "Be sure to keep the batteries in the housing, even when using an AC adaptor. Then, if the AC adaptor is disconnected, operation immediately changes to battery, allowing continued performance."

Replica implications: memory persists across power-off; the RUN/BATTERY LED doubles as a low-battery warning by **flashing**; memory loss occurs if batteries are out more than about one minute (a replica may expose this as an explicit "memory reset").

---

## 3. Introduction and concept (pp4–6)

p4: "The TB-303 is an automatic Bass machine which can memorize the Bass line of a musical piece and replay it automatically."

p4 §2: "In order to memorize a Bass line, divide it into each measure (pattern) and memorize one pattern at a time. Each 'pattern' can remember various musical factors, such as 'pitch', 'length of not' `[sic]` and 'accent', individually. After memorizing several patterns, these patterns may be joined in order to produce the Bass line of a musical piece. (Fig. 1)"

**Fig. 1 (p5)** — a score split into measures 1, 2, 3…; each measure becomes a pattern, and each pattern is built in three separate layers written in this order: `● Pitch` (note heads only, no rhythm) → `● The length of Note` (rhythm) → `● Accents/Slides`. Patterns are then chained 1, 2, 3… into the bass line. This is the manual's statement of the data model: **pitch list, time list, and accent/slide attributes are separate layers**.

**A. PITCH (p5)**
1. HOW TO MEMORIZE PITCH — "Press the key switches on the panel, in order, for one pattern."
2. KEY SWITCHES AND RANGE — "The key switches have only one octave on the panel, but actually you can play four octaves by using the transpose switches. Then by using these additional switches, the TB-303 can easily cover the essential range of an electric or acoustic bass."
   - `[ambiguity]` "four octaves": the 13-key keyboard (C–C') with TRANSPOSE DOWN / UP gives three shifted octave positions; the "four octaves" claim presumably counts the pattern-shift (key transposition) in track/pattern-play, or both transposes together. Resolve against the SOUND RANGE TABLE (p88, other half).

**B. THE LENGTH OF NOTE (p5)**
- "By pressing the correct combination of the switches labelled [●♪] [○♪ tie] and [— rest symbol], the rhythm for one pattern can be memorized. The use of sixteenth notes as the basic writing tool allows highly technical bass lines to be written into memory, while slower timings can be achieved by using combinations of this basic unit (e.g. quarter note = four tied sixteenths)."

**C. ACCENT (p5)**
- "After memorizing the pitch and length of note (rhythm), particular features of BAss `[sic]` instruments, like accent or portamento (slide), can be written into memory where needed."
- HOW TO MEMORIZE ACCENT OR PORTAMENTO — "Whilst calling back the memorized pattern, place the accent or slide against the required note by using the switches."
- "One complete Bass PATTERN has now been written into memory."

**D. COMPLETING THE BASS LINE (p6)**
- "After memorizing several patterns, complete the Bass line for a piece of music by combining these patterns."
- HOW TO MEMORIZE THE BASS LINE — "To memorize the Bass line, simply select each measure, in turn, and write them into the memory. One pattern can be chosen several times, and can also be transposed into any other key. Consequently, if the Bass line is simply a repetition of one pattern, or only a transposition of that pattern, then you only need to write one pattern into memory (Fig. 2)."
- **Fig. 2**: a C-major bar (C E G E quarter notes approx.) with "Memorize this parttern `[sic]` only"; bars 2 and 3 are the same pattern "Shifting up a perfect fourth" (F) and "Shifting up a perfect fifth" (G).

**E. CREATING A SOUND (p6)**
- "The TB-303 cannot memorize the tone colour, but can make a Bass sound, just like a synthesizer, by using the TONE CONTROL SECTION."  → **knob positions and waveform are never stored in memory.**

**F. HOW TO USE THIS MANUAL (p6)** — "The switches and control knobs have several functions, so operating the TB-303 may seem a little complicated…"

---

## 4. Panel inventory — every printed legend (from panel drawings on pp8, 10, 12, 14, 16, 17, 23, 24, 40 and close-ups)

### 4.1 Rear edge (legends printed along the top of the panel with ▲ arrows pointing to the rear-panel items)
Left to right: `MIX IN` · `WAVEFORM` (with sawtooth symbol to the left of the ▲ and square-wave symbol to the right; a slide switch) · `SYNC IN` · [tone knobs] · `CV` · `GATE` · `HEADPHONE` · `OUTPUT` · `DC 9V`.

Rear-panel jack order as drawn on p7 (viewed from the rear, left→right): AC adaptor jack (square), Output jack, Headphone jack, then two smaller jacks (GATE, CV by correspondence with the top legends `[inference]`).

### 4.2 Top row — tone control section (six small knobs, each with an 11-tick scale, no numbers)
`TUNING` · `CUT OFF FREQ` · `RESONANCE` · `ENV MOD` · `DECAY` · `ACCENT`. Logos: `Roland` (left), `Bass Line` (right).

### 4.3 Second row
- `TEMPO` knob (large), scale ends labelled `SLOW` (ccw) and `FAST` (cw).
- `[TRACK] PATT. GROUP` rotary selector — 7 positions. Printed scale: boxed track numbers `1`–`7` with bracketed Roman pattern-group numerals: positions **1 and 2 = group I**, **3 and 4 = group II**, **5 and 6 = group III**, **7 = group IV**. ("TRACK" is printed in a box, matching the boxed track numbers; "PATT. GROUP" is plain, matching the plain Roman numerals.)
- `MODE` rotary selector — 4 positions, top to bottom: `• [WRITE]` and `• [PLAY]` bracketed as `[TRACK]`; `• PLAY` and `• WRITE` bracketed as `PATTERN`. Order clockwise-from-bottom: PATTERN WRITE, PATTERN PLAY, TRACK PLAY, TRACK WRITE.
- `TB-303` / `Computer Controlled`.
- `VOLUME` knob (large), with `POWER SW OFF` at the ccw end and `MAX` at the cw end (power switch is integrated in the volume pot; turning clockwise from OFF switches on).

### 4.4 Lower section — buttons, LEDs
Left block:
- Small button under legends `D.C.` (italic, boxed) `BAR RESET` (boxed) and `PATTERN CLEAR` — the manual calls it the **CLEAR/RESET button (I)**. No LED.
- `RUN ○ BATTERY` — one LED (J) between the words; below it the large **RUN/STOP** button (K), legend `RUN/STOP` beneath.

Mode block:
- `PITCH MODE` — LED (G) above a small button (H); printed white-on-black.
- `FUNCTION ○` — button (L) with LED (M) labelled `NORMAL MODE` beside it. Beneath the FUNCTION button is an inverse (white-on-black) legend `BAR` `[the box is small; reading "BAR" is consistent across all close-ups]`.

Keyboard / selector block (13 key-switches, one octave C–C):
- Note legends above: `C  C#  D  D#  E  F  F#  G  G#  A  A#  B  C`.
- Eight white-key switches (C D E F G A B C'), each with an LED above it. Under them, a black band `PATTERN 1 2 3 4 5 6 7 8`, and below that `SELECTOR` with inverse numerals `1 … 8`.
- Five black-key switches (C#, D#, F#, G#, A#), each with an LED. The C# key also carries the legend `DEL` and the D# key `INS` (printed at the foot of those black keys and repeated in the SELECTOR row between 1–2 and 2–3). (DEL/INS functions are not explained in pp1–46.)
- The upper C is referred to in writing tables as "C'" (p12: "There are two 'C' keys on the keyboard, the upper 'C' is marked 'C'".) In the tables on p39 it is printed as `C` with a small raised triangle/tick.

Time-mode block (four switches to the right of the keyboard, each with an LED above):
- Header `TIME MODE` with LED (O) and, at far right of that header row, the small **TIME MODE button (P)**.
- Top legends (time-mode meanings), left→right: `● ♪` (note) | `○ ♪` with tie mark (tie/sustain) | `— 𝄿` (rest) | [TIME MODE button].
- Middle band legends (pitch-mode meanings): `TRANSPOSE` spanning `DOWN` | `UP`; then `ACCENT`; then `SLIDE`.
- Bottom legends: switch 1: `STEP`, selector number `9`; switch 2: triplet symbol (three notes bracketed "3"), selector number `0`; switches 3 and 4: `A` | `B` over `PATT. SECTION`, selector numbers `100` and `200`.

So each of those four switches has up to four roles:

| Switch (selector no.) | Normal-mode role | Pitch-mode role | Time-mode role | Other legend |
|---|---|---|---|---|
| `9` | — | TRANSPOSE DOWN (hold + key) | ● note (start a new note on this 16th step) | `STEP` (step-number function; later pages) |
| `0` | — | TRANSPOSE UP (hold + key) | ○ tie (sustain previous note through this step) | triplet symbol (later pages) |
| `100` | PATT. SECTION A select | ACCENT (while holding TAP) | — rest | — |
| `200` | PATT. SECTION B select | SLIDE (while holding TAP) | (not used in pp1–46) | — |

Right block:
- `BACK` small button (Q) with a segno-like symbol printed above it.
- Large **TAP button (R)**: `D.S.` (italic, boxed) above, `WRITE/NEXT` (boxed) below, `TAP` beneath.

### 4.5 LEDs — complete list visible in pp1–46
RUN/BATTERY (J); PITCH MODE (G); NORMAL MODE (M); TIME MODE (O); 13 key-switch LEDs (8 white + 5 black); 4 LEDs over switches 9, 0, 100, 200.

---

## 5. Connections (p7)

- **Output Jack — to amplifier** (guitar amplifier, or audio amplifier + speakers).
- **HEADPHONE JACK** — "(When using headphones, do not connect anything to the output jack). ● Use stereo headphones (impedance 8Ω~30Ω)". `[inference: plugging into OUTPUT disables or degrades the headphone output; the manual does not say which.]`
- **AC Adaptor Jack** — "● Connect an AC adaptor to this jack ● Use only a BOSS ACA-100 or equivalent".
- Note: "Firstly, we should mention that when monitoring a bass sound through headphones, quite often the pitch will appear incorrect. This occurs whenever a bass sound is produced so close to the eardrum. To avoid this you might try altering the TONE CONTROLS, otherwise you will have to use a loud speaker."

MIX IN, SYNC IN, CV, GATE are not explained in pp1–46 (see Advanced Course, p73+).

---

## 6. Initial settings and power-on state (p8)

1. "Complete the connections as instructed in A. CONNECTIONS on page 7."
2. "Turn on the POWER SWITCH/VOLUME CONTROL (A) (clockwise)."
   Power-on LED state shown:
   - "The NORMAL MODE indicator (M) lights up."
   - "One of the SELECTOR SWITCHES 1 to 8 flashes."
   - "One of the SELECTOR SWITCHES 100 to 200 is lit."
   (i.e. at power-on the unit is in NORMAL MODE with a current pattern 1–8 shown **flashing** and the current section A/B shown **steady**. In the drawing, LED 1 flashes and LED 100 is lit. `[inference: which pattern/section is shown at power-on is not stated — "one of".]`)
3. "Set the cotrol `[sic]` knobs on the panel as shown below." Drawing (read from a 300-dpi crop; approximate clock positions): WAVEFORM switch = left (sawtooth); TUNING 12 o'clock; CUT OFF FREQ ≈10; RESONANCE ≈8–9 (low); ENV MOD ≈3; DECAY ≈9–10; ACCENT ≈10–11; TEMPO ≈11; TRACK/PATT GROUP selector at `1`; VOLUME ≈4 o'clock. MODE selector pointer position in this drawing is `[unclear]`.

---

## 7. BASIC COURSE §2 — Writing and playing a bass line, Part 1 (pp9–32)

Sample score (p9, p22): four bars, chords C | Am | Dm | G7, each bar = dotted quarter, dotted quarter, quarter.

**Writing table, bar 1 (C)** — fixture F1:
```
PITCH | C           | E           | G       |
TIME  | ● ○ ○ ○ ○ ○ | ● ○ ○ ○ ○ ○ | ● ○ ○ ○ |      (16 steps)
```
**Writing table, bar 2 (Am)** — fixture F2 (A with a black bar under it = one octave down):
```
PITCH | A(8vb)      | C           | E       |
TIME  | ● ○ ○ ○ ○ ○ | ● ○ ○ ○ ○ ○ | ● ○ ○ ○ |
```

### 7.1 Task 1 — "Write the Bass pattern of the first measure (in C major) into the memory position chosen by the SELECTOR SWITCH (N) marked 1" (pp9–17)

| # | Operation | Result | Operation notes |
|---|---|---|---|
| 1 | "Set the TB-303 according to the instructions in INITIAL SETTINGS (page 8)." | | "Make sure the TB-303 is not running, (the BATTERY CHECK/RUN indicator button (J) is OFF)." |
| 2 | "Set the MODE SELECTOR (B) to PATTERN WRITE." | | "The TB-303 is now ready to write a Bass pattern." |
| | **SELECTING** (p10) | | |
| 3 | "Select GROUP 1 by using the TRACK/PATTERN GROUP SELECTOR (C)" (drawing: pointer at boxed `1`, i.e. group I) | | "Refer to ABOUT THE MEMORY POSITIONS on the next page." |
| 4 | "Select PATTERN SECTION A by pressing the SELECTOR SWITCH (N) marked 100." | "The indicator lights up." (steady) | |
| 5 | "Select PATTERN 1 by pressing SELECTOR SWITCH (N) marked 1." | "The indicator starts flashing." | "Writing switches are selected from the Selector switches (N) 1 to 8." |
| 6 (p11) | "Whilst holding the SELECTOR SWITCH (N) marked 1 down, press the CLEAR/RESET button (I). This clears the chosen memory position of any previous data." | "Refer to the operating note." | "A new Bass pattern can be written into." / "It is not out of order even if other indicators light up when CLEAR/RESET button and FUNCTION button are being pressed." |
| | **WRITING THE PITCH** (p12) | | |
| 7 | "Press the PITCH MODE button (H)" | "The PITCH MODE indicator (G) lights up." | "The TB-303 is ready to accept the pitches." |
| 8 | "According to the 'WRITING TABLE' for PITCH, press the key-switches representing the notes, in order, from left to right." (C, E, G) | "The sound is heard and the indicator illuminates." (the LED of the key pressed) | See "How to use the writing table" below. "If you press the wrong switch, and a) wish to begin again - repeat the operation from 7. b) only need corect `[sic]` one note — refer to 'HOW TO USE THE [symbol]/BACK BUTTON'." |
| 9 (p13) | "Press the FUNCTION button (L)." | "The NORMAL MODE indicator (M) lights up." | "The pitches have now been written into memory, and the TB-303 is in its NORMAL MODE." |
| | **CHECKING THE PITCHES (This can be omitted)** | | |
| 10 | "Press the PITCH MODE button (H)" | "The PITCH MODE indicator (G) lights up." | |
| 11 | "Press the TAP button (R) slowly three times." | "The indicators light up to show the written pitch. The notes are heard in order" | "Whenever you press the TAP button, the sound is heard. • In this case, you must press the button three times because you have written three pitches. If you press the button more than three times, you will hear a random selection of notes. • If you wish to check it again, repeat the operation from 10. • Be sure not to press the key-switches this time, otherwise the pitch you have written will change." RIGHT → go to 12; WRONG → "Repeat the operation from 7". |
| 12 (p14) | "Press the FUNCTION button (L)." | "The NORMAL MODE indicator (M) lights up." | "Once again the TB-303 is in NORMAL MODE." |
| | **WRITING THE LENGTH OF NOTE** | | |
| 13 | "Press the TIME MODE button (P)." | "The TIME MODE indicator (O) lights up." | "The length of note can be written into." |
| 14 (p15) | "According to the Writing Table for TIME, press the switches." (● = `9`, ○ = `0`, — = `100`), 16 presses | "The appropriate indicators light up, as you press each switch." … "After pressing the switches 16 times, the NORMAL MODE indicator (M) lights up." | "Each sign has been drawn in order, from left to right. When writing in the TIME MODE, no sound is produced. • Should you fail to press a switch, repeat the operation from 13. • When you have finished writing the length of note, the TB-303 automatically changes to the NORMAL MODE." |
| | **CHECKING THE LENGTH OF NOTE (This can be omitted)** | | |
| 15 | "Press the TIME MODE button (P)" | "The TIME MODE indicator (O) lights up." | |
| 16 (p16) | "Press the TAP button (R) slowly 16 times." | "The indicators illuminate in the appropriate order." | "Remember, no sound is produced in the TIME MODE. After pressing 16 times, it automatically changes to the NORMAL MODE. If you wish to check it again, repeat the operation from 15." Correct → 17; WRONG → "Repeat from the operation 13." |
| | **PLAY** | | |
| 17 | "Press the RUN/STOP button (K)." | "The BATTERY CHECK/RUN indicator (J) lights up and the Bass pattern will play repeatedly." | "Use the TEMPO control knob (D) and POWER SWITCH/VOLUME control knob (A) to adjust tempo and volume." |
| 18 (p17) | "Press the RUN/STOP button (K)" (when pattern is correct) | "* The BATTERY CHECK/RUN indicator light (J) goes out. * The TB-303 stops immediately" | see HOW TO CORRECT below |

**HOW TO USE THE WRITING TABLE FOR PITCH (p12)**: "• The letters in the table show the pitch of the notes. • There are two 'C' keys on the keyboard, the upper 'C' is marked 'C'". • The pitches line up, in the order of playing, from left to right."

**HOW TO USE THE WRITING TABLE FOR TIME (p15)**: "● …… Press the SELECTOR switch marked 9. ○ …… Press the SELECTOR switch marked 0. — …… Press the SELECTOR switch marked 100 (not used in this example)."

**HOW TO USE [symbol]/BACK BUTTON (p13)** (verbatim, the English is poor): "In case of correcting the mistaken sound, press the [symbol]/BACK button (Q) after pressing the wrong key-switch. When pressing the [symbol]/BACK button, one sound is back to before (It is the condition of finishing writing one sound before the wrong sound), so you can re-write the right key-switch."
`[inference]` In pitch-write, BACK steps the pitch write pointer back by one note so that the next key press overwrites the wrong note.

**HOW TO CORRECT (p17)**:
- "If there were errors in both the pitch and length of note: a) stop the TB-303 by pressing the RUN/STOP button (K) b) repeat operation from 7."
- "If the error was in the pitch only: a) stop the TB-303 by pressing the RUN/STOP button (K). b) repeat operation from 7 to 9. c) then go to operation 17."
- "If the error was only in the length of note: a) stop the TB-303 by pressing the RUN/STOP button (K). b) repeat operation from 13."

Behavioural facts established by this procedure:
- Pattern writing (pitch mode, time mode via 9/0/100) is done with the sequencer **stopped**.
- Entering PITCH MODE always starts at the first note (re-entering and pressing keys rewrites from note 1; re-entering and pressing TAP auditions from note 1).
- PITCH MODE is left only by pressing FUNCTION (→ NORMAL MODE). TIME MODE is left automatically after the step count (16) has been entered or tapped through, or (see p42/p44) by FUNCTION.
- Pitch entry sounds the note and lights the key LED; time entry is silent and lights the LED over the pressed switch (9, 0 or 100).
- In time-check, each TAP press lights the LED (9 / 0 / 100) for that step.
- Pattern clear = hold the pattern's SELECTOR switch (1–8) + press CLEAR/RESET, in PATTERN WRITE mode while stopped. "Other indicators" may light while CLEAR/RESET or FUNCTION is held — the manual says this is normal (an emulation detail to capture from another source if exact LED behaviour is needed).
- RUN: RUN LED on, the selected pattern loops. STOP: LED off, "stops immediately".

### 7.2 ABOUT THE MEMORY POSITIONS (p11)

Diagram: 4 pattern groups (I–IV), each with rows A and B of 8 positions (1–8).
- "TRACK/PATTERN GROUP selector (C) (Selectors PATTERN GROUPS I, II, III, IV)"
- "Selector switches (N) marked 1 to 8 (Select memory positions)"
- "SELECTOR switches marked 100, 200. (Select PATTERN SELECTIONS `[sic]` A, B.)"
- "Write the patterns into ☆ signs. (There are **64 patterns altogether**.) Select one pattern by operating 3 switches."
- "When the PATTERN GROUP selector is between two levels, you can set the knob to either position (as shown beside)." — i.e. for group I either position 1 or 2, group II either 3 or 4, group III either 5 or 6; group IV only position 7.

### 7.3 Task 2 — write bar 2 (Am) into pattern 2 (pp17–22)

| # | Operation | Result / notes |
|---|---|---|
| 1 | "Make sure the control knobs and indicators are as shown below." (normal mode, pattern write, LED 1 flashing, 100 lit) | |
| 2 (p18) | "Press the SELECTOR switch (N) marked 2" | "The indicators of 2 flashes". "(As the PATTERN GROUP-1 and PATTERN SELECTION-A `[sic]` have already been selected in the previous example, this need not be changed)" |
| 3 | "Holding the SELECTOR switch (N) marked 2 down, press the CLEAR/RESET button (I)." | (pattern clear) |
| 4 | "Press the PITCH MODE button (H)." | "The indicator lights up." |
| 5 (p19) | "Whilst holding the SELECTOR switch (N) marked 9 down, press the 'A' key-switch. (Refer to 'TRANSPOSE')" | "Indicator …… lights up" (drawing: both the A key LED and the 9/DOWN LED lit). "The sound A, which is one octave lower, will be heard." |
| 6 | "According to the Writing Table for PITCH, press the key-switches in order." (C, E) | |
| 7 | "Press the FUNCTION button (L)." | |
| 8 (p20) | CHECKING THE PITCH: "Press the PITCH MODE button (H)." | |
| 9 | "Press the TAP button (R) for confirmation." | |
| 10 | "Press the FUNCTION button (L)." | |
| 11 (p21) | WRITING THE LENGTH OF NOTE: "Press the TIME MODE button (P)." | |
| 12 | "According to the Writing Table for TIME press the appropriate switches (SELECTOR switch (N) marked 9, and 0, in order)." | |
| 13 | CHECKING (can be omitted): "Press the TIME MODE button (P)." | |
| 14 | "Press the TAP button (R) for confirmation." | |
| 15 (p22) | PLAY: "Press the RUN/STOP button (K)." | "If the pattern is wrong, refer to 'HOW TO CORRECT' (Page 17)." |
| 16 | "If the pattern is correct, stop the TB-303 by pressing the RUN/STOP button (K) again." | "Now you have correctly entered two Bass PATTERNS" |

**TRANSPOSE (p20)** — verbatim: "When writing a pitch one octave down (or up) from the keyboard range, press the SELECTOR switch (N) marked 9 (TRANSPOSE DOWN) or 0 (TRANSPOSE UP) for moving the range of the keyboards, then press the appropriate key-switch. The first 'A' sound of the second measure is one octave down from the keyboard on the panel."

"HOW TO USE THE WRITING TABLE FOR TRANSPOSE: A̲ (black bar under the pitch letter) …… represents a note one octave down. …… holding the SELECTOR switch marked 9 down, press the key-switch. A̅ (black bar over the pitch letter) …… represents a note one octave up. …… holding the SELECTOR switch marked 0 down, press the key-switch."

- Transpose is per note, entered as a **hold** of 9 or 0 while the key is pressed. The corresponding LED (DOWN/UP) lights together with the key LED, both at entry and (by implication of "The indicators light up to show the written pitch", p13) on playback/audition.
- `[open question]` holding both 9 and 0 together is not described in this half.

### 7.4 Task 3 — "Complete the Bass Line of Four Measures Using these Two Patterns (C and Am)" — TRACK WRITE (pp22–31)

**Track score (p22)** — fixture T1, `PATTERN GROUP I`, written to Track 1:

| Bar | Chord | Pattern | Shift key |
|---|---|---|---|
| 1 | C | 1–A | (none) |
| 2 | Am | 2–A | (none) |
| 3 | Dm | 2–A | F |
| 4 | G7 | 1–A | G, then D.C. (repeat sign) |

**HOW TO USE THE TRACK SCORE (p25)**: "• The letters and numerals in a box signify the bass pattern you have selected. • Letters in a circle show the key-switch you press (refer to operation 10). • The letter on the left shoulder of the box shows the Chord name. • The title shows that all the Bass Patterns are from PATTERN GROUP-1. • The Bass Patterns line up left to right, in order."

| # | Operation | Result | Operation notes |
|---|---|---|---|
| 1 (p23) | "Stop the TB-303 by pressing the RUN/STOP button. Set the MODE selector (B) to TRACK WRITE." | | |
| | **SELECTING THE TRACK** | | |
| 2 | "Set the TRACK/PATTERN GROUP selector (C) to [1]" | | "● TRACKS: A Track can memorize the Bass line of a musical piece by combining several Bass Patterns in order. There are **7 Tracks all together** and they are selected by the TRACK/PATTERN GROUP selector (C). The PATTERN GROUP (e.g. PATTERN GROUP-I) of the Bass Pattern to be written into the Track is also decided at the same time." |
| 3 (p24) | "Press the CLEAR/RESET button (I)." | | "In the TRACK WRITE MODE, this button simply resets the track to the beginning, so that it is ready to write into the first bar of the musical piece. Any indicators flashing at this stage are not important and will be explained later." |
| | **WRITING INTO THE TRACK** | | |
| 4 | "Press the RUN/STOP button (K)." | "The BATTERY CHECK/RUN indicator (J) lights up and the Bass Pattern will start to play." | "For convenience, TRACK WRITING is performed while the TB-303 is playing. (The Bass pattern playing is the first measure of a previous composition in the selected TRACK.)" |
| 5 (p25) | "According to the TRACK SCORE, select the Bass Pattern of the first measure (Press the SELECTOR switch #1 PAT. SECTION-A……C) *NOTE: Even if the Bass Pattern is already at the selected position, make sure you press the switch again." | "The indicator of the SELECTOR switch marked 100 lights up, the indicator marked 1 flashes. The Bass Pattern in 1 will be played repeatedly." | |
| 6 | "Press the TAP button (R)." | "The Bass Pattern will change." | "When pressing the TAP button, the selected Bass Pattern (as in Operation 5) will be written into the first measure. At the same time, the TB-303 moves on to the second measure and bar 2 of the previous composition will be played. Now you are ready to change bar 2, if you need to." |
| 7 | "Select your Bass Pattern for the 2nd measure (SELECTOR switch #2; PAT. SECTION-A…… Am) *NOTE: (Even if the Bass Pattern is already being played, make sure you press the switch once again)" | "The indicator of the SELECTOR switch marked 100 lights up, the switch marked 2 flashes, the Bass Pattern written into #2 will be played repeatedly." | |
| 8 (p26) | "Press the TAP button (R)." | "The Bass Pattern will change." | "The selected Bass Pattern will be written into bar 2 and the TB-303 is ready for bar 3." |
| 9 | "Select your Bass Pattern for the 3rd measure (SELECTOR switch #2, PAT. SECTION-A…… Am) *NOTE: (Even if the Bass Pattern is already being played, make sure you press the switch once again)" | | |
| 10 | "Holding the PITCH MODE button (H) down, press the key-switch 'F'." | "THE PITCH MODE indicator (G), and the indicator of key-switch (F) light up. The Bass Pattern of Am will shift to Dm." | "Shifting the key from Am to Dm by pressing the F key-switch we refer to simply as 'SHIFTING' (Refer to SHIFTING on the next page) If you press the wrong key-switch, repeat operation from 10." |
| 11 (p27) | "Press the TAP button (R)" | "The Bass Pattern will change." | "The 3rd measure, shifted to Dm in operation 10, will be written into the memory, and the TB-303 will proceed to the 4th measure." |
| | **WRITING THE LAST MEASURE** — "Writing the last measure (in this example, Measure 4) is a little different to writing the previous measures." | | |
| 12 | "Select your Bass Pattern for the 4th measure (SELECTOR switch #1, PAT. SECTION……C) *NOTE: Even if the Bass Pattern is already being played, make sure you press the switch once again." | | |
| 13 (p28) | "Holding the PITCH MODE button (H) down, press the G key-switch." | "*The Bass Pattern in C, will shift to G." | "The key of the 1st measure (C), and the 4th measure (G7), of the Sample Score are different, but the organization of the pattern is the same. Therefore you can write the G Pattern by shifting the C Pattern." |
| 14 | "Press the CLEAR/RESET button (L `[sic — I]`)." | | "In this case, the CLEAR/RESET button assigns the sign D.C., to the 4th measure. So now the TB-303 will recognize bar 4 as the last measure and begin again at bar 1." |
| 15 | "Press the TAP button (R)." | "*The Bass Pattern will change." | "The shifted G Pattern will be written into the 4th measure as in Operation 13. After writing the 4th measure, the TB-303 moves onto the 5th measure, but a D.C. sign is set at the 4th measure so the 5th measure cannot play." |
| 16 | "Press the RUN/STOP button (K)." | "*The BATTERY CHECK/RUN indicator (J) goes out." | "You have now completed one full Bass Track." |

**SHIFTING (p27)** — verbatim:
"The written Bass Pattern can be shifted into any other key you want by pressing the chosen key-switch. This saves a great deal of memory space while simplifying the operation of the TB-303."
"● SHIFTING AND WRITING: The key of Am (the 2nd measure) and Dm (the 3rd measure) of the Sample Score are different, but the organization of the patterns is the same. So by shifting the Am Pattern up, you have the Dm Pattern."
"■ HOW TO CHOOSE THE KEY-SWITCHES TO 'SHIFT' CORRECTLY. The key-switches, when shifting the Bass Pattern, are decided by the INTERVAL between the written Pattern and the shifted Pattern. This interval is then added to the TB-303, **but relative to the key of C**. In this case, the interval between Am and Dm is a perfect fourth. When the original key is C, F is a perfect fourth from C, so select the F key-switch. Similarly, to change an Am to Em, an interval of a perfect fifth, choose the key-switch that is a perfect fifth above C, so that key-switch is G."
"This method is very simple, although sometimes it can be confusing, so we have included a 'CHORD SHIFT SCALE' as an appedix `[sic]` to this manual."

Replica rule: shift amount = semitones of the pressed key above low C (C = 0 = no shift, C# = +1 … B = +11, upper C = +12 `[inference for upper C]`); always upward relative to the pattern as written. No-shift state is displayed as the low-C LED.

**CHECKING & CORRECTING THE TRACK (This can be omitted)** (pp29–31):

| # | Operation | Result | Notes |
|---|---|---|---|
| 17 | "Press the CLEAR/RESET button (I), this resets the track to the first measure." | | (still in TRACK WRITE, stopped) |
| 18 | "Press the RUN/STOP button (K)." | "*The BATTERY CHECK/RUN indicator (J) lights up, and the Bass Pattern of the 1st measure will be played." | |
| 19 | "Check the Bass Pattern, is it the correct pattern, or not?" WRONG → "Select the right Bass Pattern again." | | |
| 20 | "Hold the PITCH MODE button (H) down. (Right until operation 21 is completed)" | "*The PITCH MODE indicator (G), and the indicator of the C key-switch lights up." | "While holding the PITCH MODE button (H), you can check the amount of 'shift'." |
| 21 (p30) | "Confirm whether the written key is right or not, by watching the indicators on the keyboard." WRONG → "Shift the key to the right key. (Holding the PITCH MODE button (H) down, press the correct key-switch" | | **HOW TO USE THE INDICATORS**: "• When writing a Pattern without a 'shift', the indicator of the C key-switch lights up. • When writing a Pattern with a 'shift', the indicator of the key-switch that you pressed when shifting lights up. • As the 1st measure was not shifted, the indicator of the C key-switch lights up." |
| 22 | "Press the TAP button (R)" | "*The Bass Pattern of the 2nd measure is played." | "Whenever pressing the TAP button, the TB-303 moves on to the next measure." |
| 23 | "Check the Bass Pattern of the 2nd measure by repeating Operations 19 to 21." | | |
| 24 | "Press the TAP button (R)" | "*The Bass Pattern of the 3rd measure is played." | |
| 25 (p31) | "Check the Bass Pattern of the 3rd measure by repeating Operations 19 to 21." | | "The indicator of the F key-switch lights up, because of the shift." |
| 26 | "Press the TAP button (R)." | "*The Bass Pattern of the 4th measure is played." | |
| 27 | "Check the Bass Pattern of the 4th measure by repeating Operations 19 to 21." | | "The indicator of G key-switch lights up, because of the shift." |
| 28 | "Press the RUN/STOP button (K) after checking." | "*The BATTERY CHECK/RUN indicator (J) goes out, and the TB-303 stops." | "You have now correctly written Bass LINE of four measures into Track [1]." |

Behavioural facts established (TRACK WRITE):
- Track write is done **while running**. The current bar's stored pattern loops ("played repeatedly") until TAP (WRITE/NEXT) is pressed; i.e. in TRACK WRITE the sequencer does not auto-advance through bars — it loops the current bar.
- Pressing a pattern selector (1–8, with section 100/200) replaces what is auditioned for the current bar; LED 100/200 steady, pattern LED flashing.
- The manual insists the pattern switch be pressed even if that pattern is already showing ("make sure you press the switch again"). `[inference]` Without a fresh selection, TAP re-writes/keeps the bar's existing content (pattern and shift) and just advances — this is exactly how the "checking" pass (steps 17–28) uses TAP to step through bars without changing them. A fresh selection also evidently resets the shift to none (bar 4 is selected fresh then shifted to G; bar 2 selected fresh is unshifted).
- Shift: hold PITCH MODE + key; audible immediately; PITCH MODE LED and key LED light while held. Holding PITCH MODE alone shows the current bar's shift on the keyboard LEDs (C = none).
- TAP = write current selection (+shift) into current bar and advance to the next bar. Pattern change is described as taking effect on TAP ("The Bass Pattern will change"); whether the switch is immediate or at the next bar boundary is `[not stated]`.
- CLEAR/RESET in TRACK WRITE has two meanings by context: **stopped** → reset track to bar 1 ("BAR RESET"); **running** → mark the current bar as last bar ("D.C."), which is then committed by the following TAP. After the D.C. bar is written the track cannot play beyond it.
- Each track is tied to one pattern group by selector position: tracks 1,2 ↔ group I; 3,4 ↔ group II; 5,6 ↔ group III; 7 ↔ group IV.
- `[ambiguity]` In the track-write context the drawings show only section A (100). Whether section B (200) patterns can be chained in a track is not addressed in this half (expected: yes; check the other half).

### 7.5 Task 4 — "LET'S PLAY THE TRACK" (pp31–32)

| # | Operation | Result | Notes |
|---|---|---|---|
| 1 | "Set the MODE selector (B) to TRACK PLAY, while the TB-303 is stopped. This sets the TB-303 into its PLAY MODE." | | |
| 2 | "Make sure the TRACK/PATTERN GROUP selector (C) is at [1], or in other words, choose TRACK [1]." | | |
| 3 | "Press the CLEAR/RESET button (I), to reset the track to the first bar." | | |
| 4 | "Press the RUN/STOP button (K)." | "The BATTERY CHECK/RUN indicator (J) lights up, and the Bass Line, from the 1st measure to the 4th measure, plays repeatedly. The indicators of the SELECTOR switches change according to the playing order." | "If something in `[sic]` incorrect, repeat from Operation [3] 'COMPLETE THE BASS LINE OF FOUR MEASURES USING THESE TWO PATTERNS'. Page 22." |
| 5 | "Stop the TB-303 by pressing the RUN/STOP button (K) again." | "*The BATTERY CHECK/RUN indicator (J) goes out and the TB-303 stops immediately." | "If you wish to play it again, press the RUN/STOP button (K), after pressing the CLEAR/RESET button (I)" |

"● This is the Basic Method for Using the TB-303."

Behavioural facts: track play loops from bar 1 to the D.C. bar; selector LEDs follow the playing pattern; mode changes are made while stopped; to restart from bar 1 after a stop, press CLEAR/RESET first `[inference: otherwise play resumes from where it stopped]`.

---

## 8. INTERMEDIATE COURSE §1 — Tone control section and tuning (pp33–35)

### 8.1 A. TUNING (p33)
"There is a control at the top of the instrument that will allow you to adjust the tuning of the TB-303 to A (220Hz) or to other instruments, like a guitar or piano."

TUNING METHOD:
1. "Set the TB-303 to its initial condition, according to the section 'CONNECTION AND INITIAL SETTINGS'. Page 8."
2. "Set the MODE selector (B) to PATTERN PLAY."
3. "Holding the PITCH MODE button (H) down, press the A key-switch. *While pressing the button, the PITCH MODE indicator (G) and the A key-switch indicator lights up."
4. "Then, by pressing the TAP button (R), the pitch of A (approx 220Hz) will be heard. To repeat the sound, simply press the TAP button (R) again."
5. "Adjust the TUNING control knob to tune the TB-303 to exactly A (220Hz) or to the pitch of other instruments."
- "To raise the pitch, turn the knob clockwise."
- "If you wish to tune to a note other than A, repeat operation 3, but press the key-switch of the pitch you want (e.g. E), then press the TAP button (R). (Shown in Diagram 1)"

**Diagram 1** — "*These are the pitches produced by the 'TUNING' method, when the TB-303 is tuned to A (220Hz)". Staff shows the white notes in bass clef up to "Middle C" for the top key.

| Key | Hz | Key | Hz |
|---|---|---|---|
| C | 130.81 | F# | 185.00 |
| C# | 138.59 | G | 196.00 |
| D | 146.83 | G# | 207.65 |
| D# | 155.56 | A | 220.00 |
| E | 164.81 | A# | 233.08 |
| F | 174.61 | B | 246.94 |
| | | C' (upper) | 261.63 (Middle C) |

Notes for the replica:
- These are equal-tempered values for C3–C4 (A3 = 220 Hz). They are stated for the "tuning method" (PITCH MODE + key, then TAP, in PATTERN PLAY). `[caution]` This mechanism is the same hold-PITCH-MODE-plus-key gesture as pattern *shift*, so the tone heard is a shifted reference note; do not assume from this diagram alone that the un-transposed keyboard in pattern write sounds C3–C4 — confirm with the SOUND RANGE TABLE (p88).
- In PATTERN PLAY mode while stopped, TAP sounds a note (tuning tone). TUNING knob: clockwise = higher; range not given in this half.

### 8.2 B. TONE CONTROL SECTION (p34) — verbatim
"This section is really a small synthesizer control panel, for creating the sounds to suit your music."
1. **CUTOFF FREQ (Cutoff Frequency)** — "This knob controls the tone colour. By turning it counter-clockwise, it will begin to shave off the upper harmonics of the sound making the tone softer and reducing the volume."
2. **RESONANCE** — "Resonance emphasizes certain frequencies. The effect will become stronger when this knob is rotated clockwise."
3. **ENV MOD (Envelope Modulation)** — "This knob controls the tone movement of a note. The effect will be stronger when the knob is turned clockwise."
4. **DECAY** — "This knob controls the time a note takes to fade. Both the volume and the tone will take a longer time to fade if the knob is turned clockwise." `[note: the manual claims DECAY affects both volume and tone fade time.]`
5. **ACCENT** — "This knob controls the accent of the Bass Pattern. The effect will be stronger when the knob is turned clockwise."
6. **WAVEFORM** — "The TB-303 has two waveforms, and you can select either one of them. The tone colour will be changed by the WAVEFORM switch, even if the other dials in the TONE CONTROL SECTION are in the same position."

### 8.3 C. SAMPLE SOUNDS (pp34–35) — knob positions read from 450-dpi crops
Positions are approximate clock-face readings of the drawn pointer (knob travel roughly 7 o'clock = min to 5 o'clock = max; 12 = centre). Treat as ±½ hour.

| Sound | WAVEFORM | TUNING | CUT OFF FREQ | RESONANCE | ENV MOD | DECAY | ACCENT |
|---|---|---|---|---|---|---|---|
| 1. Electric Bass Type A | saw (left) | 12 | 10:30 | 1:30 | 3 | 10:30 | 9 |
| 2. Electric Bass Type B | saw (left) | 12 | 1:30 | 10 | 2:30 | 7 (min) | 10:30 |
| 3. Acoustic Bass | saw (left) | 12 | 9 | 7 (min) | 1 | 1 | 10:30 |
| 4. Synthesized Bass | square (right) | 12 | 11 | 3 | 3 | 1:30 | 12 |

"*NOTE: The tone colour will also depend on what type of amplifier, speaker or headphones you use."

---

## 9. INTERMEDIATE COURSE §2 — Writing the length of note, alternative method: TAP / real-time (pp35–37)

"In the Basic Course, we wrote the length of note using the SELECTOR switches marked 9, 0, 100. However, the TB-303 has an alternative method, using the TAP button."

**Fixture F3 (p35)** — sample score: dotted quarter C, quarter E, eighths G A G (4/4):
```
PITCH | C           | E       | G   | A   | G   |
TIME  | ● ○ ○ ○ ○ ○ | ● ○ ○ ○ | ● ○ | ● ○ | ● ○ |    (16 steps)
```

| # | Operation | Result | Operation notes |
|---|---|---|---|
| 1 | "Perform the operations up to [CHECKING THE PITCH], according to the section on [WRITING BASS PATTERNS] in the PROCEDURE TABLE. Omit the operation [SELECTING STEP MODE], [SETTING STEP NUMBER]" | "The PITCH MODE indicator (G) lights up." | "Select any memory position. (Refer to ABOUT THE MEMORY POSITIONS in the BASIC COURSE — Page 11)." |
| | **WRITING THE LENGTH OF NOTE BY USING THE TAP BUTTON** (p36) | | |
| 2 | "Press the RUN/STOP button (K)." | "The BATTERY CHECK/RUN indicator (J) lights up." | "Although the TB-303 is now running, you cannot hear anything because, as yet, you have not written in the timing." |
| 3 | "Press the CLEAR/RESET button (I)." | "The metronome sound rings at eighth note intervals." | "The lower sound of the metronome is the first step of the pattern. Control the tempo with the TEMPO control knob (D). Adjust the tone colour by using the knobs in the TONE CONTROL SECTION." |
| 4 | "Holding the SELECTOR switch (N) marked 1 down, press the TAP button (R), using the metronome for time, as shown below and on the next page." | "You can hear each note played by pressing the TAP button, and at the same time the metronome sounds fade out. When the measure is complete, the Bass Pattern will be played repeatedly." | "It is not out of order if you hear the sound shaking, or if the metronome fades. If you made an error, or if the timing is wrong, repeat the operation from 3. However, you will notice that slight errors on your part will be corrected by the TB-303." Diagram: "Tap within one measure. You cannot write correctly if tapping between two measures." |
| 4 cont. (p37) | (score with ON marks over each note head; metronome drawn as one **low** pulse followed by **high** pulses) | | "In this example, holding SELECTOR switch 1 added sustain to the notes. Any of the SELECTOR switches marked 1 to 8 work as SUSTAIN switches. If you don't need SUSTAIN, press the TAP button only. In this case the sound is heard only while pressing the TAP button, just like playing a keyboard." |
| 5 | "Press the RUN/STOP button (K) if the Pattern is correct." | "The BATTERY CHECK/RUN indicator (J) goes out and the TB-303 stops." | "Now you have correctly entered the Writing PATTERN with the TAP button." |

"NOTE: If you press the CLEAR/RESET button (I) after writing the length of note whilst the TB-303 is running, the memory will be cleared of the timing information, although the pitches will remain."

Behavioural facts / implications:
- Context: PATTERN WRITE mode, a pattern selected, pitches already entered. `[ambiguity]` Step 1 ends with the PITCH MODE LED lit ("up to CHECKING THE PITCH"); it is not stated whether one must return to NORMAL MODE before pressing RUN. The p40 note ("If you write the length of note by using the TAP button, use SUSTAIN") treats it as an ordinary alternative step.
- With RUN on in PATTERN WRITE, pressing CLEAR/RESET **erases the pattern's time data (pitch data kept)** and starts a metronome: a click every eighth note (every 2 steps), the first-step click lower pitched than the rest. The metronome is produced by the synth voice itself (tone knobs affect it; "adjust the tone colour").
- Each TAP press starts a note at the (quantised) current step — "slight errors on your part will be corrected", i.e. taps are quantised to the 16th-step grid. Each tap consumes the next pitch in the pitch list and sounds it.
- With TAP alone, "the sound is heard only while pressing the TAP button" → `[inference]` the note is recorded as ● for its step and the following steps become rests (—) until the next tap. With any selector 1–8 held ("SUSTAIN"), the note is tied (○) through to the next tap. Exact rule for whether releasing TAP timing matters (i.e. whether hold duration of TAP is recorded as ties) is `[not stated]`; the plain reading is that without SUSTAIN the note is a single 16th followed by rests.
- All taps must fall within one pass of the bar ("Tap within one measure"); on completion of the measure the pattern loops with the newly written timing and the metronome fades.
- This CLEAR/RESET-while-running behaviour is a distinct third meaning of the CLEAR/RESET button (pattern write + running = clear time data and enter tap-write).

---

## 10. INTERMEDIATE COURSE §3 — Writing and playing a bass line, Part 2 (pp38–46)

### 10.1 A. Writing and playing (p38)
"This Bass line of 12 measure is a sample score of Rock 'n' Roll." 12-bar blues: C | C | C | C | F | F | C | C | G7 | F | C | G7.

**Outline of the Writing**:
- ★ The 1st measure — Write
- ★ The 2nd and the 3rd measures — Repeat the 1st measure
- ★ The 4th measure — Write
- ★ The 5th and the 6th measures — Shift the 1st measure into F
- ★ The 7th measure — Repeat the 1st measure
- ★ The 8th measure — Write
- ★ The 9th measure — Shift the 10th measure into G. (track score uses key-switch D: F pattern + whole tone = G)
- ★ The 10th measure — Write
- ★ The 11th measure — Write
- ★ The 12th measure — Write

**BEFORE OPERATING** — "Follow the PROCEDURE TABLE unless stated otherwise. If you do not understand the TABLE, please repeat the BASIC COURSE."
NOTE:
- "The memory position of each Bass Pattern is chosen to suit the composition. So, for convenience, please use the memory positions designated here."
- "**Do not change the MODE selector (B) when the BATTERY CHECK/RUN indicator (J) is alight (i.e. when the TB-303 is running). If the operation is incorrect, turn the POWER switch OFF, and it will return to the normal condition.**"

### 10.2 [1] WRITING A BASS PATTERN — Writing Tables (p39), "WRITE INTO PATTERN GROUP II"

"By following PROCEDURE TABLE [WRITING A BASS PATTERN], write the Bass Patterns into the memory positions instructed. Omit the operation [SELECTING THE STEP MODE] and [SETTING THE STEP NUMBERS]." (i.e. all are 16-step patterns.)

Notation: `●` = switch 9 (note), `○` = switch 0 (tie), `—` = switch 100 (rest). `C'` = upper C key. `↓` = black bar under letter (TRANSPOSE DOWN, hold 9). `↑` = black bar over letter (TRANSPOSE UP, hold 0). Transcribed from a 230-dpi crop; all TIME rows verified to total 16 steps and the count of ● to equal the count of pitches.

**Fixture F4 — 1st measure → memory position 1-A** ("Write this pattern after reading operation [2] on the next page.")
```
note#  |  1    2    3    4    5    6    7   8    9
PITCH  |  C    C    D#   E    G    G    A   G#   G
TIME   |  ●○   ●○   ●○   ●○   ●○   ●○   ●   ●    ●○
ACC.   |            ON
SLIDE  |                 ON
```
(steps: 2+2+2+2+2+2+1+1+2 = 16; 9 notes)

**Fixture F5 — 4th measure → memory position 2-A** ("Write this pattern after reading operation [2] on the next page.")
```
note#  |  1    2    3    4    5    6     7    8
PITCH  |  C    C'   C#   D    D#   D#↑   E    E↑
TIME   |  ●○   ●○   ●○   ●○   ●○   ●○    ●○   ●○
SLIDE  |            ON
```
(Pitch 6 is printed as "D" with an overbar and a sharp-like mark; read as D#↑ — confirmed against the p38 score, where bar 4 is C, C', C#, D, D#, high D#, E, high E, with a slur from C# to D matching the slide. Pitch 8 is E with overbar. Slide ON on note 3, C#.)

**Fixture F6 — 8th measure → memory position 3-A** ("*Press the SELECTOR SWITCH (N) marked 100." for the — signs)
```
note#  |  1    2    3    (rest)  4    5    6     7    8     9
PITCH  |  C'   C'   C            C    C    A#↓   A#   A↓    A
TIME   |  ●    ●    ●○   — —     ●    ●    ●○    ●○   ●○    ●○
```
(steps: 1+1+2+2+1+1+2+2+2+2 = 16; 9 notes, 2 rest steps. Rest steps have **no** entry in the PITCH row — rests consume no pitch.)

**Fixture F7 — 10th measure → memory position 4-A**
```
PITCH  |  F    F    G#   A    C'   F    G#   A
TIME   |  ●○   ●○   ●○   ●○   ●○   ●○   ●○   ●○
```

**Fixture F8 — 11th measure → memory position 5-A**
```
PITCH  |  C    C'     A#     A      G#
TIME   |  ●○   ●○○○   ●○○○   ●○○○   ●○
```
(2+4+4+4+2 = 16)

**Fixture F9 — 12th measure → memory position 6-A** ("*Write this pattern after reading operation [2] on the next page.")
```
note#  |  1    2      3      4     5     6
PITCH  |  G    G↓     G↓     G↓    A#↓   B↓
TIME   |  ●○   ●○○○   ●○○○   ●○    ●○    ●○
ACC.   |       ON     ON
```
(2+4+4+2+2+2 = 16. Note 1 has no underbar in the scan; notes 2–6 do.)

### 10.3 [2] WRITING A PATTERN WITH ACCENT & SLIDE I (pp40–44)

"This method is quite different from what you have encountered so far. For example, let's write the first measure of the sample score, using the ACCENT and SLIDE."

| # | Operation | Result | Operation notes |
|---|---|---|---|
| 1 (p40) | "Complete all the steps up to [CHECKING THE LENGTH OF NOTE] as in the PROCEDURE TABLE. Note: ● Omit the operation [SELECTING THE STEP] MODE and [SETTING THE STEP NUMBERS] ● If you write the length of note by using the TAP button, use SUSTAIN." | "Make sure the TB-303 is in its NORMAL MODE." | "Select the designated memory position for bar one, from the Writing Table." |
| | **WRITING ACCENT/SLIDE** | | |
| 2 | "Press the PITCH MODE button (H)." | "The PITCH MODE indicator (G) lights up." | "Setting is the same as that of writing pitches or checking." |
| 3 (p41) | "Press the TAP button (R) once, and you'll hear the first note." | | "In other words, the method is similar to [CHECKING THE PITCH], although to add an accent (or slide) the TAP button must be held down." "NOTE: When you heard the first note (C on the keyboard) its indicator illuminated. The same applies to the other notes as they are played. Also, when you released the accent, or slide buttons, their respective indicators illuminated." |
| | "● Press it once again, and you will hear the second note." | | |
| | "● For a third time, press and hold the TAP button (R) down, press the SELECTOR switch (N) marked 100 (Accent switch) to accent this note." | (ACCENT LED lit) | "Putting the accent on the third note (Refer to the Writing Table [ACC]). **Do not release the TAP button, or you cannot write.**" |
| 3 cont. (p42) | "● Once again, press and hold the TAP button (R) down, press the SELECTOR switch marked 200 (Slide switch) to slide from this note to the next." | (SLIDE LED lit) | "Putting the slide on the fourth note (Refer to the Writing Table [SLIDE])." |
| 4 | "Press the FUNCTION button (L)." | "The NORMAL MODE indicator (M) lights up, and the TB-303 returns to the normal mode." | "To finish this measure, since there are no more accents or slides, simply TAP through to the end of the measure." `[ambiguous: placed against step 4; the plain reading is that tapping through the remaining notes is optional/harmless and FUNCTION exits at any point.]` |
| | **CHECKING & CORRECTING ACCENT/SLIDE (This can be omitted)** | | |
| 5 | "Press the PITCH MODE button (H)." | "The PITCH MODE indicator (G) lights up." | |
| 6 (p43) | "Press the TAP button (R), and hold it down." | "When you hear the first note (C on the keyboard), its indicator illuminates." | "Keep holding the TAP button, even if the sound has faded away." |
| 7 | "Confirm the accent and slide by their indicators." WRONG → "Re-press the wrong switch. When the indicator has been lighting, it will put out and when it has not been lighting, it will light up." | | "● HOW TO CONFIRM: The appropriate indicator lights up when an accent (or slide) is written. The first note does not have an accent (or slide) so its indicator will not light up. By re-pressing a switch, you can cancel or write an accent (or slide)." |
| 8 | "Repeat operations 6 and 7, and confirm the other notes." | | "The accent indicator should light up at the 3rd note, and the slide indicator should light up at the 4th note." |
| 9 (p44) | "Press the FUNCTION button (L) after checking." | "The NORMAL MODE indicator (M) lights up." | "If you want to check again, repeat from Operation 5." |
| 10 | "To hear the result, refer to [PLAYING A BASS PATTERN] in the PROCEDURE TABLE." | | "Adjust the amount of accent by using the accent control, located in the tone control section." |

"Now you have correctly entered the writing pattern with Accents/Slides."

**■ NOTE (p44)** — rules, verbatim:
- "When re-writing the pitch after writing an accent or a slide, the accent (or slide) will be cleared. However, this is not the case when you re-write the length of notes."
- "To slide from one note to another, write the slide on the first of the two notes."
- "When writing a slide, if there is a rest between the two notes, the slide effect does not work."
- "If you write a slide between two notes of the same pitch, the result is a 'TIED' note."

Behavioural facts:
- Accent and slide are attributes of a **pitch-list entry** (per note, not per time step): they are addressed by stepping through notes with TAP in PITCH MODE, and are erased when the pitch is rewritten but survive a time rewrite.
- Entry gesture: in PITCH MODE, hold TAP on the target note, press `100` (ACCENT) and/or `200` (SLIDE). Each press **toggles**; LEDs over 100/200 show the state while TAP is held on that note. Requires TAP to remain held.
- While auditioning with TAP in PITCH MODE, the LEDs show: key LED for the pitch, 9/0 LED for transpose down/up `[inference from p13/p19]`, 100/200 LED for accent/slide.
- Slide on note N means glide from N into N+1; slide across a rest is ineffective; slide between equal pitches = tie (no retrigger).
- The "NOTE" on p41 ("when you released the accent, or slide buttons, their respective indicators illuminated") is loosely worded; the sense is that the indicators show the flag once written.

### 10.4 [3] WRITING A PATTERN WITH ACCENT & SLIDE II (p44)
"Write the Bass Patterns of measure 4 and 12 as operation [2] on the page 40. Refer to PROCEDURE TABLE for operating. Omit [SELECTING THE STEP MODE] and [SETTING THE STEP NUMBER]."

### 10.5 [4] WRITING INTO A TRACK (p44)
"Compose the Bass line for this piece according to the TRACK score. Write into the designated TRACK. (Refer to WRITING INTO A TRACK in the PROCEDURE TABLE)."

**TRACK Score — fixture T2**: "★ Choose Track [3]", `PATTERN GROUP II`

| Bar | Chord | Pattern | Shift key |
|---|---|---|---|
| 1 | C | 1–A | — |
| 2 | C | 1–A | — |
| 3 | C | 1–A | — |
| 4 | C | 2–A | — |
| 5 | F | 1–A | F |
| 6 | F | 1–A | F |
| 7 | C | 1–A | — |
| 8 | C | 3–A | — |
| 9 | G7 | 4–A | D |
| 10 | F | 4–A | — |
| 11 | C | 5–A | — |
| 12 | G7 | 6–A | — , **D.C.** |

(Track 3 → pattern group II, consistent with the selector scale.)

### 10.6 [5] PLAYING/CHECKING A BASS LINE (p45)
"Play the written Bass line according to the PROCEDURE TABLE 'PLAYING A BASS LINE'." Flow: "Is the Bass line correct?" RIGHT → "Press the RUN/STOP button (K) to stop the TB-303." WRONG → "Stop the TB-303 and go to B. HOW TO CORRECT."

### 10.7 B. HOW TO CORRECT (pp45–46)

Fault table (p45):

| Category | Trouble symptom | Possible cause | Action |
|---|---|---|---|
| Incorrect Pattern | Wrong PITCH | "Mistake in pressing the key-switch or TRANSPOSE switch" | (1) Correcting the pitch |
| | Incorrect number of Notes / Length of Note is wrong | "Mistake in pressing the SELECTOR switches 9, 0, & 100 when writing the length of note." | (2) Correcting the length of note |
| | Accent/Slide is wrong | "Mistake in pressing the switches" | (3) Correcting accent/slide |
| Incorrect Shift | Shift is wrong | "Mistake in pressing the key-switch when shifting" | (4) Correcting patterns and shifting |
| | Pattern which should not be shifted is shifted. | "Mistake in pressing the key-switch when shifting, or used for the previous pattern." | (4) |
| Incorrect Track | Order of patterns is wrong / Unnecessary pattern | "Mistake in selecting patterns." | (4) Correcting a track |
| | Track does not play repeatedly | "Mistake in setting D.C." | (5) Correcting the D.C. position |
| | Incorrect number of measures | "Mistake in pressing the TAP button or setting D.C." | (4) and (5) |

Note "Incorrect number of Notes" is attributed to time-entry mistakes: the audible note count is determined by the number of ● in the time data. "used for the previous pattern" implies a shift can carry over if the next bar's pattern is not freshly selected.

**1. CORRECTING THE PITCH (p46)**
1. "Set the MODE selector (B) to PATTERN WRITE."
2. "Select the pattern that needs correction."
3. "Re-write the pitch according to the PROCEDURE TABLE — [WRITING THE PITCH]."
4. "Press the RUN/STOP button (K), to play the corrected pattern."
5. "Stop the TB-303 if the pattern is now correct."
- "IF THE PATTERN STILL NEEDS CORRECTION, START FROM OPERATION (3)."
- "When correcting the pitch, an accent (or slide) will be cleared."

**2. CORRECTING THE LENGTH OF NOTES**
1. "Set the MODE selector (B) to PATTERN WRITE."
2. "Select the pattern in need of correction."
3. "Re-write the length of the notes according to the PROCEDURE TABLE — [WRITING THE LENGTH OF NOTE]."
4. "Press the RUN/STOP button (K), to play the corrected pattern."
5. "Stop the TB-303 if the pattern is now correct."
- "IF THE PATTERN STILL NEEDS CORRECTION, START FROM OPERATION (3)."

**3. CORRECTING ACCENT/SLIDE**
1. "Set the MODE selector (B) to PATTERN WRITE."
2. "Select the pattern that needs correction."
3. "Re-write the accent or slide according to [CHECKING THE ACCENT/SLIDE & CORRECTION] on page 42 and 43."
4. "Press the RUN/STOP button (K) to play the corrected pattern."
5. "Stop the TB-303 if the pattern is now correct."
- "IF THE PATTERN STILL NEEDS CORRECTION, START FROM OPERATION (3)."

**4. CORRECTING A TRACK**
1. "Set the MODE selector (N `[sic — B]`) to TRACK WRITE."
2. "Select the TRACK that needs correction using the TRACK/PATTERN GROUP selector (C)."
3. "Correct the TRACK according to [CHECKING & CORRECTING THE TRACK] on page 29 to 31."
4. "Play the track according to the Procedure Table — 'Playing a Bass Line' after correction."
5. "Stop the TB-303 if the TRACK is correct."
- "IF THE TRACK STILL NEEDS CORRECTION, START FROM OPERATION (3)."

**5. CORRECTING THE D.C. POSITION.**
1. "Set the MODE selector (B) to TRACK WRITE."
2. "Select the TRACK that needs correction."
3. "Reset the first measure of the TRACK by pressing the CLEAR/RESET button (K `[sic — I]`)."
4. "Press the RUN/STOP button (K). (The 1st measure of Bass Pattern is played.)"
5. "By pressing the TAP button (R), proceed one measure at a time until you reach the measure at which you want to set the new D.C."
6. "Set the D.C. by pressing the CLEAR/RESET button (I), followed by the TAP button (R)."

*(Page 46 ends here; continued on p47 — see §13.)*

---

## 11. Consolidated limits and rules (from pp1–46 only)

| Item | Value / rule | Source |
|---|---|---|
| Patterns | 64 = 4 groups (I–IV) × 2 sections (A, B) × 8 positions | p11 |
| Tracks | 7, selected by TRACK/PATT GROUP selector; track↔group binding 1,2→I; 3,4→II; 5,6→III; 7→IV | p23, panel |
| Steps per pattern | 16 sixteenth-notes in all examples (default). Step-number setting and triplets exist ("SELECTING THE STEP MODE", "SETTING THE STEP NUMBER", `STEP` and triplet legends) but are described after p46 | p15, p39 |
| Bars per track / total memory | not stated in pp1–46 | — |
| Keyboard | 13 keys, C to C' (one octave) | p5, p12 |
| Transpose | per note, one octave DOWN (hold 9) or UP (hold 0) while pressing the key | p20 |
| Range | "four octaves" claimed with transpose switches | p5 |
| Reference pitches | C 130.81 Hz … A 220 Hz … C' 261.63 Hz (tuning method, tuned to A=220) | p33 |
| Time symbols | ● note-on (switch 9), ○ tie (switch 0), — rest (switch 100); basic unit = 16th | p5, p15 |
| Pitch/time relationship | separate lists; the k-th ● takes the k-th pitch; rests and ties consume no pitch | pp9, 13, 39 |
| Accent / slide | per note, stored with the pitch entry; toggled with 100 / 200 while holding TAP in PITCH MODE | pp41–44 |
| Slide rules | written on the first of the two notes; no effect across a rest; same pitch → tie | p44 |
| Rewriting pitch | clears accent/slide; rewriting time does not | p44, p46 |
| Pattern shift (track / play) | hold PITCH MODE + key; interval relative to C; stored per bar in a track | pp26–30 |
| Tone settings | never memorised | p6 |
| Mode selector | must not be moved while running; recovery = power off/on | p38 |
| Memory backup | by the batteries; survives battery change if done within one minute | p3 |
| Power | 4 × UM-2 (C) 1.5 V cells, or BOSS ACA-100/220/240 adaptor, DC 9V jack | p3, p7 |
| Headphones | stereo, 8–30 Ω; nothing in OUTPUT while using them | p7 |

### CLEAR/RESET button — context-dependent functions seen so far
| Mode | State | Gesture | Effect |
|---|---|---|---|
| PATTERN WRITE | stopped | hold SELECTOR 1–8 + CLEAR/RESET | "PATTERN CLEAR": erases that pattern (p11) |
| PATTERN WRITE | running | CLEAR/RESET alone | erases time data only, starts metronome for TAP time-writing (pp36–37) |
| TRACK WRITE / TRACK PLAY | stopped | CLEAR/RESET | "BAR RESET": return track to bar 1 (pp24, 29, 32) |
| TRACK WRITE | running | CLEAR/RESET then TAP | "D.C.": marks the current bar as the last bar (p28, p46) |

### TAP button — context-dependent functions seen so far
| Mode | State | Effect |
|---|---|---|
| PATTERN WRITE, PITCH MODE | stopped | audition next pitch (LEDs show key, transpose, accent, slide); held = allow accent/slide toggle |
| PATTERN WRITE, TIME MODE | stopped | step through time data silently (LEDs 9/0/100); auto-exit to NORMAL after last step |
| PATTERN WRITE, after CLEAR | running | real-time note entry (with SELECTOR 1–8 held = sustain) |
| TRACK WRITE | running | "WRITE/NEXT": write bar and advance |
| PATTERN PLAY (after PITCH MODE+key) | stopped | sound tuning note |

### LED behaviour summary (pp1–46)
| LED | Behaviour |
|---|---|
| RUN/BATTERY (J) | lit while running; off when stopped; **flashes** on low battery (p3) |
| NORMAL MODE (M) | lit in normal mode (power-on default; after FUNCTION; automatically after completing time entry/check) |
| PITCH MODE (G) | lit in pitch mode; also lit while PITCH MODE is held for shift / shift display / tuning |
| TIME MODE (O) | lit in time mode |
| Selector 1–8 LEDs (white keys) | normal mode: currently selected pattern **flashes**; pitch mode: lit for the note pressed/auditioned; with PITCH MODE held in track/play modes: shows shift key (C = no shift); track play: follow the playing pattern |
| Black-key LEDs | pitch entry/audition; shift display |
| LED over 9 | TRANSPOSE DOWN on the current note (pitch mode); ● step (time mode) |
| LED over 0 | TRANSPOSE UP on the current note (pitch mode); ○ step (time mode) |
| LED over 100 | Section A selected — **steady** (normal mode); ACCENT on current note (pitch mode with TAP held); — rest step (time mode) |
| LED over 200 | Section B selected — steady (normal mode); SLIDE on current note (pitch mode with TAP held) |

---

## 12. Ambiguities and behavioural subtleties to resolve (flag for the spec)

1. **Pitch count vs. time-note count mismatch.** The manual only says that tapping more times than there are pitches in pitch-check gives "a random selection of notes" (p13). `[inference]` pitch memory is a fixed-length list (one slot per step) and old/uninitialised entries beyond those written remain; if the time data has more ● than pitches written, the surplus notes play whatever is in those slots (old data, or default after clear). Fewer ● than pitches → surplus pitches are simply unused. The replica needs a defined rule (and what PATTERN CLEAR initialises pitch slots to) — check the other half and hardware references.
2. **Rewriting pitch from the start.** Re-entering PITCH MODE and pressing a key overwrites from note 1; it is not said whether notes after the last newly-entered one keep their old values (expected: yes, see item 1), nor whether accent/slide are cleared for the whole pattern or only for rewritten notes ("the accent (or slide) will be cleared").
3. **TIME MODE early exit.** Auto-return to NORMAL after 16 entries; "Should you fail to press a switch, repeat the operation from 13" implies re-pressing TIME MODE restarts at step 1. What happens to remaining steps if FUNCTION is pressed mid-entry is not stated.
4. **BACK button** in pitch mode is described only vaguely (p13); its role in time mode and track mode is not covered in this half.
5. **TAP real-time write without SUSTAIN** — whether note length follows TAP hold time or is a single step; quantisation rule; behaviour if more taps than pitches (pp36–37).
6. **Whether tap-write is started from PITCH MODE or NORMAL MODE** (p35 step 1 vs p40 note).
7. **Track write: unselected bar.** Does TAP without a new pattern selection keep the bar unchanged (as the check procedure implies), and does a previous shift persist into the next bar unless a pattern is re-selected (p45 "used for the previous pattern")?
8. **When pattern/shift changes take effect** while running (immediately vs. next bar boundary) — not stated for track write; pattern play is in the other half.
9. **D.C. semantics**: CLEAR/RESET while running in track write arms D.C. for the bar being written; it is committed by TAP. What an un-committed D.C. press does, and how a previous D.C. at a later/earlier bar is removed, is not explained here (p46 §5 only says set the new one).
10. **"Other indicators light up when CLEAR/RESET button and FUNCTION button are being pressed"** (p11) — exact LED patterns not specified.
11. **"Four octaves"** (p5) vs. 13 keys ± 1 octave; and the actual sounding octave of un-shifted pattern notes vs. Diagram 1.
12. **Headphone/OUTPUT interaction** (p7) — electrical detail unspecified.
13. **Mode change while running** is prohibited, "turn the POWER switch OFF, and it will return to the normal condition" (p38) — implies the real unit can enter an inconsistent state; a replica must choose (ignore the change until stop, or emulate).
14. **Power-on selection** — "one of" the pattern LEDs flashes and "one of" 100/200 is lit; whether the last selection is remembered is not stated.
15. Printed typos to ignore: wrong circled letters on pp28 and 46 (listed at top); contents page gives battery section as p2 (it is p3).
16. Fixture F5 note 6 was cross-checked against the p38 score and is D# one octave up.

---

## 13. Where page 46 breaks off (join point for pages 47–92)

Page 46 ends mid-procedure in **B. HOW TO CORRECT → 5. CORRECTING THE D.C. POSITION**, with step (6): "Set the D.C. by pressing the CLEAR/RESET button (I), followed by the TAP button (R)."

Page 47 (glanced at only to establish the join) continues with step "(7) Press the RUN/STOP button (K)." and "● IF THE TRACK STILL NEEDS CORRECTION, START FROM OPERATION (3).", then begins **"C. PLAYING THE BASS LINE (ALTERNATIVE METHOD)"** ("In this method you control the order and amount of shift in which the patterns are played by pressing the appropriate key-switches while the TB-303 is playing…"; step 1 "Set the MODE selector (B) to PATTERN PLAY"; step 2 "Select the 1st pattern using the TRACK/PATTERN GROUP selector (C) and SELECTOR switches (N)" → "One of the indicators of the chosen SELECTOR switches lights up and the other one flashes."). Everything from that heading onward belongs to the second half.

Topics referenced in pp1–46 but defined only after p46 (or in the separate Procedure Table): step-number setting (`STEP`), triplets, `DEL`/`INS`, the `BAR` legend under FUNCTION, `D.S.` legend on TAP, BACK button in other modes, MIX IN / SYNC IN / CV / GATE, pattern-play chaining, CHORD SHIFT SCALE, SOUND RANGE TABLE, SPECIFICATIONS, TROUBLE SHOOTING, bars-per-track capacity.

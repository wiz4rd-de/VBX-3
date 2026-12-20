# TB-303 Service Notes: digital / control side

Source: `/mnt/project-files/TB-303_Service-Manual.pdf` (Roland "TB-303 SERVICE NOTES, First Edition", dated Feb. 19, 1982; footer "Nov. 1984 E-2 (3rd Printing Sep. 1986 B-2)"; 10 scanned pages, 400 dpi bilevel).
Working crops are in `/home/user/work/sm-digital/`.

Page map (PDF page = printed page):

| Page | Content |
|---|---|
| 1 | Specifications, panel photo with part call-outs, bottom/rear views, screws |
| 2 | IC data: MC14001B, BA662, HD14584B, µPD650C pinout and port function table, MC14050B, LA4140, AN6562, MC14174B, MC14013B, MC14556B, MC14066B |
| 3 | Block diagram |
| 4 | Schematic, MAIN BOARD (digital) and SWITCH BOARD |
| 5 | Schematic, MAIN BOARD (DAC, VCO, VCF, VCA, ENV, headphone, mixer, power supply) |
| 6 | Adjustment (TEMPO, INT CLOCK, CV), PCB view from component side |
| 7 | Adjustment (VCO, VCF), PCB view from foil side, Preliminary Diagnosis |
| 8 | VCF envelope modulation note, Parts list |
| 9 | Correction sheet (pages 1, 5, 8) |
| 10 | Errata & Supplement ER00056, 1992.07.02 (scanned upside down) |

Conventions used below:

- "Read" means the value is printed and legible. "Traced" means I followed lines on the schematic. "Derived" means I calculated it; the formula is given.
- Anything not printed in the manual is marked as such. Items I could not resolve are collected in section 9.
- Supply symbols on the schematics: hollow triangle = "+6V" logic supply, solid arrow = 12 V, circle-with-cross = 5.333 V, pentagon "BU" = memory backup rail.

---

## 1. CPU, clocks, ports, scan matrix, RAM, backup

### 1.1 CPU (IC8)

| Item | As printed | Where |
|---|---|---|
| Schematic marking | "IC-8 µPD650C -133" | p.4 |
| Parts list | "15179126 µPCD650C-133 CMOS CPU" (sic, "µPCD") | p.8 |
| Port function table heading | "µPD650C-085 FUNCTIONAL DESCRIPTION" (different mask suffix from the schematic) | p.2 |
| Package | 42-pin DIP, "(Top View)" | p.2 |

Pinout as printed on p.2 (arrows show direction):

| Pin | Name | Dir | Pin | Name | Dir |
|---|---|---|---|---|---|
| 1 | CL1 | n/a | 42 | CL0 | n/a |
| 2 | PC0 | I/O | 41 | Vss (0V) | n/a |
| 3 | PC1 | I/O | 40 | PB3 | in |
| 4 | PC2 | I/O | 39 | PB2 | in |
| 5 | PC3 | I/O | 38 | PB1 | in |
| 6 | INT (overlined) | in | 37 | PB0 | in |
| 7 | RES | in | 36 | PA3 | in |
| 8 | PD0 | I/O | 35 | PA2 | in |
| 9 | PD1 | I/O | 34 | PA1 | in |
| 10 | PD2 | I/O | 33 | PA0 | in |
| 11 | PD3 | I/O | 32 | PI2 | out |
| 12 | PE0 | out | 31 | PI1 | out |
| 13 | PE1 | out | 30 | PI0 | out |
| 14 | PE2 | out | 29 | PH3 | out |
| 15 | PE3 | out | 28 | PH2 | out |
| 16 | PF0 | out | 27 | PH1 | out |
| 17 | PF1 | out | 26 | PH0 | out |
| 18 | PF2 | out | 25 | PG3 | out |
| 19 | PF3 | out | 24 | PG2 | out |
| 20 | TEST | in | 23 | PG1 | out |
| 21 | (+5V) Vcc | n/a | 22 | PG0 | out |

Port function table, transcribed from p.2:

| Port | Bits : pins | Printed description |
|---|---|---|
| PH | 0-3 : 26, 27, 28, 29 | "Scanning signal outputs to switches / Switching signal outputs to STATUS BUFFER & GATE" |
| PA | 0-3 : 33, 34, 35, 36 | "Switch scanning signal inputs / STATUS (TEMPO CLOCK. START/STOP. TAP) inputs" |
| PB | 0-3 : 37, 38, 39, 40 | "Inputs from switch board switches" |
| PG | 0-3 : 22, 23, 24, 25 | "Drive signals to switch board LEDs" |
| PE | 0-3 : 12, 13, 14, 15 | "MEMORY ADDRESS" |
| PD | 0-3 : 8, 9, 10, 11 | "MEMORY ADDRESS" and "PITCH DATA" |
| PF | 0-3 : 16, 17, 18, 19 | "MEMORY ADDRESS" and "PITCH DATA" |
| PC | 0-3 : 2, 3, 4, 5 | "Data Inputs/Outputs" |
| PI | 0 : 30 | "Memory WE" |
| PI | 1 : 31 | "Pitch data latch strobe" |
| PI | 2 : 32 | "Gate signal" |

The "PITCH DATA" bracket on p.2 spans PD and PF. The schematic shows PE0 also leaves the CPU area (accent data, section 3).

Actual connections of each CPU pin, traced on p.4:

| Pin | Signal | Connected to |
|---|---|---|
| 1 / 42 | CL1 / CL0 | T1 IFT coil S74230 (YEL) secondary ends; coil tap to C12 0.01 µF to GND; TP3 at CL1 |
| 6 | INT | R38 33K from the interrupt oscillator (TP2) |
| 7 | drawn "PR" on the schematic (RES on p.2) | Power-on reset line (section 5.4) |
| 20, 21 | TEST, Vcc | Drawn tied together, to the D2/C1 logic supply |
| 41 | Vss | GND |
| 2-5 | PC0-PC3 | R51-R54 15K x4 pull-downs to GND; via R44, R41, R40, R39 (3.3K x4) to RAM D0-D3; also to switch-board connector pins 22, 21, 20, 19 (four directly driven LEDs) |
| 8-11 | PD0-PD3 | R43, R42, R49, R50 47K x4 pull-downs; RAM address pins 7, 6, 5, 15; off-page 1-4 to IC9 pitch latch |
| 16-19 | PF0-PF3 | RAM address pins 1, 2, 3, 4; PF0, PF1 also off-page 5, 6 to IC9 |
| 12, 13 | PE0, PE1 | RAM address pins 16, 17; PE0 also off-page 7 (accent data to IC13) |
| 14, 15 | PE2, PE3 | IC2 (4556) pins 14 (A), 13 (B): RAM chip select |
| 22-25 | PG0-PG3 | Switch-board pins 3-6 to R212, R213, R215, R214 (3.3K) to LED row sinks Q208, Q207, Q205, Q206 |
| 26-29 | PH0-PH3 | Switch-board pins 7-10 to R209, R222, R226, R224 (2.2K) to column drivers Q209, Q211, Q213, Q212; also R25, R24, R26, R27 (47K x4) to base of Q5 |
| 33-36 | PA0-PA3 | R55-R58 15K x4 pull-downs; switch-board pins 11-14; IC7 outputs via D10, D11, D13, D12; encoder diodes D14-D22 |
| 37-40 | PB0-PB3 | Switch-board pins 15-18 (key rows); pull-downs R48 15K (PB0, main board, returned to the DIN pin 2 / R28 node), R218, R219, R223 15K x3 (PB1, PB2, PB3, switch board) |
| 30 | PI0 | R23 22K, D4, base of Q4 (R7 10K base to GND); Q4 collector = RAM WE |
| 31 | PI1 | Off-page 8: clock of IC9 and IC13, and "SLIDE ON/OFF" |
| 32 | PI2 | Off-page 9: R146 22K to Q37 (gate) |

### 1.2 CPU clock (p.4, p.8)

- T1 = "IFT coil S74230 (yellow), CPU clock" (part 12449217). C12 = 0.01 µF from the coil tap to GND.
- TP3 waveform printed as a sine with period "2.2 µs". Derived frequency = 1 / 2.2 µs ≈ 455 kHz.
- The PCB overlay (p.6) labels the coil "CPU RATE" and repeats "2.2µs". There is no printed adjustment procedure for it.

### 1.3 Interrupt clock (p.4, p.6)

- Oscillator: one section of IC6 (HD14584B Schmitt inverter), input pin 9, output pin 8.
- C8 = 0.033 µF from pin 9 to GND.
- Charge path from pin 8 to pin 9: R37 120K in series with TM2 470K(B), wired as a rheostat.
- Discharge path in parallel: R33 22K in series with D8, oriented so C8 discharges into pin 8 when the output is low.
- Output pin 8 = TP2, then R38 33K to INT (pin 6).
- TP2 waveform printed: high level with narrow negative pulses, period "1.8ms" (p.4). Adjustment on p.6: "INT CLOCK, Check point: TP2, Adjust TM2 for 1.8ms ± 0.2ms".
- Derived: interrupt rate = 1 / 1.8 ms ≈ 556 Hz (range 500-625 Hz over the tolerance).
- Derived low-pulse width ≈ R33 x C8 x ln(VT+/VT-) = 0.73 ms x about 0.4 ≈ 0.3 ms. The Schmitt thresholds are not printed, so this is an estimate.

### 1.4 Key / switch / LED scan matrix (p.4, traced)

Column strobes (PH, active low):

- PH0-PH3 go through R209, R222, R226, R224 (2.2K) to the bases of PNP Q209, Q211, Q213, Q212 (2SA937(Q)), emitters on the switch-board +V rail.
- Each collector feeds one column through a boxed diode "S-5500G x4": D226, D232, D236, D233.
- Each column line carries both the anodes of four matrix LEDs and one side of four key switches.
- A column is active when its PH line is low.

Row returns for keys go to PB0-PB3 (active high, 15K pull-downs). LED rows are sunk by NPN Q208, Q207, Q205, Q206 (2SC2021(R), emitters to GND, 100 Ω collector resistors R210, R211, R216, R217), driven by PG0-PG3 (active high).

Key matrix. Key names come from the PCB position of each switch (p.6) against the panel photo (p.1) and the block-diagram labels (p.3):

| | PB0 (pin 15) | PB1 (pin 16) | PB2 (pin 17) | PB3 (pin 18) |
|---|---|---|---|---|
| PH0 (Q209, D226) | S8 = C | S10 = D | S12 = E | S13 = F |
| PH1 (Q211, D232) | S15 = G | S17 = A | S19 = B | S20 = high C |
| PH2 (Q213, D236) | S21 = DOWN | S22 = UP | S23 = ACCENT | S25 = SLIDE |
| PH3 (Q212, D233) | S14 = F# | S16 = G# | S18 = A# | S26 = BACK |

D228 and D229 are drawn in parallel with S14 and S16 (anode on the PH3 column, cathode on the row). See section 9, item 3.

Switches read on PA0-PA3 (active high, 15K pull-downs R55-R58), each through a series diode:

| Strobe | PA0 (pin 11) | PA1 (pin 12) | PA2 (pin 13) | PA3 (pin 14) |
|---|---|---|---|---|
| PH0 | MODE switch bit 0 | MODE switch bit 1 | S9 = C# (D225) | S11 = D# (D227) |
| PH1 | PATT. GROUP / TRACK bit 0 | bit 1 | bit 2 | not used |
| PH2 | S4 = PATTERN CLEAR (D222) | S6 = FUNCTION (D223) | S7 = PITCH MODE (D224) | S24 = TIME MODE (D235) |
| PH3 | not used | not used | not used | not used |
| all PH high | RUN/STOP status | TAP status | DIN pin 5 status (Q7) | TEMPO CLOCK status |

- The MODE switch common (switch-board pin 25) is fed from the PH0 column via D230.
- The PATT. GROUP / TRACK switch common (pin 24) is fed from the PH1 column via D231.
- Status gating: R25, R24, R26, R27 (47K) from PH0-PH3 to the base of Q5 (PNP, emitter to the logic supply, collector load R22 10K to GND). Q5's collector drives the common inputs (pins 5, 9, 2, 12) of IC7 (4001 quad NOR).
- Any PH low turns Q5 on, so its collector is high and all NOR outputs are low (status blocked).
- All PH high turns Q5 off, so the common inputs are low and each NOR gate inverts its status input onto PA through D10, D11, D13, D12.

IC7 status inputs:

| IC7 gate (in, out) | Source | Pull-up | Output diode to |
|---|---|---|---|
| pin 6, pin 4 | Q1 collector (RUN/STOP, inverted) | R8 15K | D10 to PA0 |
| pin 8, pin 10 | Q2 collector (TAP, inverted) | R11 33K | D11 to PA1 |
| pin 1, pin 3 | Q7 collector (DIN pin 5, inverted) | R17 100K | D13 to PA2 |
| pin 13, pin 11 | Q3 collector (TEMPO CLOCK, inverted) | R14 15K | D12 to PA3 |

Because each signal is inverted twice (transistor, then NOR), PA reads true polarity: PA0 = 1 when running, PA3 = 1 while the clock line is high, PA1 = 1 while TAP is pressed.

TAP switch S27 is not scanned: switch-board +V, D234, S27, pin 27, R13 22K, Q2 base (R12 10K to GND).

RUN/STOP switch S5 is not scanned: it grounds switch-board pin 1 (section 4.3).

LED matrix (16 LEDs, GL3AR2). Assignment is from PCB position: each LED sits directly above its key.

| | Column PH0 | Column PH1 | Column PH2 | Column PH3 |
|---|---|---|---|---|
| Row PG0 (Q208, R210, R212) | D204 = C | D211 = G | D217 = DOWN | D205 = C# |
| Row PG1 (Q207, R211, R213) | D206 = D | D213 = A | D218 = UP | D207 = D# |
| Row PG2 (Q205, R216, R215) | D208 = E | D215 = B | D220 = ACCENT | D210 = F# |
| Row PG3 (Q206, R217, R214) | D209 = F | D216 = high C | D221 = SLIDE | D212 = G# |

A matrix LED is lit when its PH column is low and its PG row is high.

Directly driven LEDs. Each has a 680 Ω anode resistor to switch-board +V and an NPN sink whose base is fed through 47K with a 1 µF/50 V capacitor from base to GND ("1/50 x4"):

| CPU line | Connector pin | Base resistor | Transistor | Base cap | LED resistor | LED | Panel function (from PCB position) |
|---|---|---|---|---|---|---|---|
| PC3 | 19 | R201 47K | Q202 | C202 | R206 680 | D202 | PITCH MODE |
| PC2 | 20 | R202 47K | Q201 | C201 | R208 680 | D203 | FUNCTION ("NORMAL MODE") |
| PC1 | 21 | R221 47K | Q210 | C203 | R220 680 | D214 | A# |
| PC0 | 22 | R227 47K | Q214 | C205 | R225 680 | D219 | TIME MODE |

Derived: base filter time constant = 47K x 1 µF = 47 ms, so these LEDs follow the average of the PC bus, which also carries RAM data.

RUN/BATTERY LED D201:

- Q203 (PNP, emitter on switch-board +V) has base divider R207 1.8K to +V and R203 10K to GND. Collector to R204 680 Ω, D201, collector of Q204 (NPN, emitter GND).
- Q204 base is fed through R205 47K from switch-board pin 2, the RUN line.
- Derived: Q203 conducts when +V x 1.8 / 11.8 exceeds about 0.6 V, i.e. +V above about 3.9 V. So the LED lights only when RUN is high and the supply is above roughly 4 V (battery check).

Main-board to switch-board connector (numbers as printed at the board boundary, p.4):

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | RUN/STOP switch S5 | 15-18 | PB0-PB3 |
| 2 | RUN line to LED driver | 19-22 | PC3, PC2, PC1, PC0 |
| 3-6 | PG0-PG3 | 23 | +V, from the logic supply through D23 (boxed diode symbol, type not printed) |
| 7-10 | PH0-PH3 | 24 | TRACK / PATT. GROUP switch common |
| 11-14 | PA0-PA3 | 25 | MODE switch common |
| 27 | TAP | 28 | GND |

- Pin 26 appears on the PCB overlay ("23 ... 26") but is not shown on the schematic.
- One unnamed electrolytic sits between switch-board +V and GND. The PCB shows C204 and C206, which have no designator on the schematic.

### 1.5 RAM (IC3, IC4, IC5) and chip select (IC2)

- Three "µPD444C" (part 15179305, "CMOS RAM"), 18-pin. The schematic shows 10 address pins and 4 data pins each. Derived capacity: 3 x 1024 x 4 bits = 3072 nibbles.
- Data: D0-D3 = pins 11, 12, 13, 14, from PC0-PC3 through R44, R41, R40, R39 (3.3K x4), common to all three chips.
- Vcc = pin 18 (BU rail), GND = pin 9, WE = pin 10, CE = pin 8.

Address pins, in the order printed under IC-4 ("7 6 5 15 1 2 3 4 16 17"):

| RAM pin | 7 | 6 | 5 | 15 | 1 | 2 | 3 | 4 | 16 | 17 |
|---|---|---|---|---|---|---|---|---|---|---|
| CPU line | PD0 | PD1 | PD2 | PD3 | PF0 | PF1 | PF2 | PF3 | PE0 | PE1 |

Chip select: IC2 (4556, one half used).

- Pin 14 (A) = PE2, pin 13 (B) = PE3. Pins 15, 8, 3, 2, 1 are grounded. Pin 16 (Vdd) is on BU.
- Outputs: Q1 (pin 11) to IC5 CE, Q2 (pin 10) to IC3 CE, Q3 (pin 9) to IC4 CE. Q0 (pin 12) is unused.

| PE3 | PE2 | Selected chip |
|---|---|---|
| 0 | 0 | none |
| 0 | 1 | IC5 |
| 1 | 0 | IC3 |
| 1 | 1 | IC4 |

Write enable: WE of all three chips is common, pulled up to BU by R6 33K, and pulled low by Q4 (NPN) when PI0 is high (R23 22K, D4 in series, R7 10K base to GND). PI0 = 1 means write.

### 1.6 Memory backup and batteries (p.3, p.4, p.5)

- Batteries: "1.5V x 4" (spec: "6V: 1.5V battery x 4"). Terminals 30 (+) and 29 (-, to GND).
- BU rail = diode-OR of two sources: D38 from battery + (terminal 30, ahead of the power switch) and D39 from the switched supply (collector side of Q44). The block diagram calls it "CMOS MEMORY BACK UP"; the PCB overlay marks it "BU 6V".
- BU feeds only RAM Vcc (C57 100 µF/6.3 V, R6 pull-up) and IC2 Vdd.
- With power off, Q4 is off so WE is held high by R6. PE2 and PE3 are undriven, which selects no chip if they sit low; the manual does not state this.
- Diode types for D38 and D39 are not printed on the schematic. The parts list includes one germanium type (1S-188FM).

---

## 2. Pitch data path

### 2.1 Latch IC9 (4174) and buffers IC10 (4050), p.5

- IC9 "4174" (HD14174BP hex D flip-flop). Pins 1 and 16 to 5.333 V, pin 8 GND, pin 9 clock from PI1 (off-page 8).
- IC10 "4050" buffers the two most significant bits and is also powered from 5.333 V.
  - Four sections in parallel (inputs 5, 7, 9, 11; outputs 4, 6, 10, 12) buffer IC9 pin 10.
  - Two sections in parallel buffer IC9 pin 7. The correction sheet (p.9) redraws these as inputs 3, 14 and outputs 2, 15.
- The 4174 latches on the rising edge of its clock (truth table, p.2).

| DAC weight | CPU line | Off-page tag | IC9 D pin | IC9 Q pin | Buffer | Rung resistor |
|---|---|---|---|---|---|---|
| bit 0 (1) | PD0 | 1 | 4 | 5 | none | R82 |
| bit 1 (2) | PD1 | 2 | 13 | 12 | none | R81 |
| bit 2 (4) | PD2 | 3 | 3 | 2 | none | R80 |
| bit 3 (8) | PD3 | 4 (tag printed defectively) | 14 | 15 | none | R79 |
| bit 4 (16) | PF0 | 5 | 6 | 7 | IC10 x2 | R87 |
| bit 5 (32) | PF1 | 6 | 11 | 10 | IC10 x4 | R90 |

The tracing gives a monotonic PD0-PD3, PF0-PF1 = bit 0 to bit 5 assignment, which supports it.

### 2.2 D/A converter (p.5)

- Printed note: "(R74-R90) → 200K" and "MATCHED PAIR .1% SELECTED MFR: R74-R90". All 17 resistors are 200 kΩ.
- Topology: R-2R ladder.
  - Rungs (2R = 200K): R90, R87, R79, R80, R81, R82, from MSB to LSB.
  - Each series element is two 200K in parallel (R = 100K): R88 with R89, R85 with "R96" (very likely R86, see section 9), R83 with R84, R76 with R77, R74 with R75.
  - Terminator R78 (200K) from the LSB node to the circle-with-cross symbol, i.e. the 5.333 V rail, not ground.
- Reference: the 5.333 V rail (IC16 pin 7), which is also the logic-high level of IC9 and IC10.
- Output node (MSB end) goes to IC11b (AN6562) pin 5.
  - Feedback: R107 2.2K from output pin 7 to pin 6 (unity-gain follower). Pin 7 = TP4.
  - Output clamps: D30 to GND and D31 to the circle-with-cross symbol at the TP4 marker.
  - The buffer output is the "CV" line: it goes to the VCO and directly to J3 (CV jack), with no series resistor drawn.

Derived transfer function, with N = latched 6-bit code (0-63):

- V_CV = 5.333 V x (N + 1) / 64 = (N + 1) / 12 V. The "+1" comes from the terminator being returned to the reference.
- Step size = 5.333 / 64 = 83.33 mV = 1/12 V per code, i.e. one semitone per LSB at 1 V/octave.
- Ladder output resistance = R = 100 kΩ. This matters for slide (section 3.3).

Printed calibration points and the codes they imply:

| Printed statement | Where | Implied code N |
|---|---|---|
| "CV OUT: 2.75V (A KEY)", "TUNE: 110 Hz" | p.5 | 32 |
| "CV KEY C=1.000V" | p.5 | 11 |
| "C (double overline) =4.000V" | p.5 | 47 |
| "CV Out: +1V to +5V (1 volt/oct)" | p.1 | 11 to 59 |
| "WIDTH: 1 OCT./VOLT" | p.5 | n/a |

Derived key voltages, from A = 2.75 V and the CV adjustment procedure:

| Key | CV | Code N |
|---|---|---|
| Low C with TRANSPOSE DOWN | 1.000 V | 11 |
| Low C | 2.000 V | 23 |
| A | 2.750 V | 32 |
| High C | 3.000 V | 35 |
| High C with TRANSPOSE UP | 4.000 V | 47 |
| Top of track key-shift range | 5.000 V | 59 |

- The spec gives "3 octaves (PATTERN) w/TRANSPOSE, 4 octaves (TRACK) w/Key shift", which matches 1-4 V and 1-5 V.
- Maximum possible output is code 63 = 5.333 V.
- Derived pitch reference: 2.75 V = 110 Hz, so 2.000 V = 65.4 Hz. The VCF waveform note "15ms KEY C" (p.5) agrees: 1 / 65.4 Hz = 15.3 ms. The "9ms KEY A" note agrees with 110 Hz (9.09 ms).

### 2.3 Reference and tuning trimmers

- 5.333 V reference: IC16 (AN6562), section 5.3. Trimmer TM6 4.7K, boxed label "CV", sets the reference and therefore the DAC scale.
- CV adjustment, transcribed from p.6: "CV. Check point: CV out jack. With PITCH mode, press low C key and note the reading — CVL. Press high C key, adjust TM6 for CVL+1.000V±3mV — CVM. While holding down TRANSPOSE UP, press high C key, confirm that the reading is CVM+1.000±3mV."
- TM4 "TUNE" (value print unclear, "4?K(B)", probably 47K(B)) and TM5 "WIDTH" 4.7K are VCO trimmers on p.5 (analog side). VR2 TUNING is 50K(B); the spec gives "TUNING Control: approx. ±700 cents (perfect fifth)".

---

## 3. Gate, accent and slide

No digital timing chart is printed anywhere in the manual. There is nothing showing gate on/off relative to the clock, slide timing, or when the pitch latch is strobed. Everything below comes from the circuit.

### 3.1 Interface signals between digital and analog (off-page tags, p.4 to p.5)

| Tag | CPU line | Destination on p.5 |
|---|---|---|
| 1-4 | PD0-PD3 | IC9 D inputs (pitch bits 0-3) |
| 5, 6 | PF0, PF1 | IC9 D inputs (pitch bits 4, 5) |
| 7 | PE0 | IC13 pin 9 (D): accent data |
| 8 | PI1 | IC9 pin 9 (clock), IC13 pin 11 (clock), and the line labelled "SLIDE ON/OFF" to R59 |
| 9 | PI2 | R146 22K to Q37: gate |

### 3.2 Accent latch

- IC13 "HD14013" (one half): D = pin 9 from PE0; clock = pin 11 from PI1; pins 8 and 10 (set, reset) to GND; pin 14 to the logic supply; pin 7 GND.
- Output Q-bar (pin 12) goes through R141 100K to the base of Q35 (R140 100K base to GND). Q35 collector has R139 100K to 12 V. The collector is the line labelled "ACCENT", which goes to IC12 (4066) control pin 5 (switch pins 3-4) in the envelope section.
- Derived logic: PE0 = 1 at the PI1 rising edge gives Q-bar low, Q35 off, ACCENT line high (about 12 V), switch closed. This assumes PE0 high means accent, which is not stated in the manual.

### 3.3 Slide

- R59 100K from the PI1 line to the base of Q29 (NPN, emitter GND). Collector: R92 100K to 12 V, and to IC12 control pin 12 (switch pins 10-11).
- Q29 collector also goes through R91 1M to the base of Q30 (NPN, emitter GND). Q30 collector: R93 100K to 12 V, and to IC12 control pin 6 (switch pins 8-9).
- C35 = 0.22 µF from the junction of IC12 pins 9 and 10 to GND.
- Switch 10-11 connects C35 to the buffer output (IC11b pin 7). Switch 8-9 connects C35 to the DAC output node (IC11b pin 5).

| PI1 level | Q29 | Switch 10-11 | Switch 8-9 | Effect |
|---|---|---|---|---|
| Low | off | on | off | C35 tracks the buffer output; DAC node unloaded; pitch steps immediately |
| High | on | off | on | C35 loads the 100 kΩ DAC node; pitch glides |

- Derived slide time constant = 100 kΩ x 0.22 µF = 22 ms, plus the 4066 on-resistance (not printed).
- Consequence of the wiring: PI1 is both the latch clock and the slide control. The rising edge latches pitch and accent. If PI1 then stays high, C35 (still charged to the previous pitch) is connected to the DAC node and the note slides from the old pitch. If PI1 returns low straight away, the note steps.
- The pulse width used for a non-slide note is firmware-determined and not given in the manual.

### 3.4 Gate

- PI2, R146 22K, base of Q37 (NPN, R144 10K base to GND, emitter GND).
- Q37 collector, R143 10K, base of Q36 (PNP). R142 10K from Q36 base to 12 V. C72 10 µF/16 V is drawn in parallel with R142 (see section 9, item 5).
- Q36 emitter through R147 22 Ω to 12 V (the resistor is drawn in parentheses). Q36 collector has R145 10K to GND.
- Q36 collector is the "GATE" line: to J4 (GATE jack) directly, and to the VCA / envelope circuits.
- Gate level, printed (p.1): "Gate Out: OFF: 0V; ON: +12V". PI2 high = gate on. The regulated rail is nominally 11.85 V (section 5.3).
- Q37 collector also feeds C54 0.047 µF and R148 10K to the base of Q38 (PNP; R149 10K base to 12 V; emitter via R150 22 Ω to 12 V with C55 47 µF/16 V to GND; collector R151 22K to GND). This differentiates the gate-on edge into a trigger pulse.
- Q38 collector goes through D37 and R152 100 Ω to C62 1 µF/35 V (envelope capacitor), and is the block diagram's "TRIGGER" line. That is analog-voice territory.
- Block diagram (p.3) shows "PI → Q37 → Q36" feeding GATE OUT, GATE and TRIGGER, with "MONO MULTI" ahead of the envelope generator.

---

## 4. Tempo clock, start/stop, DIN sync

### 4.1 Tempo oscillator (p.4)

Components:

- IC6 (HD14584B) section pin 13 in, pin 12 out; second section pin 11 in, pin 10 out.
- C7 0.039 µF from pin 13 to GND. This is the timing capacitor.
- Discharge path from pin 13 to GND: TM1 220K(B) rheostat, R18 47K, VR1 TEMPO 1M(C) rheostat.
- Recharge path: Q6 (PNP, emitter to 5.333 V, collector to C7 / pin 13).
- Q6 base: R31 47K to a node that has C9 0.001 µF to GND and D6 (cathode to pin 10). R19 47K from IC6 pin 2 also reaches the Q6 area (see section 9, item 4).
- Clock output is taken from pin 12 to IC1a pin 3.

Operation (derived):

1. C7 discharges through TM1 + R18 + VR1 until pin 13 reaches the lower Schmitt threshold.
2. Pin 12 goes high and pin 10 goes low. D6 pulls Q6's base low, Q6 turns on and recharges C7 to about 5.3 V.
3. Pin 12 goes low and pin 10 goes high. C9 keeps Q6 on briefly so the recharge completes.

Derived period: T ≈ (TM1 + 47K + VR1) x 0.039 µF x ln(V_start / V_T-), plus the recharge time.

- With ln(...) of about 0.85 (thresholds assumed, not printed) and VR1 = 0, TM1 at about 70K gives 4 ms.
- With VR1 = 1M the period is about 37-40 ms.

### 4.2 Dividers, test point, clock rate

- IC1a (4013): D (pin 5) tied to Q-bar (pin 2), clock (pin 3) from the oscillator. Q (pin 1) = TP1, the tempo clock.
- TP1 on p.4 is drawn as a square wave with "4ms" marked across one half-cycle.
- Adjustment, transcribed from p.6: "TEMPO. Check point: TP1. Turn TEMPO full clockwise. Adjust TM1 for 8ms ± 1ms" (drawn as one full period).
- Derived: maximum clock at TP1 = 1 / 8 ms = 125 Hz.
- The manual does not print the clock resolution (pulses per quarter note). The spec gives "TEMPO Control: (quarter note = 40 to 300)".
  - Assuming 24 pulses per quarter note: 125 Hz x 60 / 24 = 312.5 BPM at maximum, and 40 BPM needs 16 Hz at TP1 (62.5 ms period).
  - The estimated slowest oscillator period (about 37-40 ms, giving 74-80 ms at TP1) is consistent with that.
  - So 24 ppqn fits the printed figures, but it is an inference.
- Block diagram (p.3) chain: "TEMPO VR1 → OSC IC6 → D.F/F DIVIDER IC1 → (sync switch)", and "SCHMITT TRIGGER IC6 → D.F/F DIVIDER IC1 → MONO MULTI C3 R1".

### 4.3 Start/stop logic

- S5 RUN/STOP connects switch-board pin 1 to GND. Pin 1 has R20 33K to the logic supply and C5 1 µF/50 V to GND (debounce; derived time constant 33 ms). It feeds IC6 pin 5, output pin 6.
- IC6 pin 6 clocks IC1b (4013; pin 11 clock, D pin 9 tied to Q-bar pin 12). Each press toggles Q (pin 13), the RUN signal.
- IC1b set (pin 8) is grounded. Reset (pin 10) is on the power-on reset line, so the unit powers up stopped.
- RUN (IC1b Q) goes to:
  - R3 1K and on to the sync switch (section 4.4).
  - C2 220 pF with R5 470K to GND, into IC1a reset (pin 4). The rising edge of RUN resets the divider. Derived time constant about 0.1 ms.
  - C3 0.01 µF with R1 1M and D1 to GND, into IC6 pin 1 (output pin 2). This is the block diagram's "MONO MULTI C3 R1". Derived: pin 2 goes low for roughly R1 x C3 x ln(Vdd / V_T-), on the order of 7-10 ms (thresholds not printed).
- IC6 pin 2 goes to:
  - R19 47K into the Q6 circuit. While pin 2 is low, C7 is held charged, so the oscillator is stopped and re-phased.
  - C4 220 pF with R4 470K to GND, into IC1a set (pin 6). The rising edge at the end of the mono pulse sets the divider.
- Derived start sequence: on RUN, TP1 is forced low and the oscillator is held; about 10 ms later TP1 is forced high and the oscillator is released from a fully charged capacitor. The first clock edge therefore has a fixed delay after start.
- When stopped, IC6 pin 2 is high and the oscillator free-runs.

### 4.4 DIN SYNC jack (p.3, p.4)

Pin list as printed on both the schematic and the block diagram:

| DIN pin | Printed function | Circuit (traced) |
|---|---|---|
| 1 | RUN/STOP | Sync-switch pole B common; R10 100K to Q1 base (R9 33K to GND); also to switch-board pin 2 (RUN LED) |
| 2 | GND | R28 22 Ω to GND |
| 3 | TEMPO CLOCK | Sync-switch pole A common; R16 100K to Q3 base (R15 33K to GND) |
| 4 | TAP | R182 22K to Q2 base (shared with the front-panel TAP via R13 22K; R12 10K to GND) |
| 5 | "—" (no function printed) | R29 1.5M to Q7 base (R30 100K to GND); read on PA2 |

- The spec calls the jack "SYNC In: DIN connector"; the panel legend is "SYNC IN".
- A two-pole switch is drawn with a dashed line to the socket, i.e. operated by plug insertion.
  - No plug: pole A connects TP1 through R2 1K to the pin 3 node, and pole B connects RUN through R3 1K to the pin 1 node. The CPU and RUN LED see the internal clock and run signal, and both appear on the DIN pins through 1 kΩ.
  - Plug inserted: both internal sources are disconnected. The clock, run/stop status and RUN LED then follow DIN pins 3 and 1 only.
- With a plug inserted the internal oscillator and the RUN/STOP flip-flop keep operating but are disconnected from the CPU.
- Signal levels are not printed. Derived input thresholds:
  - Pins 1 and 3: about 0.6 V x (100K + 33K) / 33K ≈ 2.4 V.
  - Pin 4: about 0.6 V x (22K + 10K) / 10K ≈ 1.9 V.
  - Pin 5: about 0.6 V x (1.5M + 100K) / 100K ≈ 9.6 V.
- Internal source level is CMOS logic (4013 on the roughly 6 V logic supply) through 1 kΩ.

---

## 5. Mode / track switches, power, reset, rails

### 5.1 MODE switch (rotary SRM1034) and PATT. GROUP / TRACK switch (rotary SRM1017)

Schematic contact labels for MODE: TW, TP, PP, PW. Panel legends: TRACK WRITE, TRACK PLAY, PATTERN PLAY, PATTERN WRITE.

Encoding (traced; diodes D14-D22 on the main board; read on PA while PH0 is low):

| MODE position | Diodes | PA1 | PA0 |
|---|---|---|---|
| PP (pattern play) | none | 0 | 0 |
| PW (pattern write) | D17 | 0 | 1 |
| TP (track play) | D14 | 1 | 0 |
| TW (track write) | D16, D15 | 1 | 1 |

PATT. GROUP / TRACK switch, 7 positions, read on PA while PH1 is low. Positions 2, 3 and 4 share the PW, TP and TW encoder nets:

| Position | Diodes | PA2 | PA1 | PA0 |
|---|---|---|---|---|
| 1 | none | 0 | 0 | 0 |
| 2 | D17 | 0 | 0 | 1 |
| 3 | D14 | 0 | 1 | 0 |
| 4 | D16, D15 | 0 | 1 | 1 |
| 5 | D22 | 1 | 0 | 0 |
| 6 | D18, D19 | 1 | 0 | 1 |
| 7 | D20, D21 | 1 | 1 | 0 |

- The code equals position minus 1.
- Panel legend: positions 1-7 for TRACK; PATT. GROUP I, II, III, IV bracket pairs of positions. The print is too coarse to confirm which pairs.

Other switches:

- S1 WAVEFORM slide switch (p.5): selects the sawtooth or square line to the VCF. Analog only; no CPU connection.
- POWER SW: on the VOLUME pot VR8 (part "master vol. & power switch"; panel legend "POWER SW OFF ... MAX").

### 5.2 Power input (p.5)

- J7 adaptor jack ("9VDC", spec "9V: AC adaptor", "80mA to 120mA"), with a switching contact. With no plug, battery + (terminal 30) passes through the jack contact to POWER SW.
- POWER SW feeds the emitter of Q44 (2SB647(C), PNP; base to GND via R169 1.5K, so it is a saturated series pass). Collector goes through R168 2.7 Ω fuse resistor ("FRNB 1/4W") to the +6V rail. Rail capacitors: C63 100 µF/16 V, C64 10 µF/16 V.
- Adaptor regulation is in the negative lead. The adaptor's third jack contact goes to the collector of Q45 (2SB596(O), PNP), whose emitter is GND. Base is fed by an RD6.8EB3 zener from the + rail, with R167 1.5K from base to collector. R166 100K from the collector line to GND.
- Derived: + rail ≈ Vz - Vbe ≈ 6.8 - 0.6 ≈ 6.2 V on the adaptor. On batteries the rail is the battery voltage minus Q44 saturation and the R168 drop.
- Logic supply: +6V through D2 to C1 100 µF/6.3 V. This feeds CPU Vcc, the INT oscillator and, per the PCB overlay's "from D2" markers, the CMOS logic. Derived: about 5.5-5.6 V if D2 is silicon (type not printed).
- IC6's supply pin is drawn fed by D7 from +6V and D9 from 5.333 V (diode-OR), with C71 10 µF/16 V.

### 5.3 DC-DC converter, 12 V and 5.333 V (p.5, with p.9 corrections)

- Converter: T2 "MC102" (parts list "MC102C, DC-DC converter"), Q43 2SD667C, and a second transistor identified on the correction sheet as Q42 = 2SC536.
  - T2 pin 1 to +6V. Pin 2 to Q43 collector and D41.
  - Feedback winding: pin 3 through R170 22 Ω and C66 to Q43 base; pin 4 to GND. C66 is 0.001 on the schematic, corrected to 0.0022 on p.9.
  - R171 3.3K bias from +6V to Q43 base.
  - D41 feeds C68 47 µF/16 V (raw output).
  - Regulation: D42 RD15EB3 zener from the raw output to Q42 base, with C67 base to GND (2.2 µF/50 V on the schematic, corrected to 10 µF/16 V). Q42 shunts Q43's base drive.
  - Derived raw output ≈ 15 V + 0.6 V. The PCB overlay marks "15V".
- Raw 15 V through R172 100 Ω to C69 47 µF/16 V: IC16 supply.
- Raw 15 V through R173 1K (C70 10 µF/16 V) and R176 6.8K to zener D43 (printed "1SZ46A" on the schematic, "158-46A" in the parts list). Then the divider R174 5.6K, TM6 4.7K (rheostat), R180 39K to GND. The tap at the top of R180 goes to IC16 pin 5.
- IC16 (AN6562) second amplifier (pins 5, 6, 7): follower with R177 6.8K from output to pin 6. Output pin 7 = 5.333 V rail (TP5, C60 10 µF/16 V). The schematic notes "5.333V connects to pin 7 of IC16 (POWER SUPPLY)".
  - Derived: 5.333 V = Vz x 39 / (5.6 + TM6 + 39). TM6 from 0 to 4.7K corresponds to Vz from 6.10 to 6.74 V.
- IC16 first amplifier (pins 3, 2, 1): non-inverting from 5.333 V, with R178 2.2K feedback and R179 1.8K to GND. Output pin 1 = "12V" rail (C61 10 µF/16 V).
  - Derived: 5.333 x (1 + 2.2 / 1.8) = 11.85 V.

Rails summary:

| Rail | Source | Nominal | Used by (digital side) |
|---|---|---|---|
| Battery | 4 x 1.5 V | 6 V | Input; BU via D38 |
| +6V | Q44 and R168 (battery), or Q45 regulator (adaptor) | 6 V; about 6.2 V on adaptor (derived) | DC-DC, D2, reset circuit |
| Logic ("from D2") | +6V through D2, C1 | about 5.5 V (derived) | CPU, IC1, IC6, IC7, pull-ups, switch board via D23 |
| BU | D38 or D39 | about 6 V minus one diode drop | RAM x3, IC2 |
| Raw DC-DC | T2, Q43, Q42, D42 | about 15 V | IC16, reference zener |
| 12V | IC16 pin 1 | 11.85 V (derived) | Gate, accent and slide drivers, IC12, analog |
| 5.333V | IC16 pin 7, TM6 | 5.333 V | IC9, IC10, DAC reference, tempo recharge (Q6), analog bias |

Block diagram (p.3) labels: "12V IC16", "5.333V IC16", "6V Q42", "1.5V x 4", "CMOS MEMORY BACK UP", "AC ADAPTER".

### 5.4 Power-on reset (p.4)

- IC6 section pin 3 in, pin 4 out.
- Pin 3: R21 1M to +6V, D3 across R21 (discharges C6 at power-off), C6 1 µF/50 V to GND.
- Pin 4: R181 3.3K pull-up to +6V, then R32 33K in series to the reset line.
- The reset line goes to CPU pin 7 (RES, active high) and IC1b reset (pin 10).
- Derived: reset is asserted for roughly R21 x C6 x ln(Vdd / (Vdd - V_T+)), about 0.7-1 s after power-on (threshold not printed).

---

## 6. Printed waveforms, test points, adjustments, specifications

### 6.1 Test points

| TP | Location | Printed waveform or value |
|---|---|---|
| TP1 | IC1a Q (tempo clock) | Square wave; "4ms" half-period on p.4; "8ms ± 1ms" period at full-clockwise TEMPO on p.6 |
| TP2 | IC6 pin 8 (INT oscillator) | High with narrow low pulses; "1.8ms" (p.4); "1.8ms ± 0.2ms" (p.6) |
| TP3 | CL1 / T1 | Sine; "2.2 µs" |
| TP4 | IC11b pin 7 (CV buffer output) | n/a |
| TP5 | IC16 pin 7 (5.333 V) | "CV KEY C=1.000V, C (double overline) =4.000V" printed beside it |
| TP6 | VCF (analog) | Damped ringing; "2ms ± .5ms"; levels 5.8 V / 5.2 V / 0; "(15ms KEY C : see ADJ. VCF)" |

Other printed waveforms on p.5 (analog side, listed for completeness):

- VCO sawtooth: levels "12V", "5.5V", "GND".
- Square: levels "8V", "5V", "GND"; "(9ms KEY A)".
- Envelope decay: "DECAY VR MAX T=2.5 sec. MIN T=200ms." with T measured from 100% to 10%.

### 6.2 Adjustment procedure, transcribed (p.6, p.7)

"ADJUSTMENT. Adjustments should be done from the component side. Use digital voltmeter or oscilloscope, as appropriate."

- TEMPO: "Check point: TP1. Turn TEMPO full clockwise. Adjust TM1 for [square wave] 8ms ± 1ms."
- INT CLOCK: "Check point: TP2. Adjust TM2 for [negative pulses] 1.8ms ± 0.2ms."
- CAUTION: "The following adjustments will be done in PATTERN WRITE mode. If existing rhythm patterns need to be restored, locate a PATTERN that contains no rhythms or the easiest ones to copy and write it down."
- CV: see section 2.3.
- VCO: "Check point: Q28 source or S1 WAVEFORM terminal. Set TUNE in its middle position. With PITCH mode. While tapping CL and CH keys alternately, adjust TM5 WIDTH for 2:1 waveforms. Press A key and adjust TM4 for 110Hz. Confirm 4:1±0.5% with CL and CH + TRANSPOSE UP."
- VCF: "Check point: TP6. Panel settings: CUTOFF FREQ: center; WAVEFORM: SAWTOOTH; RES: Full clockwise; ENV MOD, DECAY, ACC: Full counterclockwise. Adjust TM3 for [ringing] 2ms ± 0.5ms."

### 6.3 Preliminary diagnosis, transcribed (p.7)

"BATTERY. First check the DC voltage. Most users are not so familiar with battery operated equipment as to suspect aged dry cells in the malfunctioning (silent) TB-303 when LEDs other than RUN/BATTERY are lit up."

"MISOPERATION. The versatile TB-303 inevitably needs to be manipulated according to what is instructed in the TB-303 Owner's manual. Symptoms listed below are likely to be found (by the user) in a unit which will be returned for servicing, as an evidence of defect. Confirm the operation following to the steps described in the manual — on the page(s) referenced."

- Patterns (especially note value) are not reproduced as they should be: "[4] TO WRITE YOUR OWN BASS LINE", PP. 49-64.
- Incorrect PATTERN selection: "IMPORTANT NOTES", P. 3.
- The LED above the selected PATTERN switch does not flush [sic]: "(2) Setting the STEP number", P. 53; "b. WRITING A BASS PATTERN IN 3/4", PP. 55-57.
- TRACK fails to store data being written into it.
- Phrases do not repeat in order in TRACK PLAY mode: "SELECTING THE TRACK", PP. 23-32; "B. TO WRITE YOUR OWN BASS LINE", PP. 64-68.
- Melody does not run at the beginning of the 1st measure in TRACK PLAY mode: "[4] LET'S PLAY THE TRACK", PP. 31-32.

Transistor package legend on p.7: 2SC536F, 2SA733P, 2SC2021R, 2SA937Q.

### 6.4 Specifications, transcribed (p.1)

- PATTERN MEMORY CAPACITY: 64: 8 (PATTERN) x 2 (PATT. SECTION) x 4 (PATT. GROUP I, II, III, IV). Contents: Pitch, Value, Accent, Slide.
- MINIMUM STEP: quarter note = four sixteenths, or quarter note = triplet (shown as music symbols).
- STEPs/measure: sixteenth base, 1 to 16 steps (2, 3 or 4 meter); triplet base, 1 to 15 steps (2, 3, 4 or 5 meter).
- Scale: 3 octaves (PATTERN) w/TRANSPOSE; 4 octaves (TRACK) w/Key shift.
- TRACK MEMORY CAPACITY: 64 measures/TRACK, Total 256 measures (64 x 7 TRACKs). Contents: Pattern Order, TRANSPOSE, D.C. (plus a segno sign).
- TUNING Control: approx. ±700 cents (perfect fifth).
- TEMPO Control: (quarter note = 40 to 300).
- CONNECTIONS:
  - Output: Impedance 10kΩ.
  - Headphone: Impedance 8Ω to 30Ω.
  - Gate Out: OFF: 0V; ON: +12V.
  - CV Out: +1V to +5V (1 volt/oct).
  - SYNC In: DIN connector.
  - MIX In: Impedance 100kΩ. Gain: Unity.
- POWER: 6V: 1.5V battery x 4. 9V: AC adaptor. 80mA to 120mA.
- Dimensions: 300(W) x 146(D) x 55(H) mm. Weight: 1.0 kg.
- Boxed note: "READ 'PRELIMINARY DIAGNOSIS' ON PAGE 7 BEFORE STARTING TROUBLESHOOTING".

### 6.5 Block diagram (p.3), digital part

- "CPU CLOCK IFT T1" to CL; "INTERRUPT CLOCK IC6" to INT; "MICRO PROCESSOR IC8".
- "CMOS MEMORY IC 3, 4, 5" on PC, PD, PF, PE, PI.
- PD, PF to "LATCH IC9" to "D/A CONV. R74-90" to IC11 to CV OUT, with IC12 switches and C35 marked "SLIDE".
- PI to "LATCH IC13".
- PI to Q37 to Q36 to GATE OUT, GATE, TRIGGER.
- Switch board: 16-LED matrix with "BOOSTER Q205-8" (PG) and "BOOSTER Q209, 11-13" (PH); 4x4 key matrix to PB.
- Individually labelled switches: RUN/STOP S5, PITCH S7, TIME S24, CLEAR S4, FUNC. S6, TAP S27, D# S11, C# S9; "PATT.G SWITCH S2"; "MODE SWITCH S4".
- "MODE, SCALE ENCODER D14-21"; "STATUS BUFFER GATE IC7"; Q5 drawn as an AND gate of the PH lines.
- Tempo chain as in section 4.2. DIN pin list as in section 4.4.

---

## 7. Parts list entries (p.8, with p.9 and p.10 corrections)

Digital semiconductors:

| Part no. | Type | Description | Used as |
|---|---|---|---|
| 15179126 | µPCD650C-133 (sic) | CMOS CPU | IC8 |
| 15179305 | µPD444C | CMOS RAM | IC3, IC4, IC5 |
| 15159101H0 | HD14001BP | Quad 2-input NOR gate | IC7 |
| 15159105 | HD14013BP or MN4013B | Dual type D flip-flop | IC1, IC13 |
| 15129128 | HD14050BP | Hex buffers | IC10 |
| 15159115 | HD14066BP | Quad analog switch / multiplexer | IC12 |
| 15159133 | HD14174BP | Hex type D flip-flop | IC9 |
| 15159308 | HD14556BP | Dual binary to 1-of-4 decoder/demultiplexer | IC2 |
| 15159303H0 | HD14584B | Hex Schmitt trigger | IC6 |
| 15189138 | AN6562 | Dual op amp | IC11, IC16 |
| 15229802 | BA662(A) | Vari-conductance amp | IC15 |
| 15199509 | LA4140 | AF power amp | IC14 |

Transistors, FETs, LED, diodes:

| Part no. | Type | Note |
|---|---|---|
| 15119105 | 2SA733(P) | All PNP on main board |
| 15119602 | 2SB647(C) | Q44 |
| 15119806 | 2SB596(O) | Q45 |
| 15129602 | 2SD667(C) | Q43 |
| 15129121 | 2SC2021(R), or 15129608 2SD637(R) (p.9) | All NPN on switch board |
| 15129130 | 2SC1583(F) | Dual transistor |
| 15129131 | 2SC2291(F) | Dual transistor |
| 15129102 | 2SC536(F) (added on p.9) | Q42 |
| "15119121" as typed | 2SA937(Q), or 15119607 2SB642(R) (added on p.9) | All PNP on switch board |
| 15139101 | 2SK30TM(Y) | FET |
| 15139102 | 2SK30TM(O) | FET |
| 15029109 | GL3AR2 | LED (all 21) |
| 15019120 | 1S2473 | Si diode |
| 15019209 | S-5500G | D226, D232, D236, D233 |
| 15019122 | 1S-188FM | Ge diode |
| 15019655 | RD6.8EB-3, or 15019656 RD6.8EB2-T | Zener |
| 15019653 | RD15EB-3 | Zener (D42) |
| 15019126 | 1SS-133 | Si diode |
| 15019630 | "158-46A" as printed | Reference zener D43 (schematic: 1SZ46A) |

The schematic note says main-board NPN transistors are 2SC945(P). That type is not in the parts list.

Switches, sockets, coils:

| Part no. | Type | Description |
|---|---|---|
| 13119601 | SRM1017 | Rotary, "TRACK, INSTRUMENT" (the PATT. GROUP / TRACK selector) |
| 13119303 | SRM1034 | Rotary, MODE |
| 13129715 | KHC10901 | Push, "All switches on the switch board" (S4-S27) |
| 13159114 | SSFZ-22-07 | Slide, "SYNC in/out" |
| 13429609 (corrected from 13429706) | TCS0727-01-010 (corrected from TCS0737-01-010) | DIN connector, Sync |
| 13449218 | HLJ0305-01-030 | Jack, MONO |
| 13449217 | HLJ0305-01-010 | Jack, STEREO |
| 13449401 | SG8026 | Jack, MINI |
| 13449706 | HEC0470-01-230 | Adaptor jack, AC adaptor |
| 12449217 | S74230 (yellow) | IFT coil, CPU clock |
| 12449507 | MC102C | DC-DC converter |

Potentiometers and trimmers:

| Part no. | Type | Use | Schematic designator and value |
|---|---|---|---|
| 13219333 | K161100FAE-1MC | tempo | VR1, 1M(C) |
| 13219334 | VM11R851A-5M1411-50KA | master vol. & power switch | VR8, 50K(A) |
| 13219331 | K161B0-50KB | TUNING, ACCENT | VR2 50K(B), VR7 50K(B) |
| 13219340 | K161B0-50kA | CUT OFF FREQ, ENV MOD | VR3 (value not read), VR5 50K(A) |
| 13219339 | K161B0-1MA | DECAY | VR6, 1M(A) |
| 13219775 (corrected from 13219774) | K162T00W-50kB x 2 | RESONANCE | VR4, dual 50K(B) |
| 13299116 | H1051A016-47kB | trimmer | probably TM4 |
| 13299119 | H1051A021-220kB | trimmer | TM1 |
| 13299122 | H1051A023-470kB | trimmer | TM2, TM3 |
| 13299543 | H1021A011-4.7kB | trimmer | TM5, TM6 |
| 12559708 | FRNB 2.7Ω | Fuse resistor | R168 |

Mechanical and other:

- 2201061500 Top case N615.
- 2201061400 Bottom case N-614.
- 2202062300 Battery cover N-623.
- 2202062400 Battery holder N-624.
- 2221027701 Sub panel N-277 (corrected from 2221027700).
- 7312705010 MAIN BOARD OP3127-050 (PCB 291 502C).
- 7312704010 SWITCH BOARD OP3127-040 (PCB 291 503C).
- Knobs: 2247019400 N-194 (master VR & TEMPO); 2247019500 N-195 ("instrument level", the six small knobs); 2247019100 N-191 (RUN/STOP, TAP); 2247019200 N-192 ("step number", key caps); 2247019800 N-198 (rotary switch).
- 1299503 PCB Holder LCBS-12NS.
- 2219028700 Holder N-287 (potentiometer for master vol. & tempo).
- 2343097600 Flat cable 8-core; 2343097700 Flat cable 4-core.
- 2345012500 Terminal board (battery + side); 2345012600 Terminal spring (battery - side).
- 2224011500 Dust cover N-115 (slide switch); 2224050600 Dust cover N-506 (master vol., tempo, rotary switch).

Passive values for the digital section are not in the parts list; they are only on the schematic (given in sections 1-5).

---

## 8. Front panel and mechanical (p.1)

Top strip, left to right (arrows point to rear-panel connectors): MIX IN, WAVEFORM (saw / square symbols), SYNC IN, then the Roland logo.

Six small knobs (N-195): TUNING, CUT OFF FREQ, RESONANCE, ENV MOD, DECAY, ACCENT.

Rear-connector legends on the right: CV, GATE, HEADPHONE, OUTPUT, DC 9V. Then "Bass Line".

Middle strip:

- TEMPO knob, with "SLOW" and "FAST".
- "TRACK / PATT. GROUP" rotary: positions 1-7, with group marks I, II, III, IV.
- MODE rotary: WRITE and PLAY bracketed "TRACK"; PLAY and WRITE bracketed "PATTERN".
- "TB-303 Computer Controlled".
- VOLUME knob, with "POWER SW OFF" and "MAX".

Keyboard strip:

- Left block:
  - "D.C." / "BAR RESET" / "PATTERN CLEAR" button (S4).
  - "PITCH MODE" button with LED (S7, D202).
  - "RUN/BATTERY" LED (D201).
  - "FUNCTION" button (S6) with "NORMAL MODE" LED (D203).
  - "RUN/STOP" button (S5).
  - "BAR" legend.
- 13 note keys labelled C, C#, D, D#, E, F, F#, G, G#, A, A#, B, C, each with an LED.
- Lower legends:
  - "PATTERN 1-8" under the white keys.
  - "SELECTOR 1 2 3 4 5 6 7 8 9 0 100 200".
  - "DEL" and "INS" by keys 2 and 3 (C# and D# positions).
  - "STEP".
  - A triplet symbol.
  - "A" / "B" pattern-section legend (small text below it is illegible).
- Right block:
  - "TIME MODE" with three note-value symbols and its button and LED (S24, D219).
  - Keys "DOWN", "UP" (a bracket legend above them is illegible; presumably TRANSPOSE), "ACCENT", "SLIDE" (S21, S22, S23, S25), each with an LED.
  - "BACK" button (S26).
  - Large "TAP" button (S27) with "D.S.", "WRITE" / "NEXT" legends.

Jack list, with schematic designators (p.5) and part call-outs (p.1 rear view):

| Function | Schematic | PCB silk (p.6) | Part |
|---|---|---|---|
| MIX IN | J1 | (MIX IN) | HLJ0305-01-030 mono (13449218) |
| SYNC IN | (unnumbered) | J2 | DIN TCS0727-01-010 (13429609) |
| CV | J3 | J3 | SG-8026 mini (13449401) |
| GATE | J4 | J4 | SG-8026 mini (13449401) |
| HEADPHONE | J2 | J5 | HLJ0305-01-010 stereo (13449217) |
| OUTPUT | J6 | J6 | HLJ0305-01-030 mono (13449218) |
| DC 9V | J7 | J7 | HEC0470-01-230 (13449706) |
| WAVEFORM switch | S1 | S1 | SSFZ-22-07 (13159114), called out beside the DIN in the rear view |

Mechanical:

- Screws 1-4: 3 x 10 mm Binding, self tapping (Fe, Cr).
- Screws 5-9: 3 x 18 mm Binding, self tapping (Fe, Ni).
- "BOTTOM CASE REMOVAL SCREWS: 3-9".
- Internal call-outs: Bottom case N-614, Terminal board N-125 (2345012500), Battery holder N-624, Terminal spring N-126 (2345012600), Battery cover N-623, Main board ass'y OP3127-050.
- Panel-photo part call-outs:
  - Top case N-615.
  - Sub panel N-277.
  - LED GL-3AR-2.
  - Knob N-191 / Switch KHC-10901.
  - Knob N-192 / Switch KHC-10901.
  - Knob N-194 with Pot K161100FAE-1MC.
  - Knob N-194 with Pot VM11R-851A-5M1411-50kA.
  - Knob N-198 with Switch SRM-1017 and with Switch SRM-1034.
  - Dust cover N-506.
  - "Knbo N-195" [sic].

---

## 9. Illegible, ambiguous or inconsistent items

1. CPU mask number. The schematic and parts list say "-133"; the port function table on p.2 is headed "µPD650C-085". The parts list spells the part "µPCD650C".
2. CPU pin 7 is labelled "PR" on the schematic but RES on the pinout. TEST (pin 20) is drawn tied to Vcc.
3. D228 and D229 are drawn directly across S14 (F#) and S16 (G#), column to row. As drawn, those two keys would always read closed during the PH3 strobe. This is probably a drawing simplification, or the diodes actually serve another purpose. The PCB places D228-D230 next to S11 and S14. I did not trace the copper.
4. Q6 / R19 crossing in the tempo oscillator. R19's upper lead and the Q6 base lead cross the Q6-collector-to-C7 line, and no clear junction dot is visible at 400 dpi. I read it as R19 going to Q6 base, with the collector going to C7. The alternative (R19 to the C7 node) gives a similar "hold oscillator during the start pulse" behaviour but would load the timing capacitor.
5. C72 (10 µF/16 V) is drawn from the 12 V rail to the base of Q36, in parallel with R142. As drawn it would delay gate-on by about 5 ms and stretch gate-off by tens of ms. It may really be supply decoupling drawn loosely (compare C55 on Q38). R147 22 Ω is printed inside parentheses, meaning unknown. Treat gate edge timing from this drawing as unverified.
6. PI1 is shared between the latch clock and "SLIDE ON/OFF". This was traced through a visible junction dot on p.5 and is consistent with only nine off-page lines existing. The block diagram, however, draws SLIDE as coming from port PE and shows IC13 simply as "LATCH" on PI. No timing chart exists to settle it. The functional reading in section 3.3 is my inference.
7. The polarity of the accent bit (PE0 high = accent) is inferred, not printed.
8. Clock resolution (24 ppqn) is not printed. It is inferred from the 8 ms TP1 period and the 40-300 BPM spec.
9. DIN pin 5 is printed as "—" but is wired through 1.5M / 100K to Q7 and read on PA2. Its purpose is not stated.
10. The plug-operated sync switch has no designator. The parts list calls SSFZ-22-07 "slide, SYNC in/out", while the rear-view call-out places that switch beside the DIN where the panel legend reads WAVEFORM. Only one slide switch is listed, so either the DIN socket has integral switch contacts or the parts-list description is wrong.
11. Supply symbols. The same hollow triangle is used for "+6V" and for the post-D2 logic supply. The PCB overlay distinguishes "from D2" points, but the schematic does not say which triangles are which. D23 (feed to the switch board) is drawn boxed with no type.
12. Designator clashes.
    - "S4" is used for both the MODE rotary and a push switch (PATTERN CLEAR). The PCB silk shows MODE as S3.
    - Headphone jack is J2 on the schematic but J5 on the PCB, where J2 is SYNC IN.
    - The block diagram says "6V Q42", but the schematic's 6 V regulator is Q45.
    - The block diagram says encoder "D14-21", but the schematic has D14-D22.
13. In the DAC, the resistor in parallel with R85 is printed "R96". The PCB shows R86 there and the note says the set is R74-R90, so R86 is almost certainly intended.
14. TM4 value is partly illegible ("4?K(B)"); probably 47K(B), matching the only 47 kB trimmer in the parts list. VR3 CUTOFF value was not read (parts list implies 50 kA).
15. D43 type: "1SZ46A" on the schematic, "158-46A" in the parts list. Its voltage is not printed; derived range is 6.1-6.7 V.
16. Diode types for D2, D38, D39 and the encoder diodes are not printed. Schmitt-trigger thresholds are not printed. All derived timing figures that depend on them are estimates.
17. Panel photo is a coarse halftone. The PATT. GROUP I-IV bracket positions, the legend over DOWN / UP, and the small text under the "A / B" legend could not be read with confidence.
18. Switch-board connector pin 26 and capacitors C204 / C206 appear on the PCB overlay but not (by name) on the schematic.
19. Correction sheet (p.9) changes for p.5: IC10 second buffer pins (3, 14 in; 2, 15 out); Q42 = 2SC536; C66 = 0.0022; C67 = 10/16. One further circled detail around R170 / T2 pins 2-3 is too small to interpret.

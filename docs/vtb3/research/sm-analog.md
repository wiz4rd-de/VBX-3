# TB-303 analog voice: extraction from the Roland Service Notes

Source: `/mnt/project-files/TB-303_Service-Manual.pdf` (Roland "TB-303 Service Notes, First Edition", dated Feb. 19, 1982; 3rd printing Sep. 1986). 10 A3 pages, 400 dpi bilevel scans. Working copies and crops are in `/home/user/work/sm-analog/` (`p-05.png` is the main schematic at native 400 dpi; `h5/` and `t5/` hold the crops used).

PDF page map:

| PDF page | Content |
|---|---|
| 1 | Specifications, panel pot/knob part numbers, case views |
| 2 | IC pinouts (BA662, AN6562, LA4140, CMOS), uPD650C port function table |
| 3 | Block diagram |
| 4 | Schematic: CPU, memory, switch board, tempo clock |
| 5 | Schematic: DAC, slide, VCO, VCF, VCA, envelopes, mixer, headphone amp, power supply |
| 6 | Adjustment (tempo, int clock, CV) and component-side PCB layout |
| 7 | Adjustment (VCO, VCF), foil-side PCB layout, transistor outline legend |
| 8 | "VCF Envelope Modulation" explanatory text with Figs 1-3, parts list |
| 9 | Corrections (hand-annotated) to pages 1, 5, 8 |
| 10 | 1992 errata (DIN connector part number only) |

## How to read this report

- Everything stated as a value or connection was read from the schematic on PDF p.5 unless another page is cited.
- "Derived" means computed by me from the printed values; the formula is shown. "Inferred" means my circuit interpretation, not something the manual states.
- Rail symbols on p.5: filled arrow = +12 V; circle with cross = +5.333 V; open triangle = +6 V (battery/logic rail); hatched bar = ground.
- The schematic does not print pot rotation direction. Pot terminals are numbered 1-2-3 with 2 the wiper. I assume terminal 3 is the clockwise end (consistent with every pot: e.g. Volume pin 3 is the signal, pin 1 ground).
- Wire tracing across the long bus between the stages and the pot column was done by eye. Each bus connection listed in section 10 was followed on at least two crops, but a netlist built from this report should be sanity-checked against the items in section 12.

---

## 0. Block diagram (PDF p.3)

Signal flow as drawn:

- CPU port lines -> LATCH IC9 -> D/A CONV (R74-R90) -> series resistor -> buffer IC11 -> CV OUT jack and VCO anti-log.
- Slide: two IC12 switches and C35. One switch sits between the DAC output node and C35, the other (drawn with an inverting control bubble) between C35 and the IC11 output. Both are driven from the line labelled SLIDE, which is the same line that clocks LATCH IC9 and LATCH IC13.
- VCO block: ANTI LOG Q26 -> integrator capacitor -> buffer Q28; reset switch Q24/Q25/Q27 to +12 V; saw-to-square converter Q8; WAVE FORM switch S1. "TIME VR2" (tuning) feeds the anti-log.
- VCF block: summing node (two "+" inputs: VCO and resonance return) -> "TR.C LADDER" -> AMP. ANTI LOG Q10, Q11 below, fed by CO FREQ VR3, ENV MOD VR5, and one gang of RES VR4 with C13.
- VCA block: IC15 with two "+" signal inputs, one from the VCF AMP output and one from the resonance pot wiper. Control from ENV GEN Q31, Q32 (inputs GATE and TRIGGER) plus ACCENT.
- Envelope: gate from CPU PI -> Q37 -> Q36 -> MONO MULTI -> diode -> C62 -> buffer Q40/Q41. DECAY TIME VR6 in series with R138, with an "ACC. ON/OFF" switch across VR6. Envelope output goes to ENV MOD VR5 directly, and through a second accent switch to the accent pot (labelled "ACC VR4" on the block diagram, a misprint for VR7), whose output goes to the VCA and to the second gang of the resonance pot.
- VCA -> VOLUME VR8 -> MIXER Q33, Q34 (second input MIX IN) -> OUTPUT jack and H.P AMP IC14.
- Power: AC adapter or 1.5 V x 4 -> "6V Q42" (schematic calls the regulator transistor Q45) -> "5.333V IC16" -> "12V IC16".

---

## 1. Pitch CV source and VCO (PDF p.5)

### 1.1 DAC and CV buffer (context for the VCO)

- IC9 = 4174 hex D latch, pins 1 and 16 to +5.333 V, pin 8 ground, clock pin 9.
- Inputs (from p.4 connector flags 1-6): IC9 pins 4, 13, 3, 14, 6, 11. Flags 1-4 come from CPU PD0-PD3; flags 5-6 come from two PF lines (PF0/PF1, probable). The port table on p.2 labels PD and PF "PITCH DATA".
- 6-bit R-2R ladder, all resistors R74-R90 are 200 k, "matched pair, 0.1 % selected, MFR" (metal film).
  - Series (2R) arms, one per bit, top to bottom: R90, R87, R79, R80, R81, R82 (200 k each).
  - Rail (R) elements: pairs of 200 k in parallel = 100 k: R88 || R89, R85 || R86 (printed as "R96" on the drawing, almost certainly R86), R83 || R84, R76 || R77, R74 || R75.
  - Bottom termination R78 200 k goes to the +5.333 V symbol, not to ground.
  - MSB is the top arm (IC9 pin 10 -> R90); the two top bits are buffered by paralleled IC10 (4050) sections: pin 10 through four paralleled buffers (inputs 5, 7, 9, 11, outputs 4, 6, 10, 12) into R90; pin 7 through two paralleled buffers into R87. Remaining bits drive directly: pin 15 -> R79, pin 2 -> R80, pin 12 -> R81, pin 5 -> R82 (LSB). The p.9 correction redraws one IC10 section as input pins 3/14, output pins 2/15.
- Ladder output node (top of the ladder) -> IC11b pin 5 (+). IC11b = half of AN6562, follower with R107 2.2 k from output pin 7 to pin 6 (-). Pin 7 is TP4.
- CV line = IC11b pin 7: goes to the CV OUT jack J3 (no series resistor drawn), to the VCO scaling network, and has clamp diodes D31 (anode on CV, cathode to +5.333 V) and D30 (anode ground, cathode on CV).
- Printed annotation at TP5/TP4 area: "CV KEY C = 1.000 V, C (two octaves up) = 4.000 V"; and "CV OUT: 2.75 V (A KEY)".

Derived:

- LSB = 5.333 V / 64 = 83.33 mV = 1/12 V, so one code step = one semitone at 1 V/oct. This is why the reference is 5.333 V (= 16/3 V).
- With the termination tied to +5.333 V the output is Vref x (code + 1)/64 (the termination acts as a permanently-set extra LSB). C = 1.000 V then corresponds to code 11, A = 2.750 V to code 32, top C = 4.000 V to code 47. If the termination were actually ground, subtract one LSB from these codes. The absolute offset is trimmed out by TM4 in any case.
- Ladder output resistance = R = 100 k.

### 1.2 Slide circuit (section 6 of the brief)

Netlist:

- IC12 (4066) switch A: pins 8-9, control pin 6. Pin 8 = DAC output node / IC11b pin 5. Pin 9 = C35 top.
- IC12 switch B: pins 10-11, control pin 12. Pin 10 = C35 top. Pin 11 = IC11b output pin 7.
- C35 = 0.22 uF, C35 top to ground.
- Control: SLIDE ON/OFF line -> R59 100 k -> Q29 base. Q29 NPN, emitter ground, collector to R92 100 k to +12 V. Q29 collector drives IC12 pin 12 directly and R91 1 M -> Q30 base. Q30 NPN, emitter ground, collector to R93 100 k to +12 V and IC12 pin 6.
- The SLIDE ON/OFF line is the same net as IC9 pin 9 (latch clock) and IC13 pin 11 (accent latch clock), fed from connector flag 8 = CPU PI1, which the p.2 table calls "Pitch data latch strobe". So the level the CPU leaves on the strobe after latching selects slide.

Behaviour (inferred from the netlist):

- SLIDE line high: Q29 on, pin 12 low (switch B open); Q30 off, pin 6 high (switch A closed). C35 hangs on the DAC output node, so the buffer input sees the ladder's 100 k output resistance into 0.22 uF.
- SLIDE line low: switch A open, switch B closed. C35 is tied to the buffer output, so it tracks the current CV with no effect on the signal (it is pre-charged to the present pitch, ready for the next slide).

Derived: slide time constant = R_ladder x C35 = 100 k x 0.22 uF = 22 ms (single-pole exponential glide; 99 % in about 101 ms). There is no separate slide resistor; the "portamento R" is the DAC output resistance.

### 1.3 Exponential converter

Netlist:

- CV line -> TM5 4.7 k trimmer (wired as a variable resistor, "WIDTH") -> R106 27 k (metal film) -> node X.
- Node X = base of Q26 right-hand transistor.
- R100 = 560 ohm "POSISTOR" (PTC tempco resistor) from X to +5.333 V.
- R118 100 k from X to the TUNE line = wiper (pin 2) of VR2 TUNING 50 k(B). VR2 pin 1 = ground. VR2 pin 3 goes to a rail symbol that is damaged in the scan (see uncertainties; most likely +5.333 V).
- Q26 = 2SC1583 matched dual NPN. Emitters tied together -> R104 2.2 k -> IC11a output pin 1.
- Q26 left: base to +5.333 V; collector to node S.
- Node S = IC11a pin 2 (-). Also on S: R103 220 k to +12 V; R102 (printed "100", read as 100 k) to the wiper of TM4 ("TUNE", printed "4?K(B)", read as 47 k(B)), whose ends are at +5.333 V and +12 V; C34 0.001 uF from S to IC11a pin 1.
- IC11a (AN6562 half): pin 3 (+) to +5.333 V, pin 1 output.
- Q26 right collector -> integrator node N1 (sinks current out of the timing capacitor).

Equations (inferred, standard servo'd anti-log pair referenced to 5.333 V):

- Iref = (12 - 5.333)/R103 + (V_TM4 - 5.333)/R102 = 30.3 uA + (0 ... 66.7 uA), i.e. 30 to 97 uA over TM4's travel (with R102 = 100 k).
- I_osc = Iref x exp((V_X - 5.333)/V_T).
- V_X - 5.333 = (CV - 5.333) x R100/(R100 + R106 + TM5) + (V_tune - 5.333) x Rx/(R118 + Rx), with Rx = R100 || (R106 + TM5) about 550 ohm (superposition; R118 loading on the CV divider is under 0.6 %).
- For 1 V/oct the CV divider must give V_T ln 2 = 17.9 mV per volt at 300 K: R106 + TM5 = 560/0.01792 - 560 = 30.7 k, so TM5 sits near 3.7 k of its 4.7 k.
- CV is always below 5.333 V, so V_X is below the reference and I_osc is below Iref; rising CV raises the current.
- R100's positive tempco tracks V_T (about +0.33 %/K is what is needed; the manual only says "posistor", no ppm figure).

Tuning pot range (derived): each volt at the VR2 wiper moves V_X by 550/100.55 k = 5.47 mV = 0.305 octave. If VR2 spans 0 to 5.333 V the range is 1.63 octaves = about +/-975 cents; if it spanned 0 to 12 V it would be about +/-2200 cents. The spec page says "approx. +/-700 cents (perfect fifth)" (p.1), which favours the 5.333 V reading.

### 1.4 Sawtooth core

Netlist:

- N1 = top of C33 0.01 uF (other side ground) = Q26 right collector = Q25 emitter = Q28 gate.
- Q25 NPN: emitter N1, collector -> Q27 base, base -> node N2.
- Q27 PNP: emitter +12 V, collector -> D25 anode; D25 cathode -> N2.
- Q24 NPN: collector and base both tied to N2 (diode-connected); emitter -> R101 10 k -> +5.333 V.
- Q28 = 2SK30(O) JFET source follower: drain +12 V, gate N1, source -> R105 10 k -> ground. Source = saw output.

Operation (inferred):

- C33 is discharged linearly by I_osc, so the saw is a falling ramp.
- With Q27 off, N2 rests about one diode drop above 5.333 V at most. When N1 falls far enough below N2 for Q25 to conduct, Q25 collector current turns on Q27, which drives N2 up through D25; Q25 saturates and recharges C33 from the +12 V rail through Q27, D25 and Q25 (regenerative, fast). When C33 is recharged Q25 current stops, Q27 turns off and N2 falls back through Q24 and R101.
- Printed waveform next to the Q28 source (p.5): falling saw, upper level marked 12 V, lower level marked 5.5 V, above GND. Period annotation on the square drawing: "(9 ms KEY A)" i.e. 110 Hz.
- Frequency: f = I_osc/(C33 x dV), dV about 6 to 6.5 V. At 110 Hz, I_osc = 110 x 0.01 uF x 6.5 V = 7.2 uA.

Saw level and offset: about 6.5 V p-p riding between about 5.5 V and 12 V at N1 as annotated. The JFET follower output at the Q28 source is shifted by its V_GS (2SK30(O) at roughly 0.6 to 1 mA into 10 k), so the absolute levels at the source are not exactly those at N1; the manual's drawing points at the source line.

### 1.5 Square wave shaper

Netlist:

- Saw (Q28 source) -> R35 100 k -> Q8 base. In parallel with R35: C10 0.01 uF in series with R34 10 k (speed-up branch).
- Q8 PNP (2SA733): emitter node -> R45 22 k to +12 V, and C11 1 uF/50 V from emitter to ground. Collector -> R36 10 k -> +5.333 V. Collector = square output.

Operation (inferred):

- Q8 conducts while the saw is more than one V_EB below the emitter voltage. The emitter is not a fixed threshold: C11 holds it, R45 charges it toward +12 V and Q8's own conduction discharges it, so the threshold floats to wherever the average emitter current balances R45. The duty cycle is therefore set by this self-biasing loop and shifts with frequency and with the base-drive network; it is not 50 %.
- Output levels: Q8 off -> collector at +5.333 V. Q8 saturated -> collector = 5.333 + 10 k x (V_E - V_CEsat - 5.333)/10 k, close to the emitter voltage. Printed waveform (p.5): levels marked 8 V (high) and 5 V (low) over GND, with rounded/sloped tops, about 3 V p-p, same 9 ms period at key A.
- The drawn square has a slightly drooping top and a curved bottom edge, consistent with the capacitor-held emitter and the C10/R34 edge speed-up.

### 1.6 Waveform switch

- S1 WAVE FORM: one contact from the saw line (Q28 source), one from the square line (Q8 collector), common to the VCF input (R62). No level-matching network: the saw (about 6.5 V p-p) and square (about 3 V p-p) reach the filter through the same 220 k.

---

## 2. VCF (PDF p.5; explanatory text PDF p.8)

### 2.1 Input coupling and ladder

Netlist:

- S1 common -> R62 220 k -> C17 1 uF/50 V -> Q12 left base.
- Bias node B1: R68 2.2 k from +5.333 V; C16 10 uF/16 V to ground.
- R70 2.2 k from Q12 left base to B1. R98 2.2 k from Q12 right base to B1.
- Q12 = 2SC1583 dual NPN, emitters common -> R69 2.2 k -> Q11 collector (control current sink).
- Ladder, from bottom to top. Each left/right pair is two single NPN transistors with base tied to own collector (diode-connected), emitter down:
  - Q12 collectors = emitters of Q13 (left) / Q15 (right). C18 = 0.018 uF between these two nodes.
  - Q13/Q15 collectors = emitters of Q14 / Q17. C19 = 0.033 uF between them.
  - Q14/Q17 collectors = emitters of Q16 / Q23. C24 = 0.033 uF between them.
  - Q16/Q23 collectors = emitters of Q22 (2SC2291 dual NPN). C26 = 0.033 uF between them.
  - Q22: collectors to the filtered supply VF; both bases tied together to node B2. B2 = R115 10 k from VF, C30 10 uF/16 V to ground.
- VF = +12 V through R95 100 ohm, decoupled by C28 47 uF/16 V.

Four differential capacitors: three of 0.033 uF and one of 0.018 uF. The odd one is C18, the first pole directly on the Q12 collectors.

### 2.2 Differential output amplifier

Netlist:

- Left top ladder node (Q22 left emitter) -> C25 0.1 uF -> Q21 right base. Right top ladder node -> C27 0.1 uF -> Q21 left base.
- Q21 = 2SC1583 dual NPN. R113 100 k (left base) and R114 100 k (right base) to bias node B3.
- B3: R116 10 k from +5.333 V; C29 1 uF/50 V to ground; R112 10 k from B3 to Q20 base; R109 10 k from Q20 base to ground.
- Q20 NPN: collector = Q21 common emitters; emitter -> R108 2.2 k -> ground.
- Q21 collectors: R111 2.2 k (left) and R110 2.2 k (right) to VF.
- Q21 right collector -> Q19 base. Q19 NPN emitter follower: collector VF, emitter -> R96 10 k -> ground.
- Q19 emitter -> C14 1 uF/50 V -> node VCFOUT.

Derived bias and gain:

- B3 = 5.333 x 20/30 = 3.56 V; Q20 base = 5.333 x 10/30 = 1.78 V; Q20 emitter current = (1.78 - 0.6)/2.2 k = 0.54 mA, so 0.27 mA per side.
- Collector drop = 0.27 mA x 2.2 k = 0.59 V; Q19 emitter rests near 12 - 0.6 - 0.6 = 10.8 V.
- Single-ended gain from differential input = gm x Rc/2 = (0.27 mA/25.9 mV) x 2.2 k/2 = about 11.4.

### 2.3 Resonance feedback path and the dual pot

VR4 RESONANCE = dual-gang 50 k(B) (K162T00W-50kB x 2, p.1/p.8/p.9).

Gang A (signal):

- Pin 3 = VCFOUT (after C14). Pin 1 = ground. Wiper (pin 2) = node RESW.
- RESW -> C15 1 uF/50 V -> R67 2.2 k -> Q18 base.
- Q18 base bias: R99 100 k to node B4; B4 = R66 100 k from +5.333 V and C22 1 uF/50 V to ground.
- Q18 NPN emitter follower: collector +12 V, emitter -> R94 10 k -> ground.
- Q18 emitter -> C23 1 uF/50 V -> R97 10 k -> Q12 right base (which has R98 2.2 k to B1).

Derived:

- Feedback attenuation into the right base = R98/(R97 + R98) = 2.2/12.2 = 0.18 (treating B1 as AC ground).
- Input attenuation into the left base = R70/(R62 + R70) = 2.2/222.2 = 0.0099. A 6.5 V p-p saw becomes about 64 mV p-p at the base, a 3 V p-p square about 30 mV p-p, both comparable to or larger than V_T, so the input pair is driven well into its tanh nonlinearity.
- The feedback loop contains three series coupling capacitors (C14, C15, C23) plus C25/C27, so it is high-passed. There is no separate frequency-compensation capacitor in the loop other than these.

Gang B (accent sweep) is described in section 5.

### 2.4 High-pass corners in the VCF path (derived, f = 1/(2 pi R C))

| Element | R seen | Corner |
|---|---|---|
| C17 1 uF, input | R62 + R70 = 222 k | 0.72 Hz |
| C25, C27 0.1 uF into Q21 bases | 100 k each | 15.9 Hz |
| C14 1 uF, output | VR4-A 50 k (in parallel with R121 path) | about 3.2 to 3.9 Hz |
| C15 1 uF, feedback pickoff | R67 + R99 = 102 k plus pot source R | about 1.5 Hz |
| C23 1 uF, feedback return | R97 + R98 = 12.2 k | 13.0 Hz |
| C16 10 uF on B1 | R68 || (R70, R98) about 0.7 to 2.2 k | about 7 to 23 Hz (bias node stops being AC ground below this) |

### 2.5 Cutoff control current source

Netlist:

- Q9 PNP: base = junction of R65 10 k (to +5.333 V) and R64 10 k (to ground); collector ground; emitter = node VQ9.
- Q11 NPN: collector -> R69 2.2 k -> Q12 emitters; emitter = VQ9; base = node E10.
- Q10 PNP: emitter = E10; collector = VQ9; base = node B10.
- R71 2.2 k from B10 to VQ9.
- R73 100 k in series with TM3 470 k trimmer (variable resistor, "FREQ") from E10 to the wiper of VR3 CUTOFF FREQ.
- VR3 = 50 k(A): pin 3 = +12 V, pin 1 -> R47 10 k -> VQ9.
- R63 220 k from B10 to the wiper of VR5 ENV MOD.
- VR5 = 50 k(A): pin 3 = main envelope output ENV, pin 1 -> R61 10 k -> VQ9.
- R72 100 k from B10 to the wiper of VR4 gang B (accent sweep network, section 5).

Equations (inferred):

- VQ9 = 5.333/2 + V_EB(Q9) = about 3.27 V. Q9 is a shunt follower that absorbs all currents returned to VQ9.
- I1 = (V_VR3wiper - V_E10)/(R73 + TM3), V_E10 = V_B10 + V_EB(Q10). This current flows through Q10.
- V_BE(Q11) = V_B10 - VQ9 + V_EB(Q10), so I_C(Q11) = I1 x (Is11/Is10) x exp((V_B10 - VQ9)/V_T).
- V_B10 - VQ9 = R71 x [ (V_VR5wiper - V_B10)/R63 + (V_VR4Bwiper - V_B10)/R72 ], i.e. about 10 mV per volt of ENV-MOD wiper offset from VQ9 (2.2/220) and 22 mV per volt of accent-network offset (2.2/100).
- So: the Cutoff pot sets a linear current I1 (made roughly exponential by the pot's A taper); envelope and accent act exponentially on top of it, at about 0.55 oct/V and 1.2 oct/V respectively (9.9 mV/V and 21.5 mV/V divided by V_T ln 2 = 17.9 mV per octave at 300 K).
- I1 range (derived, TM3 mid about 235 k, unloaded pot): VR3 at pin 1 end, wiper = VQ9 + (12 - VQ9) x 10/60 = about 4.7 V, I1 = about 2.5 uA; at pin 3 end, I1 = (12 - 3.9)/335 k = about 24 uA. TM3's full range changes these by about -40 %/+235 %.
- R69 2.2 k only limits the maximum tail current and gives Q11 collector headroom.

Ladder frequency versus current (inferred; not in the manual): each diode-connected transistor carries I/2, r_d = 2 V_T/I; a stage is two r_d with C across them, tau = 4 V_T C/I, nominal f0 = I/(8 pi V_T C). With C = 0.033 uF and V_T = 25.9 mV, f0 = 46.7 Hz per uA. Because a diode ladder's stages load each other the real poles are spread, not four coincident poles at f0, and C18 = 0.018 uF puts the first section about 1.83 times higher than the others.

### 2.6 Manual's own description of the envelope-mod bias (PDF p.8, "VCF ENVELOPE MODULATION")

Paraphrased: in a conventional VCF the envelope rises from a fixed potential and can only open the filter (Fig. 1). In the TB-303, Q9 develops a bias VQ9 for Q10 and Q11 that sets the initial cutoff at the centre of the range (Fig. 2 shows Q11, Q10, VR5 terminals 1-2-3 and a battery symbol "VQ9"). Rotating VR5's wiper towards terminal 3 increases the envelope voltage fed to Q10's base and at the same time changes the bias so that the resting cutoff is lowered, "equal to turning CUTOFF knob counterclockwise" (Fig. 3 shows the envelope curve crossing below the VQ9 line). Because Q10/Q11 convert in anti-log fashion the cutoff stays in an effective range for most of the sweep.

This matches the netlist: the resting envelope voltage is below VQ9 (section 4), so with Env Mod turned up the wiper sits below VQ9 between notes and pulls the cutoff down.

Derived example: Env Mod at maximum (wiper = ENV). ENV peak about 10 V gives V_B10 - VQ9 = (10 - 3.3) x 2.2/222 = +66 mV = +3.7 octaves; ENV at rest about 0.4 V gives -29 mV = -1.6 octaves.

---

## 3. VCA, volume, mixer, outputs (PDF p.5; BA662 pinout PDF p.2)

### 3.1 BA662 pinout (p.2)

Single-in-line 9 pin: 1 = C (control current), 2 = IN-, 3 = IN+, 4 = (unlabelled on p.2; tied with pin 9 to +12 V on the schematic), 5 = -V, 6 = OUT 1 (OTA output), 7 = IN 2 (buffer input), 8 = OUT 2 (buffer output), 9 = +V. Part is BA662A (schematic) / BA662(A) "Vari-conductance amp" (parts list p.8).

### 3.2 VCA netlist

- Signal input A: VCFOUT -> C21 0.01 uF -> R121 220 k -> IC15 pin 3 (+).
- Signal input B: RESW (resonance pot gang A wiper) -> capacitor printed "C22" 0.01 uF (duplicate designator, see uncertainties) -> R122 100 k -> IC15 pin 3.
- Bias node B5: R126 2.2 k (middle digit unclear) from +5.333 V; C37 10 uF/16 V to ground.
- R124 2.2 k from pin 3 to B5. R125 2.2 k from pin 2 (-) to B5.
- Pin 5 = ground. Pins 9 and 4 = +12 V.
- Pin 1 (control): Q31 collector, and cathode of the accent diode (printed D27, see uncertainties).
- Pin 6 (OTA out) = pin 7 (buffer in) = node O.
- Load on O to bias node B6: R128 220 k in parallel with (R127 47 k + R129 22 k in series). B6 = R162 2.2 k from +5.333 V, C40 10 uF/16 V to ground.
- Pin 8 (buffer out) -> C38 1 uF/50 V -> VR8 VOLUME pin 3.

Derived:

- Load resistance = 220 k || 69 k = 52.5 k.
- Input attenuators: 2.2/222.2 = 0.0099 for the VCF output; 2.2/102.2 = 0.0215 for the resonance-wiper signal. So the wiper signal is weighted 2.17 times more than the full output: at maximum resonance the VCA sees about 3.2 times (10 dB) more drive than at zero resonance, for the same VCF output. This is a level make-up that rises with the resonance setting.
- High-pass corners at the VCA input: C21 with R121 + R124: 1/(2 pi x 0.01 uF x 222.2 k) = 71.6 Hz. "C22" with R122 + R124: 1/(2 pi x 0.01 uF x 102.2 k) = 156 Hz. These are the highest high-pass corners in the audio path and act on the fundamental of every bass note.
- Gain (inferred, generic OTA model, not from the manual): v_out = gm x 52.5 k x v_diff with gm about I_C/(2 V_T); with I_C = 45 uA, gm = 0.87 mS, stage gain about 45.7 from pin 3, about 0.45 from VCFOUT via R121.

### 3.3 VCA control current (see also section 4.3)

- Normal: Q31 collector current, at most about (12 - 0.6 - 0.6 - V_C42)/(R133 + R131) = up to about 45 uA.
- Accent adds current through R119/R120/diode (section 5).

### 3.4 Volume, mixer, output

Netlist:

- VR8 VOLUME 50 k(A), ganged with the power switch (VM11R851A...50KA, p.8): pin 3 = C38, pin 1 = ground, wiper -> C59 1 uF/50 V -> R155 47 k -> mixer summing node M.
- MIX IN jack J1 (tip normalled to ground when unplugged) -> C58 1 uF/50 V -> R156 100 k -> M.
- Q34 NPN: emitter = M; base -> R157 10 k -> +5.333 V with C52 10 uF/16 V from base to ground; collector -> R154 100 k -> VM (VM = +12 V through R136 100 ohm, C53 47 uF/16 V to ground).
- Q34 collector -> R158 10 k -> Q33 base. Q33 PNP: emitter VM, collector = node MIXOUT.
- R160 10 k from MIXOUT to ground. R153 100 k from MIXOUT to M (feedback).
- MIXOUT -> C56 1 uF/50 V -> R161 1 k -> OUTPUT jack J6, with R165 100 k from the jack side to ground.
- MIXOUT -> R159 33 k -> C51 2.2 uF/50 V -> IC14 pin 2 (headphone amp input).

Derived:

- Inverting summing amplifier: gain = -R153/R155 = -2.13 for the synth voice, -R153/R156 = -1.0 for MIX IN (spec p.1: "MIX IN impedance 100 k, gain unity").
- MIXOUT DC about V_M + 100 k x I_E(Q34), V_M = 5.333 - 0.6; roughly 5.4 V.
- High-pass corners: C38 with VR8 50 k: 3.2 Hz (up to about 6.6 Hz at full volume where R155 loads the wiper); C59 with R155: 3.4 Hz; C58 with R156: 1.6 Hz; C56 with R161 + R165: 1.6 Hz unloaded, 14.5 Hz into a 10 k load.

### 3.5 Headphone amplifier

- IC14 = LA4140 AF power amp, supplied from the +6 V rail. Pin 2 input; pin 3 -> C50 10 uF/16 V -> R135 4.7 k -> ground (feedback leg); pin 5 ground; pin 9 -> C48 100 uF/6.3 V to ground; C46 0.01 uF between pins 7 and 8; C47 0.0068 uF between pin 4 and pin 9 side; C44 47 uF/16 V bootstrap on pin 8; C49 100 uF/6.3 V supply decoupling.
- Pin 6 output -> C43 1000 uF/6.3 V -> R163 10 ohm and R164 10 ohm -> the two channels of HEADPHONE jack J2. D33 (output to supply) and D32 (ground to output) clamp diodes; C45 0.068 uF output to ground.
- The LA4140 pin-level wiring around pins 4, 7, 8 is cramped on the drawing; treat it as approximate. It is outside the synthesis path.

---

## 4. Gate, trigger and envelope generators (PDF p.5)

### 4.1 Gate and trigger shaping

Netlist:

- Connector flag 9 (CPU PI2, "Gate signal" on p.2) -> R146 22 k -> Q37 base; R144 10 k base to ground. Q37 NPN, emitter ground, collector = node GN (active low).
- Q36 PNP: emitter -> R147 22 ohm (fusible) -> +12 V; base node -> R142 10 k to +12 V, C72 10 uF/16 V to +12 V, R143 10 k to GN. Collector = node GATE, with R145 10 k to ground.
- GATE -> R137 1 k -> D34 (anode at R137) -> GATE OUT jack J4.
- GATE -> D35 (anode at GATE) -> VCA envelope (4.3).
- Q38 PNP: emitter -> R150 22 ohm -> +12 V, C55 47 uF/16 V from emitter to ground; base -> R149 10 k to +12 V, and R148 10 k in series with C54 0.047 uF to GN. Collector = node TRIG, with R151 22 k to ground.
- TRIG -> D37 -> R152 100 ohm -> C62 (main envelope). TRIG -> D36 -> VCA envelope reset (4.3).

Behaviour (derived/inferred):

- GATE is 0 V off, about +12 V on (spec p.1: "Gate out OFF 0 V, ON +12 V").
- Trigger: the falling edge of GN is differentiated by C54 with R148 (+ R149 || Q38 input): time constant 0.047 uF x 10 k = 0.47 ms up to about 0.94 ms. TRIG is a positive pulse of about 12 V lasting on the order of 1 ms, produced only at a gate-on edge. Slid notes hold the gate high, so they produce no new trigger and neither envelope restarts.
- Gate edge softening by C72: at gate-on the Q36 base node must be pulled 0.6 V below +12 V through R143 with C72 across R142 (Thevenin 6 V, 5 k, tau = 50 ms), so GATE rises about 50 ms x ln(6/5.4) = about 5 ms after the CPU gate and after the trigger pulse. At gate-off C72 keeps Q36 conducting until its charge has leaked through R142 and the base, so GATE falls late and with a soft edge (order of 10 ms or more; depends on transistor gain). This is what gives the VCA a click-free release; the exact times are model-dependent and are not printed in the manual.

### 4.2 Main (filter) envelope

Netlist:

- C62 1 uF/35 V from node CE to ground. Charged by TRIG through D37 and R152 100 ohm.
- Q41 NPN base = CE; Q41 emitter -> Q40 base (Darlington); both collectors +12 V. Q40 emitter = node ENV.
- Q39 = 2SK30(Y), gate tied to source and to ground, drain = ENV (constant-current pull-down, I_DSS of the Y grade, nominally 1.2 to 3 mA).
- Discharge path: CE -> R138 68 k -> node DEC -> VR6 ENV DECAY 1 M(A) (pin 1 = DEC; pin 3 and wiper tied together = node P) -> D28 -> diode printed "D27" -> node Mdl -> D26 -> ground (all three in series, anodes towards P).
- R117 22 k from +5.333 V to Mdl (keeps D26 conducting, about 0.21 mA).
- IC12 switch C: pins 3-4, control pin 5. Pin 3 = DEC, pin 4 = P. Closed when ACCENT is high: it shorts VR6.
- ENV goes to VR5 pin 3 (Env Mod) and to IC12 switch D pin 1.

Derived:

- Peak: CE charges to about 12 - V_CEsat(Q38) - V_D37 = about 11.3 V within about 5 x 100 ohm x 1 uF = 0.5 ms (attack is effectively instantaneous, limited by the trigger width). ENV peak = CE - 2 V_BE = about 10 V.
- Decay time constant = (R138 + VR6) x C62: 68 ms (VR6 = 0) to 1.068 s (VR6 = 1 M). Time to 10 % = 2.303 tau = 157 ms to 2.46 s. The schematic prints a decay sketch (100 % to 10 % in time T) with "DECAY VR MAX T = 2.5 sec, MIN T = 200 ms", in agreement.
- Accent: switch C shorts VR6, forcing tau = 68 ms (T about 0.16 to 0.2 s) regardless of the Decay knob.
- Floor: the capacitor discharges towards the three-diode stack, not ground, so CE settles around 1.2 to 1.6 V and ENV (two V_BE lower) settles near 0.2 to 0.5 V. The diode stack roughly cancels the Darlington's offset. Because the stack voltage falls with current, the tail of the decay is not a pure exponential.
- Decay pot is A (log) taper, 1 M (K161B0-1MA, p.8).

### 4.3 VCA envelope

Netlist:

- GATE -> D35 -> R133 2.2 k -> R131 220 k -> Q31 emitter. Q31 PNP: base = node CV42, collector -> IC15 pin 1.
- CV42: C42 1 uF/35 V to ground; R123 1.5 M to +12 V; R132 100 ohm to Q32 collector.
- Q32 NPN: emitter -> R130 100 ohm -> ground; base node -> C41 0.1 uF to ground and R134 22 k from D36 cathode. D36 anode = TRIG.

Behaviour (derived/inferred):

- I_VCA = (V_GATE - V_D35 - V_EB(Q31) - V_C42)/(R133 + R131) while positive, zero otherwise. 222.2 k total.
- At each trigger Q32 dumps C42 through R132 + R130 (200 ohm x 1 uF = 0.2 ms time constant; base drive delayed and smoothed by R134 x C41 = 2.2 ms). With C42 near 0.5 to 1 V the current starts at about (10.8 - 1)/222 k = about 44 uA.
- C42 then recharges towards +12 V through R123: tau = 1.5 M x 1 uF = 1.5 s. The control current falls exponentially towards a negative asymptote and reaches zero when V_C42 = about 10.8 V, i.e. after about 1.5 s x ln(11/1.2) = about 3.3 s. So the VCA "decay" is fixed, slow, and truncated: an exponential with 1.5 s time constant that hits zero at about 3 to 3.5 s.
- Attack: set by how fast GATE rises (4.1) and how fast C42 is dumped; a few milliseconds, with the gate arriving a few ms after the trigger.
- Gate-off: D35 stops conducting, Q31 loses emitter current and I_VCA goes to zero as GATE falls. The release shape is the GATE fall shape of 4.1 (no capacitor on pin 1 or on the R133/R131 node).
- Slid/tied notes: no trigger, so C42 keeps recharging and the level continues to fall from where it was.

---

## 5. Accent circuit (PDF p.5)

### 5.1 Accent flag

- IC13 = HD14013 (half used): D pin 9 from connector flag 7 (a CPU PE line on p.4; which PE bit is not legible), clock pin 11 from the same strobe as IC9. Q-bar pin 12 -> R141 100 k -> Q35 base, R140 100 k base to ground. Q35 NPN, emitter ground, collector -> R139 100 k to +12 V = line ACCENT.
- ACCENT is high (+12 V) when Q-bar is low. It drives IC12 control pins 5 (switch C, decay short) and 13 (switch D).

### 5.2 Accent level pot

- IC12 switch D: pins 1-2, control pin 13. Pin 1 = ENV, pin 2 -> VR7 ACCENT pin 3.
- VR7 = 50 k(B): pin 1 ground, wiper = node ACW.
- With no accent, switch D is open and ACW sits at 0 V through the pot.

### 5.3 Accent to VCA

- ACW -> R119 47 k -> node A1; C36 0.033 uF from A1 to ground; A1 -> R120 22 k -> diode (printed D27; anode at R120) -> IC15 pin 1.

Derived: added control current about (V_ACW x k - V_D - V_pin1)/(R119 + R120) where V_pin1 is about two junction drops above ground; with ACW = 10 V this is about (10 - 0.6 - 1.2)/69 k = about 120 uA, added to the normal 0 to 45 uA. Smoothing time constant (R119 || R120) x C36 = 15 k x 0.033 uF = 0.5 ms. The accent VCA boost therefore follows the (68 ms) accented filter envelope, scaled by the Accent pot, and only exists above the diode/pin-1 threshold of roughly 1.8 V at A1.

### 5.4 Accent to VCF: the accent sweep network

Netlist:

- ACW -> D24 (anode at ACW) -> R46 47 k -> VR4 gang B pin 1.
- VR4 gang B (50 k(B)): pin 3 -> C13 1 uF/50 V -> ground. Wiper (pin 2) -> R72 100 k -> B10 (Q10 base, which has R71 2.2 k to VQ9).

Behaviour (derived/inferred):

- The only DC return for C13 is through R72 and R71 to VQ9 (about 3.3 V), so C13 idles at about VQ9 and D24 only conducts when ACW exceeds V_C13 by a diode drop. D24 prevents C13 from discharging back into the accent pot.
- Resonance at minimum (wiper at pin 1): R72 sees the R46 end of the track. The accent pulse reaches the filter almost directly, divided by R46 against R72 (and the 50 k + C13 branch): a fast bump that follows the accented envelope. C13 is charged only through R46 + 50 k and is isolated from the wiper by the full 50 k.
- Resonance at maximum (wiper at pin 3): R72 sees C13 itself. The accent pulse is integrated: charge time constant (R46 + 50 k) x C13 = 97 ms, discharge time constant (R72 + R71) x C13 = about 102 ms. The contribution to cutoff is a smoothed, delayed swell. Because the discharge time constant is comparable to or longer than a 16th-note step at normal tempos, C13 does not fully discharge between consecutive accented notes and each successive accent starts from a higher voltage: the cutoff peak climbs over a run of accents.
- Intermediate settings mix the two: the wiper divides the track between the "direct" end and the "capacitor" end.
- Scale: 21.5 mV at B10 per volt of (wiper - VQ9), i.e. about 1.2 octaves per volt at the wiper end of R72.

---

## 6. Slide circuit

Covered in section 1.2. Summary: R = 100 k (output resistance of the 200 k/100 k R-2R ladder), C = C35 0.22 uF, switches = two sections of IC12 (4066) driven in antiphase by Q29/Q30 from the latch strobe line, buffer = IC11b (AN6562) follower with R107 2.2 k, tau = 22 ms. Envelope behaviour during slide comes from the absence of a trigger (section 4), not from this circuit.

---

## 7. Power supply and reference rails (PDF p.5, corrections PDF p.9, block PDF p.3)

- Input: 1.5 V x 4 (6 V) or 9 V DC adapter jack J7 (spec p.1: "6 V: 1.5 V battery x 4; 9 V: AC adaptor; 80 mA to 120 mA").
- Power switch (ganged with VR8), series transistor Q44 2SB647(C) with R169 1.5 k base resistor, R168 2.7 ohm fusible resistor (FRNB 1/4 W).
- +6 V regulator: Q45 2SB596(O) with zener D40 RD6.8EB3, R167 1.5 k, R166 100 k, C63 100 uF/16 V, C64 and C65 10 uF/16 V. Rail symbol: open triangle. Feeds logic and the LA4140. A further open-triangle rail via D2 and C1 100 uF/6.3 V and the "BU" memory backup rail via D38/D39 are digital-side.
- DC-DC converter: T2 MC102 with a two-transistor oscillator (Q43 2SD667C drawn; p.9 correction adds "Q42 2SC536" for the second transistor), R170 22 ohm, R171 3.3 k, C66 (0.001 uF printed, corrected on p.9 to 0.0022 uF), C67 (2.2 uF/50 V printed, corrected on p.9 to 10 uF/16 V), rectifier D41, reservoir C68 47 uF/16 V, zener D42 RD15EB3 (about 15 V raw rail).
- Reference: raw rail -> R173 1 k -> C70 10 uF/16 V -> R176 6.8 k -> zener D43 (printed 1SZ46A on the schematic; "158-46A" in the parts list). Across the zener: R174 5.6 k -> TM6 4.7 k (variable) -> R180 39 k -> ground. Junction TM6/R180 -> IC16 pin 5 (+).
- IC16 (AN6562) section B: pin 6 (-) via R177 6.8 k from output pin 7. Pin 7 = +5.333 V rail (TP5), C60 10 uF/16 V. The schematic notes that the +5.333 V symbol "connects to pin 7 of IC16".
- IC16 section A: pin 3 (+) = +5.333 V; pin 2 (-) -> R179 1.8 k to ground and R178 2.2 k from output pin 1. Pin 1 = "+12 V" rail, C61 10 uF/16 V.
- IC16 supply: raw rail through R172 100 ohm, C69 47 uF/16 V.
- Local decoupling in the voice: C32 10 uF/16 V on +12 V and C31 10 uF/16 V on +5.333 V near the VCO; VF (R95 100 ohm, C28 47 uF) for the VCF; VM (R136 100 ohm, C53 47 uF) for the mixer.

Derived:

- +12 V rail = 5.333 x (1 + 2.2/1.8) = 11.85 V nominal. It is a ratio of the 5.333 V reference, so TM6 moves both.
- 5.333 V = V_Z x 39/(39 + 5.6 + TM6), which needs V_Z between about 6.1 V (TM6 = 0) and 6.74 V (TM6 = 4.7 k).
- Reference nodes used by the voice: +5.333 V (DAC reference, expo converter reference, VCO reset floor via R101, square low level via R36, all filter/VCA/mixer bias dividers); VQ9 about 3.27 V (cutoff converter and pot returns); B3 3.56 V (filter output amp); +12 V (VCO charge level, envelope peak, gate level, Cutoff pot top).

---

## 8. Annotations, test points, adjustment procedure, specifications

### 8.1 Printed voltages and waveforms (PDF p.5)

| Location | Annotation |
|---|---|
| IC9 supply | 5.333 V |
| TP4 = IC11b pin 7 | (label only) |
| VCO header | "TM4 TUNE: 110 Hz (set TUNING knob at centre; CV OUT: 2.75 V (A key))"; "TM5 WIDTH: 1 OCT./VOLT" |
| Q28 source | Falling sawtooth, levels 12 V / 5.5 V / GND |
| Q8 collector | Square with sloped top, levels 8 V / 5 V / GND, period "9 ms, KEY A" |
| TP5 = IC16 pin 7 | 5.333 V; "CV KEY C = 1.000 V, high C = 4.000 V" |
| IC16 pin 1 | 12 V |
| TP6 (arrow lands on the VR4 gang A pin 3 line) | Damped ringing burst repeating every "15 ms, KEY C: see ADJ. VCF", ring period "2 ms +/- 0.5 ms", levels 5.8 V / 5.2 V / 0 |
| Envelope | Decay sketch 100 % -> 10 % in T: "DECAY VR MAX T = 2.5 sec, MIN T = 200 ms" |
| DAC | "(R74-R90) 200 k; matched pair 0.1 % selected; MFR: R74-R90"; "POSISTOR: R100" |

Note on TP6: the drawn DC level (5.2 V baseline) cannot exist on the net the arrow touches, because that net is after C14 and returned to ground through the pot. TP6 is probably a node biased from 5.333 V (Q18 base or IC15 pin 3 are candidates). Unresolved.

### 8.2 Adjustment procedure (PDF p.6 and p.7)

General: adjust from the component side; use a digital voltmeter or oscilloscope.

1. TEMPO. Check point TP1. Turn TEMPO fully clockwise. Adjust TM1 for a square wave period of 8 ms +/- 1 ms.
2. INT CLOCK. Check point TP2. Adjust TM2 for a pulse period of 1.8 ms +/- 0.2 ms.
3. Caution: the following are done in PATTERN WRITE mode; note down any pattern that must be restored.
4. CV. Check point: CV out jack. In PITCH mode press the low C key and note the reading (CVL). Press the high C key and adjust TM6 for CVL + 1.000 V +/- 3 mV (= CVM). Holding TRANSPOSE UP, press high C and confirm CVM + 1.000 V +/- 3 mV.
5. VCO. Check point: Q28 source or the S1 WAVE FORM terminal. Set TUNE to its middle position. In PITCH mode, tapping the low C and high C keys alternately, adjust TM5 (WIDTH) for a 2:1 relationship between the two sawtooth periods (drawing shows one long ramp spanning two short ramps). Then press the A key and adjust TM4 for 110 Hz. Confirm a 4:1 ratio +/- 0.5 % between low C and high C + TRANSPOSE UP.
6. VCF. Check point TP6. Panel: CUTOFF FREQ centre; WAVEFORM sawtooth; RES fully clockwise; ENV MOD, DECAY, ACCENT fully counter-clockwise. Adjust TM3 so the ringing period on the waveform is 2 ms +/- 0.5 ms (i.e. resonant frequency about 500 Hz, 400 to 667 Hz within tolerance). The schematic note says this is with key C (15 ms period).

Trimmers: TM1 220 k (tempo), TM2 470 k(B) (CPU clock), TM3 470 k (VCF frequency), TM4 47 k(B) (VCO tune; value partly obscured), TM5 4.7 k (VCO width/scale), TM6 4.7 k (5.333 V reference, hence CV scale and the 12 V rail).

Useful consequence of step 6: with Cutoff at centre and no modulation, the ladder's resonant frequency is defined as 500 Hz. With RES fully clockwise gang B puts C13 (idling at VQ9) on R72, so the accent/sweep input contributes zero, and with ENV MOD at minimum the R63 input sits close to VQ9 as well.

### 8.3 Specifications (PDF p.1) relevant to the voice

- Scale: 3 octaves (pattern) with transpose; 4 octaves (track) with key shift.
- Tuning control: approx. +/-700 cents (perfect fifth).
- Output: impedance 10 k. Headphone: 8 to 30 ohm. Gate out: OFF 0 V, ON +12 V. CV out: +1 V to +5 V (1 volt/oct). Sync in: DIN. Mix in: impedance 100 k, gain unity.
- Power: 6 V (1.5 V x 4) or 9 V adaptor, 80 to 120 mA. Dimensions 300 x 146 x 55 mm, 1.0 kg.
- Tempo 40 to 300.

---

## 9. Parts list for the analog section

### 9.1 Semiconductors (types from PDF p.8, as corrected on p.9; assignment from the schematic p.5)

| Ref | Type | Function |
|---|---|---|
| IC9 | HD14174BP hex D flip-flop | Pitch latch |
| IC10 | MC14050B hex buffer | DAC MSB drivers |
| IC11 | AN6562 dual op amp | a: expo converter servo; b: CV buffer |
| IC12 | HD14066BP quad analog switch | Two slide switches, decay-short switch, accent envelope switch |
| IC13 | HD14013BP dual D flip-flop | Accent latch |
| IC14 | LA4140 AF power amp | Headphone amp |
| IC15 | BA662A "vari-conductance amp" | VCA (OTA + buffer) |
| IC16 | AN6562 dual op amp | 5.333 V reference buffer and 12 V rail |
| Q12, Q21, Q26 | 2SC1583(F) dual NPN | Ladder input pair, VCF output pair, VCO anti-log pair |
| Q22 | 2SC2291(F) dual NPN | Top of ladder |
| Q28 | 2SK30(O) (list: 2SK30TM(O)) | Saw buffer |
| Q39 | 2SK30(Y) (list: 2SK30TM(Y)) | Envelope buffer current sink |
| Q8, Q9, Q10, Q27, Q31, Q33, Q36, Q38 | PNP small signal: 2SA733(P) | Square shaper, VQ9 follower, anti-log input, VCO reset, VCA env, mixer output, gate, trigger |
| Q11, Q13-Q20, Q23, Q24, Q25, Q29, Q30, Q32, Q34, Q35, Q37, Q40, Q41 | NPN small signal (type: see note) | Ladder "diodes", followers, switches, etc. |
| Q43 (and Q42 per p.9) | 2SD667(C); Q42 2SC536 | DC-DC converter |
| Q44 | 2SB647(C) | Power series transistor |
| Q45 | 2SB596(O) | 6 V regulator |
| D40 | RD6.8EB3 (or RD6.8EB2-T) | 6 V regulator zener |
| D42 | RD15EB3 | Raw rail zener |
| D43 | 1SZ46A (list: "158-46A") | Reference zener |
| D24-D28, D30-D37, D41 | Not individually typed on the schematic | List offers 1S2473 (Si), 1SS-133 (Si), 1S-188FM (Ge), S-5500G |

NPN type note: the note at the bottom of the p.4 schematic reads "ALL NPN TRANSISTORS ON THE MAIN BOARD ARE 2SC945(P); ALL PNP TRANSISTORS ON THE MAIN BOARD ARE 2SA733(P)". The transistor outline legend on p.7 and the corrected parts list on p.9 give 2SC536(F) (part 15129102), and the original p.8 list contains neither 2SC945 nor 2SC536. Switch-board transistors are 2SC2021(R) (or 2SD637(R)) and 2SA937(Q) (or 2SB642(R)). Treat main-board NPN as 2SC536F with 2SC945P as the manual's alternative statement.

### 9.2 Potentiometers and trimmers (PDF p.1, p.8, p.9)

| Ref | Function | Value/taper | Roland part |
|---|---|---|---|
| VR1 | Tempo | (K161100FAE-IMC) | 13219333 |
| VR2 | Tuning | 50 k B | 13219331 (K161B0-50KB) |
| VR3 | Cutoff Freq | 50 k A | 13219340 (K161B0-50kA) |
| VR4 | Resonance | 50 k B x 2 (dual gang) | 13219775 (K162T00W-50kB x 2; 13219774 struck out on p.9) |
| VR5 | Env Mod | 50 k A | 13219340 |
| VR6 | Decay | 1 M A | 13219339 (K161B0-1MA) |
| VR7 | Accent | 50 k B | 13219331 |
| VR8 | Volume + power switch | 50 k A | 13219334 (VM11R851A-5M1411-50KA) |
| TM1 | Tempo | 220 k B | 13299119 |
| TM2, TM3 | CPU clock, VCF freq | 470 k B | 13299122 |
| TM4 | VCO tune | 47 k B | 13299116 |
| TM5, TM6 | VCO width, reference | 4.7 k B | 13299543 |

### 9.3 Consolidated passive component table (PDF p.5)

Resistors:

| Ref | Value | From -> to |
|---|---|---|
| R34 | 10 k | C10 -> Q8 base |
| R35 | 100 k | Saw -> Q8 base |
| R36 | 10 k | Q8 collector -> +5.333 V |
| R45 | 22 k | +12 V -> Q8 emitter |
| R46 | 47 k | D24 -> VR4-B pin 1 |
| R47 | 10 k | VR3 pin 1 -> VQ9 |
| R59 | 100 k | Slide line -> Q29 base |
| R61 | 10 k | VR5 pin 1 -> VQ9 |
| R62 | 220 k | S1 common -> C17 |
| R63 | 220 k | VR5 wiper -> Q10 base |
| R64, R65 | 10 k, 10 k | Q9 base divider (ground, +5.333 V) |
| R66 | 100 k | +5.333 V -> B4 |
| R67 | 2.2 k | C15 -> Q18 base |
| R68 | 2.2 k | +5.333 V -> B1 |
| R69 | 2.2 k | Q12 emitters -> Q11 collector |
| R70, R98 | 2.2 k each | Q12 bases -> B1 |
| R71 | 2.2 k | Q10 base -> VQ9 |
| R72 | 100 k | VR4-B wiper -> Q10 base |
| R73 | 100 k | TM3 -> Q10 emitter / Q11 base |
| R74-R90 | 200 k, 0.1 % | DAC ladder |
| R91 | 1 M | Q29 collector -> Q30 base |
| R92, R93 | 100 k each | Pull-ups to +12 V (Q29, Q30 collectors) |
| R94 | 10 k | Q18 emitter -> ground |
| R95 | 100 ohm | +12 V -> VF |
| R96 | 10 k | Q19 emitter -> ground |
| R97 | 10 k | C23 -> Q12 right base |
| R99 | 100 k | Q18 base -> B4 |
| R100 | 560 ohm posistor | Node X -> +5.333 V |
| R101 | 10 k | Q24 emitter -> +5.333 V |
| R102 | 100 k (unit not clearly printed) | TM4 wiper -> node S |
| R103 | 220 k | +12 V -> node S |
| R104 | 2.2 k | IC11a out -> Q26 emitters |
| R105 | 10 k | Q28 source -> ground |
| R106 | 27 k metal film | TM5 -> node X |
| R107 | 2.2 k | IC11b feedback |
| R108 | 2.2 k | Q20 emitter -> ground |
| R109, R112 | 10 k each | Q20 base divider |
| R110, R111 | 2.2 k each | Q21 collector loads |
| R113, R114 | 100 k each | Q21 base bias |
| R115 | 10 k | VF -> Q22 bases |
| R116 | 10 k | +5.333 V -> B3 |
| R117 | 22 k | +5.333 V -> diode stack |
| R118 | 100 k | VR2 wiper -> node X |
| R119 | 47 k | VR7 wiper -> A1 |
| R120 | 22 k | A1 -> accent diode |
| R121 | 220 k | C21 -> IC15 pin 3 |
| R122 | 100 k | "C22" -> IC15 pin 3 |
| R123 | 1.5 M | +12 V -> C42 |
| R124, R125 | 2.2 k each | IC15 pins 3, 2 -> B5 |
| R126 | 2.2 k (uncertain) | +5.333 V -> B5 |
| R127, R129 | 47 k, 22 k (series) | Node O -> B6 |
| R128 | 220 k | Node O -> B6 |
| R130 | 100 ohm | Q32 emitter -> ground |
| R131 | 220 k | R133 -> Q31 emitter |
| R132 | 100 ohm | C42 -> Q32 collector |
| R133 | 2.2 k | D35 -> R131 |
| R134 | 22 k | D36 -> Q32 base |
| R135 | 4.7 k | LA4140 feedback leg |
| R136 | 100 ohm | +12 V -> VM |
| R137 | 1 k | GATE -> D34 -> gate jack |
| R138 | 68 k | C62 -> decay pot |
| R139-R141 | 100 k each | Accent driver Q35 |
| R142, R143 | 10 k each | Q36 base |
| R144 | 10 k | Q37 base -> ground |
| R145 | 10 k | GATE -> ground |
| R146 | 22 k | CPU gate -> Q37 base |
| R147, R150 | 22 ohm each | Q36, Q38 emitters -> +12 V |
| R148, R149 | 10 k each | Q38 base |
| R151 | 22 k | TRIG -> ground |
| R152 | 100 ohm | D37 -> C62 |
| R153 | 100 k | Mixer feedback |
| R154 | 100 k | Q34 collector load |
| R155 | 47 k | Volume wiper input |
| R156 | 100 k | Mix-in input |
| R157 | 10 k | +5.333 V -> Q34 base |
| R158 | 10 k | Q34 collector -> Q33 base |
| R159 | 33 k | MIXOUT -> headphone amp |
| R160 | 10 k | MIXOUT -> ground |
| R161 | 1 k | Output series |
| R162 | 2.2 k | +5.333 V -> B6 |
| R163, R164 | 10 ohm each | Headphone outputs |
| R165 | 100 k | Output jack -> ground |
| R172-R180 | see section 7 | Reference and rails |

Capacitors:

| Ref | Value | Function |
|---|---|---|
| C10 | 0.01 uF | Square shaper speed-up |
| C11 | 1 uF/50 V | Q8 emitter hold |
| C13 | 1 uF/50 V | Accent sweep accumulator |
| C14 | 1 uF/50 V | VCF output coupling |
| C15 | 1 uF/50 V | Resonance wiper coupling |
| C16 | 10 uF/16 V | Ladder base bias decoupling |
| C17 | 1 uF/50 V | VCF input coupling |
| C18 | 0.018 uF | Ladder pole 1 (bottom) |
| C19, C24, C26 | 0.033 uF each | Ladder poles 2, 3, 4 |
| C21 | 0.01 uF | VCF out -> VCA coupling |
| "C22" (VCA) | 0.01 uF | Resonance wiper -> VCA coupling |
| C22 (VCF) | 1 uF/50 V | Q18 bias decoupling |
| C23 | 1 uF/50 V | Feedback return coupling |
| C25, C27 | 0.1 uF each | Ladder -> output amp coupling |
| C28 | 47 uF/16 V | VF decoupling |
| C29 | 1 uF/50 V | B3 decoupling |
| C30 | 10 uF/16 V | Q22 base decoupling |
| C31, C32 | 10 uF/16 V each | Rail decoupling |
| C33 | 0.01 uF | VCO timing capacitor |
| C34 | 0.001 uF | Expo servo compensation |
| C35 | 0.22 uF | Slide |
| C36 | 0.033 uF | Accent-to-VCA smoothing |
| C37, C40 | 10 uF/16 V each | VCA bias decoupling |
| C38 | 1 uF/50 V | VCA output coupling |
| C41 | 0.1 uF | Q32 base (VCA env reset) |
| C42 | 1 uF/35 V | VCA envelope |
| C43-C51 | see 3.5 | Headphone amp |
| C52 | 10 uF/16 V | Mixer bias |
| C53 | 47 uF/16 V | VM decoupling |
| C54 | 0.047 uF | Trigger differentiator |
| C55 | 47 uF/16 V | Q38 emitter decoupling |
| C56, C58, C59 | 1 uF/50 V each | Output, mix-in, volume coupling |
| C62 | 1 uF/35 V | Main envelope |
| C72 | 10 uF/16 V | Gate edge shaping (Q36 base) |

---

## 10. Net summary (for netlist writers)

| Net | Members |
|---|---|
| CV | IC11b.7, R107, IC12.11, D31 anode, D30 cathode, TM5 top, J3 tip |
| X | R106, R100, R118, Q26 right base |
| S | Q26 left collector, R103, R102, C34, IC11a.2 |
| N1 | C33, Q26 right collector, Q25 emitter, Q28 gate |
| N2 | Q25 base, D25 cathode, Q24 collector + base |
| SAW | Q28 source, R105, R35, C10, S1 contact |
| SQR | Q8 collector, R36, S1 contact |
| VCFIN | S1 common, R62 |
| B1 | R68, C16, R70, R98 |
| VCFOUT | C14 (- side), VR4-A pin 3, C21 |
| RESW | VR4-A wiper, C15, "C22" 0.01 uF |
| VQ9 | Q9 emitter, Q11 emitter, Q10 collector, R71, R47, R61 |
| E10 | Q10 emitter, Q11 base, R73 |
| B10 | Q10 base, R71, R63, R72 |
| CE | C62, R152, R138, Q41 base |
| ENV | Q40 emitter, Q39 drain, VR5 pin 3, IC12.1 |
| DEC | R138, VR6 pin 1, IC12.3 |
| P | VR6 pin 3 + wiper, IC12.4, D28 anode |
| ACW | VR7 wiper, R119, D24 anode |
| ACCENT | Q35 collector, R139, IC12.5, IC12.13 |
| GATE | Q36 collector, R145, R137, D35 anode |
| TRIG | Q38 collector, R151, D37 anode, D36 anode |
| CV42 | C42, R123, R132, Q31 base |
| ICTL | IC15.1, Q31 collector, accent diode cathode |
| O | IC15.6, IC15.7, R127, R128 |
| M | Q34 emitter, R153, R155, R156 |
| MIXOUT | Q33 collector, R160, R153, C56, R159 |

---

## 11. Derived quantities at a glance

| Quantity | Formula | Value |
|---|---|---|
| DAC step | 5.333 V/64 | 83.33 mV (1 semitone) |
| Slide time constant | 100 k x 0.22 uF | 22 ms |
| +12 V rail | 5.333 x (1 + 2.2/1.8) | 11.85 V |
| Expo reference current | 6.667 V/220 k + TM4 term | 30 to 97 uA |
| CV divider for 1 V/oct | 560/(560 + 27 k + TM5) = 0.01792 | TM5 about 3.7 k |
| Tune range (if VR2 on 5.333 V) | 5.333 x 550/100.55 k / 17.9 mV | 1.63 oct (about +/-975 cents) |
| VCO current at 110 Hz | f x C33 x dV | about 7 uA (dV 6.5 V) |
| Saw amplitude | printed 12 V / 5.5 V | about 6.5 V p-p |
| Square levels | printed 8 V / 5 V | about 3 V p-p |
| VCF input attenuation | 2.2/222.2 | 0.0099 (-40 dB) |
| VCF feedback attenuation | 2.2/12.2 | 0.18 |
| VCF output amp tail | (1.78 - 0.6)/2.2 k | 0.54 mA |
| VCF output amp gain | gm Rc/2 | about 11.4 |
| VQ9 | 2.667 + 0.6 | about 3.27 V |
| Env-mod sensitivity at Q10 base | 2.2/222.2 | 9.9 mV/V (0.55 oct/V) |
| Accent-sweep sensitivity | 2.2/102.2 | 21.5 mV/V (1.2 oct/V) |
| Ladder f0 per current | 1/(8 pi V_T C) | 46.7 Hz/uA (0.033 uF), 85.6 Hz/uA (0.018 uF) |
| Main env decay tau | (68 k + VR6) x 1 uF | 68 ms to 1.068 s |
| Main env time to 10 % | 2.303 tau | 0.157 to 2.46 s (printed: 0.2 to 2.5 s) |
| Accented decay | 68 k x 1 uF | 68 ms |
| VCA env tau | 1.5 M x 1 uF | 1.5 s (reaches zero at about 3.3 s) |
| VCA peak control current | (12 - 1.2 - V_C42)/222.2 k | about 44 uA |
| Accent VCA current, max | (10 - 1.8)/69 k | about 120 uA |
| Accent sweep charge tau (res max) | (47 k + 50 k) x 1 uF | 97 ms |
| Accent sweep discharge tau (res max) | (100 k + 2.2 k) x 1 uF | 102 ms |
| Trigger differentiator | 0.047 uF x 10 to 20 k | 0.47 to 0.94 ms |
| Gate-on delay | 5 k x 10 uF x ln(6/5.4) | about 5 ms |
| VCA input high-pass (main) | 1/(2 pi x 0.01 uF x 222.2 k) | 71.6 Hz |
| VCA input high-pass (res wiper) | 1/(2 pi x 0.01 uF x 102.2 k) | 156 Hz |
| VCA load | 220 k || 69 k | 52.5 k |
| Mixer gain | -100 k/47 k; -100 k/100 k | -2.13 (voice); -1 (mix in) |

---

## 12. Illegible, ambiguous or unresolved items

1. VR2 TUNING pin 3 rail symbol: prints as a short horizontal bar with a centre dot, unlike the other rail symbols. Most likely a degraded +5.333 V symbol (the tuning range then comes out closest to the spec). Uncertain.
2. TM4 value: printed "4 K (B)" with the middle digit hidden under the trimmer's wiper arrow. Read as 47 k(B); supported by the parts list, which has a 47 k B trimmer and no other place to use it.
3. R102: "100" is clear, the unit is not; 100 k assumed (100 ohm would make no sense against R103 220 k).
4. R126: prints "2.?K"; taken as 2.2 k.
5. Duplicate designator "C22": used for the 1 uF/50 V Q18 bias capacitor and for the 0.01 uF capacitor in series with R122. One of them is presumably C20 (no C20 or C12 appears elsewhere on the page).
6. Duplicate designator "D27": used for the diode from R120 to IC15 pin 1 and for the middle diode of the D28/D27/D26 decay stack. No D29 appears anywhere, so one of the two is presumably D29.
7. "R96" is printed twice: Q19 emitter resistor (10 k) and one of the DAC rail resistors (which should be R86).
8. Diode types are not given per designator. The parts list has two silicon types and one germanium type (1S-188FM); the schematic does not say whether any voice diode (D24, D36, D37, the decay stack, the accent diode) is the germanium one. This matters for thresholds and should be confirmed from another source.
9. Main-board NPN type conflict: p.4 note says 2SC945(P); p.7 legend and p.9 corrected parts list say 2SC536(F).
10. D43 reference zener: "1SZ46A" on the schematic, "158-46A" in the parts list; zener voltage not printed (derived requirement 6.1 to 6.7 V).
11. Crossing at the D24 anode line and the VR5-wiper-to-R63 line: read as a crossing without connection (no junction dot, and a connection would short the Env Mod wiper to the Accent wiper). The line weight there is heavy, so it is flagged.
12. TP6 physical node: the arrow touches the VR4 gang A pin 3 net, but the annotated DC level (5.2 V baseline) implies a 5.333 V-biased node. Not resolved from the schematic; the PCB layout on p.6 would need to be traced.
13. Saw/square level annotations: I read the two numbers on each sketch as absolute levels of the upper and lower dimension lines (12 V / 5.5 V; 8 V / 5 V). They could be read as stacked spans, but that would exceed the 12 V rail for the saw.
14. DAC termination R78 to +5.333 V (rather than ground): this is how the symbol reads; it shifts the code-to-voltage mapping by one LSB.
15. Which gang-B terminal is the clockwise end of the resonance pot is not printed. The description in 5.4 assumes both gangs share the 1-2-3 orientation (pin 3 = clockwise = maximum resonance = wiper at C13).
16. Connector flag 7 (accent data into IC13) comes from a CPU PE line on p.4; the exact bit was not traced. Flags 5 and 6 (two DAC bits) come from PF lines; exact bits not traced. Flag 4 is printed as a smudge on p.5 but is in sequence between 3 and 5.
17. R127/R129/R128 topology: read as (22 k + 47 k) in parallel with 220 k from the OTA output to the bias node. The drawing is cramped; if R129 instead bridges something else the load would be 47 k || 220 k = 38.7 k.
18. LA4140 pin wiring (pins 4, 7, 8, 9 and C44/C46/C47) is cramped and only approximately transcribed.
19. Not in the manual at all: BA662 transconductance law and linear range, 2SC1583/2SC2291 matching data, R100 tempco coefficient, JFET I_DSS/V_P values, pot rotation laws, and all "inferred" timing for the gate edges. These need other sources or measurement.

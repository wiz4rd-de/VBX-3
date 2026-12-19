# TB-303 analog sound generation: web research digest

Compiled 2026-12-18. Purpose: input to a spec for a component-level, physically modelled TB-303 emulation, built without access to a hardware unit.

## 0. How to read this document

### 0.1 Confidence labels

| Label | Meaning |
|---|---|
| **M** (measured) | Someone measured it on a real TB-303 or on an x0xb0x (same analog circuit). |
| **S** (schematic) | Read from the Roland service-notes schematic or derived from its component values by arithmetic or SPICE. |
| **E** (emulation constant) | A number used inside an emulation (Open303 etc.). It may come from a fit, a guess or another emulation. Not a hardware fact. |
| **F** (emulation-project fit) | A value an emulation project fitted to recordings of real units. Closer to a measurement than E, but model-dependent. |
| **A** (anecdotal) | Forum statement, recollection, or a claim whose primary source I could not locate. |

### 0.2 What I actually read, and what I could not

Read directly in this session:

- Tim Stinchcombe's two diode-ladder pages (through a page-summarising fetch; the equations in §2 are from that, and I checked their internal consistency by arithmetic).
- Robin Whittle: `303-unique.html`, `303-slide.html`, `303-mods/`, the Devil Fish index page and the Devil Fish manual PDF (first 100 000 characters plus the tail).
- Open303 source (`rosic_Open303.cpp/.h`, `rosic_TeeBeeFilter.cpp/.h`, wavetable code), read as raw files from GitHub. RS-MET's variant of `rosic_Open303.cpp` (for Schmidt's measurement comments).
- Andy Sloane's (a1k0n) `303` repository: README and `303.js`.
- ladyada's x0xb0x VCO build page and VCO wiki page.
- Open Music Labs' BA662 wiki page.
- Five KVR posts/pages (p=3732152, 3760402, 3773947, 3993001, 7444782).
- RE-303 build guide calibration page, Din Sync reference-recordings page, JC303 docs and PR #45, Olney's textbook chapter.
- The Lemus project's TB-303 documents (`research.md`, `circuit.md`, `model.md`, `units.md`, README), raw from GitHub.

Could not read (say so wherever these are cited second-hand):

- **Roland service notes PDF**: the copy found is an image-only scan with no text layer. Every "service notes say" item below comes from a secondary transcription (Lemus `circuit.md`, x0xb0x pages, RE-303 guide), cross-checked between those where possible.
- **Most KVR thread pages** (Open303 thread t=262829, "Diode ladder filter" t=346155, "Cheap non-linear zero-delay filters"): the site refused most fetches. Quotes from mystran, aciddose, kunn, Urs Heckmann, Z1202, Mike Janney and most antto numbers are therefore second-hand via Lemus `research.md`, except the five pages listed above.
- Stinchcombe's PDF paper, Zavalishin's book, Pirkle's AN-6, the DAFx papers, Kernmayer's thesis: not fetched. Their content is cited via the Lemus digest; the key diode-ladder results (k = 17, oscillation at ω/√2) I re-derived by hand (§2.3).
- Adafruit forum threads, synth-diy list archive (access denied), electro-music thread (deleted).
- No post by Richard Brooks was found.

### 0.3 A note on the Lemus documents

`lemus-dev/lemus` is a 2026 open-source emulation project. Its `circuit.md` is a part-by-part transcription of the service-notes schematic (two printings, Kevin Lightner's cleaned redraw, and the x0xb0x schematic), and `research.md` is a literature digest. They are the most complete written source found, but they are **secondary**: I could not check them against the schematic scan. Where I could cross-check (x0xb0x parts list, Whittle's pages, Open303 source, Stinchcombe's closed form) they agree, with the exceptions listed in §9. Values taken from them are marked "(Lemus transcription)".

---

## 1. VCO

### 1.1 Pitch control, exponential converter, tuning

| Item | Value | Source | Conf. |
|---|---|---|---|
| Scale | 1 V/oct. CV 2.0 V = C at 65.4 Hz, 3.0 V = 130.8 Hz, 4.0 V = next C | ladyada VCO page | M/S |
| Calibration target | TM5 "WIDTH": CL:CH = 2:1. TM4: A key = 110 Hz (CV 2.75 V). Check 4:1 ± 0.5 % over two octaves | service notes via Lemus `circuit.md` §8; RE-303 guide agrees (TM5 for octave, TM4 for 110 Hz) | S |
| CV accuracy | 1.000 V ± 3 mV per octave (TM6 trims the 5.333 V reference) | service notes via Lemus | S |
| DAC | 6-bit R-2R, 200 kΩ 0.1 % resistors, latch powered from 5.333 V. V = (N+1)·83.33 mV, one semitone per LSB. Thevenin output 100 kΩ | Lemus transcription; aciddose on KVR gives the same 64 notes / 5.333 V / ≈659 Hz top | S |
| CV out range | +1 V to +5 V | Whittle manual; owner's manual via Lemus | S |
| Pitch map | f = 110 Hz · 2^(V − 2.75): 1 V = 32.7 Hz, 5.333 V ≈ 660 Hz | derived (Lemus) | S |
| Tuning knob | ±700 cents (service notes) vs ±500 cents (owner's manual). Affects VCO only | Lemus transcription | S, disputed |
| Expo pair | Q26 2SC1583 matched dual; reference side held by op-amp IC11a; control base fed via R106 + TM5 against R100 PTC "posistor" to the 5.333 V rail | Lemus transcription; ladyada parts list | S |
| Expo values | R106 27 k, TM5 4.7 k, R100 560 Ω PTC, R103 220 k, R102 100 k, R118 100 k (Lemus, from service notes). x0xb0x lists R106 24.0 k 1 %, TM5 5 k, two 1 k PTC thermistors, TM4 50 k | Lemus vs ladyada | S, values differ between original and clone |
| Reference current | ≈43 µA needed for 110 Hz (computed) | Lemus | S |
| Integrator | C33 0.01 µF; ≈15.4 Hz per µA | Lemus (C33 confirmed by ladyada list) | S |
| Unit scale error | Measured octave scale ×0.997 on one unit, ×1.027 on another | antto, KVR p=3993001 (1.027 read directly); 0.997 via Lemus digest | M |
| Unit scale error | One recorded unit plays an octave 25 cents wide | Lemus `units.md` (acidvoice unit) | F |

Temperature: the only compensation is the PTC resistor in the expo divider. No published drift figure (cents per °C or warm-up curve) was found. The RE-303 guide only says to calibrate "once the machine has warmed up". Treat drift as unmeasured.

### 1.2 Saw core

- Topology: constant-current sink (expo pair) discharges C33, so the saw is a **falling ramp**; an SCR-like pair (Q24/Q25/Q27 with D25) resets it upward; JFET Q28 (2SK30) source follower buffers it. Sources: ladyada wiki (Q24/Q25/Q27 "SCR-like switch", Q28 buffer), Lemus transcription. Schmidt's RS-MET comment also calls it "sawdown". (S)
- Levels disagree between sources:

| Source | Saw level | Conf. |
|---|---|---|
| Service-notes scope sketch (via Lemus) | 12 V top, 5.5 V bottom | S (sketch) |
| ladyada build page (as I read it) | about 5.5 Vpp on about 8.5 V DC bias | M (x0xb0x) |
| ladyada via Lemus digest | 6 V to 11.5 V, DC ≈ 9 V | M (x0xb0x), second-hand |
| Lemus SPICE of the core | 10.85 V top, 5.6 V bottom (5.25 Vpp); bottom moves 5.3–6.1 V with JFET spread | S (SPICE) |

- Reset: ≈1 µs in Lemus's SPICE; ladyada notes the tip "isn't sharp" and attributes a flat section to saturation storage time, unverified. (S / A)
- Saw curvature: nobody has published a measurement. Kernmayer adds curvature by ear (E, via Lemus digest).

### 1.3 Square wave

**How it is derived.** A single PNP transistor (Q8, 2SA733) shapes the saw into a pulse. It is not a comparator and not a divider. Sources: KVR p=3732152 (Gamma-UT: single-transistor threshold detector, only adjustable by replacing Q8; mystran: limited shaper gain makes the mid-cycle edge slower than the reset edge, so even harmonics leak through), ladyada wiki ("Q8 shapes the saw into a square wave"). (S)

**Component values** (Lemus transcription; aciddose's SPICE netlist on KVR p=7444782 uses the same values under his own designators: 22 k, 1 µF, 100 k, 10 k, 10 nF):

- Emitter: R45 22 k from +12 V, C11 1 µF to ground (τ = 22 ms; 22 k·1 µF corner 7.2 Hz).
- Collector: R36 10 k to the 5.333 V rail. Collector is the output.
- Base: from the saw through R35 100 k in parallel with (C10 0.01 µF + R34 10 k).

**Resulting shape.**

- The emitter capacitor self-biases the switching threshold, so **duty cycle depends on pitch**, and the top of the pulse **droops** (≈270 V/s computed, about 1.2 V over the high time at 110 Hz). ladyada: "not truly square and droops slightly". (S/M)
- One edge is hard (the saw reset); the other is soft and its width scales with the period (aciddose via Lemus digest: "at 10 Hz it'll be 100× as wide as 1000 Hz"). (S/A)
- Output is unbuffered; loading by the filter input changes the shape (subatomicglue via Lemus digest). (A)
- Level: 4 Vpp on ≈7 V bias (ladyada, M); 8 V / 5 V on the service-notes sketch; 8.3–8.7 V high, 5.4 V low in Lemus SPICE.

**Duty cycle numbers (these disagree; see §9).**

| Source | Duty | Conf. |
|---|---|---|
| Whittle, as quoted by Olney (primary not located) | ≈71 % at lowest pitches, ≈45 % at high pitches | A |
| JC303 PR #45 (target curve) | 71 % at C1, 45 % at C4, log-frequency | E |
| Lemus SPICE of Q8 | high-time 60 % at C1, 52 % C2, 48 % C3, 43 % C4, 37 % C5 | S (SPICE) |
| Schmidt's fits to recordings (RS-MET comments, read directly) | 47.5 % (real 303 recording), 45 % (rv0's unit, C2), 43.5 % (matches AudioRealism ABL) | F / E |
| antto, KVR p=3732152 | "86–87 %" on one unit and "98 %" on another, on his own scale where 100 % = 0.5 phase offset. That converts to roughly 43 % and 49 % | M (by waveform matching) |
| Open303 default | fixed ≈46.9 % (threshold of tanh(69.98·x + 4.37)), not pitch dependent | E |

### 1.4 Open303's oscillator (emulation constants)

- Saw: wavetable ramp, negated at output. Square: `-tanh(dB2amp(36.9)·saw + 4.37)`, circularly shifted 180°. 4× oversampling, mip-mapped tables. (E, read directly)
- Schmidt's measurement note (RS-MET): "sawdown(symmetric) -> tanh(a·x+b) with a = db2amp(36.9), b = -4.37 -> HP@60.8 -> filter/dist -> HP@46.9". So he measured a 60.8 Hz highpass after the shaper and 46.9 Hz after the filter. (F)
- antto's chain (via Lemus digest): HPF ≈14.7 Hz (later 9.25 Hz) before `tanh(-60·x)`, HPF 27 Hz or "DC killer at 61 Hz" after. (F)

---

## 2. VCF

### 2.1 Topology and component values

- A four-capacitor ladder of **diode-connected transistors** (not diodes), driven at the bottom by differential pair Q12 (2SC1583) and terminated at the top by transistor pair Q22 (2SC2291) with bases tied together. Service-notes block diagram calls it "TR. C LADDER". (S, Lemus transcription; Stinchcombe analyses the same circuit.)
- Capacitors, bottom to top: **C18 0.018 µF, C19 = C24 = C26 = 0.033 µF.** Lemus reports all four schematic sources agree. Stinchcombe's analysis uses the idealised C1 = C/2 (he tested 16.5 nF against 33 nF in SPICE). (S)
- Input: waveform switch → R62 220 k → C17 1 µF → Q12 base, with R70 2.2 k to bias. Attenuation ≈1/101. The saw arrives at about 52–64 mVpp across an input pair whose linear range is about ±2V_T ≈ ±51 mV, so the input is **mildly nonlinear even before resonance**. (S, computed)
- Output: differential voltage across the top capacitor, AC-coupled by C25/C27 (0.1 µF each) into differential amplifier Q21 (2SC1583, 22 k collector loads, ≈0.52–0.54 mA tail, gain ≈106–115), emitter follower Q19, coupling cap C14 1 µF. (S)
- R110/R111 (Q21 loads): first printing of the service notes says 2.2 k, later printing and x0xb0x say 22 k. 22 k is consistent with the DC levels. (S, resolved)
- Resonance: VR4 is a **dual 50 k linear pot** (Whittle manual, read directly: "a dual 50k pot, with a linear taper"). Gang A taps the filter output and feeds C15 1 µF → Q18 follower → C23 1 µF → R97 10 k / R98 2.2 k divider (×0.18) → the other base of Q12. Gang B is the accent sweep (§4). (S)
- **No key tracking.** Nothing connects pitch CV to the filter. Devil Fish adds it as a mod (Whittle manual: Filter Tracking is a Devil Fish feature). (S)

### 2.2 Slope: "18 dB" vs "24 dB"

- Stinchcombe (read directly): these are **4-pole, 24 dB/oct filters**. Evidence: four RC sections; SPICE stage slopes of −6.1, −11.9, −17.9, −24.1 dB/oct; measured asymptote of |H_tb| is −23.9 dB/oct; dropping the fourth pole changes the response inside the audible band. (S)
- Why it sounds "18 dB-like": the four real poles are widely spread, so the knee is very soft. Olney paraphrases Stinchcombe the same way. Mike Janney (AudioRealism), via Lemus digest: slope "varies between 18 and 24 dB depending on the cutoff frequency". (A)
- Roland and Wikipedia: Roland marketed 18 dB; Wikipedia currently says 24 dB/oct, citing a Roland US article.

### 2.3 Transfer functions

Notation: I_f = current drawn from the bottom of the ladder (sets cutoff), V_T = thermal voltage, a = 2V_T/I_f, C = 33 nF.

**Core without feedback (Stinchcombe, read directly).** General form with d diodes at the top and bottom cap C1:

```
H(s) = -d / ( 16 a^4 s^4 d C1 C^3
            + 8 a^3 s^3 (C1 C^2 (1+5d) + d C^3)
            + 4 a^2 s^2 (C1 C (4+6d) + C^2 (1+4d))
            + 2 a s (C1 (3+d) + C (3+3d)) + 1 )
```

TB-303 case, d = 1 and C1 = C/2:

```
H_tb(s) = -1 / ( 8 a^4 C^4 s^4 + 32 a^3 C^3 s^3 + 40 a^2 C^2 s^2 + 16 a C s + 1 )
```

With Stinchcombe's normalisation ω_c = 1/(2^(3/4)·a·C):

```
H_tb(s) = -1 / ( s^4 + 6.727 s^3 + 14.142 s^2 + 9.514 s + 1 )      poles: -3.24, -2.33, -1.04, -0.13
```

For comparison, equal capacitors give `s^4 + 7 s^3 + 15 s^2 + 10 s + 1` (poles −3.53, −2.35, −1.00, −0.12). Halving the bottom cap is nearly a pure frequency shift by 2^(1/4) = 1.189; Stinchcombe suspects it was done for stability, not tone.

**Equivalent textbook form.** With u = s/ω_z and ω_z = I_f/(2·V_T·C) the denominator is 8u⁴ + 32u³ + 40u² + 16u + 1. This is the Zavalishin/Pirkle diode ladder (stage gains 1, ½, ½, ½). With global feedback k:

```
H(u) = 1 / ( 8u^4 + 32u^3 + 40u^2 + 16u + 1 + k )
```

- Self-oscillation at **k = 17**, at **ω = ω_z/√2**. I verified this by substituting u = j/√2: real part 2 − 20 + 1 = −17, imaginary part cancels. (Cited by the Lemus digest to Zavalishin §5.10 and Pirkle AN-6; equal caps give k = 18.39 per Stinchcombe's paper, second-hand.)
- DC gain falls as 1/(1+k): about −25 dB at full resonance. This is the passband loss the hardware partly compensates (§2.5).
- With the real 18 nF / 33 nF ratio: k_osc ≈ 17.02, oscillation at 0.692/(aC) (Lemus computation), ≈64.5 Hz per µA of ladder current.
- At k = 0 the −3 dB point is about 3.2 octaves **below** the resonant frequency (dominant pole at 0.076·ω_z). Any cutoff calibration must state whether it means the resonant peak or the −3 dB point.

**Full model with coupling capacitors (Stinchcombe "10-pole" form, read directly).** k is the resonance pot position, 0 to 1; s in rad/s:

```
H(s) =                1.06 s^3 (s+109.9)(s+34.0)(s+7.41)
       ---------------------------------------------------------------------------
        D_tb(s) (s+97.5)(s+38.5)(s+4.45)(s+578.1)(s+20.0)(s+7.41)
          + 18.7 k s^4 (s+46.5)(s+4.40)

D_tb(s) = s^4/w^4 + 2^(11/4) s^3/w^3 + 10*sqrt(2) s^2/w^2 + 2^(13/4) s/w + 1
```

Stinchcombe flags this as SPICE-derived, not checked against hardware, and "not rechecked". Converting his roots to Hz (my arithmetic):

| Root (rad/s) | Hz | Where it comes from (block attribution via Lemus digest of his figures) |
|---|---|---|
| 578.1 | 92.0 | Q21 output amplifier input coupling, **inside the resonance loop** |
| 97.5, 38.5, 4.45 | 15.5, 6.13, 0.71 | input and feedback-injection network poles |
| 20.0 | 3.18 | output coupling (C14) |
| 7.41 | 1.18 | resonance pot coupling (C15), inside the loop |
| zeros 109.9, 34.0 | 17.5, 5.41 | input network |
| zeros 46.5, 4.40 | 7.40, 0.70 | feedback injection network |
| 18.7 | (gain) | maximum loop gain = 106 × 0.98 / 5.55 |

Consequences:

- Maximum loop gain 18.7 against a threshold of 17: only about 10 % excess, and only where the 92 Hz in-loop highpass is negligible.
- **A second resonance near 8–10 Hz.** Stinchcombe (read directly): the low peak "is very real"; his TBX-303 clone oscillated at about 8 Hz under capacitive load, and he suggests it contributes to the sound. mystran on KVR (p=7444782) makes the same point: the in-loop highpass poles give low-frequency resonance that shows up as DC-offset modulation after the filter. Lemus found an unstable ≈6 Hz "bubbling" when Q21's β is set too high. Do not reset filter state between notes.

### 2.4 Feedback-path highpass (values disagree)

| Source | Corner | Conf. |
|---|---|---|
| Stinchcombe closed form | 92 Hz (plus 1.18 Hz and the injection network) | S (SPICE) |
| a1k0n, measured on x0xb0x (read directly) | "100 Hz high-pass ... formed by C27/R113 + C25/R114"; "without it, it's too resonant at lower frequencies and sounds like it's whistling fifths and octaves of the fundamental" | M |
| Lemus computation | C25/C27 0.1 µF into 100 k ∥ r_π(Q21): 49–82 Hz for β 500…250; ≈86 Hz at the service-notes operating point; plus C23 13 Hz, C15 1.6 Hz, C14 3.2 Hz | S |
| Open303 | 150 Hz, single pole. RS-MET comment: "copied from ABL" | E |
| antto fits (via Lemus digest) | 54, 70–140, 122 Hz | F |

The corner depends on Q21's β and bias, so it varies unit to unit. A single pole cannot reproduce the ≈8 Hz second resonance.

### 2.5 Resonance behaviour

- **Self-oscillation.** A stock unit does not self-oscillate cleanly. Wikipedia's spec table says "non-self-oscillating". Janney (via Lemus digest): "it will never go into self osc (but gets pretty close)". Lemus's SPICE of the transcribed schematic: no self-oscillation with any parts in tolerance; ring decay ≈ −174 to −250 dB per 100 ms at full resonance. The Lemus digest's reading of Stinchcombe's linear model puts onset at a resonant frequency above about 2 kHz, i.e. marginal. **Caution:** Whittle's sentence "The filter will only self oscillate at mid and high frequencies" (manual, read directly) describes the **Devil Fish** with its doubled resonance range, not the stock unit; the Lemus digest cites it as stock behaviour.
- **Resonance falls at low cutoff.** Follows from the in-loop highpass: loop gain at the resonant frequency drops as the resonant frequency approaches ≈90 Hz. Lemus also models extra damping of the top capacitor by the Q21 coupling network at low ladder currents. (S)
- **Resonance at very high cutoff is weaker than the schematic predicts.** Two recorded units show resonance at 10–16 kHz 4–6 dB below the schematic model; cause unknown (Lemus `model.md`). (F)
- **Level compensation.** The VCA input sums two branches: filter output through R121 220 k + 0.01 µF, and the resonance-pot wiper (the feedback-attenuated output) through R122 100 k + 0.01 µF. Turning resonance up raises the level fed to the VCA by up to ×3.2 (+10 dB), partly offsetting the 1/(1+k) passband loss. (S, Lemus transcription.) antto (via digest): the filter "looses alot of its output gain when you increase the resonance".
- **Peak moves with resonance.** Resonant peak rises from ≈0.32·ω_z at k = 4 to 0.69–0.71·ω_z at k ≈ 16–17 (Lemus computation from the ideal polynomial).
- Resonance pot law: linear taper, feedback roughly linear in rotation. Lemus's fits put the effective track at 18–90 % of knob travel with the wiper stopping at ≈97 % of the track. (F)

### 2.6 Cutoff control and ranges

**Circuit (Lemus transcription).** Q9/Q10/Q11 converter. The **Cutoff pot sets a current linearly** (VR3 50 k A-taper, through R73 100 k + TM3 470 k); **Env Mod and accent sweep act exponentially** through the voltage across R71 2.2 k (Env Mod via R63 220 k: 1.78 V per octave at the wiper; accent sweep via R72 100 k: 0.81 V per octave). Roland's own text: "Q10 and Q11 in combination convert control voltage to the current in anti-log fashion".

**Calibration target.** TM3: cutoff knob centre, saw, resonance full, Env Mod/Decay/Accent minimum: ring period at TP6 = **2 ms ± 0.5 ms** (500 Hz; 400–667 Hz). Service notes via Lemus; RE-303 guide gives the same 2 ms. (S)

**Range numbers.**

| Quantity | Value | Source | Conf. |
|---|---|---|---|
| Max resonant frequency, no Env Mod | ≈2.5 kHz typical (Devil Fish ≈5 kHz is "an octave above the typical maximum for the TB-303") | Whittle manual, read directly | M |
| Open303 knob range | 313.8 Hz to 2394.4 Hz ("lowest/highest nominal cutoff", described in code as arising from measurements) | Open303 source | F/E |
| a1k0n fits (x0xb0x, cutoff c and env mod e in 0…1) | f_peak = exp(5.559 + 2.178c + 1.992e) + 103 Hz; f_base = exp(5.226 + 1.704c − 0.684e) + 103 Hz | `303.js`, read directly | M (fit) |
| a1k0n examples | c=0,e=0: 289→363 Hz. c=1,e=0: 1126→2395 Hz. c=0,e=1: 197→2007 Hz. c=1,e=1: 619 Hz→≈16.9 kHz. c=0.5,e=0: 538→875 Hz | computed from the fits | M (fit) |
| a1k0n cutoff vs current | ≈27.6 Hz per mV across R69, + 103 Hz | `303.js` | M |
| antto, two real units, Cutoff and Env Mod both 100 % | peak cutoff 27.5 kHz and 23.5 kHz; with accent 36.4 kHz | KVR p=3993001, read directly | M (by fitting) |
| Open303 clamp | 200 Hz floor, 20 kHz ceiling | Open303 source | E |
| Aged real units as found | full Cutoff reaches only 1.4–1.5 kHz; TM3 ring 2.65–2.9 ms (outside the 2.5 ms limit) | Lemus `units.md`, `model.md` | F |
| Same units' pots recalibrated to 2.0 ms | full Cutoff 2.0–2.7 kHz (mean 2.28 kHz) | Lemus `model.md` | F |
| Cutoff knob span | ≈×9 in current (≈3.2 octaves), computed ignoring loading | Lemus `circuit.md` | S |

**Env Mod behaviour.**

- Never reaches zero on a stock unit (Whittle `303-unique`, read directly). Schematic reason: R61 10 k in series with the pot's bottom end.
- Turning Env Mod up also **lowers the resting cutoff**, because the pot's bottom returns to a node at ≈3.3 V while the envelope rests at ≈0 V. Roland service notes (via Lemus): "This is equal to turning CUTOFF knob counterclockwise". a1k0n's f_base fit shows the same (negative e coefficient).
- Sweep depth: schematic computation ≈0.94 octave at minimum, ≈5.6 octaves at maximum (assuming a 10 V envelope peak). Open303 mapping gives 0.74–0.86 octave at minimum and 4.5–5.1 octaves at maximum, with 29–34 % of the sweep below the knob value. a1k0n gives 0.33 octave (c=0) to 1.09 octave (c=1) at minimum.
- Cutoff CV settling: Whittle manual (via Lemus digest) says a step settles 99.8 % in under 1 ms with a residual drift over ≈500 ms.
- Pot tapers matter a great deal. Lemus reports that with ideal exponential A-tapers the model is about an octave too bright with knobs at maximum, and that both measured units' knobs "do almost nothing for the first fifth of their turn". (F)

### 2.7 Nonlinearities

- Each transistor pair in the ladder carries I_f·tanh(ΔV / 2V_T). State equations (Zavalishin §6.9 and mystran on KVR, via Lemus digest; consistent with Stinchcombe's per-stage relations), signals normalised to 2V_T, x = input − feedback:

```
dy1/dt = w1   * ( tanh(x)       - tanh(y1 - y2) )      w1 = I_f / (4 V_T * 18 nF)
dy2/dt = w234 * ( tanh(y1 - y2) - tanh(y2 - y3) )      w234 = I_f / (4 V_T * 33 nF)
dy3/dt = w234 * ( tanh(y2 - y3) - tanh(y3 - y4) )
dy4/dt = w234 * ( tanh(y3 - y4) - tanh(y4) )
```

- Where saturation occurs: (1) the Q12 input pair, already at ±0.5 of its linear range with a plain saw; (2) the inter-stage pairs at high resonance; (3) the Q21 output differential pair inside the loop, which limits resonance amplitude (Lemus models it as a tanh pair; flagged there as initially a hypothesis, later matched to SPICE); (4) the ladder current itself limits at ≈0.65 mA where Q11 saturates (Lemus).
- The 303 uses matched transistor junctions, so the junction scale is V_T (not the ≈1.8·V_T of the 1N4148 diodes in the EMS VCS3 model of Fontana & Civolani). (via Lemus digest)
- Urs Heckmann (via Lemus digest): a model with a single clipper behaves wrongly under cutoff modulation, because the series nonlinearities effectively modulate the stage cutoffs.

### 2.8 Numerical methods recommended in the literature

All second-hand via the Lemus digest unless marked.

| Method | Source | Notes |
|---|---|---|
| Linear TPT/ZDF diode ladder, stage gains 1, ½, ½, ½, feedback k up to 17, optional input tanh | Pirkle AN-6 | Pirkle calls the fully nonlinear version impractical |
| Nested ZDF with proven bounded instantaneous gains | Zavalishin §5.10 | Stable for k ≥ −1 |
| Trapezoidal rule + Newton–Raphson on all states | Zambon & Fontana DAFx-11 (VCS3) | 3–6 iterations, **8× oversampling**, error below −80 dB |
| "Cheap" one-step method: replace tanh(v) by v·tanh(v0)/v0 using previous state, one linear ZDF solve per sample | mystran, KVR | 4× oversampling recommended; optional Heun correction |
| Forward Euler with fitted tuning polynomials | Open303 (read directly) | 4× oversampling; **linear** in TB_303 mode (the `shape()` nonlinearity is commented out) |
| Trapezoidal + Newton on four states including the feedback loop, 4× host rate (VCO at 8×), half-band FIR decimation | Lemus (emulation practice) | Third-order initial guess; reports about 7 % of a core |
| Zavalishin §6.13 | | "heavy oversampling" of the whole feedback loop is the only reliable anti-aliasing; use double precision |

Oscillator anti-aliasing: polyBLEP on the saw reset (2-point is adequate at 4× for a ≤660 Hz oscillator); the square's soft edge is self-band-limiting at low notes.

### 2.9 Open303 filter (emulation constants, read directly)

```
y0  = in - feedbackHighpass(k * y4)          // 1-pole HPF at 150 Hz
y1 += 2*b0*(y0 - y1 + y2)
y2 +=   b0*(y1 - 2*y2 + y3)
y3 +=   b0*(y2 - 2*y3 + y4)
y4 +=   b0*(y3 - 2*y4)
out = 2*g*y4

fx = wc * (1/sqrt(2)) / (2*pi)               // wc = 2*pi*cutoff/sampleRate (oversampled rate)
b0 = (0.00045522346 + 6.1922189*fx) / (1.0 + 12.358354*fx + 4.4156345*fx*fx)
k  = fx*(fx*(fx*(fx*(fx*(fx+7198.6997)-5837.7917)-476.47308)+614.95611)+213.87126)+16.998792
g  = ((k/17 - 1)*r + 1) * (1 + r);   k = k*r
r  = (1 - exp(-3*res)) / (1 - exp(-3))       // res = knob 0..1
```

Oversampling 4×. Pre-filter highpass 44.486 Hz; post-filter highpass 24.167 Hz, allpass 14.008 Hz, notch 7.5164 Hz (bandwidth 4.7 octaves).

---

## 3. Envelopes

### 3.1 Main envelope (MEG): filter and accent

| Quantity | Value | Source | Conf. |
|---|---|---|---|
| Shape | sharp attack, exponential decay | Whittle `303-unique`, read directly | M |
| Shape confirmation | exponential decay fits a recorded sweep "very well" | Schmidt, KVR p=3760402, read directly | M |
| Shape dissent | antto: decay "was not a simple exponent or power curve" by eye | same page | A |
| Attack circuit | Q38 one-shot (≈1–3 ms pulse) charges C62 1 µF through D37 + R152 100 Ω: τ = 0.1 ms | Lemus transcription | S |
| Decay circuit | C62 1 µF discharging through R138 68 k + VR6 1 MΩ (A taper) into a three-diode string; Darlington buffer | Lemus transcription | S |
| Decay τ | **68 ms to 1.07 s** | computed from the above | S |
| Decay to 10 % | 157 ms to 2.46 s computed; schematic annotation "DECAY VR MAX T=2.5 sec., MIN T=200ms" on a 100 %→10 % sketch | Lemus transcription | S |
| Decay (Whittle) | "between 200 ms and 2 seconds" (definition not stated) | manual, read directly | M |
| Decay, accented | forced to minimum (switch shorts the Decay pot): "fixed to 200 ms" (Whittle); τ = 68 ms by schematic | Whittle; Lemus | M / S |
| Peak voltage | ≈10 V computed; 9.3–9.6 V fitted to real units | Lemus | S / F |
| Decay pot | 1 MΩ A; fitted 860 k on one unit | Lemus | S / F |
| Open303 | decay used as a **time constant**: 200 ms accented; plugin range 200–2000 ms | Open303 source | E |
| antto | fitted τ ≈ 0.28 s to 3.85 s before his output shaper; minimum-decay parameter 0.385 (was 0.341) | digest; p=3993001 read directly for the 0.385/0.341 | F |
| a1k0n | envelope reaches 10 % in (0.1 + knob) seconds, knob 0…1 | `303.js`, read directly | M (rough) |
| Retrigger | only on gate rising edges; tied and slid notes do not retrigger | Whittle `303-slide`; Lemus | M / S |

The Open303 time constants are roughly three times longer than the schematic's for the same knob extreme, because a "200 ms" 10 % time was used as τ. See §9.

### 3.2 Volume envelope (VEG) and VCA timing

| Quantity | Value | Source | Conf. |
|---|---|---|---|
| Shape | sharp attack, fixed long exponential decay; drives the VCA only; no panel control | Whittle `303-unique`, read directly | M |
| Decay | "fixed at ~ 3 to 4 seconds" | Whittle manual, read directly | M |
| Circuit | C42 1 µF recharged through R123 1.5 MΩ: τ = 1.5 s. Control current falls toward a negative asymptote and reaches zero at ≈3.3 s. Peak control current ≈47 µA | Lemus transcription and computation | S |
| Early decay | a trigger transistor (Q32) releases slowly, so the first ≈100 ms decays about half as fast as τ = 1.5 s predicts | Lemus SPICE | S |
| Note-start delay | "a (typical) 4 ms delay and then a 3 ms attack"; audible start 1–5 ms (typically 4 ms) after gate | Whittle manual, read directly | M |
| Cause of delay | C72 10 µF on the gate-conditioning transistor Q36: ≈5.3 ms computed; 5.8–7.0 ms in Lemus model/SPICE | Lemus | S |
| Attack | "TB-303 attack was ~3 msec" | Whittle index page, read directly | M |
| Attack (a1k0n) | one-pole coefficient 1 − 0.94406088 per sample at 44.1 kHz, τ ≈ 0.39 ms | `303.js` | M (fit) |
| Gate-off, unaccented | "about 16 ms – 8 ms of normal volume and 8 ms of linear decay" | Whittle manual, read directly | M |
| Gate-off, SPICE | VCA current below 10 % at 12.3–15.3 ms after gate-off | Lemus | S |
| Gate-off, real recording | level drops ≈25 dB within ≈10 ms, leaving a low-frequency step at −40 to −55 dB decaying over tens of ms | Lemus `model.md` (acidvoice clips) | F |
| Gate-off, accented | accent current is not gated, so accented notes ring on briefly, decaying with the MEG | Whittle `303-slide`; Lemus | M / S |
| Decay knob and volume | Decay affects only the MEG; owner's-manual wording that it changes volume is loose | Lemus | S |
| Open303 | amp decay 1230 ms, release 1 ms normal / 50 ms accented, attack 0, plus a 200 Hz 2-pole "de-clicker" lowpass on the control signal | Open303 source | E |
| Open303 extra | amp control = VEG + 0.45·MEG + 4.0·accent·MEG while the note is on; no circuit basis found for the 0.45·MEG term | Open303 source | E |

### 3.3 Click / thump behaviour

- BA662 offset puts a small DC step of the control envelope through to the output at each note. Measured input offsets on original chips: 30 µV (a selected BA662A from a TB-303) and 250 µV; buffer offsets −5 mV and +25 mV (Open Music Labs, read directly). (M)
- The RE-303 guide's optional VCA trim procedure minimises "the thump, which will never fully disappear". (M, replica)
- Lemus models a turn-on click from the OTA's current mirrors filling at note start. (E/F)

---

## 4. Accent

### 4.1 Mechanism (Whittle `303-unique`, read directly; component designators from Lemus transcription)

On an accented step three things happen:

1. **MEG decay is forced to minimum** regardless of the Decay knob (analog switch shorts the Decay pot).
2. **VCA boost.** The MEG voltage passes through a switch that is on only for accented notes, then the Accent pot (VR7, 50 k linear), then adds to the VCA control current "via an RC network of a 47k and a 0.033uF to soften the attack a little". Whittle: "the primary reason why accented notes are louder". Components: R119 47 k, C36 0.033 µF (τ ≈ 1.55 ms), R120 22 k, D27.
3. **Filter accent via the accent sweep circuit.** The same accent-pot voltage drives "a diode and a 47k resistor in series driving the ACW end of a 100k pot, and a 1uF capacitor (to ground) hanging off the CW end. The wiper of the pot goes via a 100k mixing resistor" to the filter-frequency summing node. "This pot is the second section of the Resonance pot." Components: D24, R46 47 k, VR4-B, C13 1 µF, R72 100 k.

### 4.2 Dependence on the Resonance knob

- Resonance fully anticlockwise: the filter gets "largely a direct copy" of the MEG pulse: "100/147 of the MEG voltage minus the capacitor voltage" (Whittle).
- Resonance fully clockwise: the pulse "is smoothed by coming from the 1uF cap as it is charged via the diode and 147k of resistance", giving the rounded "wow" sweep (Whittle).
- **Accumulation.** The capacitor does not fully discharge between closely spaced accents, so successive accented sweeps peak higher (Whittle; antto independently observed that accent amount grows over runs of accented notes, KVR p=3993001).

### 4.3 Numbers

| Quantity | Value | Source | Conf. |
|---|---|---|---|
| Sweep pot value | "100k" in Whittle's text; **dual 50 k B** per service notes, parts list and Whittle's own manual | see §9 | S (50 k) |
| Charge τ, resonance max | ((47 k + 50 k) ∥ 100 k)·1 µF ≈ **49 ms** (59.5 ms if the pot were 100 k) | Lemus computation | S |
| Discharge τ, resonance max | 100 k·1 µF = **100 ms** (diode off) | Lemus computation | S |
| τ, resonance min | ≈82 ms; direct jump of 0.42 rising toward 0.68 of the drive | Lemus computation | S |
| Diode threshold | sweep only starts once accent voltage exceeds ≈3.9 V (summing node ≈3.3 V + diode), so low Accent settings give no filter sweep | Lemus computation | S |
| Carry-over | at 130 BPM a 16th is 115 ms, so ≈30 % of the charge remains for the next step | Lemus computation | S |
| Sensitivity | 0.81 V per octave at the wiper; several octaves at full accent | Lemus computation | S |
| VCA boost | up to ≈125 µA added to a 47 µA peak: ≈+11 dB upper bound by hand | Lemus computation | S |
| VCA boost, SPICE | **+4.1 dB at half Accent, +9.0 dB at full** (+3.7…+4.7 and +8.3…+9.8 dB across part spread); part of the accent current is diverted early in the note | Lemus SPICE | S |
| VCA boost, real units | model within ≈1.5–2 dB of two units; loud accents flatten (clip) on real units | Lemus | F |
| Accent knob law | effective track ≈5–95 % of rotation; one unit gave no accent at 25 % | Lemus | F |
| Fitted variations | sweep gang 37.5–44 k, R72 86–90 k, C13 1.09 µF on individual units | Lemus | F |
| Open303 | filter: + accent × (MEG through a leaky integrator, **τ = 15 ms**, state never reset) octaves, max +1 octave. VCA: + 4.0 × accent × MEG. No resonance dependence | Open303 source | E |

Accent bit and pitch are latched together on the rising edge of the strobe line (Lemus transcription; mystran on KVR p=7444782: edge-triggered flip-flops).

---

## 5. Slide

| Quantity | Value | Source | Conf. |
|---|---|---|---|
| Circuit | DAC's 100 kΩ output resistance charging C35 0.22 µF when the slide switch (4066) is closed | Whittle manual, read directly: "caused by the 100K resistance of the DAC feeding a 0.22uF capacitor"; ladyada wiki (C35) | M / S |
| Time constant | **τ = 22 ms** | computed | S |
| Quoted "slide time" | "Normally the slide time is 60 ms" (≈2.7 τ, about 93 % of the interval). Devil Fish range 60–360 ms | Whittle manual, read directly | M |
| Law | constant time, not constant rate: an RC on the **control voltage**, so exponential approach in pitch (semitones), same duration for any interval | follows from the circuit | S |
| 10–90 % / 99 % | 48 ms / 101 ms | computed | S |
| When active | the slide flag on step N keeps the gate high into step N+1 and engages the glide during step N+1 | Whittle `303-slide`, read directly | M |
| Gate/envelopes | gate stays high across the boundary: no retrigger of either envelope (legato) | Whittle; Lemus | M / S |
| Strobe side effect | slide line doubles as the latch strobe: ≈44 µs pulse at each note start | mystran, KVR p=7444782, read directly | M |
| Pitch-step pop (square) | the 22 k·1 µF shaper bias network takes ≈50 ms to settle after a pitch step | aciddose, same page | S |
| Open303 | one-pole on **frequency in Hz**; constructor sets 60 ms, but `setSlideTime(t)` uses τ = 0.2·t, i.e. 12 ms for the default 60 | Open303 source, read directly | E |
| Alternative reading | 44 ms if the source were 200 k (rejected: the ladder's Thevenin resistance is 100 k) | via Lemus digest | A |

---

## 6. Output stage

### 6.1 VCA

- IC15 **BA662A**: OTA plus buffer, **no linearising diodes** (Lemus, citing Open Music Labs and clone data sheets). No Rohm data sheet is known.
- OML's reverse engineering (read directly): Wilson current mirrors; input control-mirror emitter resistors ≈500 Ω (AS662 clone: 400 Ω); input bias ≈150 nA; offsets as in §3.3.
- Input: divider ≈1/100 (220 k into 2.2 k), so the OTA input pair sees tens of mV and behaves as I_ABC·tanh(v/2V_T). aciddose (via digest): "the filter and vca have significantly non-linear inputs".
- Clone gm: AS662 7700–9100 µS; BA6110 typ 8000 µS at 500 µA (via Lemus).
- Lemus fit: real units flatten their loudest accents much earlier than the reverse-engineered chip's swing predicts; cause unknown. (F)

### 6.2 Highpass corners after the filter

| Section | Corner | Source | Conf. |
|---|---|---|---|
| VCA input, filter branch: R121 220 k + 0.01 µF | **71.6 Hz** | Lemus computation | S |
| VCA input, resonance branch: R122 100 k + 0.01 µF | **156 Hz** | Lemus computation | S |
| VCA output C38 1 µF into Volume 50 k | 3.2 Hz | Lemus | S |
| Mixer input C59 1 µF + R155 47 k | 3.4 Hz | Lemus | S |
| Output C56 1 µF into 100 k | 1.6 Hz (14.5 Hz into a 10 k load) | Lemus | S |
| Overall | "In the TB-303, 32 Hz was down by 5 dB" | Whittle manual, read directly | M |
| Cause | "weedy bass response due to the low value of capacitors C20 and C21" | Whittle index page, read directly | M |
| Schmidt's fit | 46.9 Hz after the filter | RS-MET comment | F |
| Open303 | 24.167 Hz highpass + 14.008 Hz allpass + 7.5164 Hz notch after; 44.486 Hz before | Open303 source | E |
| Count | "seven highpass filters between the oscillator and output" | aciddose via digest | A |
| a1k0n | "The 303 actually loses quite a lot of low-end bass sound between the filter and amplifier" | README, read directly | M |

A single pole giving −5 dB at 32 Hz would sit at ≈47 Hz, matching Schmidt's 46.9 Hz. Because the two VCA-input branches have different corners, the bass roll-off changes with the Resonance knob.

### 6.3 Mixer, level, clipping, noise

- Mixer Q33/Q34: instrument gain ≈−2.13 nominal (≈1.98 in Lemus SPICE), MIX IN gain −1. Output through 1 k and 1 µF. Output impedance spec 10 kΩ; MIX IN 100 kΩ. (S)
- Headphone amp LA4140 on the 6 V rail, 5–6 Vpp range (Whittle manual). Not in the line path.
- **Absolute line output level: no published measurement found.** Lemus's model: mixer idles at ≈4.1 V and clips asymmetrically, about +6.9 V / −4.25 V; it treats 2.72 V peak at the jack as full scale. (E/S)
- Noise: Lemus fits a white VCA input noise of 16 nV/√Hz to two units' hiss. Whittle `303-mods` reports a low-frequency buzz from LED currents (worst on batteries) and a higher-frequency buzz from the CPU interrupt oscillator on an adaptor. (F / M)
- Distortion: none intentional in the stock output path. Character comes from the filter's junction nonlinearities, the Q21 pair, and the OTA input.

---

## 7. Unit-to-unit variance, tolerances, temperature, supply

### 7.1 Service-notes calibration targets (via Lemus transcription; RE-303 guide agrees on VCO and VCF items)

| Trimmer | Target |
|---|---|
| TM1 tempo | clock period 8 ms ± 1 ms at full tempo |
| TM2 internal clock | 1.8 ms ± 0.2 ms |
| TM6 CV | 1.000 V ± 3 mV per octave at CV out |
| TM5 width | 2:1 period ratio between low and high C |
| TM4 tune | A = 110 Hz with Tuning centred; then 4:1 ± 0.5 % over two octaves |
| TM3 VCF | ring period 2 ms ± 0.5 ms (see §2.6 for panel settings) |

Rails: 5.333 V reference (= 64/12 V, so one DAC step is one semitone), "12 V" rail derived from it (≈11.85 V computed).

### 7.2 Observed spread

| Item | Spread | Source | Conf. |
|---|---|---|---|
| VCF trim on aged units | ring 2.65–2.91 ms vs 2.0 ms nominal: about 5 semitones darker than factory | Lemus (four units) | F |
| Full-Cutoff resonant frequency | 1.4–1.5 kHz as found; 2.0–2.9 kHz if recalibrated; ≈2.5 kHz "typical" (Whittle) | Lemus; Whittle | F / M |
| Peak cutoff, everything at max | 23.5 kHz vs 27.5 kHz on two units | antto | M |
| Octave scale | ×0.997, ×1.027; one unit 25 cents wide per octave | antto; Lemus | M / F |
| Square duty | ≈43 % vs ≈49 % on two units (antto's scale converted) | antto | M |
| Q21 β (sets loop gain and in-loop highpass) | rank F: 250–500; 220–435 at its operating point | data sheet via Lemus | S |
| Small-signal transistors | h_FE 200–400; three NPN types used in production (2SC536F, 2SC1815GR, 2SC945P) | via Lemus | S |
| JFET Q28 I_DSS | 0.6–1.4 mA: moves saw bottom 5.3–6.1 V | Lemus SPICE | S |
| BA662 | Roland graded chips by gm into nine colour grades; "A" suffix = lower offset | AMSynths via Lemus | A |
| Knob dead zones | Cutoff, Resonance, Env Mod start acting ≈16–18 % into rotation on measured units | Lemus | F |
| Same unit, repeat takes | 2.2–2.5 dB log-spectral distance between retakes of the same notes | Lemus (Din Sync set) | F |

Din Sync's reference set (page read directly): low C notes, saw and square, plain and accented, with the five tone knobs stepped through approximate percentages; about 25 sets of 16 notes. Knob positions are stated as approximate. This is the best public systematic recording set found.

### 7.3 Temperature

- Filter: cutoff ∝ I_f/(C·V_T) and the junction nonlinearity scale is 2V_T, so both shift with temperature; the filter converter has no stated compensation. No measured drift figures found.
- VCO: PTC resistor compensates the expo scale. No measured residual drift found.
- Treat all temperature behaviour as derived-only.

### 7.4 Battery / supply voltage

- Analog rails are regulated from a DC-DC converter, so pitch and cutoff should not track battery voltage directly. (S, Lemus transcription)
- Whittle (manual and `303-mods`, read directly): power is 4 × 1.5 V cells or a 9 V adaptor; fresh alkalines reach 6.4 V no-load; the CPU needs 4.5–5.5 V; regulator drops of 76–612 mV at various points matter near end of battery life. These concern reliability of the digital side. No published data on audio changes with low batteries.
- Current draw 80–120 mA (service notes via Lemus).

---

## 8. Emulation constants (not hardware measurements)

### 8.1 Open303 (Robin Schmidt, MIT; read directly from source)

| Constant | Value |
|---|---|
| Oversampling | 4× (oscillator, pre-filter highpass, filter), elliptic decimation |
| Tuning reference | A4 = 440 Hz |
| Square shaper | −tanh(10^(36.9/20)·saw + 4.37), 180° shift, pulse-width parameter 50 |
| Pre-filter highpass | 44.486 Hz |
| Filter feedback highpass | 150 Hz (copied from AudioRealism ABL per RS-MET comment) |
| Post-filter | highpass 24.167 Hz, allpass 14.008 Hz, notch 7.5164 Hz, bandwidth 4.7 oct |
| Filter coefficients | see §2.9; resonance skew (1 − e^(−3r))/(1 − e^(−3)); k → 17·r at low cutoff |
| Cutoff clamp | 200 Hz … 20 kHz |
| Cutoff knob range | 313.8152786 Hz … 2394.411987 Hz |
| Env mapping | e = envMod/100; c = log position of cutoff in [c0, c1]; scaler (octaves) = (1−c)(3.773996·e + 0.736966) + c(4.194549·e + 0.864345); offset = 0.048293·c + 0.294391; f = cutoff·2^(scaler·(MEG − offset) + accentGain·rc2(MEG)) |
| MEG | attack 3 ms (rc1 set to 0 in the constructor), decay = knob as time constant, default 1000 ms; accent decay 200 ms |
| Accent filter smoothing | rc2 τ = 15 ms |
| Amp envelope | attack 0, decay 1230 ms, sustain 0, release 0.5 ms default; 1 ms normal / 50 ms accented |
| Amp extras | + 0.45·MEG + 4.0·accent·MEG while note on; de-clicker 2-pole lowpass 200 Hz |
| Slide | constructor 60 ms; `setSlideTime` applies τ = 0.2 × value; operates on Hz |
| Level | −12 dB default; accent threshold velocity ≥ 100 |

RS-MET variant comments (Schmidt): three alternative parameter sets matched to ABL (PW 43.5 %, input allpass 70 Hz, input highpass 200 Hz), to a real-303 recording (47.5 %, 75 Hz, 40 Hz) and to rv0's unit (45 %, 60 Hz); final "measurement" set uses highpass 60.8 Hz before and 46.9 Hz after the filter.

### 8.2 a1k0n browser model (read directly)

Cutoff envelope endpoints as in §2.6; VCF decay reaches 10 % in (0.1 + knob) s; VCA attack coefficient 0.05594 per sample and decay coefficient 0.99897516 per sample at 44.1 kHz (τ ≈ 22 ms); 100 Hz highpass pole/zero in the feedback; filter modelled with fitted pole tables, not the coupled ladder; no accent or slide.

### 8.3 Lemus (2026 project; from its docs)

- Rates: audio path 4× host rate, VCO and square shaper 8×, half-band FIR decimation; control circuits once per host sample with per-sample interpolation of ladder current (log-linear).
- Fitted "unit" values: Q21 β 385; MEG peak 9.3–9.6 V; Decay pot 860 k; TM3 ships at 2.0 ms; full Cutoff ships at 2.3 kHz; resonance wiper stops at 97 % of track; accent-sweep gang 37.5 k; R72 86 k; VCA input noise 16 nV/√Hz.
- Claimed accuracy: 2.6–3.0 dB mean log-spectral distance to 400 recorded notes, against 2.2–2.5 dB between the real unit's own retakes. Self-reported; not independently verified.
- Known mismatches it reports: accent sweep 1–4 semitones high in its first 50 ms with resonance up; a notch around 260–330 Hz on accented low notes of real units that the model lacks; brightness of the first 100 ms of a note.

### 8.4 Others

- JC303 (Open303 port): stock accent sweep 15 ms; Devil Fish-style decay ranges 30 ms–3 s; PR #45 targets pulse width 71 % at C1 to 45 % at C4, clamped 25–75 %. (E)
- Kernmayer thesis (via digest): by-ear VCA decay 800 ms, attack 3 ms, release 10 ms; square via rational shaper plus 38 Hz second-order highpass. (E)
- Devil Fish ranges for reference (Whittle, read directly): soft attack 0.3–30 ms; slide 60–360 ms; filter tracking up to ≈2.7 kHz per volt; max resonant frequency ≈5 kHz; Env Mod range tripled (100 k across R63 220 k) and reaching zero; overdrive up to 66.6× (via Lemus).

---

## 9. Disagreements between sources

| # | Topic | Side A | Side B | Other | Comment |
|---|---|---|---|---|---|
| 1 | Filter slope | Roland marketing: 18 dB/oct, 3-pole | Stinchcombe: 4-pole, 24 dB/oct asymptote (−23.9 measured in SPICE) | Janney: "varies between 18 and 24 dB" | Resolved in substance: four spread real poles, soft knee |
| 2 | Feedback highpass | Open303: 150 Hz (copied from ABL) | Stinchcombe: 92 Hz; a1k0n: ≈100 Hz measured | Lemus: 49–86 Hz depending on β; antto fits 54–140 Hz | Unit-dependent; prefer circuit-derived, β-dependent model |
| 3 | Self-oscillation | Janney, Wikipedia, Lemus SPICE: never | Stinchcombe-model reading: marginal above ≈2 kHz | Whittle's "mid and high frequencies" is about the Devil Fish | Stock unit: just below threshold |
| 4 | Bottom ladder capacitor | Analyses use exactly C/2 | Schematic: 18 nF against 33 nF (ratio 0.545) | | ≈2 % effect on resonant-frequency ratio |
| 5 | MEG decay range | Whittle: 200 ms–2 s (unspecified measure); service notes: 200 ms–2.5 s to 10 % | Schematic: τ 68 ms–1.07 s (157 ms–2.46 s to 10 %) | Open303: τ 200–2000 ms; antto: τ 0.28–3.85 s; a1k0n: 0.1–1.1 s to 10 % | Open303 and antto are 2–3× longer than the circuit if their values are true time constants |
| 6 | Accented MEG decay | Whittle "200 ms"; Open303 τ = 200 ms | Schematic τ = 68 ms (157 ms to 10 %) | | Same definitional issue as #5 |
| 7 | VEG decay | Whittle: 3–4 s | Schematic: τ 1.5 s toward a negative asymptote, zero at ≈3.3 s | Open303 τ 1230 ms; Kernmayer 800 ms | Whittle and schematic agree once the offset is included |
| 8 | Gate-off release | Whittle: 8 ms flat + 8 ms linear | Open303: exponential τ 1 ms | a1k0n: τ ≈ 22 ms; Lemus SPICE: <10 % after 12–15 ms | |
| 9 | Slide | τ 22 ms on CV (circuit); "60 ms" as audible time (Whittle) | Open303: 12 ms (or 60 ms) one-pole on Hz | 44 ms if 200 k source | Circuit value is unambiguous; Open303 uses the wrong domain |
| 10 | Gate length | Whittle scope: 3.5 of 6 clocks (58 %) | Lemus firmware emulation: 3 of 6 clocks; Open303, JC303: 50 % | Lemus notes one owner's unit holds gates 0.15–0.32 step longer | Unresolved between 50 % and 58 % |
| 11 | Square duty cycle | Whittle (via Olney): 71 % low → 45 % high | Lemus SPICE: 60 % (C1) → 37 % (C5) | Fits: 43.5–49 % mid-range; Open303 fixed ≈47 % | All agree it is pitch dependent and near 45–50 % around C2–C3; the extremes are disputed. Polarity convention (which half is "high") also differs between sources |
| 12 | Shaper highpass corners | Circuit: 22 k·1 µF = 7.2 Hz bias network | antto fits: 14.7 or 9.25 Hz before, 27 or 61 Hz after | Schmidt: 60.8 Hz after | Fits lump several circuit effects |
| 13 | Saw level | Service sketch: 12 V / 5.5 V | Lemus SPICE: 10.85 V / 5.6 V | x0xb0x: 5.5 Vpp, bias quoted as 8.5 V or ≈9 V | ≈5.25–6.5 Vpp |
| 14 | Accent sweep pot | Whittle text: 100 k | Service notes, parts list, Whittle manual: dual 50 k linear | Fits: 37.5–44 k | Use 50 k nominal |
| 15 | Accent sweep time | Open303 / JC303: 15 ms smoothing, independent of resonance | Circuit: 49 ms charge / 100 ms discharge at full resonance, near-direct at zero resonance | | Open303 lacks the resonance dependence and the diode asymmetry |
| 16 | Accent loudness | Hand computation: up to +11 dB | SPICE: +9 dB at full, +4 dB at half | Open303: +4.0·accent·MEG on top of 1.45 (≈+11.5 dB peak at full) | Real units clip loud accents |
| 17 | Env Mod minimum sweep | Schematic: ≈0.94 oct | Open303: 0.74–0.86 oct | a1k0n: 0.33–1.09 oct | All non-zero |
| 18 | Cutoff range | Open303: 314–2394 Hz | Whittle: ≈2.5 kHz max typical | Aged units: 1.4–1.5 kHz max; a1k0n: 289–2395 Hz | "Cutoff" here means resonant-peak frequency |
| 19 | Peak cutoff with everything at maximum | antto: 23.5–27.5 kHz (36.4 kHz accented) | a1k0n: ≈16.9 kHz | Lemus: real unit 5.2 kHz at 0.4 s where nominal model gives 10.3 kHz | Different quantities and times; shows large spread |
| 20 | Tuning knob range | Service notes: ±700 cents | Owner's manual: ±500 cents | Computed from transcribed values: ±880–980 cents | Transcription or pot-supply uncertainty |
| 21 | Expo divider values | Service notes (Lemus): R106 27 k, R100 560 Ω PTC | x0xb0x: 24.0 k 1 %, 1 k PTC ×2 | | Clone may differ deliberately; my reading of the x0xb0x list was flagged as uncertain by the fetch |
| 22 | Q21 load resistors | Service notes 1st printing: 2.2 k | Later printing, x0xb0x: 22 k | | 22 k |
| 23 | Envelope shape | Schmidt, Whittle: exponential | antto: not a simple exponential (uses a shaper) | | The diode-string floor and Darlington may bend the tail |
| 24 | Nonlinearity placement in models | Open303: none | Pirkle: input only; Kernmayer: input + feedback | Zavalishin, mystran, Fontana, Lemus: every junction pair | Physics supports every pair |
| 25 | VCA attack | Whittle: ≈3 ms after ≈4 ms delay | a1k0n: τ ≈ 0.39 ms | Open303: instant, then 200 Hz lowpass | |

---

## 10. Master table of numeric values

| Block | Quantity | Value | Source | Conf. |
|---|---|---|---|---|
| VCO | Scale | 1 V/oct; A (2.75 V) = 110 Hz | service notes via Lemus, RE-303 guide | S |
| VCO | C at 2.0 V | 65.4 Hz | ladyada | M |
| VCO | Octave tolerance | 4:1 ± 0.5 % over two octaves | service notes via Lemus | S |
| VCO | CV per octave | 1.000 V ± 3 mV | service notes via Lemus | S |
| VCO | DAC | 6 bit, 83.33 mV/step, 100 k source | Lemus; aciddose | S |
| VCO | Top note | ≈659–660 Hz at 5.333 V | aciddose; Lemus | S |
| VCO | Tuning knob | ±700 cents (or ±500) | service notes / owner's manual via Lemus | S |
| VCO | Integrator cap | 0.01 µF | Lemus; ladyada | S |
| VCO | Saw amplitude | 5.25–6.5 Vpp, falling | §1.2 | S/M |
| VCO | Saw reset | ≈1 µs | Lemus SPICE | S |
| VCO | Square level | 4 Vpp (5→9 V) / 5.4→8.5 V | ladyada / Lemus SPICE | M/S |
| VCO | Square shaper parts | 22 k, 1 µF, 10 k to 5.333 V, 100 k ∥ (10 nF + 10 k) | Lemus; aciddose | S |
| VCO | Square duty | 60→37 % (C1→C5) or 71→45 % | Lemus SPICE / Whittle via Olney | S / A |
| VCO | Square droop | ≈270 V/s | Lemus computation | S |
| VCO | Scale error between units | ×0.997, ×1.027 | antto | M |
| VCF | Ladder caps | 18 nF, 33 nF ×3 | Lemus; Stinchcombe (16.5/33 idealised) | S |
| VCF | Input attenuation | ≈1/101 (220 k : 2.2 k) | Lemus | S |
| VCF | Input level at Q12 | ≈52–64 mVpp (saw) | Lemus | S |
| VCF | Core polynomial | 8u⁴+32u³+40u²+16u+1 | Stinchcombe | S |
| VCF | Normalised polynomial | s⁴+6.727s³+14.142s²+9.514s+1 | Stinchcombe | S |
| VCF | Poles (Stinchcombe norm.) | −3.24, −2.33, −1.04, −0.13 | Stinchcombe | S |
| VCF | Oscillation threshold | k = 17 at ω_z/√2 | Zavalishin/Pirkle via digest; verified by hand | S |
| VCF | Resonant frequency per current | ≈64.5 Hz/µA | Lemus computation | S |
| VCF | Max loop gain | 18.7 | Stinchcombe | S |
| VCF | In-loop highpass | 92 Hz / ≈100 Hz / 49–86 Hz | Stinchcombe / a1k0n / Lemus | S/M |
| VCF | Other loop corners | 13 Hz, 1.6 Hz (1.18 Hz), 3.2 Hz | Lemus; Stinchcombe | S |
| VCF | Low resonance | ≈8 Hz | Stinchcombe | S/M (clone) |
| VCF | Q21 stage | gain ≈106–115, tail ≈0.52 mA, 22 k loads | Stinchcombe; Lemus | S |
| VCF | Stage slopes | −6.1/−11.9/−17.9/−24.1 dB/oct | Stinchcombe | S |
| VCF | Calibration | 2 ms ± 0.5 ms ring at knob centre | service notes via Lemus; RE-303 | S |
| VCF | Max resonant frequency | ≈2.5 kHz typical | Whittle | M |
| VCF | Knob range (Open303) | 313.8–2394.4 Hz | Open303 | E/F |
| VCF | a1k0n endpoint fits | see §2.6 | a1k0n | M |
| VCF | Peak with all at max | 23.5–27.5 kHz | antto | M |
| VCF | Resonance level compensation | up to ×3.2 (+10 dB) | Lemus | S |
| VCF | Key tracking | none | Whittle; Lemus | S |
| Env | MEG attack | 0.1 ms RC, ≈1–3 ms pulse | Lemus | S |
| Env | MEG decay τ | 68 ms–1.07 s | Lemus | S |
| Env | MEG decay to 10 % | 200 ms–2.5 s (printed) | service notes via Lemus | S |
| Env | MEG decay (Whittle) | 200 ms–2 s | Whittle | M |
| Env | MEG accent decay | minimum (200 ms / τ 68 ms) | Whittle / Lemus | M/S |
| Env | MEG peak | ≈10 V; 9.3–9.6 V fitted | Lemus | S/F |
| Env | VEG τ | 1.5 s (1.5 MΩ·1 µF), zero at ≈3.3 s | Lemus | S |
| Env | VEG (Whittle) | 3–4 s | Whittle | M |
| Env | Note-start delay | 1–5 ms, typ. 4 ms | Whittle | M |
| Env | Attack | ≈3 ms | Whittle | M |
| Env | Gate-off | 8 ms hold + 8 ms linear fall | Whittle | M |
| Accent | VCA path | 47 k + 0.033 µF (τ 1.55 ms), 22 k, diode | Whittle; Lemus | M/S |
| Accent | VCA boost | +4.1 dB half, +9.0 dB full | Lemus SPICE | S |
| Accent | Sweep network | diode, 47 k, 50 k pot gang, 1 µF, 100 k | Whittle; Lemus | M/S |
| Accent | Sweep τ at full resonance | 49 ms up, 100 ms down | Lemus computation | S |
| Accent | Sweep at zero resonance | ≈100/147 of drive, direct | Whittle | M |
| Accent | Open303 smoothing | 15 ms | Open303 | E |
| Slide | τ | 22 ms (100 k · 0.22 µF) | Whittle; Lemus | M/S |
| Slide | Quoted time | 60 ms | Whittle | M |
| Seq | Gate | 3.5/6 clocks (or 3/6) | Whittle (Lemus) | M (disputed) |
| Seq | Strobe | ≈44 µs | mystran | M |
| Out | VCA input highpass | 71.6 Hz and 156 Hz | Lemus | S |
| Out | Bass response | −5 dB at 32 Hz | Whittle | M |
| Out | Post-filter highpass fit | 46.9 Hz | Schmidt (RS-MET) | F |
| Out | Output impedance | 10 kΩ | service notes via Lemus | S |
| Out | Mixer gain | ≈2.0–2.13 | Lemus | S |
| Out | Mixer clip | ≈+6.9 V / −4.25 V | Lemus SPICE | S |
| VCA | BA662 offsets | 30 µV, 250 µV input; −5, +25 mV buffer | Open Music Labs | M |
| VCA | Input bias | ≈150 nA | Open Music Labs | M |
| VCA | Noise | 16 nV/√Hz | Lemus fit | F |
| Var | Aged-unit VCF trim | 2.65–2.91 ms ring | Lemus | F |
| Var | Retake repeatability | 2.2–2.5 dB | Lemus | F |

---

## 11. Gaps: things no source provides

- Absolute line output level of a real unit (Vpp or dBu).
- Measured temperature drift of pitch or cutoff; warm-up behaviour.
- Measured audio effect of battery voltage.
- A primary citation for the "71 % / 45 %" duty-cycle figures.
- Saw curvature and exact reset shape from a real unit.
- The cause of early clipping of loud accents and of the 260–330 Hz notch on accented low notes (both reported by Lemus as unexplained).
- A readable copy of the service notes was not obtained in this session; a spec should re-verify the transcribed component values against the scan (archive.org item `synthmanual-roland-tb-303-service-notes`, per Lemus).

---

## 12. Bibliography

Primary analyses and measurements:

- Tim Stinchcombe, "Diode Ladder Filters (including the pretension to 18dB)": https://www.timstinchcombe.co.uk/index.php?pge=diode . High trust for the linear analysis; he states the 10-pole form is SPICE-based and unchecked against hardware.
- Tim Stinchcombe, "A Comprehensive TB-303 Diode Ladder Filter Model": https://www.timstinchcombe.co.uk/index.php?pge=diode2 . Block values are in figures; I obtained them via the Lemus digest and checked them against the closed form.
- Tim Stinchcombe, "Analysis of the Moog Transistor Ladder and Derivative Filters" (PDF): https://www.timstinchcombe.co.uk/synth/Moog_ladder_tf.pdf . Not fetched.
- Robin Whittle, "Investigating some Unique aspects of the TB-303's sound": https://www.firstpr.com.au/rwi/dfish/303-unique.html . High trust (designer of the Devil Fish, measured many units); one internal inconsistency on the pot value.
- Robin Whittle, "Timing of the Gate, CV and Slide": https://www.firstpr.com.au/rwi/dfish/303-slide.html . High trust.
- Robin Whittle, Devil Fish manual: https://www.firstpr.com.au/rwi/dfish/Devil-Fish-Manual.pdf . High trust for stock-unit figures it quotes.
- Robin Whittle, TB-303 modifications and maintenance: https://www.firstpr.com.au/rwi/dfish/303-mods/ ; index: https://www.firstpr.com.au/rwi/dfish/index.html
- Andy Sloane (a1k0n), "303" repository and demo: https://github.com/a1k0n/303 , https://www.a1k0n.net/code/x0x/ . Scope measurements on a self-built x0xb0x; author calls his envelope model "crummy". Medium-high trust for the cutoff fits.
- Open Music Labs, BA662: https://www.openmusiclabs.com/wiki/BA662/ . Reverse engineering of original chips; medium-high trust.
- ladyada x0xb0x VCO build page: https://ladyada.net/make/x0xb0x/fab/vco.html ; wiki: https://www.ladyada.net/wiki/x0x/voltagecontrolledoscillator . Clone of the analog circuit; medium-high trust, wiki page incomplete.
- Roland TB-303 Service Notes (scan, image only): https://notebook.zoeblade.com/Downloads/Documentation/Roland/TB-303_service_notes.pdf . Authoritative but unreadable here.
- Din Sync, TB-303 reference recordings for x0xb0x: http://www.dinsync.info/2010/02/tb-303-reference-recordings-for-x0xb0x.html
- RE-303 build guide, calibration: https://smakela.github.io/re-303-buildguide/docs/build_calibration

Forum posts read directly (KVR, medium trust, individual claims):

- "Strange comment in wikipedia about TB303's square waves": https://www.kvraudio.com/forum/viewtopic.php?p=3732152
- Open303 thread pages: https://www.kvraudio.com/forum/viewtopic.php?p=3760402 , https://www.kvraudio.com/forum/viewtopic.php?p=3773947 , https://www.kvraudio.com/forum/viewtopic.php?p=3993001 , https://www.kvraudio.com/forum/viewtopic.php?p=7444782

Forum threads not readable here (cited second-hand):

- Open303 thread: https://www.kvraudio.com/forum/viewtopic.php?t=262829
- "Diode ladder filter": https://www.kvraudio.com/forum/viewtopic.php?t=346155
- "Cheap non-linear zero-delay filters": https://www.kvraudio.com/forum/viewtopic.php?p=6076114

Emulations and their documentation:

- Robin Schmidt, Open303: https://github.com/RobinSchmidt/Open303 . Source read directly; values are emulation constants.
- Robin Schmidt, RS-MET (Open303 variant with measurement comments): https://github.com/RobinSchmidt/RS-MET
- Lemus TB-303 machine and docs (`machines/tb303/docs/research.md`, `circuit.md`, `model.md`, `units.md`): https://github.com/lemus-dev/lemus ; project page https://lemusdev.org/ro-mono-303 . Secondary; detailed and internally consistent; unverified against the schematic scan; accuracy figures self-reported.
- Acid-303 (port of the Lemus voice): https://github.com/robsanderson69/mpc-vst-acid303
- JC303: https://github.com/midilab/jc303 , docs https://midilab.co/docs/dsp/jc303/ , PR #45 https://github.com/midilab/jc303/pull/45

Background and tertiary:

- Andrew Olney, "Computational Thinking through Modular Sound Synthesis", ch. 13: https://olney.ai/ct-modular-book/tb-303.html . Tertiary; source of the Whittle duty-cycle attribution.
- Wikipedia, Roland TB-303: https://en.wikipedia.org/wiki/Roland_TB-303
- tinyloops mirror of Whittle's text: https://tinyloops.com/tb303/sound_robin_whittle.htm
- "Roland TB-303: The Machine That Failed Correctly": https://thesoberraver.substack.com/p/roland-tb-303-the-machine-that-failed . Tertiary.

Literature cited second-hand (not fetched):

- V. Zavalishin, "The Art of VA Filter Design", rev. 2.1.2 (diode ladder §5.10, nonlinear §6.9–6.13).
- W. Pirkle, "AN-6: Virtual Analog Diode Ladder Filter" (2013).
- M. Civolani and F. Fontana, "A nonlinear digital model of the EMS VCS3 voltage-controlled filter", DAFx-08; F. Fontana and M. Civolani, IEEE TASLP 18(4), 2010.
- S. Zambon and F. Fontana, "Efficient polynomial implementation of the EMS VCS3 filter model", DAFx-11.
- A. Huovilainen, "Non-linear digital implementation of the Moog ladder filter", DAFx-04.
- M. Kernmayer, "The Sound of Acid", Diplomarbeit, FH St. Pölten, 2020: https://phaidra.ustp.at/o:4344
- AMSynths, "All about the BA662 chip": https://amsynths.co.uk/2018/01/07/all-about-the-ba662-chip/

# Findings: AMAZONA.de DIY Fairchild 670 article (Bernd Pfeffer, 2016/2018)

Source: `temp/www-amazona-de-workshop-fairchild-670-nachbau.md` (article text), with all
article images and audio examples now mapped to local copies in `temp/fokus/` and
`temp/more/` (no internet references needed). This document extracts the pieces that are
**missing or open** in `docs/AnalysisReport.md` (v4) and adds externally sourced data.
Confidence tags follow the report: **[V]** verified, **[M]** moderate, **[L]** low/open.

---

## 1. Facts that resolve or sharpen open points in AnalysisReport.md

### 1.1 Feedback topology — confirmed independently [V]
Article: *"Da der Fairchild 670 ein Feedback-Kompressor ist, regelt man die Kompressionsstärke
durch Erhöhen des Input-Signals mit dem Input-Gain-Regler."*
Matches report C1 (sidechain fed from T102 output, not input). Also explains why the input
pad interacts with the threshold: in a feedback limiter the input gain *is* the compression
drive.

### 1.2 6386 quiescent bias point: −6.3 V at the grids [V]
Article: *"Der Bias, sprich der Arbeitspunkt, ist auf −6,3 Volt am Gitter der 6386 Röhren
eingestellt Ug(V)."*
This anchors the level map (report C5 / Step 1.2): the 6386 push-pull stage idles at
Eg = −6.3 V (per grid, sections in parallel), with the CV swinging the operating point
further negative (never positive of −6.3 V). Direct input for the 6386 Koren refit
(report Step 3.4) and for the node-level voltage map (Step 1.2).

### 1.3 Plate supply: B+ = 240 V, set by a trimmer [V]
Matches the report's "plate ~230–240 V" and the manual's B+ note. In the original the three
bottom-right trimmers are: **B+ 240 V**, **DC THRESHOLD left**, **DC THRESHOLD right**.
Pfeffer moved the B+ trim inside the chassis because a wrong setting destroys the eight
6386s quickly.

### 1.4 DC Threshold behaves like a knee control [V behaviour / M mechanism]
Article: *"Die Wirkung kann man jedoch eher mit der Einstellung des 'Knees' vergleichen.
'Softknee' auf der einen Seite und 'Hardknee' am anderen Anschlag des Reglers."*
Supports report C10: DC THRESHOLD is an **onset/threshold control** (where the 3 dB limiting
point sits, Manual p.8), not a static CV attenuation. Functional descriptions found on the
web agree: it biases the rectifier/threshold path so that gain reduction only starts once
the rectified sidechain voltage exceeds the set bias (a delay-bias on the diode-bridge path
rather than a grid-bias offset — still to be confirmed on the redraw, report Step 1.1).

### 1.5 6386 heater: separate, filtered, soft-started [V]
- Heater 6.3 V nominal (JJ 6386 LGP: 6.3 V / ~320 mA per tube). Pfeffer runs **6.1 V** to
  reduce filament wear (no functional impairment).
- The eight 6386 heaters have their **own filtered/smoothed supply** (stabiliser board at the
  rear), separate from the other tubes, to minimise hum pickup; a soft-start protects the
  tubes. Relais run from a separate 5 V supply.
Relevant if heater-induced hum/CV modulation is ever modelled; mainly build-quality data.

### 1.6 Measured performance of a completed replica [V, third-party hardware]
Useful as sanity targets next to the manual's specs (report §2.4):
- THD **0.25 % at +15 dBm input** (manual: <1 % up to +18 dBm out, no limiting).
- Noise **−80 dB** (CCIR-weighted) — 14 dB better than a stock original.
- Max level **+27 dBm** (= clip point, matches Manual p.4), dynamic range 107 dB.
- CMRR **−68 dB** at 0 dB / 1 kHz; crosstalk L/R **> 80 dB** @ 1 kHz.
- **Frequency response at 10 dB compression shows a slight HF lift**, whose size depends on
  the amount of compression — called out as part of the "characteristic Fairchild sound".
  For the model this means the sidechain/CV path must be **bandwidth-limited at HF** (less
  GR on treble ⇒ treble lift under compression). This is a measurable target for the
  sidechain filter design (report §9.2 "CV amplifier: gain, ceiling and bandwidth").

### 1.7 Tube/transformer inventory confirmation [V]
20 tubes, 14 transformers total; per channel 4x 6386 (8 sections, 2 parallel per push-pull
side) — matches the report's topology §2.1. Remaining tubes per the manual: 12AX7 x2,
12BH7 x2, 6973 x4, 6084, 5651, EL34, GZ34. Sowter sells the full 14-piece set
(8 audio transformers in mu-metal, 2 chokes, 4 mains transformers) per "original specs".

---

## 2. T-Pad input attenuator — complete design data [V]

The original INPUT GAIN control is **not a pot** but a 3-deck T-pad attenuator
("dreilagiges Poti"). Reason given: constant impedance at **input and output** (600 Ω);
a normal pot's varying output impedance would disturb the linear frequency response.
This is the "INPUT GAIN step attenuator (1 dB/step, ≈10 dB for unity; Manual p.9)" from
report §2.1 — a model should treat input gain as a **constant-600 Ω pad**, not a variable
loading element.

Construction (Pfeffer's, 21-step Elma):
- 21 positions, exactly **1 dB per step**, range **−20 dB … 0 dB** (max).
- **63 resistors**: each deck selects 1 of 21 discrete resistors:
  deck 1 = R1 (input series arm), deck 2 = R2 (output series arm), deck 3 = R3 (shunt).
- Wiring: wiper of deck 1 = input, wiper of deck 2 = output, ground = the "wire ring"
  joining the bottoms of all 21 R3 resistors.
- As R1/R2 get smaller, R3 gets larger (reciprocal, keeps Z constant).

Standard unbalanced T-pad formulas (600 Ω system, K = voltage ratio = 10^(dB/20)):

```
R1 = R2 = Z0 * (1 − K) / (1 + K)
R3 = 2 * Z0 * K / (1 − K²)        (Z0 = 600 Ω)
```

Computed table (Pfeffer's Excel table in
`temp/fokus/Fairchild-670-Pfeffer-Nachbau-T-Pad-Tabelle-305x900_72ek.png` shows the same
quantities; the image is heavily web-compressed, values below are exact from the formulas):

| Pos | Att (dB) | R1 (Ω) | R2 (Ω) | R3 (Ω) |
|----:|---------:|-------:|-------:|-------:|
|  1  |    0     |  0.0 (link) |  0.0 (link) | open |
|  2  |   −1     |  34.50 |  34.50 | 5200.0 |
|  3  |   −2     |  68.77 |  68.77 | 2582.9 |
|  4  |   −3     | 102.60 | 102.60 | 1703.1 |
|  5  |   −4     | 135.76 | 135.76 | 1257.9 |
|  6  |   −5     | 168.08 | 168.08 |  986.9 |
|  7  |   −6     | 199.37 | 199.37 |  803.2 |
|  8  |   −7     | 229.48 | 229.48 |  669.6 |
|  9  |   −8     | 258.30 | 258.30 |  567.7 |
| 10  |   −9     | 285.73 | 285.73 |  487.1 |
| 11  |   −10    | 311.70 | 311.70 |  421.6 |
| 12  |   −11    | 336.16 | 336.16 |  367.4 |
| 13  |   −12    | 359.09 | 359.09 |  321.7 |
| 14  |   −13    | 380.49 | 380.49 |  282.8 |
| 15  |   −14    | 400.39 | 400.39 |  249.4 |
| 16  |   −15    | 418.82 | 418.82 |  220.4 |
| 17  |   −16    | 435.83 | 435.83 |  195.1 |
| 18  |   −17    | 451.48 | 451.48 |  173.0 |
| 19  |   −18    | 465.82 | 465.82 |  153.5 |
| 20  |   −19    | 478.94 | 478.94 |  136.4 |
| 21  |   −20    | 490.91 | 490.91 |  121.2 |

Note the −20 dB end: R1+R2 ≈ 982 Ω and R3 = 121 Ω — the pad is *not* a simple L-pad;
the symmetric T keeps 600 Ω facing both directions. For the plugin this control is exactly
linear-in-dB; a faithful "Input Gain" model is a pure gain with no impedance side effects.

---

## 3. JJ 6386 LGP / GE 6386 tube data [M datasheet, V vs report]

- **Type**: dual **remote-cutoff triode** (medium mu), NOT a pentode — fixes report C9
  (`TubePresets6386.h` comment says "pentode").
- **Mu is not 70** (current `TubePresets6386.h` value): datasheet gives
  mu ≈ **19 down to 7** at Vp = 100 V, and **17 down to 4** at Vp = 300 V
  (the "variable mu" property: mu falls as bias deepens).
- **rp ≈ 4.25 kΩ** at datasheet test conditions; gm correspondingly varies over a wide
  range (remote cutoff: gm decays roughly exponentially with negative Eg, never a hard
  clamp).
- Heater 6.3 V / ~320 mA (JJ 6386LGP remake; the original GE 6386 is out of production).
- **Implication for report C3**: with mu ≈ 19 and Eg(max) ≈ −10 V (see Kennlinie below),
  the CV scale "38 V @ −10 dB" cannot act on a single grid through a 1:1 path — it must be
  scaled (T101 centre-tap injection / voltage divider) or the 38 V note refers to the
  sidechain output before division. This must be resolved on the redraw (Step 1.1).
- Koren refit targets (Step 3.4): fit mu, kg1, x so that (a) small-signal gain at
  Eg = −6.3 V gives the 7 dB amp gain, and (b) the gm-vs-Eg slope matches the exponential
  remote-cutoff decay over roughly 0…−10 V of grid swing.

## 4. Kennlinie image analysis (partial digitisation) [M]

`temp/fokus/Fairchild-670-Nachbau-Pfeffer-Kennlinie-6386-1200x738_72ek.png` is a transfer
characteristic plot (pixel analysis):
- Origin bottom-**right**; x-axis arrow points **left** = grid voltage in negative volts,
  labelled 0 (right) to **−10 V** (left end, "−10" legible at x 10-50 below the axis);
  scale ≈ 82.9 px/V.
- A dashed vertical marker at x≈359 ≙ **−6.2…−6.3 V** = the article's bias point; a second
  dashed vertical at x≈330 ≙ ≈ −6.6 V.
- Y-axis (right side) appears log-scaled current: digit "3" at y≈255, faint "1" at y≈517,
  1 decade ≈ 545 px → curve top ≈ 6-7 mA near Eg = 0, sub-mA at the −6.3 V bias point.
- Main curve: two near-parallel steep strokes near Eg ≈ 0..−1 V (two sections/halves),
  gentle exponential decay across the middle, plunging to cutoff approaching −10 V. This is
  the classic remote-cutoff shape and the article's explanation: flat-left operating point
  = high ratio, steep-right = low ratio; further left = less output at same input.
- Y-axis calibration is only partially recovered (compressed web image); use the GE/Tung-Sol
  6386 datasheet transfer curves as the authoritative source for the refit, and this image
  as a qualitative cross-check.

## 5. Extra material now available locally

- **Six sound examples** (`temp/more/*-Timing-1..6_72ek.mp3`) + unprocessed original:
  drum loop through the replica at each of the 6 time-constant positions, gain reduction
  ca. 8-10 dB. Usable as informal listening/calibration material for timing behaviour
  (attack/release artefacts, P5/P6 programme-dependence).
- Photos of a finished unit (top, interior, rear), the Drip 670 PCB, the Sowter transformer
  set, and an original 670 interior (P2P wiring) — build reference only.
- References named in the article: Drip Electronics (boards + ~150-page manual), Sowter
  (transformer set), collective cases / diy-racked (chassis), don-audio (VUs, Elma switches,
  knobs), schematics at audio.kubarth.com/fairchild/, original manual PDF at
  thehistoryofrecording.com.

## 6. Still open after this pass

- **R117 physical location** (bridge delay bias vs grid offset) — functional behaviour now
  corroborated (knee/onset control, §1.4), but the schematic redraw must be read
  (report Step 1.1). `docs/CircuitSchematics_1_2.png` / `_2_2.png` are in-repo; a targeted
  zoom-inspection of the CV region would settle it.
- T101/T102/T103/T104 turns ratios and the "38 V" CV note (report C3) — same redraw session.
- Exact y-axis values of the Kennlinie plot (see §4) — datasheet supersedes.
- Whether the replica's HF lift under compression (§1.6) comes from sidechain HF rolloff
  (most likely), transformer HF behaviour, or both — a simulation experiment once the
  sidechain filter exists.

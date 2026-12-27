# Fairchild 670 model — Analysis Report (v4, adds performance / fidelity trade-off)

Analysis only — no code changed. v2 corrected errors in v1 that were raised in the PR #66 review, plus further errors found on re-verification. v3 adds facts from the full original manual and corrects v2 where the manual contradicts it (see §0, R11–R14, and §2.4). v4 adds a measured CPU profile and a quality-versus-performance analysis: which parts of the circuit must be modelled faithfully and which can be simplified (§9).

**Evidence base**
- Code: this repo @ `main`, plus `phu-audio-lib` @ `7ac4ae0` (what `GIT_TAG main` resolved to).
- Build/tests: DSP-only build, `ctest` (187 tests).
- Calibration runs: `phu_calibrate --measure-transfer` for the 5 reference states, compared with `calibration/reference/Transfere-Curve-N.csv`.
- Harnesses: throw-away per-stage harnesses (gain vs level; GR vs CV).
- Micro-benchmarks (v4): throw-away harness linked against the DSP-only Release build (`-O3`). It times `Fairchild670Core::processStereo` and each tube stage at 192 kHz (48 kHz × 4) on an AMD EPYC 9V74, single thread. Absolute numbers are host-specific; the ratios between stages are what matter.
- Hardware references:
  - the schematic redraw (`docs/CircuitSchematics_1_2.png`, `_2_2.png`);
  - the **original "Fairchild 670 Limiter" manual** (14 pages, scanned page images, supplied by the maintainer; not committed). Cited as "Manual p.N".
  - Radiomuseum's tube/semiconductor list.
- How reliable the manual is as a source:
  - The typed pages (1–5, 7–10, 12, 13) were read from the page images, not from the PDF's OCR text layer. That layer has errors, e.g. ".3 s" → "43 seconds", "240 V" → "20 V", "6084" → "1-608h5".
  - The graphs (p.6, p.11) are readable only to about ±1 dB.
  - The full schematic (p.14) is too low-resolution for component values; only its legend block is legible. The redraw remains the source for values.

**Confidence tags:** **[V]** verified by measurement, direct reading of code or schematic, or the manual's typed text; **[M]** moderate — inferred from the schematic or manual, needs confirmation; **[L]** low or open.

---

## 0. Corrections to v1

| # | v1 claim | Verdict | Correction |
|---|---|---|---|
| R1 | dBm = dBFS + 19.2 applied to `phu_calibrate` CSVs | **Wrong** (review comment 1) | `phu_calibrate` writes **RMS** dBFS (`tools/calibrate.cpp:269–273`). With ±1.0 = ±10 V peak, a full-scale sine is −3.01 dBFS RMS = 7.07 V RMS = +19.2 dBm, so **dBm = dBFS_rms + 22.2**. 19.2 is only valid for *peak* dBFS. All repo scripts make the same mistake (§3.1). Numbers recomputed below. |
| R2 | The 12AX7→12BH7→6973→T104 chain is the audio amplifier; "add output amp" to the audio path | **Wrong** (comment 2) | The manual says each channel has "a single push-pull stage of audio amplification" and "two separate amplifiers: one is the Automatic Gain Amplifier, the other provides the necessary power for producing the DC control voltage". In the schematic, T104 has **no** audio output winding; its secondary feeds only R136 and the diode bridge. The audio path is **T101 → 6386 → T102**. That chain is the **control-voltage amplifier**. |
| R3 | Repo uses "two independent single-ended stages" | **Inaccurate** (comment 3) | `VariableMuPushPullStage` (`VariableMuPushPullStage.cpp:61–63`) drives two single-ended models with ±x and combines them differentially, so push-pull is approximated at the signal level. What is missing is the physical part: shared cathode network, transformer plate load, 2× parallel sections per side, and CV applied common-mode via the T101 centre tap. |
| R4 | Threshold `10 − param` mapping listed as a defect | **Wrong** (comment 4) | This is intentional and documented (`USER_GUIDE.md:100,195`; `PluginProcessor.cpp:271–282`). The real issue is different: at the default (5 → 5 V AC threshold) the AC path **never** engages, because raw CV is at most 0.62 V (§3.2). The guide's "≈ −6 dBFS onset" is false. |
| R5 | "Point TransferFamily at `Transfere-Curve-N.csv`" fixes it | **Incomplete** (comment 5) | `TransferFamilyConformanceTests.cpp:19–60` parses 3 comma-separated columns (dBFS in/out/GR) and asserts threshold-ordered curves. The reference CSVs have 2 semicolon-separated dBm columns (Curve 1 also has a decimal comma and BOM) and represent AC/DC states. The parser, unit/GR conversion and assertions all need rewriting. |
| R6 | "Curves 2–5 have non-monotonic x" | **Wrong** (self-found) | Only **Curve 3** has one non-monotonic step. Curve 4 starts at −7.7 dBm and has a `Curve 4` header plus a blank line. Curve 1 uses decimal comma + BOM. |
| R7 | `Ck` set per block "resets capacitor state" | **Overstated** (self-found) | `VariableMuStage::setCathodeBypassCapacitance` → `updateCathodeBypassCompanion` (lib `VariableMuStage.cpp:149–152, 249–263`) keeps the cathode voltage but forces capacitor current history to 0 **every block**. The effect is a per-block-rate perturbation, not a full reset. |
| R8 | Timing-change "warm" hack (minor) | **Understated** (self-found) | `setTimingPosition` (`Fairchild670Core.cpp:147–167`) pushes one sample of `savedCv/10` through `SoftRectifierDetector`, which subtracts Vf = 0.8 V. Since CV is at most 0.62 V, the rectified value is 0 and the CV is **reset**, not preserved. |
| R9 | Plans "disagree on DC range 0–10 vs 0–5 V" | **Weak** (self-found) | The substantive contradiction is method: per-curve AC/DC fitting (`Calibration-Plan.md`, `New-Calibration-Apporach-Plan.md`) vs a locked AC/DC table + global-only fit (`New-Calibration-Approach-Plan.md`). |
| R10 | Diode bridge, not 6AL5; feedback topology | **Confirmed** [V] | The manual's tube list (Manual p.5: 8×6386, 1×6084, 1×5651, 2×12AX7, 2×12BH7, 1×EL34, 4×6973, 1×GZ34) has **no 6AL5 and no 12AU7**; Radiomuseum lists a semiconductor rectifier. T102 secondaries feed both the output pads (R145–R148) and, via R149/R150 680 Ω, T103, the CV-amp input. So the 670 is a **feedback** limiter. |
| R11 | v2 §2.1: "R142 2k5 (DC threshold trim)" | **Wrong** (manual, v3) | The schematic legend (Manual p.14) names **R115/R215 = AC THRESHOLD**, **R117/R217 = DC THRESHOLD**, **R142/R242 = ZERO** and R105/R205 = BALANCE. R142 is the meter zero, not a threshold. |
| R12 | v2 C7: "published tables give 0.2/0.2/0.4/0.8 ms attack" | **Wrong** (manual, v3) | Manual p.4: attack **0.2 ms in positions 1, 2, 6** and **0.4 ms in positions 3, 4, 5**. Full table in §2.4. |
| R13 | v2 §3.3: "specified clean to about +27 dBm" | **Imprecise** (manual, v3) | +27 dBm is the **clipping point**. The distortion spec is <1 % up to +18 dBm out with no limiting, and <1 % at 10 dB limiting with +12 dBm out (Manual p.4). |
| R14 | v2 treated the 5 curves' AC/DC volt values as givens | **Incomplete** (manual, v3) | The manual defines the curves as **knob positions**, not voltages, and Curve 3 is the factory setting with AC THRESHOLD fully CW (§2.4). The repo's Curve 3 uses AC 5 V (mid-travel), which contradicts this. |

---

## 1. Executive summary

1. **The compressor "works" by accident [V].**
   - Raw detector CV never exceeds **0.62 V** at any level. The model's 6386 needs ≥2 V for audible GR.
   - Programme-dependent (AC) gain reduction is therefore effectively dead. What you hear is (a) the constant DC-bias CV and (b) static saturation of the forward path.
2. **The forward path is not clean [V].**
   - With AC 10 V / DC 0 (should be a straight line), output flattens at about **+11 dBm** against +25 dBm in the reference.
   - CV is exactly 0 there, yet "GR" reaches 17 dB at the top of the sweep.
3. **The topology is partly right, partly wrong [V].**
   - Right: one 6386 push-pull audio stage; a separate tube CV amplifier.
   - Wrong:
     - the repo adds two audio-path elements that do not exist (12AU7 preamp, interstage transformer);
     - it feeds the sidechain from the **input** (feed-forward) instead of the **output** (feedback);
     - it omits the 6973 power stage and T104;
     - it uses a 6AL5 instead of a diode bridge;
     - its CV scale is about 4× too small (repo cvMax 9 V; the schematic notes **"38 V @ −10 limit"**).
4. **Calibration is stuck because the structure is wrong, and because the level reference is 3 dB off.** No AC/DC pair can fix a dead sidechain plus a saturating straight path.
5. **The DC threshold is modelled as the wrong kind of control [V].**
   - In the manual, DC THRESHOLD sets the 3 dB limiting point, i.e. where limiting starts (Manual p.8). The reference curves 2, 3 and 5 are at unity (±0.7 dB) at −9 dBm.
   - The repo adds DC as a constant CV, so it reduces gain at every level. Measured at −10.8 dBm: Curve 2 state gives **6.8 dB** of gain reduction, Curve 4 state 5.3 dB, while the references show about 0.6 dB and about 2.5 dB.
6. **The timing table is partly wrong against the manual [V]:** attack in positions 3–5 should be 0.4 ms, and the P5/P6 fast-release branches should be 2 s / 0.3 s (§2.4).
7. **Settings 1–5 on the UI** are a small feature, but they are only meaningful after the structural fixes. A provisional version is possible earlier. The manual defines them as knob positions, which gives a principled preset table (§2.4).
8. **CPU cost is high, and most of it buys no audible fidelity [V].**
   - The core costs about **3.5 µs per stereo sample** at the oversampled rate. That is about 17 % of one core at 1×, about 67 % at 4×, and more than one core at 8×.
   - Breakdown: **47 %** goes to the three tube stages in the sidechain, whose internal physics is not heard. **19 %** goes to the 12AU7 preamp, which does not exist in the hardware. Only **34 %** goes to the 6386 stage that actually shapes the audio.
   - The "Draft" quality setting saves nothing.
   - The structural fixes (Steps 3–4) remove the non-existent stages and replace the sidechain tube chain with a filter plus a static curve. Together with a looser solver tolerance, this should make the model about **3–4× cheaper** while making it more faithful (§9).

---

## 2. Circuit fidelity

### 2.1 Real topology per channel (from schematic + manual) [V unless noted]

```
IN ─ INPUT GAIN step attenuator (1 dB/step, ≈10 dB for unity; Manual p.9)
   ─ T101 (600 Ω, R101/R102 150 Ω) ─ 6386 ×4 (8 sections, 2 parallel per side, push-pull)
       │ CV via T101 centre tap        cathodes: R103/R104 680 Ω + R105a/b 100 Ω BALANCE, C101/C102 4 µF
       ▼                                plate ~230–240 V
     T102 ─┬─ R145–R148 150 Ω pads ─ OUT          (amp gain 7 dB, clip +27 dBm; Manual p.4)
           └─ R149/R150 680 Ω ─ T103 ─ R115a/b 100k (front-panel AC THRESHOLD, dual)
                 ─ 12AX7 (V105a/b, push-pull) ─ 12BH7 (V106a/b) ─ 6973 ×2 (V107/V108, push-pull)
                 ─ T104 ─ R136 3k9 ─ diode bridge ─ timing net (S102: R138–R141, C109–C113, R137 220k)
                 ─ CV → T101 centre tap                                            ("38 V @ −10 limit")
     R117 = DC THRESHOLD (internal screwdriver trim); R142 2k5 = ZERO (meter); Manual p.14 legend
Stereo: S301A–K lat/vert matrixing; R111/R211 33 Ω tie CV lines for link.
```

Where exactly R117 sits in the CV path (delay bias on the bridge, or a bias offset at the 6386 grids) is not legible on the manual's schematic. It must be traced on the redraw (§7 Step 1) [M].

### 2.2 Repo topology (`Fairchild670Core.cpp:170–256`)

```
IN ─ inputXfmr(tanh 1.2) ─┬─ 12AU7 "preamp" ─ 6386 PP (2 SE models ±x) ─ interstage xfmr(tanh 1.1) ─ output xfmr ─ OUT
                          └─ 12AX7 ─ 12AX7 ─ 12BH7 (all SE, unity-normalised) ×0.7 ─ 6AL5 (Vf 0.8) ─ 1-pole A/R
                              ─ max(0, CV − AC) + DC ─ soft-knee 0.75 ─ clamp 9 V ─ 6386 grids
```

### 2.3 Mismatches, ranked by impact

| # | Issue | Impact | Conf. |
|---|---|---|---|
| C1 | Sidechain fed from input (feed-forward) vs T102 output (feedback). This changes the curve shape: a feedback limiter's slope flattens asymptotically, which matches the reference shapes. | High | V |
| C2 | CV amplifier has no real gain. Each stage is normalised to unity (lib `VariableMuStage.cpp:108`, `invGainMag_`) and then ×0.7. The real chain (3 push-pull stages + 6973 + T104 step-up) produces tens of volts. | High | V |
| C3 | CV scale: repo 0–9 V gives about 0 to −41 dB. The schematic note says 38 V ⇒ −10 dB. The 6386 Koren fit (`TubePresets6386.h:29`, mu 70, x 1.0) is far too sharp in cutoff. | High | M |
| C4 | Non-existent audio-path elements: 12AU7 preamp, interstage transformer. Both add saturation (§3.3). | High | V |
| C5 | Level map unverified: ±1.0 = ±10 V is applied directly to every stage's grid, with no T101 ratio or per-node scaling. | High | V |
| C6 | Detector: 6AL5 (Vf 0.8 V) vs diode bridge driven from T104 through R136 3k9. Vf is negligible relative to ~38 V CV. | Med | V |
| C7 | Timing: ideal one-pole followers with a uniform 0.2 ms attack (`TimingNetwork.cpp:18–34`). The code derives attack from R107/R108 30 Ω × C101 4 µF (`TimingNetwork.cpp:9–21`), but those parts are in the 6386 cathode/meter circuit, not the detector. Versus the manual (§2.4): attack in P3/P4/P5 should be 0.4 ms; P5 fast branch 0.5 s should be 2 s; P6 fast branch 1 s should be 0.3 s, and P6 has a third (10 s) branch. | Med | V |
| C8 | Push-pull is approximated only at the signal level: no shared cathode network, transformer load or common-mode CV injection (R3). | Med | V |
| C9 | 6386 is described as a "pentode" (`TubePresets6386.h:7,9`). It is a dual remote-cutoff triode (V101a/b sections). | Low (doc) | M |
| C10 | DC threshold is modelled as an additive constant CV (`max(0, CV − AC) + DC`), which gives gain reduction at **all** levels: 6.8 dB at −10.8 dBm in the Curve 2 state. In the manual, DC THRESHOLD sets the 3 dB limiting point and AC THRESHOLD the 10 dB point (Manual p.8), and the reference curves are at unity at low level (§1 item 5). The DC control is an onset/threshold control, not a static attenuation. | High | V (behaviour) / M (circuit mechanism) |
| C11 | Level anchor: the manual gives amp gain **7 dB** (no limiting) with about **10 dB** of input attenuation for unity (Manual p.4, p.9). The repo has digital input/output trims (`inputTrim*Db`, `outputTrim*Db`) but no fixed level map tied to this, so "unity at Curve 1" holds only because the stages compress (§3.3). | Med | V |

### 2.4 What the manual fixes as ground truth [V unless noted]

**Timing (Manual p.4; release measured from 10 dB of limiting)**

| Pos | Attack (manual) | Release (manual) | Repo (`TimingNetwork.cpp`) |
|---|---|---|---|
| 1 | 0.2 ms | 0.3 s | 0.2 ms / 0.3 s ✓ |
| 2 | 0.2 ms | 0.8 s | 0.2 ms / 0.8 s ✓ |
| 3 | **0.4 ms** | 2 s | 0.2 ms ✗ / 2 s |
| 4 | **0.4 ms** | 5 s | 0.2 ms ✗ / 5 s |
| 5 | **0.4 ms** | auto: 2 s individual peaks, 10 s multiple peaks | 0.2 ms ✗ / auto 0.5 s ✗, 10 s |
| 6 | 0.2 ms | auto: 0.3 s individual peaks, 10 s multiple peaks, 25 s consistently high level | 0.2 ms / auto 1 s ✗, 25 s (no 10 s branch) ✗ |

Position 3 is the normal operating position (Manual p.9).

**Specifications (Manual p.4)**
- 600 Ω in and out. Output +4 or +8 VU; **clipping +27 dBm**.
- **Gain 7 dB** with no limiting.
- 40 Hz–15 kHz ±1 dB; noise 70 dB below +4 dBm.
- Distortion <1 % up to +18 dBm out with no limiting; <1 % at 10 dB limiting with +12 dBm out (graph p.6).
- Compression ratio 1:1 to 1:20 above a predetermined level, factory-set to +2 dBm.
- Separation 60 dB L-R, 40 dB V-L (lat/vert).

**Threshold controls (Manual p.8–9)**
- **AC THRESHOLD** (front panel, R115): sets the **10 dB** limiting point. Fully CCW = no limiting, "simple Unity Gain Line Amplifier". This matches the repo's intentional `10 − param` inversion (R4).
- **DC THRESHOLD** (internal screwdriver, R117): sets the **3 dB** limiting point.
- Set-up procedure:
  1. AC to zero; set INPUT GAIN for unity.
  2. Turn both controls CW.
  3. Apply an input 3 dB above the wanted output and set DC.
  4. Apply an input 10 dB above and set AC.
  5. Iterate.

**The five reference curves (Manual p.11 legend)**

| Curve | Knob positions (manual) | Repo AC / DC (V) | Consistent? |
|---|---|---|---|
| 1 | Straight amplifier: AC fully CCW, DC position unimportant | 10 / 0 | ✓ (AC 10 V ≙ CCW) |
| 2 | AC slightly CW from CCW; DC fully CW | 8.5 / 4.5 | ✓ ordering |
| 3 | Factory adjustment, **AC fully CW** (p.9) | 5 / 1.5 | ✗ AC is mid-travel |
| 4 | AC fully CW; DC slightly CCW from CW | 0.5 / 4 | ✓ ordering |
| 5 | AC fully CW; DC slightly CW from CCW | 0.5 / 0.5 | ✓ ordering |

Consequences:
- The curves are **control positions**, which supports the "locked AC/DC table + global fit" approach (R9). The table should be expressed in normalised knob travel (0–1), not volts.
- Curves 3, 4 and 5 differ **only in DC**. So the DC control alone must move the plateau from about +10 dBm (C5) to +6 dBm (C3) to 0 dBm (C4) without adding low-level gain reduction (C10).
- The graph (p.11) can only be read to about ±1 dB. It cannot improve on the existing digitised CSVs, but it confirms their shape.

## 3. Tube simulation and calibration

### 3.1 Level reference (K) [V]
- Correct conversion: **dBm = dBFS_rms + 22.2** (or dBFS_peak + 19.2 for sines).
- Every tool and doc applies 19.2 to RMS CSVs:
  - `compare_to_reference.py:114–115,194`
  - `fit_ac_dc.py:149–150,188`
  - `scan_sidechain_gain.py:107–108,125`
  - `run_curve_family.ps1:38,86`
  - `Calibration-Plan.md:48`
  - `docs/calibration-workflow.md:147`
- Both older plans list "Phase 1 — verify K" as blocking. It was never done.

### 3.2 Measured transfer vs reference (K = 22.2) [V]

| State (AC V / DC V) | RMS err (dB) | Max err (dB) | Plugin out @ +20 dBm in | Ref out |
|---|---|---|---|---|
| Curve 1 (10 / 0) | 5.66 | 13.7 | +10.6 | +19.5 |
| Curve 2 (8.5 / 4.5) | 4.40 | 6.3 | +7.4 | +10.2 |
| Curve 3 (5 / 1.5) | 3.29 | 5.4 | +11.0 | +6.1 |
| Curve 4 (0.5 / 4) | 5.36 | 9.0 | +8.1 | 0.0 |
| Curve 5 (0.5 / 0.5) | 0.56 | 1.2 | +10.8 | +10.0 |

- Raw CV peaks at 0.61 V (−8 dBFS RMS in) and *falls* at higher levels, as the CV chain saturates.
- Effective CV is the DC constant in all states except 4 and 5, where AC = 0.5 V lets up to 0.12 V through.
- Curve 5's good fit comes from forward-path saturation coinciding with the reference knee, not from sidechain action.

### 3.3 Per-stage behaviour at CV = 0, 1 kHz (peak dBFS; +dBm = +19.2) [V]

| Stage | −5 dBFS (+14 dBm) | +9 dBFS (+28 dBm) |
|---|---|---|
| Input xfmr (tanh 1.2) | −1.2 dB | −10.6 dB |
| 12AU7 preamp (not in hardware) | −1.5 dB | −9.6 dB |
| 6386 push-pull | −4.7 dB | −18.3 dB |
| Interstage xfmr (not in hardware) | — | ≈ −10 dB |
| CV-amp cascade | −8.9 dB | −23 dB |

The real 670 clips at +27 dBm and stays under 1 % distortion up to +18 dBm out with no limiting (Manual p.4). Here every stage compresses from about +10 dBm.

### 3.4 Tube-model notes
- GR-vs-CV shape (smooth 0 → −41 dB over 0–9 V) is plausible; only the scale is wrong (C3) [V/M].
- Unity small-signal normalisation and the 10 Hz DC blocker are lib-level conveniences. They hide real stage gains and break quiescent-voltage tests (§5) [V].
- The 12AX7/12BH7 Koren parameters are community fits. There is no 6973 model [V].

### 3.5 Reference data quality [V]
- Hand-digitised.
- Mixed formats: Curve 1 uses a decimal comma + BOM.
- Curve 4 has a header line, a blank line, and starts at −7.7 dBm.
- Curve 3 has one non-monotonic step.
- File names spell "Transfere".
- `TransferCurveTests.cpp:43–47` uses an "implementation-provisional" table produced from the plugin's own output, so the comparison is circular.

---

## 4. UI / plugin defects [V]

- **No curve selector** (the requested Settings 1–5).
- **No DC-bias control in the editor**: `dcBiasLeft/Right` params exist but are not attached. In the hardware, DC THRESHOLD is an internal trim, so hiding it in normal use is faithful. It should, however, be reachable for set-up (Manual p.8) and be driven by Settings 1–5.
- **Timing table deviates from the manual** in P3–P6 (C7, §2.4).
- Default threshold (5 ⇒ AC 5 V) means **zero programme-dependent GR**; the USER_GUIDE "−6 dBFS onset" is false (R4).
- **Mono layout is accepted** (`PluginProcessor.cpp:186–193`), but channel 1 is accessed unconditionally (`:307,320,335,359`; `OversamplingChain.cpp:43,59`). This risks out-of-bounds access and crashes.
- **`Ck` applied every block** (`PluginProcessor.cpp:286`). See R7.
- **Timing change resets CV** (R8).
- **GR meter** is an in/out peak ratio (`PluginProcessor.cpp:374–390`), not CV-based. `meters.cvL/cvR` are **raw** CV (`Fairchild670Core.cpp:260–261`).
- **Two M/S mechanisms**: Stereo Mode param (`:90,303`) and Link Mode "Mid/Side" (`:52,260`).
- **`phu-audio-lib` is unpinned** (`CMakeLists.txt:55` `GIT_TAG main`). Lib drift already broke tests.

## 5. Tests — 10 fail, 1 skipped (of 187) [V]

| Test(s) | Cause |
|---|---|
| VariableMuStage quiescent Vp ×2 (#82, #83) | Lib output is now DC-blocked and normalised; the assertion is stale. |
| Fairchild670Core link/independent ×5 (#120–124) | Assume `meters.cvL` is post-threshold/linked CV and >1 V; it is raw CV (≤0.62 V). |
| TransferCurve ±4 dB (#184) | Circular provisional table. |
| TransferFamily ×2 (#186, #187) | Missing `transfer_curve_ref_thresh*.csv`; format mismatch (R5). |
| RectifierDetector preset 6 (#70) | Skipped. |

## 6. Cleanup inventory [V]

- **Calibration plans:** three overlapping plans; `New-Calibration-Apporach-Plan.md` (typo) and `Calibration-Plan.md` follow the superseded per-curve-fit method.
- **Stale docs:**
  - `docs/calibration-workflow.md`, `docs/ManualReferencePlot.md` and `docs/TOOLS_AND_SCRIPTS.md` reference non-existent files (`transfer_curve_ref_thresh*.csv`, `transfer_curve_reference.csv`, `Transfere-Curve-1.csv` naming variants).
  - ManualReferencePlot.md states the plugin lacks DC bias (stale).
  - `docs/fairchild670-spec-traceability.md` and the plans encode the 12AU7, interstage and 6AL5 assumptions (C4, C6).
  - `TimingNetwork.cpp:7–34` comments cite a 6AL5 and claim the attack values are "manual-specified"; both are wrong (C6, C7).
  - The calibration plans store the curves as AC/DC volts; per the manual they are knob positions (§2.4).
- **Broken workflow:** `.github/workflows/calibration-sweep.yml:64` calls `scripts/sweep_global_calibration.sh`, which does not exist.
- **Platform-specific script:** `run_curve_family.ps1` is PowerShell-only.
- **Unrelated spec:** `spec.md` specifies another project (PHU-TUBE-SAT).
- **Unbuilt file:** `update_test_reference.cpp` (root) is not built, and its output is circular.
- **Legacy wrappers:** `Fairchild670Core.h:264–268` (`setThresholdLeft/Right` → AC threshold).
- **Over-strong claim:** `docs/BUILDING.md` "ensure ctest passes" is currently untrue.

---

## 7. Stepwise plan

**Step 0 – Hygiene (low risk, no behaviour change)**
1. Pin `phu-audio-lib` to a commit.
2. Fix the level reference to dBm = dBFS_rms + 22.2 (or switch `phu_calibrate` to peak) in every script, plan and doc.
3. Rewrite or retire the 10 failing tests:
   - core tests read `effectiveCv`/`appliedCv`;
   - VariableMu tests target the DC-blocked contract;
   - delete the circular table;
   - rewrite TransferFamily per R5.
4. Fix the mono out-of-bounds access, the per-block `Ck` call (set only on change), and CV reset on timing change.
5. Fix or delete `calibration-sweep.yml`.
6. Correct the timing table to the manual (§2.4): 0.4 ms attack in P3–P5; P5 fast branch 2 s; P6 branches 0.3 s / 10 s / 25 s. This is a self-contained change and is independent of the re-architecture.
7. Commit the manual (or a high-resolution scan of p.14) to `docs/reference/` so later work can cite it.
8. Lower the Newton–Raphson tolerance from 1e-9 to 1e-6. The float output is bit-identical in the benchmark and the cost drops by about 19 % (§9.1). Either make "Draft" do something real or remove it (§9.1).

**Step 1 – Ground truth (design, no code)**
1. Confirm against the schematic redraw (the manual's p.14 is too low-resolution):
   - the feedback tap (T102 → T103);
   - the T101/T102/T103/T104 ratios;
   - the CV range (38 V @ −10 dB);
   - the S102 RC network per position, checked against the manual's timing table;
   - **where R117 (DC THRESHOLD) acts**: a delay bias on the diode bridge or a grid-bias offset. This decides how C10 is fixed. R115 = AC threshold and R142 = ZERO are already settled by the manual legend.
2. Produce a node-level voltage and gain map at 0, +10 and +20 dBm. Anchor it to the manual: 7 dB amp gain, about 10 dB input pad for unity, +27 dBm clip.
3. Get the 6386 datasheet curves (gm vs Eg).

**Step 2 – Verification harness**
1. Add per-stage gain, clip and THD checks against datasheet or SPICE.
2. Add the gate test: **AC 10 / DC 0 straight to +25 dBm within ±0.2 dB, CV ≡ 0**.
3. Add manual-spec tests:
   - THD < 1 % at +18 dBm out with no limiting, and at +12 dBm out with 10 dB limiting;
   - unity (±0.5 dB) at −10 dBm for curves 1, 2, 3 and 5;
   - attack and release per §2.4.

**Step 3 – Forward path**
1. Remove the 12AU7 preamp and the interstage transformer. This also removes about 19 % of the CPU cost (§9.1).
2. Model T101 → 6386 push-pull → T102 with a correct level map.
3. Inject CV common-mode, and model a shared cathode network and transformer load.
4. Refit 6386 Koren parameters so the CV scale matches about 38 V ⇒ −10 dB.

**Step 4 – CV amplifier (feedback)**
1. Take the input from the T102 output.
2. Model the R115 threshold attenuator and 3 push-pull stages with real gain (12AX7 → 12BH7 → 6973), then T104. Build this first as a full tube-level **reference** model. Ship a behavioural equivalent (band-pass filter + static gain/ceiling curve) that is validated against the reference (§9.3, §9.4).
3. Model the diode bridge and an RC timing network from the S102 values (the lib MNA elements are available).
4. Model R117 DC THRESHOLD at the location found in Step 1 as a threshold/delay control, replacing the additive `+ DC` CV (C10).
5. Delete `sidechainAmplifierGain`, the soft-knee and Vf unless physically justified.
6. Note that feedback requires a one-sample delay or a solver. Run the loop at the oversampled rate (§9.2).

**Step 5 – Calibration**
1. Normalise the CSVs (one format, sorted, cleaned, with weights).
2. Lock the curve table as normalised knob positions per the manual legend (§2.4). Curve 3 must use AC fully CW.
3. Fit only global physical parameters across all 5 curves.
4. Acceptance: per-curve RMS < 0.5 dB, max < 1.5 dB.
5. Commit `locked_threshold_table.json` and `locked_global_parameters.json`.

**Step 6 – UI: Settings 1–5**
1. Add a `calibrationCurve` choice param (Manual, 1–5) that sets the AC and DC knob positions for both channels from one shared header, used by the plugin and `phu_calibrate`. Label the settings with the manual's descriptions, e.g. "3 – Factory".
2. Expose DC THRESHOLD in Manual mode (an "internal trim" section is faithful to the hardware).
3. Version the parameters.
4. If shipped before Step 5, label the preset values "provisional".

**Step 7 – Docs and cleanup**
1. Execute §6.
2. Consolidate into one calibration doc and one architecture/traceability doc, reflecting the Step 1 topology.

**Step 8 – Performance (after Step 5)**
1. Profile again on the new topology.
2. Only if the 6386 stage is still too expensive: replace its solve with a precomputed table (§9.4), keeping the tube model as the reference in tests.
3. Add a CPU regression benchmark (ns per sample, per stage) to CI or as a manual tool.

## 8. Risks
- Steps 3–4 are a re-architecture. Feedback CV changes stability and latency behaviour, and some work belongs in `phu-audio-lib`, which needs coordinated PRs.
- Behavioural sidechain and table substitutions (§9) are only as good as the reference they are validated against. They must be regenerated or re-checked whenever tube parameters or the calibration change.
- The schematic is a redraw and component values may differ by unit, so Step 1 confirmation matters. The manual's own schematic page is not legible enough to cross-check values.
- The manual's curve legend gives qualitative knob positions ("slightly CW"), so the locked knob table still carries a few free values per curve.
- The reference curves are hand-digitised, so ±0.5 dB acceptance may be at the limit of data accuracy.

---

## 9. Performance: what must be faithful, what can be simplified

Guiding rule: spend CPU only where it changes what is heard **and** where the reference data can tell the difference. The reference curves are hand-digitised to about ±0.5–1 dB (§3.5) and the manual's graphs to about ±1 dB. Modelling detail below that resolution cannot be validated.

### 9.1 Where the CPU goes today [V]

Each tube stage is a `VariableMuStage`: a 2-unknown Newton–Raphson solve in double precision (lib `VariableMuStage.cpp:184–228`). Every iteration evaluates the Koren triode model, which calls `exp`, `log1p`, `pow` and `sqrt` (lib `TriodeKoren.cpp:63–156`). Per channel and per **oversampled** sample, the core runs **6 solves**: 1 for the 12AU7 preamp, 3 for the sidechain (12AX7, 12AX7, 12BH7) and 2 for the 6386 push-pull (one per side, `VariableMuPushPullStage.cpp:61–62`). All of them sit inside the oversampler (`OversamplingChain.cpp:54–68`).

Measured at 192 kHz, 1 kHz sine, per channel:

| Stage | ns / sample | Share | In hardware? | Heard directly? |
|---|---|---|---|---|
| 12AU7 preamp | 270–330 | ≈ 19 % | **No** (C4) | Yes, wrongly |
| Sidechain 12AX7 → 12AX7 → 12BH7 | 730–830 | ≈ 47 % | Partly (wrong stages, no 6973) | No, only via the CV |
| 6386 push-pull (2 solves) | 420–640 | ≈ 34 % | Yes | **Yes** |
| Transformers, detector, timing, link | — | < 5 % | Yes | Yes |

- Whole core, stereo: **≈ 3.4–3.5 µs per oversampled sample**. That is about 17 % of one core at 1×, about 67 % at 4×, and over 100 % at 8×. The 8× option (`PluginProcessor.cpp:41–42`) is not real-time on this host.
- A solve converges in about 3 iterations, each costing about 95 ns.
- **"Draft" quality is ineffective.** It only lowers the iteration cap from 20 to 8 (`Fairchild670Core.cpp:115–137`), and the cap is never reached at tolerance 1e-9. Draft and High measured the same.
- **A fixed iteration count is not an option.** `NRPolicy::solve` restores the previous state when it does not converge (lib `NR.h:154–160`). With a cap of 1–3 and no tolerance, the output is wrong (0 dB error relative to the reference). In Draft, any sample that fails to converge within 8 iterations is silently replaced by the previous sample's state.
- Solver tolerance, measured against a tolerance of 1e-12:

| Tolerance | Cost vs 1e-9 | Output error |
|---|---|---|
| 1e-9 (current) | 100 % | — |
| 1e-6 | ≈ 81 % | bit-identical in float |
| 1e-4 | ≈ 66 % | −53 dB (≈ 0.2 %) |
| 1e-3 | ≈ 56 % | −52 dB |

  A tolerance of 1e-6 is a free saving (Step 0.8). A tolerance of about 1e-4 is a candidate for a *real* Draft mode.

### 9.2 Must be modelled faithfully (they define the sound)

| Part | Why it matters to the sound | Required fidelity | Conf. |
|---|---|---|---|
| **6386 variable-mu stage** (T101 → 6386 ×4 → T102) | Every audible sample passes through it. Its gain-vs-CV law *is* the compression law. In a feedback limiter that law sets the knee and ratio. Its curvature also sets the harmonic content (the "colour"). | Real tube solve, or a validated table (§9.4). The CV scale (about 38 V ⇒ −10 dB, C3) and remote-cutoff shape must be right. Oversample this stage. | V |
| **Push-pull structure with common-mode CV** | Push-pull cancels even harmonics and CV feedthrough; the BALANCE trim (R105) nulls the residue. The leftover imbalance gives the 670's characteristic low-order harmonics and gain-change thump on fast attack. | A shared cathode node (a 3-unknown solve instead of 2 × 2), or 2 solves plus a calibrated imbalance/feedthrough term. The two parallel sections per side are identical, so model them as one solve with scaled current (no extra cost). | M |
| **Feedback topology** (sidechain from T102, C1) | Produces the asymptotically flattening transfer curve and the 1:1 to 1:20 ratio range (Manual p.4). Structural, not a detail. | Exact topology. A one-sample loop delay is acceptable at ≥ 2× oversampling: 5.2 µs at 192 kHz is 2.6 % of the 0.2 ms attack. At 1× the delay is 21 µs, about 10 % of the attack, and can cause measurable attack overshoot. Test this (§7 Step 2). | V |
| **CV amplifier: gain, ceiling and bandwidth** | The *gain* sets where limiting starts. The *ceiling* (the 6973/T104 output limit, about 38 V) sets the maximum gain reduction and the plateau. The *bandwidth* (T103/T104 and coupling capacitors) decides how strongly bass and treble drive gain reduction, i.e. bass pumping. | Behaviour only: frequency response, small-signal gain and a soft saturation curve. Its harmonic distortion is **not** heard, because it is rectified and smoothed. | M |
| **Rectifier + S102 timing network** | Attack and the programme-dependent multi-branch release (§2.4) are much of the 670's sound. | Full-wave rectification and the real RC values per position (C7). Cheap: < 1 % of the cost. | V |
| **AC/DC threshold mechanism** (C10) | Sets the knee shape and the 3 dB / 10 dB limiting points (Manual p.8). | The mechanism located in §7 Step 1, not the additive `+ DC` CV. Cheap. | V/M |
| **T101/T102 level map and mild saturation** | Sets the operating point of the 6386 (whether +10 dBm drives it gently or hard), clipping at +27 dBm, and the 40 Hz–15 kHz response. | Correct ratios. One gentle LF-dependent saturation, not a stack of tanh stages. Already cheap. | V |

### 9.3 Can be simplified (low audible impact, or not validatable)

| Part | Simplification | Saving | Risk |
|---|---|---|---|
| 12AU7 preamp, interstage transformer | **Delete.** They do not exist in the hardware (C4). | ≈ 19 % | None. This improves fidelity. |
| Sidechain tube cascade (today 3 solves; in hardware 12AX7 → 12BH7 → 6973 → T104) | Replace with **band-pass (biquads) → static gain/ceiling curve → full-wave rectifier → S102 timing**. Keep the full tube cascade only as an offline reference model. | ≈ 45 % | Low, if validated against the reference model across level and frequency (§9.4). |
| Diode bridge | Use `abs()` or a smooth abs. Its Vf is negligible against tens of volts of CV (C6). Remove the 0.8 V Vf and the soft knee unless calibration needs them. | small | None |
| Stereo link / lat-vert matrix (S301, R111) | Algebraic CV mixing; no circuit solve. Already the case. | — | None |
| Meter, ZERO (R142), input/output pads | Pure gains or display maths. | — | None |
| Cathode bypass capacitor | Already a companion model inside the 6386 solve, so free. Only fix the per-block reset (R7). | — | None |
| Unity normalisation / 10 Hz DC blocker per stage | Keep one DC blocker at the output instead of one per stage, and use real stage gains. | small | None |
| Solver tolerance | 1e-9 → 1e-6 (Step 0.8). | ≈ 19 % of what remains | None measured |

**Expected result [M]:** after the Step 3–4 re-architecture, about 2 solves per channel remain (the 6386 stage) plus cheap filters. At tolerance 1e-6 that is about **0.8–1.0 µs per stereo oversampled sample**, about **3.5–4× cheaper than today**, with better fidelity. A shared-cathode 3-unknown solve would add about 30–50 % to the 6386 cost. That is affordable inside this budget and it is the right place to spend CPU.

### 9.4 Lookup tables and an offline generator

A helper program that builds tables offline from the full tube models is a sound idea, with these constraints:

1. **A table can only replace the memoryless part of a circuit.** Split each block into linear dynamics (filters, capacitors, transformers) and a static nonlinearity; only the static part goes into a table. Check the split by confirming that the extracted curve is the same at several test frequencies.
2. **Sidechain: prefer a parametric curve to a table.** A curve such as `ceiling · tanh(gain · x / ceiling)` with an optional knee costs about the same as a table. Its 2–3 parameters can be fitted directly in the Step 5 global calibration. A table baked from tube models also bakes in their uncertainty: community Koren fits, no 6973 model, unconfirmed T104 ratio. Use the generator to **derive the shape and the initial parameter values**, then let calibration adjust a few scalars.
3. **6386 stage: a table is the bigger win, but only later.** It is the remaining hot spot after Steps 3–4. A 2-D table indexed by input level and CV, interpolated bilinearly or with cubics, could replace the Newton solve. But the cathode bypass capacitor gives the stage memory, so either the cathode node stays an explicit state or the table must include it as a third input. Do this only after Step 5 has fixed the CV scale (C3); otherwise the table bakes in the error. This is §7 Step 8.
4. **Generator mechanics:**
   - Add it as a second executable in `tools/CMakeLists.txt` next to `phu_calibrate`, reusing the phu-audio-lib models.
   - Have it output a C++ header containing a `constexpr` array and a comment recording the source parameters and lib commit.
   - Commit both the generator and the generated header, so a plugin build never depends on running the tool.
   - Add a test that compares the table-based stage with the full model (for example, |ΔGR| < 0.1 dB and THD within a stated tolerance over the operating range). The test fails when either side drifts.

### 9.5 Oversampling policy
- The 6386 stage is the only strong harmonic generator left after Steps 3–4. It, the transformers and the feedback loop should run at the oversampled rate. Once the sidechain is a filter plus a curve it costs almost nothing, so keeping it inside the oversampled loop is cheaper than splitting rates, and it keeps the loop delay short.
- The default oversampling is **1×** (`PluginProcessor.cpp:41–42`). That aliases the 6386 harmonics and gives the longest loop delay. After the speed-up, consider making 2× the default.

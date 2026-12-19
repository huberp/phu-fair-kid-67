# Fairchild 670 model — Analysis Report (v2, revised after review)

Analysis only — no code changed. v2 corrects errors in v1 that were raised in the PR #66 review, plus further errors found on re-verification (see §0).

**Evidence base**
- Code: this repo @ `main`, plus `phu-audio-lib` @ `7ac4ae0` (what `GIT_TAG main` resolved to).
- Build/tests: DSP-only build, `ctest` (187 tests).
- Calibration runs: `phu_calibrate --measure-transfer` for the 5 reference states, compared with `calibration/reference/Transfere-Curve-N.csv`.
- Harnesses: throw-away per-stage harnesses (gain vs level; GR vs CV).
- Hardware references: the schematic (`docs/CircuitSchematics_1_2.png`, `_2_2.png`), plus excerpts of the original manual (tube complement, circuit description, timing) and Radiomuseum's tube/semiconductor list.

**Confidence tags:** **[V]** verified by measurement or direct reading of code or schematic; **[M]** moderate — inferred from the schematic or manual, needs confirmation; **[L]** low or open.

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
| R10 | Diode bridge, not 6AL5; feedback topology | **Confirmed** [V] | The manual's tube list (8×6386, 2×12AX7, 2×12BH7, 4×6973, EL34, 5651, E80F, GZ34) has **no 6AL5 and no 12AU7**; Radiomuseum lists a semiconductor rectifier. T102 secondaries feed both the output pads (R145–R148) and, via R149/R150 680 Ω, T103, the CV-amp input. So the 670 is a **feedback** limiter. |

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
5. **Settings 1–5 on the UI** are a small feature, but they are only meaningful after the structural fixes. A provisional version is possible earlier.

---

## 2. Circuit fidelity

### 2.1 Real topology per channel (from schematic + manual) [V unless noted]

```
IN ─ T101 (600 Ω, R101/R102 150 Ω) ─ 6386 ×4 (8 sections, 2 parallel per side, push-pull)
       │ CV via T101 centre tap        cathodes: R103/R104 680 Ω + R105a/b 100 Ω balance, C101/C102 4 µF
       ▼                                plate ~230–240 V
     T102 ─┬─ R145–R148 150 Ω pads ─ OUT
           └─ R149/R150 680 Ω ─ T103 ─ R115a/b 100k (front-panel THRESHOLD, dual)
                 ─ 12AX7 (V105a/b, push-pull) ─ 12BH7 (V106a/b) ─ 6973 ×2 (V107/V108, push-pull)
                 ─ T104 ─ R136 3k9 ─ diode bridge ─ timing net (S102: R138–R141, C109–C113, R137 220k)
                 ─ R142 2k5 (DC threshold trim) / C115 ─ CV → T101 centre tap        ("38 V @ −10 limit")
Stereo: S301A–K lat/vert matrixing; R111/R211 33 Ω tie CV lines for link.
```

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
| C7 | Timing: ideal one-pole followers with a uniform 0.2 ms attack. The code derives attack from R107/R108 30 Ω × C101 4 µF (`TimingNetwork.cpp:9–21`), but those parts are in the 6386 cathode/meter circuit, not the detector. Published tables give 0.2/0.2/0.4/0.8 ms attack and P5/P6 multi-branch auto-release. The repo's P5 (0.5/10 s) and P6 (1/25 s) differ. | Med | M |
| C8 | Push-pull is approximated only at the signal level: no shared cathode network, transformer load or common-mode CV injection (R3). | Med | V |
| C9 | 6386 is described as a "pentode" (`TubePresets6386.h:7,9`). It is a dual remote-cutoff triode (V101a/b sections). | Low (doc) | M |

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

The real 670 is specified clean to about +27 dBm. Here every stage compresses from about +10 dBm.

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
- **No DC-bias control in the editor**: `dcBiasLeft/Right` params exist but are not attached.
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

**Step 1 – Ground truth (design, no code)**
1. Confirm against the full manual and schematic:
   - the feedback tap (T102 → T103);
   - the T101/T102/T103/T104 ratios;
   - the CV range (38 V @ −10 dB);
   - the S102 RC network per position;
   - the R115 / R142 roles.
2. Produce a node-level voltage and gain map at 0, +10 and +20 dBm.
3. Get the 6386 datasheet curves (gm vs Eg).

**Step 2 – Verification harness**
1. Add per-stage gain, clip and THD checks against datasheet or SPICE.
2. Add the gate test: **AC 10 / DC 0 straight to +25 dBm within ±0.2 dB, CV ≡ 0**.

**Step 3 – Forward path**
1. Remove the 12AU7 preamp and the interstage transformer.
2. Model T101 → 6386 push-pull → T102 with a correct level map.
3. Inject CV common-mode, and model a shared cathode network and transformer load.
4. Refit 6386 Koren parameters so the CV scale matches about 38 V ⇒ −10 dB.

**Step 4 – CV amplifier (feedback)**
1. Take the input from the T102 output.
2. Model the R115 threshold attenuator and 3 push-pull stages with real gain (12AX7 → 12BH7 → 6973), then T104.
3. Model the diode bridge and an RC timing network from the S102 values (the lib MNA elements are available), then R142/C115.
4. Delete `sidechainAmplifierGain`, the soft-knee and Vf unless physically justified.
5. Note that feedback requires a one-sample delay or a solver.

**Step 5 – Calibration**
1. Normalise the CSVs (one format, sorted, cleaned, with weights).
2. Lock the AC/DC table per the newest plan.
3. Fit only global physical parameters across all 5 curves.
4. Acceptance: per-curve RMS < 0.5 dB, max < 1.5 dB.
5. Commit `locked_threshold_table.json` and `locked_global_parameters.json`.

**Step 6 – UI: Settings 1–5**
1. Add a `calibrationCurve` choice param (Manual, 1–5) that sets AC/DC for both channels from one shared header, used by the plugin and `phu_calibrate`.
2. Expose DC bias in Manual mode.
3. Version the parameters.
4. If shipped before Step 5, label the preset values "provisional".

**Step 7 – Docs and cleanup**
1. Execute §6.
2. Consolidate into one calibration doc and one architecture/traceability doc, reflecting the Step 1 topology.

## 8. Risks
- Steps 3–4 are a re-architecture. Feedback CV changes stability and latency behaviour, and some work belongs in `phu-audio-lib`, which needs coordinated PRs.
- The schematic is a redraw and component values may differ by unit, so Step 1 confirmation matters.
- The reference curves are hand-digitised, so ±0.5 dB acceptance may be at the limit of data accuracy.

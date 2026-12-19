# Analysis report — circuit, tubes, calibration (no code changed)

Method: read DSP/plugin/calibration code and `phu-audio-lib`, built the DSP-only tree out-of-tree, ran ctest, ran `phu_calibrate` for the 5 reference states, and ran throw-away harnesses (per-stage gain vs level, GR vs CV). Compared against `docs/CircuitSchematics*.png`.

## 1. Headline findings
1. **The compressor works by accident.** Raw detector CV peaks at ~0.62 V at every level; the 6386 needs 2–9 V. The programme-dependent sidechain is effectively dead. What you hear is the DC-bias constant plus static saturation of the forward path.
2. **The "straight amp" isn't straight.** Curve 1 settings (AC 10 V, DC 0) flatten at ~+8 dBm vs +25 dBm in the reference (RMS error 7.2 dB).
   - Every stage is unity-normalised and driven by ±10 V (0 dBFS).
   - At CV=0 the 6386 stage already gives −4.7 dB at −5 dBFS and −18 dB at +9 dBFS; tanh transformers and the 12AU7 preamp add more.
3. **Fit with the plan's initial AC/DC pairs** (RMS dB, K = 19.2 dBm):

   | Curve | 1 | 2 | 3 | 4 | 5 |
   |---|---|---|---|---|---|
   | RMS error | 7.15 | 5.30 | 1.60 | 3.97 | 1.59 |

   Curves 3 and 5 match only because the saturation knee coincides with the reference. Calibration is "stuck" because the structure is wrong; parameter fitting cannot fix that.

## 2. Does the circuit follow the real 670? (schematic reading; verify in Step 1)
- **Topology.** The real channel has one amp chain: T103 → 12AX7×2 → 12BH7 → 6973×2 → T104, and T104 also feeds the detector. The repo has no output amp in the audio path and models that chain as a separate sidechain fed from the *input* (feed-forward). Feedback vs feed-forward is the key question.
- **Rectifier.** Schematic shows a diode bridge after T104, not a 6AL5 (code/docs assume 6AL5, Vf 0.8 V).
- **Timing network.** Real: RC network (S102, R136 3k9, R137 220k, C109–C113, R142 DC pot). Repo: ideal one-pole followers with a flat 0.2 ms attack. Verify against the manual and RC values.
- **Variable-mu stage.** Real: 4 dual 6386 per channel, push-pull, transformer-coupled (T101 in, T102 plate load), cathode network R103–R105. Repo: two independent single-ended stages, Rp=100k, Rk=1.5k, Vcc=250. Comments call the 6386 a "pentode"; it is a dual remote-cutoff triode (moderate confidence).
- **Sidechain gain.** Three unity-gain stages; `sidechainAmplifierGain=0.7`, `cvSoftKneeV` and the 0.8 V dead zone are fudge factors.
- **Tube fidelity.** Koren parameters are generic/approximate. GR-vs-CV shape (0 → −41 dB over CV 0–9 V) is plausible; operating points and levels do not follow the circuit.

## 3. Calibration status and the 5 curves
- References are hand-digitised: Curves 2–5 have non-monotonic x; Curve 4 starts at −7.7 dBm and has a stray header; Curve 1 uses decimal comma + BOM.
- Three overlapping plans (`Calibration-Plan.md`, `New-Calibration-Apporach-Plan.md` [typo], `New-Calibration-Approach-Plan.md`) disagree on DC range and per-curve vs locked AC/DC. The newest (locked trims + global fit) is the right idea.
- `TransferCurveTests.cpp` "reference" is the implementation's own output (circular).
- `calibration-sweep.yml` calls `scripts/sweep_global_calibration.sh`, which does not exist. `run_curve_family.ps1` is PowerShell-only.
- UI has no curve selector; the editor exposes AC threshold only; `dcBias` params exist without a slider.

## 4. Other defects
- `setCathodeBypassCapacitance` is called every `processBlock`, resetting capacitor state each block.
- Mono layout accepted, but channel 1 is used unconditionally (crash risk).
- Two M/S mechanisms (Stereo Mode param and Link Mode "Mid/Side").
- GR meter is an in/out peak ratio, not CV; `meters.cvL` is raw CV.
- `setTimingPosition` "warms" the detector with a one-sample hack.
- `phu-audio-lib` fetched from `main`, unpinned.
- Threshold slider is inverted (10−param).

## 5. Failing tests (10 of 187)
- `VariableMuTests` ×2: stale vs lib DC blocker.
- `Fairchild670CoreTests` ×5: assume CV>1 V and shared meter CV; raw CV ≤0.62 V.
- `TransferCurve` ±4 dB: circular table.
- `TransferFamilyConformance` ×2: missing `transfer_curve_ref_thresh*.csv`.

## 6. Stepwise plan
**Step 0 – Hygiene.** Pin `phu-audio-lib`; fix/retire the 10 red tests; delete circular tables and point TransferFamily at `Transfere-Curve-N.csv`; fix the `Ck` per-block reset and mono crash; fix or remove `calibration-sweep.yml`.

**Step 1 – Ground truth.** Trace schematic and manual: feedback vs feed-forward, detector type, stage levels, T101–T104 ratios, timing RC values. Produce a node-level voltage/gain map. Keep K as a display/measurement constant only.

**Step 2 – Stage verification harness.** Test each stage's gain, clip point and THD against datasheet/SPICE. Add gate test: "Curve 1 straight to +25 dBm within 0.2 dB".

**Step 3 – Fix the forward path.** Realistic per-stage levels; transformer-coupled 6386 push-pull; add output amp (12BH7/6973/T104); rescale or retire tanh transformers.

**Step 4 – Rebuild the sidechain.** Tap at the verified node; real gain structure; diode-bridge model; RC timing network (lib MNA elements); DC threshold network; remove scalar hacks unless physically justified.

**Step 5 – Calibrate.** Clean CSVs (one format, sorted, resampled, weighted). Lock the AC/DC table; fit only global physical parameters across all 5 curves. Acceptance: RMS <0.5 dB, max <1.5 dB per curve. Outputs: `locked_threshold_table.json`, `locked_global_parameters.json`.

**Step 6 – UI settings 1–5.** Add a `calibrationCurve` choice (Manual, 1–5) setting AC/DC for both channels, sourced from one shared header used by both plugin and `phu_calibrate`. Show the DC slider. Handle parameter versioning.

**Step 7 – Cleanup.** Consolidate the three plans + `calibration-workflow.md` + `ManualReferencePlot.md`; delete the typo-named duplicate; fix stale filenames in `TOOLS_AND_SCRIPTS.md`, `ManualReferencePlot.md`, `calibration-workflow.md`; remove/move `spec.md` (different project); delete or wire `update_test_reference.cpp`; correct 6AL5 claims after Step 1; drop legacy `setThreshold*` wrappers and duplicate M/S mode; CV-derived GR meter.

## 7. Risks
- Steps 3–4 are a re-architecture; some changes belong in `phu-audio-lib` (coordinated PRs).
- Steps 1–2 decide whether the tube stages can stay.
- Step 6 is small but should land after Step 5; if shipped earlier, label values provisional.

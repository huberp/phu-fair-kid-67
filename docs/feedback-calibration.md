# Feedback calibration

The offline mono model feeds the previous internal sample at T102 through a
band-pass, a full-wave detector, and a bounded control-voltage (CV) law. The
same CV controls both halves of the 6386 stage. AC at zero disables limiting;
DC changes the knee without injecting a constant bias. Timing positions 1–4
preserve the detector envelope when switched. The released plugin still uses
the legacy core.

The fit describes observable behavior, not the component values of the CV
amplifier or the physical action of R117. The band limits (30 Hz and 18 kHz)
and 78 V CV ceiling are provisional. The fixed release CV time constants use
one shared 1.32 multiplier to account for the nonlinear conversion from CV
decay to gain reduction (GR).

## Reproduce the calibration

```bash
cmake -S . -B build -DBUILD_PLUGIN=OFF -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target phu_forward_audio_path_tests phu_feedback_path_tests phu_feedback_measurement_tests phu_calibrate_feedback
./build/tests/phu_forward_audio_path_tests '[forward-path]'
./build/tests/phu_feedback_path_tests '[feedback]'
./build/tests/phu_feedback_measurement_tests '[feedback-measurement]'
python3 calibration/scripts/calibrate_feedback.py check
python3 calibration/scripts/calibrate_feedback.py verify --tool build/tools/phu_calibrate_feedback
./build/tools/phu_calibrate_feedback operating-points
./build/tools/phu_calibrate_feedback distortion
./build/tools/phu_calibrate_feedback dynamics
```

To refit, run:

```bash
python3 calibration/scripts/calibrate_feedback.py fit \
  --tool build/tools/phu_calibrate_feedback \
  --forward-tests build/tests/phu_forward_audio_path_tests > build/feedback-candidate.json
```

`fit` checks the [isolated forward-path targets](forward-path-verification.md)
first. It measures a fixed-CV grid on the 6386 model and fits nine shared
behavioral parameters against Curves 2–5 with the preset knob positions locked.
The objective penalizes early attenuation as well as curve error. Curve 1
disables CV, so it is verified rather than optimized. The grid is an offline
fitting aid, not a table embedded in the DSP.

Review the candidate before replacing
[`calibration/feedback.json`](../calibration/feedback.json). After adoption, run
`python3 calibration/scripts/calibrate_feedback.py generate`, rebuild, and
rerun `verify` and the closed-loop measurements. `verify` measures every
unique digitized reference point through the sample-by-sample feedback path.
It exits nonzero if any curve exceeds the draft 1.0 dB RMS or 2.0 dB maximum
limits. This is separate from the typed manual specification gates.

## Measurement setup

The probe runs a 1 kHz tone at 96 kHz internal, representing a 48 kHz session
at 2× without the plugin's resampling filters. A full-scale peak sine
represents +19.2 dBm; the input pad is −7 dB. Static results use the
fundamental over a coherent 100 ms capture after 1 s of settling in position 1.
GR compares the feedback output with zero-CV output at the same input.

The distortion probe sets the input for +22 dBm output at zero CV, then
finds the DC position that produces +12 dBm with feedback enabled. THD+N
includes 20 Hz–20 kHz spectral energy other than the 1 kHz fundamental.
The dynamics workload uses Curve 3 (factory). It finds the input that produces
10 dB GR, preconditions at a 1 kHz tone 10 dB below that input for 100 ms, and
steps up exactly 10 dB without changing phase. It repeats the measurement at
32 evenly spaced starting phases. The attack estimate uses the
phase-synchronous fundamental across runs at each sample, measures GR against
the matching dry-path fundamental, and linearly interpolates the first
crossing of 63.2% of the measured GR increase. A synthetic exponential GR
envelope checks the estimator to within half a sample, including a third
harmonic in the test waveform. Initial and final phase-sweep GR are checked
against settled measurements within 0.25 dB; otherwise the probe rejects the
result.

Overshoot is measured separately from attack: for each phase, compare the
largest absolute output sample during the first 50 ms after the step with the
largest sample in the final 10 ms. Report the worst phase-matched ratio and
phase. This directly measures the audio output peak rather than inferring
overshoot from the envelope estimate. Release steps from approximately 10 dB
GR to a below-knee tone and finds the first 1 ms fundamental measurement at or
below 3.7 dB GR.

## Steady-state behavior

One shared fit passes both draft bounds at all 347 unique points:

| Curve | Points | RMS error | Max absolute error |
|---|---:|---:|---:|
| 1 | 71 | 0.566 dB | 0.974 dB |
| 2 | 70 | 0.760 dB | 1.287 dB |
| 3 | 69 | 0.518 dB | 0.865 dB |
| 4 | 67 | 0.776 dB | 1.387 dB |
| 5 | 70 | 0.408 dB | 0.763 dB |

The fit does not meet the older [analysis report](AnalysisReport.md#7-stepwise-plan)
target of <0.5 dB RMS on every curve.

| Curve | DC point (3 dB GR) | AC point (10 dB GR) | GR 10 dB below DC point | Output change, +20 to +25 dBm input |
|---|---:|---:|---:|---:|
| 2 | +9.61 dBm | +19.35 dBm | 0.359 dB | +0.370 dB |
| 3 | +6.80 dBm | +14.92 dBm | 0.000 dB | +0.032 dB |
| 4 | −2.51 dBm | +8.01 dBm | 0.046 dB | +0.160 dB |
| 5 | +13.05 dBm | +20.06 dBm | 0.000 dB | −0.118 dB |

All four active presets pass the below-threshold probe. The +20 to +25 dBm
range does **not** establish the required ratio range: it is nearly flat for
Curve 3 and falls slightly for Curve 5. Ratio conformance and monotonicity
remain open; do not infer either from the curve error bounds.

Closed-loop THD+N is **0.85%** at +12.00 dBm output with 10.00 dB GR
(AC 0.50, DC 0.510), below the 1% limit at that operating point.

## Dynamics

The step is +4.919 to +14.919 dBm (exactly +10 dB). Settled initial GR varies
from 1.647 to 1.654 dB and final GR from 9.999 to 10.006 dB across timing
positions.

| Position | Initial GR | Final GR | Attack estimate | Nominal attack | Worst-phase overshoot | Worst phase | Release, 10 → 3.7 dB GR | Nominal release |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 1.647 dB | 9.999 dB | 0.072 ms | 0.2 ms | 7.55 dB | 78.75° | 301 ms | 300 ms |
| 2 | 1.651 dB | 10.003 dB | 0.072 ms | 0.2 ms | 7.55 dB | 78.75° | 802 ms | 800 ms |
| 3 | 1.651 dB | 10.002 dB | 0.140 ms | 0.4 ms | 8.27 dB | 78.75° | 2,005 ms | 2,000 ms |
| 4 | 1.654 dB | 10.006 dB | 0.140 ms | 0.4 ms | 8.26 dB | 78.75° | 5,015 ms | 5,000 ms |

The estimator passes its synthetic sub-cycle validation, but attack remains
outside ±10% of its nominal value. Every timing position exceeds the 1 dB
overshoot limit by a wide margin under this defined phase sweep. The one-sample solver remains unchanged per
[D-FAIRKID-4](design/Sidechain.md#d-fairkid-4-one-sample-feedback-delay).
Resolve the transient behavior before plugin integration. Positions 5/6 still
need programme-dependent release criteria.

### Why the first peak escapes

```bash
./build/tools/phu_calibrate_feedback overshoot-diagnostic > build/overshoot-peaks.csv
./build/tools/phu_calibrate_feedback overshoot-trace > build/overshoot-trace.csv
```

The diagnostic repeats the same 32-phase step at four internal rates without
changing the input levels, calibration, nominal filter frequencies, or attack
and release time constants. It reports the zero-crossing and worst-phase runs
at each rate. The trace includes the first millisecond of input, T102 output
and delayed tap, rectified detector level, demanded CV, applied CV, and a
forward-path replay that holds CV at its pre-step value. The replay uses the
same input and applied-CV history before the step; it is a diagnostic control,
not an alternate processing mode.

| Internal rate | One-sample delay | Worst-phase overshoot across positions 1–4 |
|---:|---:|---:|
| 96 kHz | 10.42 µs | 7.55–8.27 dB |
| 192 kHz | 5.21 µs | 7.67–8.19 dB |
| 384 kHz | 2.60 µs | 7.55–8.05 dB |
| 768 kHz | 1.30 µs | 7.34–8.31 dB |

At 96 kHz the worst step lands at 78.75°, near the tone crest. Multiplying the
tone amplitude there makes an immediate input jump even though the oscillator
phase is continuous. The detector demand hits its 78 V ceiling 20.83 µs after
the step. When T102 peaks at 31.25 µs, the envelope has only moved from about
8.5 V to 15.9 V in positions 1/2 or 12.3 V in positions 3/4. At that same
sample, the live loop has reduced the peak by only 1.46 dB (positions 1/2) or
0.75 dB (3/4) relative to the frozen-CV replay. A zero-crossing step gives the
loop more time before the crest and produces 1.71–2.65 dB of overshoot.

The first crest escapes because it reaches T102 before the applied CV has
charged enough, not because the detector demands too little CV at the peak.
Reducing the delay eightfold still leaves roughly the same worst peak. This
rate comparison also changes discretization and the sampled settled peak; it
is not a pure delay experiment or a hardware reference. It does not justify
adding a more expensive solver to meet the 1 dB gate. Before retuning, compare
the T102 peak and timing-capacitor charging trace against a bench unit or a
verified CV amplifier, rectifier, and timing circuit. This also tests whether
the draft 1 dB requirement is realistic for a step near the tone crest.

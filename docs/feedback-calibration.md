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
cmake --build build --target phu_forward_audio_path_tests phu_feedback_path_tests phu_calibrate_feedback
./build/tests/phu_forward_audio_path_tests '[forward-path]'
./build/tests/phu_feedback_path_tests '[feedback]'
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
The dynamics workload uses Curve 3 (factory). Overshoot compares the maximum
sample peak after a phase-continuous +10 dB input step from the 3 dB GR point
with the settled waveform peak. Attack starts below the knee and steps to the
same final input. Its reported time estimates the 63% GR crossing from
instantaneous wet/dry amplitude ratios away from zero crossings. Release
steps from approximately 10 dB GR to a below-knee tone and finds the first
1 ms fundamental measurement at or below 3.7 dB GR.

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

| Position | Attack estimate | Nominal attack | Overshoot | Release, 10 → 3.7 dB GR | Nominal release |
|---|---:|---:|---:|---:|---:|
| 1 | 0.146 ms | 0.2 ms | 1.82 dB | 301 ms | 300 ms |
| 2 | 0.146 ms | 0.2 ms | 1.84 dB | 802 ms | 800 ms |
| 3 | 0.208 ms | 0.4 ms | 2.97 dB | 2,005 ms | 2,000 ms |
| 4 | 0.208 ms | 0.4 ms | 2.99 dB | 5,016 ms | 5,000 ms |

Measured fixed release is within ±10% at the factory setting. Attack does
not demonstrate ±10% conformance, and all positions exceed the 1 dB
overshoot limit even with the faster-than-target attack estimates. The
one-sample solver remains unchanged per
[D-FAIRKID-4](design/Sidechain.md#d-fairkid-4-one-sample-feedback-delay).
Separate detector and envelope behavior from the effect of the sample delay
before deciding whether a more expensive solver is warranted. Resolve the
transient behavior before plugin integration. Positions 5/6 still need
programme-dependent release criteria.

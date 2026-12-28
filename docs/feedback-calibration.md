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
outside ±10% of its nominal value. Every timing position exceeds the
provisional 1 dB overshoot target under this phase sweep. The
`FeedbackOvershootCharacterizationTest` records the current 7.55 dB (P1) and
8.27 dB (P3) worst-phase values within ±0.3 dB, so changes are deliberate; it
does not claim conformance. The one-sample solver remains unchanged per
[D-FAIRKID-4](design/Sidechain.md#d-fairkid-4-one-sample-feedback-delay).
Resolve attack before plugin integration. Positions 5/6 still need
programme-dependent release criteria.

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

## Circuit reference

No measured 670 or verified circuit model is available. The offline
[ngspice reference](../calibration/circuit/sidechain_reference.cir) tests
whether a plausible physical detector would behave differently. It requires
ngspice (tested with ngspice-42) and takes about 10 minutes with eight jobs:

```bash
sudo apt-get install ngspice
python3 calibration/scripts/sidechain_circuit_reference.py \
  --tool build/tools/phu_calibrate_feedback --jobs 8 > build/circuit-overshoot.csv
```

The [detector](../calibration/circuit/detector_circuit.inc) uses the
schematic redraw's T104 secondary, R136 (3.9 kΩ) shunt, rectifier bridge,
R137 (220 kΩ), C109 (0.1 µF), and one directly connected S102 capacitor
(C113, 2 µF, or C111, 4 µF). The redraw does not fix the CV amplifier gain or
ceiling, T104 source resistance, or R117's location. The reference reduces the
amplifier to a linear gain with a sharp peak ceiling and adds a threshold bias
before the bridge. For each source resistance, capacitor, and ceiling, it fits
gain and bias so steady GR matches the behavioral model before and after the
step (1.647 and 10 dB, within 0.05 dB). The audio stage is a memoryless lookup of the forward
path's fixed-CV gain at each stimulus level, without transformer dynamics.
The 20 ms fade-in at the start of each run prevents start-up transients from
overcharging the slow release before the step.

The [control](../calibration/circuit/detector_control.inc) replaces the
circuit with the C++ behavioral detector, minus the one-sample delay, to check
the harness. It reaches 1.65 dB GR before the step, 9.99 dB after, and
8.22/8.28 dB worst-phase overshoot (P1/P3), compared with 7.55/8.27 dB in C++.

Matching those operating points requires CV to rise from 8.5 to 38 V while
T102 rises only 1.7 dB. A biased peak detector therefore needs about 88–100 V/V
gain, 129–134 V bias, and a T104 swing near 170 V peak; a 200 V ceiling cannot
fit. The fitted bias is a hypothesis for the steep knee, not evidence for
R117's mechanism.

| T104 source | Timing C | GR attack | Worst-phase overshoot | Zero-phase overshoot |
|---:|---:|---:|---:|---:|
| 25 Ω | 2 µF | 0.014–0.015 ms | 5.74–6.72 dB | 0.07 dB |
| 25 Ω | 4 µF | 0.024–0.027 ms | 6.90–7.52 dB | 0.72–0.73 dB |
| 50 Ω | 2 µF | 0.024–0.028 ms | 6.92–7.54 dB | 0.74 dB |
| 50 Ω | 4 µF | 0.046–0.052 ms | 7.58–7.94 dB | 1.68–1.70 dB |
| 100 Ω | 2 µF | 0.046–0.053 ms | 7.59–7.95 dB | 1.69–1.71 dB |
| 100 Ω | 4 µF | 0.099–0.116 ms | 7.95–8.14 dB | 2.83–2.90 dB |
| 200 Ω | 2 µF | 0.098–0.118 ms | 7.94–8.15 dB | 2.81–2.90 dB |
| 200 Ω | 4 µF | 0.274–0.313 ms | 8.14–8.24 dB | 4.07–4.30 dB |
| 400 Ω | 2 µF | 0.264–0.319 ms | 8.12–8.26 dB | 4.01–4.35 dB |
| 400 Ω | 4 µF | 0.456–0.553 ms | 8.22–8.30 dB | 5.26–5.83 dB |

Ranges span ceilings of 300, 600 and 1,000 V; higher ceilings give more
charging current and less overshoot. Attack uses the phase-synchronous GR
method from the [timing test](spec/Timing.md#s-timing-2-timing-test-workload).

If CV cannot change before the first crest after the step, overshoot equals
the GR difference at the final level: **8.35 dB**. No configuration exceeds
that bound or reaches 1 dB at the worst phase. When a step lands on a crest,
that crest reaches T102 before any causal feedback detector can respond.
Configurations with 0.2–0.5 ms GR attack overshoot 8.12–8.30 dB at the worst
phase and 4.0–5.8 dB at zero phase. Only detectors at least seven times faster
than the manual's 0.2 ms attack stay below 1 dB, and only at zero phase.

Within these assumptions, the 1 dB bound conflicts with the manual's attack
times for this step definition. The behavioral model's 7.55–8.27 dB falls
inside the circuit range. The evidence does not justify retuning the model or
adding an implicit solver to reduce overshoot. It does not prove hardware
behavior: unconfirmed amplifier dynamics, transformer bandwidth, and S102
wiring can change the absolute values.

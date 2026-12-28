# Test Matrix

This matrix maps specification requirements to verification procedures. The listed procedures are planned unless an existing test is named as implemented.

## Audio path

| Requirement | Verification procedure | Status |
|---|---|---|
| `REQ-AUDIOPATH-1` in [AudioPath.md](spec/AudioPath.md) | `AudioUnityTransferTest` | Offline forward path |
| `REQ-AUDIOPATH-2` in [AudioPath.md](spec/AudioPath.md) | `AudioAmplifierGainTest` | Offline forward path |
| `REQ-AUDIOPATH-3` in [AudioPath.md](spec/AudioPath.md) | `AudioFrequencyResponseTest` | Offline at zero CV; preset check planned |
| `REQ-AUDIOPATH-4` in [AudioPath.md](spec/AudioPath.md) | `AudioUncompressedDistortionTest` | Offline forward path |
| `REQ-AUDIOPATH-5` in [AudioPath.md](spec/AudioPath.md) | `AudioLimitedDistortionTest` and feedback `distortion` probe | Passes offline at the specified operating point |
| `REQ-AUDIOPATH-6` in [AudioPath.md](spec/AudioPath.md) | `BalanceFeedthroughNullTest` | Offline forward path |
| `REQ-AUDIOPATH-7` in [AudioPath.md](spec/AudioPath.md) | `BalanceFeedthroughNullTest` also checks the output before the CV step at zero input. | Offline forward path |
| `REQ-AUDIOPATH-8` in [AudioPath.md](spec/AudioPath.md) | `AudioHeadroomTest` verifies +27 dBm output, not clipping onset. | Clipping criterion open |

## Sidechain

| Requirement | Verification procedure | Status |
|---|---|---|
| `REQ-SIDECHAIN-1` in [Sidechain.md](spec/Sidechain.md) | `SidechainFeedbackTapTest` | Offline feedback path |
| `REQ-SIDECHAIN-2` in [Sidechain.md](spec/Sidechain.md) | `FullWaveDetectorTest` | Offline feedback path |
| `REQ-SIDECHAIN-3` in [Sidechain.md](spec/Sidechain.md) | `AcThresholdPointTest` | Offline knob response; plugin mapping pending |
| `REQ-SIDECHAIN-4` in [Sidechain.md](spec/Sidechain.md) | `DcThresholdPointTest` | Offline knob response; no R117 equivalence claim |
| `REQ-SIDECHAIN-5` in [Sidechain.md](spec/Sidechain.md) | `BelowThresholdGainTest`: compare output with and without limiting 10 dB below the 3 dB GR point. | Passes for four offline limiting presets |
| `REQ-SIDECHAIN-6` in [Sidechain.md](spec/Sidechain.md) | `FeedbackOvershootCharacterizationTest` guards the recorded 32-phase values; [first-peak diagnostic](feedback-calibration.md#why-the-first-peak-escapes) and [circuit reference](feedback-calibration.md#circuit-reference) | Provisional 1 dB target not met (7.55–8.27 dB offline); characterized, not gating; host path not tested |
| `REQ-SIDECHAIN-7` in [Sidechain.md](spec/Sidechain.md) | `CompressionRatioRangeTest`: [offline `operating-points` probe](feedback-calibration.md#steady-state-behavior) measures the +20 to +25 dBm input slope | Range unverified; Curve 5 is non-monotonic in the measured interval |

## Timing

| Requirement | Verification procedure | Status |
|---|---|---|
| `REQ-TIMING-1` in [Timing.md](spec/Timing.md) | `AttackTimeConformanceTest`: phase-synchronous GR from 32 phases; synthetic exponential-envelope validation in `phu_feedback_measurement_tests` | Estimator validated; model estimates outside tolerance |
| `REQ-TIMING-2` in [Timing.md](spec/Timing.md) | `FixedReleaseConformanceTest`: [offline `dynamics` probe](feedback-calibration.md#dynamics) measures from 10 to 3.7 dB GR | Positions 1–4 pass at the offline factory setting |
| `REQ-TIMING-3` in [Timing.md](spec/Timing.md) | `AutoReleaseProfileTest` | Planned |

## Controls

| Requirement | Verification procedure | Status |
|---|---|---|
| `REQ-CONTROLS-1` in [Controls.md](spec/Controls.md) | `CurveSelectorOptionsTest` | Planned |
| `REQ-CONTROLS-2` in [Controls.md](spec/Controls.md) | `CurvePresetValuesTest` | Planned |
| `REQ-CONTROLS-3` in [Controls.md](spec/Controls.md) | `PresetToManualTransitionTest` | Planned |
| `REQ-CONTROLS-4` in [Controls.md](spec/Controls.md) | `DcThresholdUiAccessTest` | Planned |
| `REQ-CONTROLS-5` in [Controls.md](spec/Controls.md) | `BalanceUiAccessTest` | Planned |
| `REQ-CONTROLS-6` in [Controls.md](spec/Controls.md) | `PluginControlAvailabilityTest` | Planned |
| `REQ-CONTROLS-7` in [Controls.md](spec/Controls.md) | `ContinuousInputTrimTest` | Planned |
| `REQ-CONTROLS-8` in [Controls.md](spec/Controls.md) | `NeutralPluginControlsTest` | Planned |
| `REQ-CONTROLS-9` in [Controls.md](spec/Controls.md) | `CurvePositionCalibrationBoundTest` | Planned |

## Stereo

| Requirement | Verification procedure | Status |
|---|---|---|
| `REQ-STEREO-1` in [Stereo.md](spec/Stereo.md) | `StereoBusLayoutTest` | Planned |
| `REQ-STEREO-2` in [Stereo.md](spec/Stereo.md) | `IndependentStereoModeTest` | Planned |
| `REQ-STEREO-3` in [Stereo.md](spec/Stereo.md) | `LinkedAverageModeTest` | Planned |
| `REQ-STEREO-4` in [Stereo.md](spec/Stereo.md) | `LinkedMaxModeTest` | Planned |
| `REQ-STEREO-5` in [Stereo.md](spec/Stereo.md) | `LatVertRoundTripTest` | Planned |
| `REQ-STEREO-6` in [Stereo.md](spec/Stereo.md) | `LeftRightSeparationTest` | Planned |
| `REQ-STEREO-7` in [Stereo.md](spec/Stereo.md) | `LatVertSeparationTest` | Planned |

## Calibration

| Requirement | Verification procedure | Status |
|---|---|---|
| `REQ-CALIBRATION-1` in [Calibration.md](spec/Calibration.md) | `LevelReferenceConversionTest` | Planned |
| `REQ-CALIBRATION-2` in [Calibration.md](spec/Calibration.md) | `CalibrationToolUnitTest` | Offline feedback probe reports dBm; broader verification pending |
| `REQ-CALIBRATION-3` in [Calibration.md](spec/Calibration.md) | `ManualSpecificationGateTest` | Forward-path pre-fit check; transient and ratio gates open |
| `REQ-CALIBRATION-4` in [Calibration.md](spec/Calibration.md) | `CurveFamilyRmsErrorTest`: [feedback `verify`](feedback-calibration.md#reproduce-the-calibration) | Passes draft offline bound |
| `REQ-CALIBRATION-5` in [Calibration.md](spec/Calibration.md) | `CurveFamilyMaximumErrorTest`: [feedback `verify`](feedback-calibration.md#reproduce-the-calibration) | Passes draft offline bound |
| `REQ-CALIBRATION-6` in [Calibration.md](spec/Calibration.md) | `SharedCalibrationParametersTest` | One shared behavioral fit; physical parameters remain unverified |
| `REQ-CALIBRATION-7` in [Calibration.md](spec/Calibration.md) | `SharedCalibrationDataTest`: generator `check` verifies source/header match | Offline tool uses generated bundle; plugin integration pending |

## Performance

| Requirement | Verification procedure | Status |
|---|---|---|
| `REQ-PERFORMANCE-1` in [Performance.md](spec/Performance.md) | `StereoInstanceCpuBudgetTest` | Planned |
| `REQ-PERFORMANCE-2` in [Performance.md](spec/Performance.md) | `CpuBenchmarkWorkloadTest` | Planned |
| `REQ-PERFORMANCE-3` in [Performance.md](spec/Performance.md) | `OversamplingChoiceTest` | Planned |
| `REQ-PERFORMANCE-4` in [Performance.md](spec/Performance.md) | `SupportedSampleRateTest` | Planned |
| `REQ-PERFORMANCE-5` in [Performance.md](spec/Performance.md) | `HighRateOversamplingCapTest` | Planned |
| `REQ-PERFORMANCE-6` in [Performance.md](spec/Performance.md) | `HostLatencyReportingTest` | Planned |

## State

| Requirement | Verification procedure | Status |
|---|---|---|
| `REQ-STATE-1` in [State.md](spec/State.md) | `VersionedStateSerializationTest` | Planned |
| `REQ-STATE-2` in [State.md](spec/State.md) | `LegacyStateMigrationTest` | Planned |
| `REQ-STATE-3` in [State.md](spec/State.md) | `LegacyOversamplingMigrationTest` | Planned |
| `REQ-STATE-4` in [State.md](spec/State.md) | `MigratedStateRoundTripTest` | Planned |

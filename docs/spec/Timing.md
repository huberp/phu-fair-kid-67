---
aspect: TIMING
status: draft
---
# Timing

## S-TIMING-1: Attack and release definitions

### Purpose

This specification defines timing-position behavior and its verification method.

### Requirements

#### REQ-TIMING-1: Attack response

After a 1 kHz input step from 10 dB below to the measured AcThreshold point
(10 dB gain reduction), measured `AttackTime` MUST remain within ±10% of the
position's table value. Measure attack from the initial gain reduction (GR) to
63.2% of the settled GR increase. Verify with
[REQ-TIMING-1](../test-matrix.md#timing).

#### REQ-TIMING-2: Fixed release response

From 10 dB to 3.7 dB GR, measured `ReleaseTime` MUST remain within ±10% of the selected fixed value. Verify with [REQ-TIMING-2](../test-matrix.md#timing).

#### REQ-TIMING-3: Automatic release

Positions 5 and 6 MUST use programme-dependent release behavior. Verify with [REQ-TIMING-3](../test-matrix.md#timing).

### Timing positions

| Position | Attack | Release |
|---|---:|---|
| 1 | 0.2 ms | 0.3 s |
| 2 | 0.2 ms | 0.8 s |
| 3 | 0.4 ms | 2 s |
| 4 | 0.4 ms | 5 s |
| 5 | 0.4 ms | 2 s for individual peaks; 10 s for repeated peaks |
| 6 | 0.2 ms | 0.3 s for individual peaks; 10 s for repeated peaks; 25 s for sustained high level |

### Status

Draft. The ±10% tolerance is provisional. Position 5 and 6 release branch selection remains unconfirmed. See the [manual summary](../AnalysisReport.md#24-what-the-manual-fixes-as-ground-truth-v-unless-noted) and [stepwise plan](../AnalysisReport.md#7-stepwise-plan).

## S-TIMING-2: Timing test workload

For offline attack tests, use Curve 3 (factory) at 96 kHz internal rate,
representing 48 kHz at 2x. Find the steady-state AcThreshold input that
produces 10 dB GR. Precondition at a 1 kHz tone 10 dB below that input for
100 ms, then step up exactly 10 dB without changing tone phase. Repeat with 32
equally spaced phases over one tone period.

At each sample after the step, estimate the fundamental amplitude by
phase-synchronous projection across the 32 runs. Compute GR against the
phase-synchronous dry-path fundamental at the same sample. Attack time is the
linearly interpolated first crossing of 63.2% of the difference between
measured initial GR and settled 10 dB GR. Validate this estimator against a
known exponential GR envelope before using it on the compressor. Confirm the
phase-swept pre-step and final-10-ms GR measurements agree with independently
settled measurements within 0.25 dB; reject the attack result if either check
fails.

For the overshoot test, use the same stimulus and phases. For each phase,
compare the largest absolute output sample in the first 50 ms after the step
with the largest absolute sample in the final 10 ms. Report the greatest
phase-matched ratio. ReleaseTime starts at 10 dB GR and ends at 3.7 dB GR.
Automatic positions use individual-peak, repeated-peak, and sustained-level
sequences.

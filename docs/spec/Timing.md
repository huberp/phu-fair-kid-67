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

After a 1 kHz step 10 dB above threshold, measured `AttackTime` MUST remain within ±10% of the position's table value. Verify with [REQ-TIMING-1](../test-matrix.md#timing).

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

The timing tests use a 1 kHz signal. `AttackTime` is measured after a 10 dB step above the limiting point. `ReleaseTime` starts at 10 dB GR and ends at 3.7 dB GR. Automatic positions use individual-peak, repeated-peak, and sustained-level sequences.

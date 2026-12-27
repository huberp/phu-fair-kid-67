---
aspect: TIMING
---
# Fairchild 670 Design: Timing

This design realizes [Timing, `S-TIMING-1`](../spec/Timing.md#s-timing-1).

## D-FAIRKID-5: Timing state and fixed positions

Serves: `REQ-TIMING-1`, `REQ-TIMING-2`
Decision: `TimingNetwork` owns per-channel envelope state and selects the manual attack and release values for positions 1 through 4.
Risk: Deriving detector attack from unrelated cathode components gives incorrect timing.
Constraint: `TimingNetwork` MUST calculate coefficients from the active sample rate and preserve envelope state when a position changes.
RejectedAlternatives: Reset CV when a timing position changes (rejected: it creates a discontinuity); use one attack value for every position (rejected: positions 3 through 5 differ).
Status: draft

The timing values and measurement definitions are in [Timing, `S-TIMING-1`](../spec/Timing.md#s-timing-1). The coefficient implementation remains open within those constraints.

## D-FAIRKID-6: Parameterized automatic release profile

Serves: `REQ-TIMING-3`
Decision: `ReleaseProfile` selects the manual release branches from measured peak density and sustained level using explicit calibration parameters.
Risk: The manual gives branch times but no transition law between isolated peaks, repeated peaks, and sustained high level.
Constraint: `ReleaseProfile` MUST select only among the manual's listed release branches.
RejectedAlternatives: Use an uncalibrated dual-envelope maximum (rejected: it does not explicitly distinguish the three specified programme conditions); invent fixed transition thresholds (rejected: no source establishes those values).
Status: draft

The branch times are specified in [Timing, `S-TIMING-1`](../spec/Timing.md#s-timing-1). Numeric branch-selection criteria require calibration signals and remain unresolved.

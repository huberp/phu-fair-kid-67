---
aspect: SIDECHAIN
---
# Fairchild 670 Design: Sidechain

This design realizes [Sidechain, `S-SIDECHAIN-1`](../spec/Sidechain.md#s-sidechain-1).

## D-FAIRKID-3: Behavioral feedback sidechain

Serves: `REQ-SIDECHAIN-1`, `REQ-SIDECHAIN-2`, `REQ-SIDECHAIN-3`, `REQ-SIDECHAIN-4`, `REQ-SIDECHAIN-5`, `REQ-SIDECHAIN-7`
Decision: `SidechainModel` uses an output-derived `FeedbackTap`, a band-pass response, a calibrated gain and ceiling curve, full-wave detection, threshold mapping, and `TimingNetwork`.
Risk: The current input-derived sidechain and additive DC bias produce the wrong transfer curve and below-threshold attenuation.
Constraint: `SidechainModel` MUST set its `AcThreshold` and `DcThreshold` behavior from the 10 dB and 3 dB GR points.
RejectedAlternatives: Run the uncertain tube chain in real time (rejected: its component models and ratios are unverified and its CPU cost is high); keep additive DC bias (rejected: it attenuates below threshold).
Status: draft

An offline tube-level reference model supplies initial curve shape and gain values. The plugin uses calibrated behavioral parameters. The runtime design does not claim to emulate R117's physical mechanism.

## D-FAIRKID-4: One-sample feedback delay

Serves: `REQ-SIDECHAIN-6`
Decision: `FeedbackTap` closes the loop with one oversampled-sample delay.
Risk: An implicit solve adds cost and complexity before measured overshoot shows a need.
Constraint: `FeedbackTap` MUST delay the feedback signal by one sample at the active oversampled rate.
RejectedAlternatives: Begin with an implicit solve (rejected: the specified overshoot test provides a simpler decision gate).
Status: draft

The design uses the overshoot bound in [Sidechain, `REQ-SIDECHAIN-6`](../spec/Sidechain.md#req-sidechain-6). A failed test requires a new decision before implementation changes the loop solver.

## D-FAIRKID-16: R117 mechanism remains unresolved

Serves: `REQ-SIDECHAIN-4`
Decision: `DcThreshold` remains a behavioral control for the observable 3 dB GR point; the design makes no claim about R117's physical effect.
Risk: An unsupported component-level interpretation could make the hardware-fidelity claim false.
Constraint: The plugin MUST NOT claim R117 component-level equivalence until a circuit source or measurement establishes its effect.
RejectedAlternatives: Assign a physical role from the redraw (rejected: the available source does not establish it).
Status: draft

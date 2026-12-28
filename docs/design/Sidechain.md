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

The design uses the overshoot bound in [Sidechain, `REQ-SIDECHAIN-6`](../spec/Sidechain.md#req-sidechain-6-feedback-loop-overshoot). That bound is provisional; the measured worst-phase overshoot is a recorded characterization, not a pass. Changing the loop solver still requires a new decision. `D-FAIRKID-17` provides the circuit evidence for that decision.

## D-FAIRKID-16: R117 mechanism remains unresolved

Serves: `REQ-SIDECHAIN-4`
Decision: `DcThreshold` remains a behavioral control for the observable 3 dB GR point; the design makes no claim about R117's physical effect.
Risk: An unsupported component-level interpretation could make the hardware-fidelity claim false.
Constraint: The plugin MUST NOT claim R117 component-level equivalence until a circuit source or measurement establishes its effect.
RejectedAlternatives: Assign a physical role from the redraw (rejected: the available source does not establish it).
Status: draft

## D-FAIRKID-17: Offline circuit reference for detector transients

Serves: `REQ-SIDECHAIN-6`
Decision: `SidechainCircuitReference` is an offline ngspice model of the T104 secondary, R136, rectifier bridge, R137, C109 and a directly connected S102 timing capacitor. It closes the loop around a memoryless fixed-CV gain lookup of `AudioPath`. A behavioral control circuit reproduces `SidechainModel`; its overshoot must track the C++ result before circuit rows are interpreted.
Risk: CV amplifier gain and ceiling, T104 source resistance and the location of R117 are unconfirmed, so any single circuit result is a hypothesis.
Constraint: `SidechainCircuitReference` MUST fit the same static operating points as `SidechainModel`, MUST report sweeps over unconfirmed parameters, and MUST NOT ship or gate releases.
RejectedAlternatives: Model the full tube-level CV amplifier (rejected: no verified 6973 model and an unconfirmed T104 ratio); treat a commercial emulation as the reference (rejected: it is another model, not evidence).
Status: draft

The schematic redraw supplies the passive values. [Feedback calibration](../feedback-calibration.md#circuit-reference) records the sweep and its limits.

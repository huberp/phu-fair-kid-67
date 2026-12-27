---
aspect: AUDIOPATH
---
# Fairchild 670 Design: Audio Path

This design realizes [Audio Path, `S-AUDIOPATH-1`](../spec/AudioPath.md#s-audiopath-1).

## D-FAIRKID-1: Calibrated forward audio path

Serves: `REQ-AUDIOPATH-1`, `REQ-AUDIOPATH-2`, `REQ-AUDIOPATH-3`, `REQ-AUDIOPATH-4`, `REQ-AUDIOPATH-5`, `REQ-AUDIOPATH-8`
Decision: `AudioPath` processes input through the input level map, T101, the 6386 stage, T102, and the output level map.
Risk: Incorrect level mapping or extra stages create audible saturation and invalidate the manual's gain, response, and distortion checks.
Constraint: `AudioPath` MUST use calibrated level maps at its boundaries and omit the non-hardware 12AU7 preamp and interstage transformer.
RejectedAlternatives: Keep the current extra stages (rejected: they add saturation absent from the reference circuit); normalize each tube stage to unity (rejected: it hides circuit gain).
Status: draft

`FairchildForwardPath` implements this path for offline verification. It uses
linear T101 and T102 bandwidth models and fixed boundary scaling. The plugin
continues to use its existing core until feedback and calibration are ready.
The fitted transformer ratios are not verified hardware values. See the
[forward-path measurements](../forward-path-verification.md).

## D-FAIRKID-2: Shared-cathode push-pull stage and balance

Serves: `REQ-AUDIOPATH-6`, `REQ-AUDIOPATH-7`
Decision: `PushPullStage` models both 6386 sides with a shared cathode state and common-mode CV injection.
Risk: Independent arms miss shared cathode interaction and do not represent balance-controlled CV feedthrough.
Constraint: `PushPullStage` MUST expose a `Balance` adjustment that minimizes CV feedthrough at its default value.
RejectedAlternatives: Retain two uncoupled single-ended stages (rejected: the shared cathode and common-mode CV are missing); inject stochastic noise (rejected: noise is explicitly out of scope).
Status: draft

The reference path uses the `phu-audio-lib` Newton–Raphson solver, capacitor
companion, and tube law. This repository supplies the Fairchild-specific circuit
equations. Each arm scales the current of four parallel sections. Both arms
share one effective cathode network. Balance changes the relative arm currents;
it does not model the R105 taper.

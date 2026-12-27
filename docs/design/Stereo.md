---
aspect: STEREO
---
# Fairchild 670 Design: Stereo

This design realizes [Stereo, `S-STEREO-1`](../spec/Stereo.md#s-stereo-1).

## D-FAIRKID-9: Stereo linking and separation

Serves: `REQ-STEREO-1`, `REQ-STEREO-2`, `REQ-STEREO-3`, `REQ-STEREO-4`, `REQ-STEREO-6`, `REQ-STEREO-7`
Decision: `StereoRouter` supports stereo-only Independent, Linked-average, and `LinkedMax` modes around two channel processors.
Risk: Mixing audio channels instead of control signals changes stereo image and limiter behavior.
Constraint: `StereoRouter` MUST combine control signals for linked modes and keep the audio channels separate.
RejectedAlternatives: Average or maximize audio samples (rejected: the hardware links control signals); accept mono layouts (rejected: the agreed product scope is stereo-only).
Status: draft

`LinkedMax` is a plugin extension, not a manual reference mode. The LatVert matrix does not use this decision.

## D-FAIRKID-10: LatVert remains unresolved

Serves: `REQ-STEREO-5`
Decision: The design retains one `LatVert` selector while leaving its transform and signal-flow location unresolved.
Risk: An unsupported matrix interpretation could make the hardware-fidelity claim false and alter sidechain routing.
Constraint: The implementation MUST NOT claim or encode a hardware LatVert route until a later decision establishes its transform and location.
RejectedAlternatives: Assume the current plugin's M/S placement matches the hardware (rejected: the redraw does not establish that); remove the selector (rejected: it conflicts with the agreed feature scope).
Status: draft

The LatVert requirement and this design are not implementation-ready together. Resolve the matrix route and reconcile [Stereo, `REQ-STEREO-5`](../spec/Stereo.md#req-stereo-5) before implementation.

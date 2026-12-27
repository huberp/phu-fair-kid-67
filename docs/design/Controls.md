---
aspect: CONTROLS
---
# Fairchild 670 Design: Controls

This design realizes [Controls, `S-CONTROLS-1`](../spec/Controls.md#s-controls-1).

## D-FAIRKID-7: Curve selection and internal controls

Serves: `REQ-CONTROLS-1`, `REQ-CONTROLS-2`, `REQ-CONTROLS-3`, `REQ-CONTROLS-4`, `REQ-CONTROLS-5`, `REQ-CONTROLS-9`
Decision: `CurveSelector` selects Manual or one of five shared presets and switches to Manual when a user edits either threshold.
Risk: Independent preset tables in the editor and DSP can disagree or expose settings that cannot reproduce the reference curves.
Constraint: `CurveSelector` MUST read preset positions from the shared calibration source.
RejectedAlternatives: Store preset values in editor code (rejected: this creates a second source of truth); keep DC threshold inaccessible (rejected: it prevents manual setup).
Status: draft

The internal-trim section contains `DcThreshold` and `Balance`. The normalized preset values and allowed refinement range are in [Controls, `S-CONTROLS-1`](../spec/Controls.md#s-controls-1).

## D-FAIRKID-8: Plugin gain and mix controls

Serves: `REQ-CONTROLS-6`, `REQ-CONTROLS-7`, `REQ-CONTROLS-8`
Decision: The plugin wrapper owns continuous input trim, output trim, and latency-compensated dry/wet mix.
Risk: Plugin convenience controls can alter calibration when their neutral values are not transparent.
Constraint: The plugin wrapper MUST keep the wet path at unity when trims are zero and mix is fully wet.
RejectedAlternatives: Put digital trim inside the hardware model (rejected: it changes the manual's circuit level map); omit dry/wet (rejected: it removes an agreed plugin feature).
Status: draft

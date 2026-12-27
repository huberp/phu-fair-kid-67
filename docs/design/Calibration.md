---
aspect: CALIBRATION
---
# Fairchild 670 Design: Calibration

This design realizes [Calibration, `S-CALIBRATION-1`](../spec/Calibration.md#s-calibration-1).

## D-FAIRKID-11: Shared versioned calibration bundle

Serves: `REQ-CALIBRATION-7`
Decision: `CalibrationBundle` stores knob positions and fitted global parameters in versioned JSON and provides a generated C++ header to the plugin.
Risk: Calibration tools and the plugin can use different values when parameters are copied by hand.
Constraint: The generated header MUST be reproducible from the committed JSON and generator.
RejectedAlternatives: Hand-copy values into C++ (rejected: it duplicates the source); load user files at runtime (rejected: it adds deployment and file-failure paths).
Status: draft

The offline generator keeps its source and dependency revision in the generated header. The calibration tool reads the same JSON source.

## D-FAIRKID-12: Manual-first global calibration

Serves: `REQ-CALIBRATION-1`, `REQ-CALIBRATION-2`, `REQ-CALIBRATION-3`, `REQ-CALIBRATION-4`, `REQ-CALIBRATION-5`, `REQ-CALIBRATION-6`
Decision: `CalibrationTool` verifies manual specifications first, then fits one shared physical parameter set against all five curves.
Risk: Per-curve fitting can hide topology errors, and a 3 dB unit error invalidates every calibration result.
Constraint: `CalibrationTool` MUST report dBm and use one shared fitted parameter set for all curves.
RejectedAlternatives: Fit each curve independently (rejected: it conceals structural errors); prioritize curve error over typed manual specs (rejected: manual precedence is agreed).
Status: draft

The acceptance bounds and unit convention are in [Calibration, `S-CALIBRATION-1`](../spec/Calibration.md#s-calibration-1). The curve digitization uncertainty remains part of result interpretation.

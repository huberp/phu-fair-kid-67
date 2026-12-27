---
aspect: CALIBRATION
status: draft
---
# Calibration

## S-CALIBRATION-1: Level reference and reference curves

### Purpose

This specification defines calibration units and the role of the five manual curves.

### Requirements

#### REQ-CALIBRATION-1: Level conversion

A full-scale peak sine at 0 dBFS MUST represent +19.2 dBm. The sample range is ±1.0 for ±10 V peak. Verify with [REQ-CALIBRATION-1](../test-matrix.md#calibration).

#### REQ-CALIBRATION-2: Tool units

Calibration tools MUST report input and output levels in dBm. Verify with [REQ-CALIBRATION-2](../test-matrix.md#calibration).

#### REQ-CALIBRATION-3: Manual precedence

Calibration MUST satisfy the manual's typed specifications before optimizing curve error. Verify with [REQ-CALIBRATION-3](../test-matrix.md#calibration).

#### REQ-CALIBRATION-4: Curve error bound

Each reference curve MUST have RMS error at or below 1.0 dB. Verify with [REQ-CALIBRATION-4](../test-matrix.md#calibration).

#### REQ-CALIBRATION-5: Maximum curve error

Each reference curve MUST have maximum absolute error at or below 2.0 dB. Verify with [REQ-CALIBRATION-5](../test-matrix.md#calibration).

#### REQ-CALIBRATION-6: Shared parameters

The five curves MUST use one shared set of fitted physical parameters. Verify with [REQ-CALIBRATION-6](../test-matrix.md#calibration).

#### REQ-CALIBRATION-7: Shared calibration data

The plugin and calibration tools MUST use the same versioned parameter set. Verify with [REQ-CALIBRATION-7](../test-matrix.md#calibration).

### Status

Draft. The curve data is hand-digitized and has about ±0.5–1 dB source uncertainty. Knob positions are defined in [Controls](Controls.md), `S-CONTROLS-1`.

## S-CALIBRATION-2: Configuration source

The locked knob table and fitted global parameters are versioned calibration data.

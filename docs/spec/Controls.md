---
aspect: CONTROLS
status: draft
---
# Controls

## S-CONTROLS-1: User and calibration controls

### Purpose

This specification defines control selection, presets, and plugin-only controls.

### Requirements

#### REQ-CONTROLS-1: Curve selection

The curve selector MUST offer `Manual` and Settings 1 through 5. Verify with [REQ-CONTROLS-1](../test-matrix.md#controls).

#### REQ-CONTROLS-2: Preset thresholds

Selecting a numbered setting MUST apply its `AcThreshold` and `DcThreshold` positions to both channels. Verify with [REQ-CONTROLS-2](../test-matrix.md#controls).

#### REQ-CONTROLS-3: Manual mode transition

Editing either threshold while a numbered setting is selected MUST change the selector to Manual. Verify with [REQ-CONTROLS-3](../test-matrix.md#controls).

#### REQ-CONTROLS-4: DcThreshold access

The user interface MUST expose `DcThreshold` in a collapsible internal-trim section. Verify with [REQ-CONTROLS-4](../test-matrix.md#controls).

#### REQ-CONTROLS-5: Balance access

The user interface MUST expose `Balance` in the collapsible internal-trim section. Verify with [REQ-CONTROLS-5](../test-matrix.md#controls).

#### REQ-CONTROLS-6: Plugin gain and mix

The plugin MUST provide input trim, output trim, and dry/wet mix controls. Verify with [REQ-CONTROLS-6](../test-matrix.md#controls).

#### REQ-CONTROLS-7: Continuous input trim

The input trim MUST accept continuous values rather than 1 dB steps. Verify with [REQ-CONTROLS-7](../test-matrix.md#controls).

#### REQ-CONTROLS-8: Neutral plugin controls

At default settings, input trim, output trim, and dry/wet mix MUST preserve the calibrated wet signal at unity. Verify with [REQ-CONTROLS-8](../test-matrix.md#controls).

### Curve selector positions

| Setting | `AcThreshold` position | `DcThreshold` position |
|---|---:|---:|
| 1 | 0.00 | Unused |
| 2 | 0.15 | 1.00 |
| 3 | 1.00 | 0.50 |
| 4 | 1.00 | 0.85 |
| 5 | 1.00 | 0.15 |

Positions are normalized from 0.00 (fully counterclockwise) to 1.00 (fully clockwise). Calibration can refine each position within 0.10 normalized travel.

#### REQ-CONTROLS-9: Calibration position range

Calibration MUST keep each specified position within 0.10 normalized travel of its table value. Verify with [REQ-CONTROLS-9](../test-matrix.md#controls).

### Status

Draft. Curve knob values are the selected starting values. The physical mapping between normalized travel and the hardware controls remains an approximation.

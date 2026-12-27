---
aspect: STEREO
status: draft
---
# Stereo

## S-STEREO-1: Channel layout and linking

### Purpose

This specification defines supported channel layouts and stereo operating modes.

### Requirements

#### REQ-STEREO-1: Stereo-only layout

The plugin MUST accept stereo input and output layouts only. Verify with [REQ-STEREO-1](../test-matrix.md#stereo).

#### REQ-STEREO-2: Independent mode

`Independent` MUST derive each channel's GR from that channel's sidechain signal. Verify with [REQ-STEREO-2](../test-matrix.md#stereo).

#### REQ-STEREO-3: Linked average mode

`Linked` MUST apply the average of the two channel control signals to both channels. Verify with [REQ-STEREO-3](../test-matrix.md#stereo).

#### REQ-STEREO-4: LinkedMax extension

`LinkedMax` MUST apply the greater channel control signal to both channels. Verify with [REQ-STEREO-4](../test-matrix.md#stereo).

#### REQ-STEREO-5: LatVert mode

`LatVert` MUST provide one selectable left-right and up-down operating mode. Verify with [REQ-STEREO-5](../test-matrix.md#stereo).

#### REQ-STEREO-6: Left-right separation

Left-right channel separation MUST be at least 60 dB. Verify with [REQ-STEREO-6](../test-matrix.md#stereo).

#### REQ-STEREO-7: LatVert separation

`LatVert` separation MUST be at least 40 dB. Verify with [REQ-STEREO-7](../test-matrix.md#stereo).

### Status

Draft. `LinkedMax` is a modern extension outside the manual reference. LatVert matrix location and linked-control behavior remain unconfirmed. See the [stepwise plan](../AnalysisReport.md#7-stepwise-plan).

## S-STEREO-2: Unresolved matrix behavior

The `LatVert` audio and sidechain matrix location remains unresolved. Its effect on audio and detection remains unresolved.

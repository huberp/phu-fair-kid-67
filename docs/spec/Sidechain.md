---
aspect: SIDECHAIN
status: draft
---
# Sidechain

## S-SIDECHAIN-1: Detection and threshold behavior

### Purpose

This specification defines how the sidechain controls audio gain.

### Requirements

#### REQ-SIDECHAIN-1: Feedback detection

The sidechain MUST derive its programme signal from the audio output. Verify with [REQ-SIDECHAIN-1](../test-matrix.md#sidechain).

#### REQ-SIDECHAIN-2: Full-wave detection

The detector MUST respond to both polarities of its sidechain signal. Verify with [REQ-SIDECHAIN-2](../test-matrix.md#sidechain).

#### REQ-SIDECHAIN-3: AcThreshold point

`AcThreshold` MUST set the input level that produces 10 dB of GR. Verify with [REQ-SIDECHAIN-3](../test-matrix.md#sidechain).

#### REQ-SIDECHAIN-4: DcThreshold point

`DcThreshold` MUST set the input level that produces 3 dB of GR. Verify with [REQ-SIDECHAIN-4](../test-matrix.md#sidechain).

#### REQ-SIDECHAIN-5: No below-threshold attenuation

At input levels at least 10 dB below the measured `DcThreshold` point, steady-state GR MUST remain below 0.5 dB. Verify with [REQ-SIDECHAIN-5](../test-matrix.md#sidechain).

#### REQ-SIDECHAIN-6: Feedback-loop overshoot

At 48 kHz and 2× oversampling, peak overshoot after a phase-continuous +10 dB
1 kHz step from 10 dB below to the measured AcThreshold point SHOULD remain
within 1 dB of steady-state output. Sweep 32 equally spaced step phases, and
compare the first 50 ms peak with the phase-matched peak in the final 10 ms.
Implementations MUST report the measured worst-phase overshoot; changes to it
MUST be deliberate. Verify with [REQ-SIDECHAIN-6](../test-matrix.md#sidechain).

#### REQ-SIDECHAIN-7: Compression ratio range

The compressor MUST support ratios from 1:1 through 1:20 above its limiting point. Verify with [REQ-SIDECHAIN-7](../test-matrix.md#sidechain).

### Status

Draft. The points derive from the manual. Detector and CV measurements use definitions in [Calibration](Calibration.md), `S-CALIBRATION-1`.

The 10 dB margin for `REQ-SIDECHAIN-5` is a provisional test boundary, not a hardware measurement. It keeps this check clear of the knee around the 3 dB GR point.

The 1 dB bound in `REQ-SIDECHAIN-6` is provisional and is not a release gate.
No hardware measurement or verified circuit model supports it. A step that
lands on a tone crest reaches the output before any causal feedback detector
can respond, so the first crest carries nearly the whole GR change. Revisit
the bound, or its phase definition, when measurements or a verified circuit
model become available.

## S-SIDECHAIN-2: Unresolved hardware detail

The location of `DcThreshold`, sidechain bandwidth, and maximum CV scale remain unconfirmed. See the [stepwise plan](../AnalysisReport.md#7-stepwise-plan).

---
aspect: AUDIOPATH
status: draft
---
# Audio Path

## S-AUDIOPATH-1: Audio transfer and quality

### Purpose

This specification defines audio-path behavior and its measurable quality.

### Requirements

#### REQ-AUDIOPATH-1: Nominal gain

With limiting disabled and input gain adjusted for unity, output MUST remain within ±0.5 dB from −10 dBm through +18 dBm. Verify with [REQ-AUDIOPATH-1](../test-matrix.md#audio-path).

#### REQ-AUDIOPATH-2: Amplifier gain

With input attenuation removed and limiting disabled, the audio amplifier MUST provide 7 dB gain. Verify with [REQ-AUDIOPATH-2](../test-matrix.md#audio-path).

#### REQ-AUDIOPATH-3: Frequency response

In Curve 1, output MUST remain within ±1 dB from 40 Hz through 15 kHz at −20 dBm input. Verify with [REQ-AUDIOPATH-3](../test-matrix.md#audio-path).

#### REQ-AUDIOPATH-4: Low-distortion output

At +18 dBm output after 1 s without limiting, 1 kHz THD+N MUST remain below 1% in 20 Hz–20 kHz. Verify with [REQ-AUDIOPATH-4](../test-matrix.md#audio-path).

#### REQ-AUDIOPATH-5: Low-distortion limiting

At +12 dBm output with 10 dB GR after 1 s, 1 kHz THD+N MUST stay below 1% in 20 Hz–20 kHz. Verify with [REQ-AUDIOPATH-5](../test-matrix.md#audio-path).

#### REQ-AUDIOPATH-6: Balance null

At default settings, `Balance` MUST minimize CV feedthrough into the audio output. Verify with [REQ-AUDIOPATH-6](../test-matrix.md#audio-path).

#### REQ-AUDIOPATH-7: No generated noise

The audio path MUST NOT generate stochastic noise when its input is silent. Verify with [REQ-AUDIOPATH-7](../test-matrix.md#audio-path).

#### REQ-AUDIOPATH-8: Clipping level

Without limiting, the audio amplifier MUST clip at +27 dBm output. Verify with [REQ-AUDIOPATH-8](../test-matrix.md#audio-path).

### Status

Draft. The manual defines the acceptance behavior. The node voltage map and transformer ratios remain unverified. The unity-gain tolerance and clipping criterion remain open. See the [stepwise plan](../AnalysisReport.md#7-stepwise-plan).

## S-AUDIOPATH-2: Unresolved hardware detail

Transformer ratios and CV scale remain unconfirmed. The design records those values after confirmation. The manual remains authoritative for observable behavior.

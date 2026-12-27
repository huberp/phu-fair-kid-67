---
aspect: PERFORMANCE
status: draft
---
# Performance

## S-PERFORMANCE-1: Runtime and platform behavior

### Purpose

This specification defines processing cost, oversampling options, supported rates, and host latency reporting.

### Requirements

#### REQ-PERFORMANCE-1: CPU budget

For [REQ-PERFORMANCE-2](#req-performance-2), median audio-thread CPU use MUST stay at or below 5% of one core. Verify with [REQ-PERFORMANCE-1](../test-matrix.md#performance).

#### REQ-PERFORMANCE-2: CPU benchmark workload

The benchmark MUST run five 10 s stereo pink-noise captures at −10 dBFS RMS, Curve 3, 48 kHz, and 2×. Use Release on CI Linux. Verify with [REQ-PERFORMANCE-2](../test-matrix.md#performance).

#### REQ-PERFORMANCE-3: Oversampling choices

The user interface MUST offer 1×, 2×, and 4× oversampling with 2× as the default. Verify with [REQ-PERFORMANCE-3](../test-matrix.md#performance).

#### REQ-PERFORMANCE-4: Supported sample rates

The plugin MUST support sample rates from 44.1 kHz through 96 kHz. Verify with [REQ-PERFORMANCE-4](../test-matrix.md#performance).

#### REQ-PERFORMANCE-5: High-rate cap

At 176.4 kHz or 192 kHz, the plugin MUST limit processing to 1× oversampling. Verify with [REQ-PERFORMANCE-5](../test-matrix.md#performance).

#### REQ-PERFORMANCE-6: Host latency

The plugin MUST report its measured processing latency to the host. Verify with [REQ-PERFORMANCE-6](../test-matrix.md#performance).

### Status

Draft. The CPU budget uses a CI Linux runner. This requirement becomes active when the runner image is pinned.

## S-PERFORMANCE-2: Benchmark method

The benchmark records audio-thread CPU time for each capture. It reports the median as a percentage of one core.

---
aspect: PERFORMANCE
---
# Fairchild 670 Design: Performance

This design realizes [Performance, `S-PERFORMANCE-1`](../spec/Performance.md#s-performance-1).

## D-FAIRKID-13: Pre-prepared oversampling paths

Serves: `REQ-PERFORMANCE-3`, `REQ-PERFORMANCE-4`, `REQ-PERFORMANCE-5`, `REQ-PERFORMANCE-6`
Decision: `OversamplingBank` prepares 1×, 2×, and 4× paths before audio processing and switches the active path at a block boundary.
Risk: Rebuilding filters or resizing buffers on the audio thread causes glitches and violates real-time safety.
Constraint: `OversamplingBank` MUST prepare buffers for the maximum block and 4× path before processing, switch paths immediately at block boundaries without crossfade, and report a fixed latency equal to the slowest eligible prepared path.
RejectedAlternatives: Rebuild the oversampler in the audio callback (rejected: it allocates on the real-time thread); expose 8× (rejected: it exceeds the agreed runtime scope).
Status: draft

The compressor envelope state is shared across paths; each path retains its own filter state. A path change can therefore cause a brief transition artifact. `LatencyAligner` delays faster paths to the fixed maximum, including the dry path. At sample rates where only 1× is allowed, that path defines the reported latency.

## D-FAIRKID-14: Reproducible CPU benchmark

Serves: `REQ-PERFORMANCE-1`, `REQ-PERFORMANCE-2`
Decision: The performance test measures the median of five fixed-duration audio-thread captures on a pinned Linux runner.
Risk: A changing workload or runner makes the CPU budget incomparable between revisions.
Constraint: The benchmark MUST use the workload and environment specified in [Performance, `S-PERFORMANCE-2`](../spec/Performance.md#s-performance-2).
RejectedAlternatives: Use a developer-only timing run (rejected: it does not gate regressions); report the fastest run (rejected: it hides typical cost).
Status: draft

The current workflow uses a moving Linux runner label. Pin its image before treating the absolute CPU bound as a release gate.

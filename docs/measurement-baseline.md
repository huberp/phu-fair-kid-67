# DSP measurement baseline

Use this baseline to compare the current Fairchild core with later changes. It
measures the existing model, not conformance to the Fairchild manual.

```bash
cmake -S . -B build -DBUILD_PLUGIN=OFF -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target phu_measure_baseline
./build/tools/phu_measure_baseline transfer > build/transfer.csv
./build/tools/phu_measure_baseline timing > build/timing.csv
./build/tools/phu_measure_baseline cpu > build/cpu.csv
```

Use the same compiler, build flags, and CPU for before/after comparisons.
The dependency revision is pinned in the root `CMakeLists.txt`.

| Capture | Method |
|---|---|
| `transfer` | Stereo 1 kHz tone at seven input levels, with a fresh core for each point. Settle for 1 s and capture 100 ms. Measure left-channel output RMS and harmonic distortion through 20 kHz, excluding noise. A full-scale peak sine represents +19.2 dBm. Positive levels above +19.2 dBm intentionally drive the core beyond digital full scale. |
| `timing` | Fixed positions 1–4, with AC threshold and DC bias set to 0 V. Drive the core for 1 s with a +10 dBm, 1 kHz tone, then switch to silence. Measure applied CV crossings at 63% and 37% of its final cycle average. `NA` means the crossing was not observed. These are CV timings, not the eventual GR-based acceptance timings. |
| `cpu` | Five 10 s captures of seeded, independent stereo pink noise at -10 dBFS RMS per channel. Measure thread CPU time after a 1 s warm-up. Report each capture and the median as a percentage of one core. Requires a thread CPU clock, as provided by Linux. |

All captures run the core at 96 kHz, the internal rate for 48 kHz at 2×. The
CPU capture generates its stimulus at that internal rate. It excludes the
plugin wrapper and oversampling filters, so it is not the 5% host-level gate.

The five transfer settings map the draft knob positions onto the legacy core.
They are not calibrated curves. The AC threshold and additive DC bias pairs
are `(10, 0)`, `(8.5, 10)`, `(0, 5)`, `(0, 8.5)`, and `(0, 1.5)` V.
The transfer and CPU captures use timing position 1 and default linked-max
processing. The CPU capture uses the third legacy setting as a stand-in for
Curve 3, which the current core does not implement.

## Initial capture

Ubuntu 24.04.5, x86-64 AMD EPYC 9V74, GCC 13.3, Release. The median
core-only CPU time was 4.75 s per 10 s capture (**47.52% of one core**);
individual captures ranged from 46.23% to 48.94%.

| Legacy setting | Output at +10 dBm input (dBm) | THD (%) |
|---|---:|---:|
| 1 | +8.29 | 9.55 |
| 2 | -20.47 | 23.31 |
| 3 | -0.95 | 3.35 |
| 4 | -20.47 | 23.31 |
| 5 | +7.08 | 5.22 |

All four fixed positions measured 0.344 ms CV attack in this workload.
CV release measured 298, 796, 1989, and 4969 ms respectively. These
values describe the current core and are not acceptance targets.

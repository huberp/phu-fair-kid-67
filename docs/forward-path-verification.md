# Forward-path verification

This offline check isolates the T101 → 6386 push-pull → T102 path. It omits the
legacy 12AU7 and interstage transformer. The plugin and [step 1 baseline](measurement-baseline.md)
still use the legacy core.

```bash
cmake -S . -B build -DBUILD_PLUGIN=OFF -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target phu_forward_audio_path_tests
./build/tests/phu_forward_audio_path_tests '[forward-path]' --success
```

## Results

Tests run at 96 kHz, the internal rate for a 48 kHz session at 2×. They use
the same 10 V peak full-scale convention as the baseline.

| Check | Result |
|---|---|
| Unattenuated gain | 7.00 dB |
| Unity trim | Within ±0.5 dB at 2 dB steps from −10 through +18 dBm |
| Frequency response | Within ±1 dB at all tested points from 40 Hz through 15 kHz |
| No limiting, 1 kHz at +18 dBm output | 0.43% THD+N |
| Fixed CV, 1 kHz at +12 dBm output | 0.84% THD+N and 10.00 dB gain reduction at about 38 V |
| Balance | Center trim nulled the silent-input CV step; either direction increased feedthrough |
| Headroom | Reached +27 dBm fundamental output with 3.58% THD+N. Clipping onset is not verified. |

The distortion checks settle for 1 s and measure a coherent 100 ms capture.
THD+N includes 20 Hz–20 kHz spectral energy other than the 1 kHz fundamental.
The limiting check first sets the input for +22 dBm output at zero CV.
It holds that input constant and raises CV until the output reaches +12 dBm.
This proves the isolated stage under gain reduction, not closed-loop limiting.

## Model limits

The two plate nodes share one effective cathode resistor and capacitor. The
coupled solve reflects a 600 Ω load through T102 and applies CV to both grids.
The model uses four sections per arm. The cathode network and balance trim are
equivalents, not a component-for-component reconstruction.

The T101 half-winding gain, T102 turns ratio, winding resistance, bandwidth,
and 6386 parameters are provisional. The manual's level and distortion
targets guided the fit; the fit does not establish hardware component values.
The model does not force an output clamp at +27 dBm. Confirm the clipping
criterion and transformer overload behavior before certifying that target.

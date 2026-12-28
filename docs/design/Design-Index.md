# Fairchild 670 Design Index

The specifications own required behavior. These design documents assign architectural responsibilities and record implementation decisions.

## Decision index

| Decision | Summary | Owner | Requirements |
|---|---|---|---|
| `D-FAIRKID-1` | Calibrated forward audio path | [AudioPath.md](AudioPath.md) | `REQ-AUDIOPATH-1`–`REQ-AUDIOPATH-5`, `REQ-AUDIOPATH-8` |
| `D-FAIRKID-2` | Shared-cathode push-pull stage and balance | [AudioPath.md](AudioPath.md) | `REQ-AUDIOPATH-6`, `REQ-AUDIOPATH-7` |
| `D-FAIRKID-3` | Behavioral feedback sidechain | [Sidechain.md](Sidechain.md) | `REQ-SIDECHAIN-1`–`REQ-SIDECHAIN-5`, `REQ-SIDECHAIN-7` |
| `D-FAIRKID-4` | One-sample feedback delay | [Sidechain.md](Sidechain.md) | `REQ-SIDECHAIN-6` |
| `D-FAIRKID-5` | Timing state and fixed positions | [Timing.md](Timing.md) | `REQ-TIMING-1`, `REQ-TIMING-2` |
| `D-FAIRKID-6` | Parameterized automatic release profile | [Timing.md](Timing.md) | `REQ-TIMING-3` |
| `D-FAIRKID-7` | Curve selection and internal controls | [Controls.md](Controls.md) | `REQ-CONTROLS-1`–`REQ-CONTROLS-5`, `REQ-CONTROLS-9` |
| `D-FAIRKID-8` | Plugin gain and mix controls | [Controls.md](Controls.md) | `REQ-CONTROLS-6`–`REQ-CONTROLS-8` |
| `D-FAIRKID-9` | Stereo linking and separation | [Stereo.md](Stereo.md) | `REQ-STEREO-1`–`REQ-STEREO-4`, `REQ-STEREO-6`, `REQ-STEREO-7` |
| `D-FAIRKID-10` | LatVert remains unresolved | [Stereo.md](Stereo.md) | `REQ-STEREO-5` |
| `D-FAIRKID-11` | Shared versioned calibration bundle | [Calibration.md](Calibration.md) | `REQ-CALIBRATION-7` |
| `D-FAIRKID-12` | Manual-first global calibration | [Calibration.md](Calibration.md) | `REQ-CALIBRATION-1`–`REQ-CALIBRATION-6` |
| `D-FAIRKID-13` | Pre-prepared oversampling paths | [Performance.md](Performance.md) | `REQ-PERFORMANCE-3`–`REQ-PERFORMANCE-6` |
| `D-FAIRKID-14` | Reproducible CPU benchmark | [Performance.md](Performance.md) | `REQ-PERFORMANCE-1`, `REQ-PERFORMANCE-2` |
| `D-FAIRKID-15` | Versioned state migration | [State.md](State.md) | `REQ-STATE-1`–`REQ-STATE-4` |
| `D-FAIRKID-16` | Behavioral DC threshold; R117 mechanism unresolved | [Sidechain.md](Sidechain.md) | `REQ-SIDECHAIN-4` |
| `D-FAIRKID-17` | Offline circuit reference for detector transients | [Sidechain.md](Sidechain.md) | `REQ-SIDECHAIN-6` |

## Files

| File | Title | Spec section |
|---|---|---|
| [AudioPath.md](AudioPath.md) | Audio Path | `S-AUDIOPATH-1` |
| [Sidechain.md](Sidechain.md) | Sidechain | `S-SIDECHAIN-1` |
| [Timing.md](Timing.md) | Timing | `S-TIMING-1` |
| [Controls.md](Controls.md) | Controls | `S-CONTROLS-1` |
| [Stereo.md](Stereo.md) | Stereo | `S-STEREO-1` |
| [Calibration.md](Calibration.md) | Calibration | `S-CALIBRATION-1` |
| [Performance.md](Performance.md) | Performance | `S-PERFORMANCE-1` |
| [State.md](State.md) | State | `S-STATE-1` |

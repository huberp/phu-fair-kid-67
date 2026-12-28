# Glossary

| Term | Gloss | Defined in |
|---|---|---|
| AcThreshold | Control that sets the 10 dB gain-reduction point. | `S-SIDECHAIN-1` in [Sidechain.md](Sidechain.md) |
| AttackTime | Time for GR to reach 63% of its final value after a level step. | `S-TIMING-1` in [Timing.md](Timing.md) |
| AudioPath | Forward audio-processing path from input level mapping through the transformers and 6386 stage. | `D-FAIRKID-1` in [AudioPath.md](../design/AudioPath.md) |
| Balance | Adjustment that minimizes CV feedthrough into the audio output. | `S-AUDIOPATH-1` in [AudioPath.md](AudioPath.md) |
| CalibrationBundle | Versioned JSON source and generated C++ calibration values shared by the tool and plugin. | `D-FAIRKID-11` in [Calibration.md](../design/Calibration.md) |
| CalibrationCurve | A named input/output transfer reference from the manual. | `S-CALIBRATION-1` in [Calibration.md](Calibration.md) |
| CalibrationTool | Offline tool that verifies manual specifications and fits shared physical parameters. | `D-FAIRKID-12` in [Calibration.md](../design/Calibration.md) |
| CI | Continuous integration environment used to verify changes. | `S-PERFORMANCE-1` in [Performance.md](Performance.md) |
| CPU | Central processing unit used to execute the audio workload. | `S-PERFORMANCE-1` in [Performance.md](Performance.md) |
| CurveSelector | Selector for Manual and the five shared curve presets. | `D-FAIRKID-7` in [Controls.md](../design/Controls.md) |
| CV | Control voltage that sets audio-path gain. | `S-SIDECHAIN-1` in [Sidechain.md](Sidechain.md) |
| dBFS | Digital level relative to full scale. | `S-CALIBRATION-1` in [Calibration.md](Calibration.md) |
| dBm | Power level relative to 1 mW. Voltage conversion uses a 600 Ω reference. | `S-CALIBRATION-1` in [Calibration.md](Calibration.md) |
| DcThreshold | Internal control that sets the 3 dB gain-reduction point. | `S-SIDECHAIN-1` in [Sidechain.md](Sidechain.md) |
| FeedbackTap | Output-derived signal point that closes the compressor feedback loop. | `D-FAIRKID-3` in [Sidechain.md](../design/Sidechain.md) |
| GR | Output level decrease relative to the uncompressed output level. | `S-AUDIOPATH-1` in [AudioPath.md](AudioPath.md) |
| Independent | Stereo mode that controls each channel from its own detector signal. | `S-STEREO-1` in [Stereo.md](Stereo.md) |
| LatencyAligner | Delay that aligns faster oversampling paths and the dry path to the fixed reported latency. | `D-FAIRKID-13` in [Performance.md](../design/Performance.md) |
| LatVert | Left-right and up-down stereo operating mode of the 670. | `S-STEREO-1` in [Stereo.md](Stereo.md) |
| Linked | Stereo mode that applies the average detector signal to both channels. | `S-STEREO-1` in [Stereo.md](Stereo.md) |
| LinkedMax | Plugin mode shown as Linked Max. | `S-STEREO-1` in [Stereo.md](Stereo.md) |
| M/S | Mid-side stereo representation. | `S-STEREO-1` in [Stereo.md](Stereo.md) |
| OversamplingBank | Prepared 1×, 2×, and 4× signal paths with block-boundary selection. | `D-FAIRKID-13` in [Performance.md](../design/Performance.md) |
| PushPullStage | Coupled 6386 audio stage with shared cathode state and balance control. | `D-FAIRKID-2` in [AudioPath.md](../design/AudioPath.md) |
| ReleaseProfile | Selection logic for the manual's automatic-release branches. | `D-FAIRKID-6` in [Timing.md](../design/Timing.md) |
| ReleaseTime | Time for GR to fall from 10 dB to 3.7 dB. | `S-TIMING-1` in [Timing.md](Timing.md) |
| RMS | Root mean square level measurement. | `S-CALIBRATION-1` in [Calibration.md](Calibration.md) |
| SidechainCircuitReference | Offline ngspice model of the rectifier and timing network, used to judge detector transients. | `D-FAIRKID-17` in [Sidechain.md](../design/Sidechain.md) |
| SidechainModel | Behavioral feedback detector and gain-control model. | `D-FAIRKID-3` in [Sidechain.md](../design/Sidechain.md) |
| StateMigrator | Converter from versioned or legacy saved parameters to the current state schema. | `D-FAIRKID-15` in [State.md](../design/State.md) |
| StereoRouter | Router for independent and linked stereo detector control. | `D-FAIRKID-9` in [Stereo.md](../design/Stereo.md) |
| THD+N | Total harmonic distortion plus noise. | `S-AUDIOPATH-1` in [AudioPath.md](AudioPath.md) |
| TimingNetwork | Per-channel envelope state and manual timing-position coefficient selection. | `D-FAIRKID-5` in [Timing.md](../design/Timing.md) |

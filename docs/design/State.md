---
aspect: STATE
---
# Fairchild 670 Design: State

This design realizes [State, `S-STATE-1`](../spec/State.md#s-state-1).

## D-FAIRKID-15: Versioned state migration

Serves: `REQ-STATE-1`, `REQ-STATE-2`, `REQ-STATE-3`, `REQ-STATE-4`
Decision: `StateMigrator` reads the saved schema version and translates legacy parameter values into the current parameter model before DSP configuration.
Risk: Changed threshold meanings and removed mode choices can silently load as unrelated current values.
Constraint: `StateMigrator` MUST preserve the source state and produce a current-version state before parameter application.
RejectedAlternatives: Replace old state without migration (rejected: it discards saved settings); retain two DSP engines (rejected: it doubles implementation and test scope).
Status: draft

The absent schema version identifies legacy state; the first versioned schema is version 1. The migrator maps legacy 8× oversampling to 4×, Linked Average to Linked, and the secondary M/S selector to the retained LatVert selector.

For each channel, preserve the normalized 0–1 travel fraction of the legacy 0–10 `thresholdLeft` or `thresholdRight` value when setting `AcThreshold`. Apply the same conversion from legacy `dcBiasLeft` or `dcBiasRight` values to `DcThreshold`. This preserves relative control travel, not the old sound: DC changes from additive CV to a threshold control.

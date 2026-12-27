---
aspect: STATE
status: draft
---
# State

## S-STATE-1: Session persistence and migration

### Purpose

This specification defines saved-state compatibility when parameter meanings change.

### Requirements

#### REQ-STATE-1: Versioned state

The plugin MUST store a version identifier with each saved state. Verify with [REQ-STATE-1](../test-matrix.md#state).

#### REQ-STATE-2: Legacy state migration

The plugin MUST migrate existing saved states to the closest equivalent supported settings. Verify with [REQ-STATE-2](../test-matrix.md#state).

#### REQ-STATE-3: Removed oversampling value

When a saved state selects 8× oversampling, the plugin MUST load it as 4× oversampling. Verify with [REQ-STATE-3](../test-matrix.md#state).

#### REQ-STATE-4: Migrated-state stability

After migration and save, the plugin MUST reload the migrated state without changing its parameter values. Verify with [REQ-STATE-4](../test-matrix.md#state).

### Migration mappings

The migration maps legacy Linked Average to `Linked` mode. It maps the legacy second Mid/Side selector to `LatVert`. For each channel, it preserves the normalized 0–1 travel fraction of the legacy 0–10 `thresholdLeft` or `thresholdRight` value when setting `AcThreshold`. It applies the same conversion from legacy `dcBiasLeft` or `dcBiasRight` values to `DcThreshold`. This preserves relative control travel, not the old sound, because DC changes from additive CV to a threshold control.

### Status

Draft. The migration mapping depends on the parameter identifiers and versions in released builds.

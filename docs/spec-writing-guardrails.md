# Spec Writing Guardrails

**Status:** active. Applies to **new and edited** spec text in `docs/spec/`. Existing text is not rewritten retroactively; adopt the rules when a section is touched.

## Scope and adoption in phuse

The spec ([docs/spec/](spec/Spec-Index.md)) stays the source of truth. These guardrails govern *writing style* only.

| Rule group | Adoption |
| --- | --- |
| SWG1 | **Not required.** The spec keeps the existing section layout (`## S-<SLUG>-<NN>: Title`, `### REQ-<SLUG>-<NN>: Title`). |
| SWG9, SWG10, SWG16 | **Adopted**: [docs/spec/Glossary.md](spec/Glossary.md) is the glossary and [docs/spec/Spec-Index.md](spec/Spec-Index.md) is the section index. |
| SWG8 | **Adopted**: link the verifying test in [docs/test-matrix.md](test-matrix.md). |

Everything below is the rule text. The shared rules WG1–WG30 live in [writing-guardrails.md](writing-guardrails.md) and apply to every spec. Where a rule conflicts with the table above, the table wins.

## Purpose

A guardrail is a rule that constrains how a spec states facts. A spec defines one concern. The goal is a spec set that supports indexing, cross-referencing, dependency extraction, and token efficiency.

## Vocabulary

Every spec uses only these relation verbs.

- `is` : defines an entity.
- `is responsible for` : states the duty of an entity.
- `consists of` : states composition. The right side names entities only.
- `depends on` : states a dependency on a named entity.
- `calls` : states that an entity invokes another entity.
- `notifies` : states that an entity sends events to another entity.
- `relates to` : states any other relation.

A spec describes functionality. A spec MUST NOT describe implementation details. A design is derived from a spec; implementation concerns belong in the design ([docs/design/](design/Design-Index.md)).

This document uses the RFC 2119 keywords as defined in [writing-guardrails.md](writing-guardrails.md).

## Structure

SWG1: A spec covers one concern. (The section template `purpose`, `definitions`, `requirements`, `interfaces`, `dependencies`, `status` is optional here.)

SWG2: A spec MUST state a `status` when it is not `active`. A status is one of `draft`, `active`, `superseded`. A `superseded` spec names its successor.

SWG3: A definition reads: "A `<name>` is `<a>`. It is responsible for `<duty>`. It consists of `<a>`, `<b>`, `<c>`. It relates to `<m>`."

SWG4: A definition in `consists of` names entities only. The details of a component belong in the definition of the component.

SWG5: A dependency reads: "`<name>` depends on `<name>` because `<one fact>`."

## Requirements

SWG6: A requirement uses one RFC 2119 keyword. A requirement states who MUST do what.

SWG7: A requirement MUST NOT be compound. A sentence with two RFC 2119 keywords states two requirements and MUST be split.

SWG8: A requirement SHOULD be verifiable by a test, a lint rule, or a named reviewer check. Link the verifying test in `docs/test-matrix.md`.

SWG15: A non-functional requirement MUST state the workload, the bound as a number with a unit, and the measurement (statistic, number of runs, and environment). A test or benchmark verifies the bound; the design records how.

## Process

SWG9: A spec change that adds or renames a named thing MUST update the glossary in the same change.

SWG10: `spec/Spec-Index.md` MUST list every spec file.

SWG11: A review of a spec checks completeness, testability, and conformity with WG1 to WG30 and SWG1 to SWG8.

SWG12: A violated rule MUST be fixed or recorded as an accepted exception in the spec's status.

SWG13: This document SHOULD be revised after every ten new specs. The revision removes rules that add no value.

SWG14: A requirement or value stated in the spec MUST NOT be restated in another document. Other documents reference its anchor.

SWG16: The glossary `docs/spec/Glossary.md` lists each domain term once, in alphabetical order, as `Term | Gloss | Defined in`. The `Defined in` cell names the defining anchor, and the gloss restates no requirement.

## Appendix A: Lintable Rules

| Rule | Check | Severity |
| --- | --- | --- |
| SWG7 | More than one RFC 2119 keyword per sentence | warning |
| SWG16 | Unique terms in alphabetical order, each citing a defined anchor | error |

Human review only: SWG3, SWG5, SWG6, SWG8, SWG9, SWG11–SWG15.
The shared lintable rules are in [writing-guardrails.md](writing-guardrails.md).

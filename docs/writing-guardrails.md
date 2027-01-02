# Writing Guardrails

**Status:** active. Applies to **new and edited** text in `docs/spec/` and `docs/design/`. Existing text is not rewritten retroactively; adopt the rules when a section is touched.

The shared rules for identity, language, and references. [spec-writing-guardrails.md](spec-writing-guardrails.md) adds the rules for specs and [design-writing-guardrail.md](design-writing-guardrail.md) adds the rules for designs. Rule identifiers are `WG<NN>` here, `SWG<NN>` in the spec guardrails, and `DWG<NN>` in the design guardrail. Each file numbers its rules from 1 without gap; an identifier is never renumbered or reused, and a new rule takes the next unused number. Identifiers are cited from the three documents, from `scripts/check_anchors.py`, and from `AGENTS.md`. Where a rule here conflicts with the adoption notes below, the notes win.

This document uses RFC 2119 keywords. MUST, MUST NOT, SHOULD, and MAY are normative. A document uses these keywords for requirements and constraints only.

## Adoption in phuse

| Rule group | Adoption |
| --- | --- |
| WG2–WG6, WG8, WG11–WG30 | **Adopted** for new and edited text. |
| WG1 | **Adopted with a change**: only self-invented abbreviations and acronyms are banned (see WG1). |
| WG7 | **Adopted** as a guideline (about 200 lines per file; split longer concerns). |
| WG9, WG10 | **Relaxed**: prefer one fact per sentence and 25 words or fewer in new text; no retroactive rewrite. |
| WG25 anchor format | Adapted: all anchors share the `<KIND>-<NAME>-<NN>` grammar — `S-<SLUG>-<NN>` for sections (slug = frontmatter), `REQ-<SLUG>-<NN>` for requirements, and a project-specific decision anchor. An anchor is the heading prefix (`## S-<SLUG>-<NN>: Title`); renaming the title does not touch the anchor. Never renumber or reuse an anchor. Enforced by `scripts/check_anchors.py` (CI). |

## Identity

WG1: A named thing MUST have a speaking name. A speaking name uses CamelCase. A name MUST NOT use a self-invented abbreviation or acronym. Widely known industry terms and acronyms MAY be used as they are, for example `MIDI`, `VST3`, `BPM`, `PPQ`, `DAW`, `UI`, `CPU`. Anchor tokens (`S-<SLUG>-<NN>`, `REQ-<SLUG>-<NN>`, `D-PHUSE-<NN>`) are allowed. For phuse, widely known acronyms include for example `ONNX`, `SQLite`, `FTS5`, `CLI`, `JSON`.

WG2: A named thing MUST be defined exactly once. The definition is the single source of truth.

WG3: A document MUST NOT use a synonym for a named thing. A document MUST NOT use a pronoun that refers to a named thing across a sentence boundary.

WG4: A named thing MUST be defined before or at first use. A use of an undefined name is a document error.

WG5: A glossary SHOULD list every named thing with a link to its definition.

WG6: A name MUST be singular. A name MUST NOT collide with another name.

## Structure (shared rules)

WG7: A document SHOULD stay within 200 lines. A longer concern SHOULD be split into modules.

WG8: A document MUST state each fact exactly once. A document references a fact by name. A document MUST NOT restate a fact from another spec.

## Language

WG9: A sentence states one fact. A sentence MUST NOT join two independent facts with "and". A sentence MAY use "and" inside a list.

WG10: A document uses simple English. A sentence SHOULD stay within 25 words.

WG11: A document uses present tense and active voice.

WG12: A requirement MUST be testable. A statement without an observable outcome is not a requirement.

WG13: A document MUST NOT contain anecdotal evidence. A document MAY state rationale, marked with "Rationale:".

WG14: A document MUST NOT use hedging words. Banned words: "might", "maybe", "probably", "somehow", "etc.", "thing", "stuff".

WG15: A document defines a term before it uses the term.

WG16: A document marks a literal, an identifier, an anchor, and a format with code style (backticks).

WG17: A document states a quantity as a number with a unit. A date uses ISO 8601.

WG18: A prohibition uses MUST NOT. A document MUST NOT use double negation or a soft prohibition. Banned forms: "should avoid", "it is not allowed", "cannot be".

WG19: A document MUST NOT use Latin abbreviations. Banned forms: "e.g.", "i.e.", "etc.", "vs.". Use "for example", "that is", "and so on", "in contrast to". (Industry acronyms are governed by WG1, not by this rule.)

WG20: An example is non-normative. An example MUST be marked with "Example:". An example MUST NOT use an RFC 2119 keyword.

WG21: A document quantifies. Banned vague words: "some", "several", "few", "many", "fast", "slow", "large", "small", "user-friendly", "efficient".

WG22: A document uses the lowercase words "may" and "should" only outside requirements. The RFC 2119 keywords are uppercase.

## References

WG23: An anchor is a stable identifier created with the element. An anchor MUST NOT be renamed or reused. A rename of a named thing changes the speaking name, not the anchor.

WG24: Sections, requirements, definitions and open questions carry anchors. A reference to an unanchored sentence is a document error; promote the fact to a requirement or a definition.

WG25: All anchors share the grammar `<KIND>-<NAME>-<NN>` with `<KIND>` one of `S`, `REQ`, `D` and `<NAME>` matching `[A-Z][A-Z0-9]+`. A section or requirement anchor uses the owning spec file's frontmatter slug (WG29) as `<NAME>`. A decision anchor uses the project identifier as `<NAME>`. `<NN>` is an unpadded decimal serial assigned once in document order; it is never a function of position and is never renumbered.

WG26: A reference states an anchor and a document name, for example "see `REQ-<SLUG>-<NN>` in `<file>.md`". A reference MUST NOT use a paragraph, line, or page number.

WG27: A reference MUST resolve to an existing anchor. A dangling reference is a document error. Every anchor token in a scanned document is a reference; there is no foreign-identifier exemption.

WG28: A superseded document MUST forward its anchors to the successor.

WG29: A spec file or a design file declares its slug as frontmatter (`slug: <SLUG>`) before any content. An `S` or `REQ` definition in a document file MUST use this slug. A design file uses the slug of the spec file with the same aspect; its `D` definitions are not slug-bound (a decision anchor uses the project identifier). A file without a frontmatter slug MUST NOT define `S`, `REQ`, or `D` anchors.

WG30: `S` and `REQ` definitions exist only in `docs/spec/*.md`. Other documents reference them and never define them. Architecture documents carry no formal `S` anchors; a reference to architecture states file and heading.

## Appendix A: Lintable Rules

| Rule | Check | Severity |
| --- | --- | --- |
| WG4, WG6 | Name resolution against glossary | error |
| WG9 | "and" outside a list | warning |
| WG10 | Word count per sentence | warning |
| WG14 | Banned word list | error |
| WG16 | Backticks around identifiers and formats | warning |
| WG17 | Number-with-unit regex, ISO 8601 date regex | error |
| WG19 | Latin abbreviation list | error |
| WG20 | Example marker present when "Example" appears | warning |
| WG21 | Vague word list | warning |
| WG22 | Lowercase "may"/"should" in requirements | warning |
| WG25 | Anchor format regex | error |
| WG27 | Reference resolution against anchor registry | error |
| WG29 | Frontmatter slug presence and definition-slug match | error |
| WG30 | Definition file restriction for `S` and `REQ` | error |

Human review only: WG1, WG2, WG5, WG8, WG12, WG13, WG18, WG23, WG24, and WG28.

The anchor check `scripts/check_anchors.py` runs in CI and enforces WG25 (anchor format), WG6/WG23 (uniqueness), WG27 (reference resolution, also for anchors cited in `src/`, `tests/`, and `scripts/`, D-PHUSE-41), WG29 (frontmatter slug binding), and WG30 (definition file restriction) for the `S-<SLUG>-<NN>`, `REQ-<SLUG>-<NN>`, and `D-PHUSE-<NN>` anchors. The remaining lintable rules have no linter yet.

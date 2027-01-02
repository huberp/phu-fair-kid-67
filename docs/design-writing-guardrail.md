# Design Writing Guardrail

## Scope and adoption in phuse

This guardrail applies to the design documents `docs/design/*.md`.
Its rules apply to new and edited design text. Existing text does not require a retroactive rewrite.
The specification owns behavior. The design document owns architecture.
The shared rules for identity, language, structure, and references are in [writing-guardrails.md](writing-guardrails.md) (WG1–WG30); this document adds the design-specific rules and does not restate them.

## Purpose

Design guides human and AI implementers from specification to implementation.
It states the constraints needed to manage risk without prescribing incidental code.
It makes specification concepts discoverable in the design document.

## Vocabulary

**Implementation latitude** is a choice left to the implementer within stated specification and design constraints.

**Unresolved question** is a decision needed to establish required behavior or design constraints that the governing documents do not resolve.

## Detail

DWG1: A design states component responsibilities, boundaries, relationships, and required data or control flow.

DWG2: A design states detail needed to remove a named risk to correctness, spec conformance, thread safety, state compatibility, or rework.

DWG3: A design states the invariant or constraint that addresses each named risk.

DWG4: A design leaves implementation mechanics open when they do not affect a requirement or design constraint.

DWG5: A design states implementation latitude and its constraints.

DWG6: A design uses a code-level blueprint only when its detail removes a named risk.

## Traceability

DWG7: A design uses the specification's name for each concept that affects the architecture.

DWG8: Each named spec concept maps to a design section or module by name or explicit reference.

DWG9: A design names each component that realizes a concept when the implementation uses multiple components.

DWG10: A reference to a spec states its name and `S-<SLUG>-<NN>` or `REQ-<SLUG>-<NN>` anchor.

DWG11: A design does not restate specification-owned requirements or code-owned declarations.

DWG12: Each cited anchor resolves to an existing section or requirement.

DWG13: A design file declares the frontmatter slug of the spec file for the same aspect, and the `Serves:` field of a decision names each requirement the decision realizes.

DWG14: A requirement that the architecture realizes MUST be named in the `Serves:` field or the Design-Index row of at least one decision.

## Clarification

DWG15: An implementation choice conforms to the specification and design constraints.

DWG16: An author stops and asks the user for clarification before proceeding when an unresolved question affects the design.

DWG17: An implementer stops and asks the user for clarification before proceeding when an unresolved question affects the implementation.

DWG18: No author or implementer resolves an unresolved question through an unstated assumption, default, or behavior.

DWG19: The specification takes precedence when a design conflicts with specified behavior.

DWG20: The design is reconciled with the specification before implementation proceeds.

DWG21: A resolution is recorded in its owning document; other documents reference it.

DWG22: An implementer presents each unresolved implementation choice to the user as named options before implementing.

## Code Examples

DWG23: Each code example has one label immediately before it: `Illustrative sketch`, `Design blueprint`, or `Source excerpt`.

DWG24: An illustrative sketch describes an idea and does not define a required API.

DWG25: A design blueprint states its required constraint, named risk, and relevant spec or design anchor.

DWG26: A source excerpt links to existing code and does not duplicate declarations or constants.

DWG27: Exact code declarations remain owned by source files.

## Maintenance and Review

DWG28: A change to a design-owned responsibility, boundary, interface intent, algorithm, or data flow updates the design in the same change.

DWG29: A refactor that preserves the design does not add implementation details to the design document.

DWG30: A design document appears in `docs/design/Design-Index.md`; the index row names the file's aspect.

DWG31: A design review checks traceability, conflicts, unresolved questions, risk-based detail, and code-block labels.

DWG32: A design review verifies that every implemented choice outside the design resolves to a `D-PHUSE-NN` decision. An undocumented choice is drift.

## References

DWG33: A `DWG<NN>` identifier anchors one rule; a new rule takes the next unused number. An identifier is never renumbered or reused.

## Dependencies

DWG34: A dependency selection conforms to the specification and the design constraints of the feature that requires it.

DWG35: A dependency version whose behavior contradicts the specification of record or a design decision is drift; the contradiction may come from version, configuration, or API shape.

DWG36: The change that introduces or bumps a pinned dependency states the evidence that the selected version implements the required behavior.

## Decisions

DWG37: A new or edited `D-PHUSE-NN` decision body has the labelled fields `Serves:`, `Decision:`, `Risk:`, `Constraint:`, the optional `Contract:`, `RejectedAlternatives:`, and, when the status is not `active`, `Status:`, each on its own line in that order.

DWG38: `Serves:` lists the `REQ-<SLUG>-<NN>` anchors the decision realizes; each anchor resolves and matches the Design-Index row.

DWG39: `Decision:` states the chosen approach in one sentence.

DWG40: `Risk:` names the risk the decision removes (DWG2); `Constraint:` states the invariant that addresses it (DWG3). A decision without a named risk states `Risk: none` and needs no `Constraint:` value.

DWG41: `RejectedAlternatives:` lists rejected options with one reason each, or states `none considered`.

DWG42: `Status:` is `draft`, `active`, or `superseded`; a `superseded` decision names its successor anchor. An absent `Status:` means `active`.

## Language

DWG43: New and edited design text follows WG11, WG14, WG18, WG19, WG21, and WG22 of [writing-guardrails.md](writing-guardrails.md).

DWG44: A design constraint uses one uppercase RFC 2119 keyword (`MUST`, `MUST NOT`, `SHOULD`, `MAY`); explanation outside a constraint uses none.

DWG45: Rationale is marked with "Rationale:" and an example with "Example:"; an example uses no RFC 2119 keyword (WG13, WG20).

DWG46: A design uses one name for each component or concept and does not use a synonym for it (WG3).

## Structure

DWG47: A design file SHOULD stay within 200 lines; a longer aspect is split into modules (WG7).

DWG48: A design fact is stated once, in its owning decision; other design text references the decision anchor and does not restate the fact (WG8).

DWG49: A superseded decision keeps its anchor and its heading, and its `Status:` names the successor (DWG42; WG28).

DWG50: `Contract:` appears only on a decision that defines a boundary between components, where one component calls another. It states the caller obligations as `pre:`, the callee guarantees as `post:`, and the state that holds before and after each call as `inv:`, in one line.

DWG51: Each `Contract:` clause is a checkable statement about inputs, outputs, or stored state. A clause names the failure behavior, for example a rollback or an exception, and does not use "should work" or "handles errors".

## Appendix A: Lintable Rules

| Rule | Check | Severity |
| --- | --- | --- |
| DWG10, DWG12 | Anchor format and reference resolution | error |
| DWG13 | Design file slug equals a spec file slug | error |
| DWG14 | Requirement without a design reference | warning |
| DWG37 | Field presence and order, in a decision that has a `Serves:` line | error |
| DWG50 | `Contract:` position, and its value starts with `pre:`, `post:` or `inv:` | error |
| DWG38 | Every `Serves:` anchor resolves to a requirement | error |
| DWG42 | `Status:` value; a `superseded` value names a decision anchor | error |
| DWG43 | Banned words (WG14) and Latin abbreviations (WG19), in a decision that has a `Serves:` line | warning |
| DWG47 | Line count per design file | warning |

Human review only: all other rules.

## Enforcement

Design-writing rules without an Appendix A entry require review.
`scripts/check_anchors.py` enforces the Appendix A rules in CI (D-PHUSE-48). Errors exit with code 2; warnings print and do not fail.

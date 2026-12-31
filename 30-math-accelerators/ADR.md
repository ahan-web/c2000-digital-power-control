# Compare writes and limiter decisions together

**Status** · Adopted for the host exercise only.

## Evidence and scope

Build options and a single-precision operation motivate this question. The paired traces are invented. No target measurements or generated assembly are assumed.

## Decision

Require input-aligned pre-limit results, equal decisions, bounded absolute error and positive per-sample slack for both paths. Keep strict arithmetic as a comparison point. A mean or a compiler flag alone cannot establish that the intended PWM update was available. Comparing clamped outputs alone loses the branch that produced them.

## Alternatives and costs

The paired trace costs storage and requires comparable timing origins. Exact decision agreement can reject harmless differences. Moving work to the CLA adds scheduling and data ownership questions, so it deserves a separate comparison.

## When to revisit

Revisit the tolerance and timing boundary with an actual numerical specification, instruction listing, linked library selection and bounded timing evidence. Repeat after an ABI, compiler or memory placement change.

See the [replay](README.md) and the [article with sources](ARTICLE.md).

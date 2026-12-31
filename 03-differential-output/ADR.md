# ADR 03 — Keep one duty fixed for the first inversion

Accepted for this host exercise.

## Context

A reviewed control path adds a limited correction to a baseline for one leg. That observation does not assign physical terminals. The exercise assigns A to the positive side and assumes a shared reference and reversible ideal sources.

## Decision

Hold B fixed when solving for A. Use a second pair shifted together as a check of the assumed differential equation. Keep initial slope, steady direction and predicted label separate. The 0.001 A zero band is a teaching convention.

## Alternatives

A symmetric split around a selected common level can distribute headroom. It requires checking both limits and coordinating both updates. Predicting current direction from differential voltage alone drops the opposing source.

## Cost and review trigger

With B fixed the available positive and negative swings can differ. No common-mode rating follows from invariance in the model. Revisit when terminal mapping, allowed common voltage, reverse conduction and energy paths are documented.

[Article](ARTICLE.md) · [Guide](README.md)

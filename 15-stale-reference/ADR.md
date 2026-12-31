# Publish one coherent reference at adoption

Digital Power Control on the TMS320F28377D · Part 15

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Lab](README.md)

## Decision for this exercise

An earlier account describes a lingering target. Separate source review found conditional reassignment in two versions. Their relationship and the success of any historical correction are unknown. Compare two invented policies using exactly the same delayed wait-state write. Prefer a single publisher for this exercise because the first eligible calculation must already see the adopted step, mode and target together.

## Alternatives and costs

Periodic repair can reuse existing storage and writers. A later repair cannot change a completed calculation. Publishing a prepared snapshot removes this writer conflict by construction. It costs preparation space, a coherent exchange and a rule for retiring old copies. It cannot correct a missed PWM load. A final-value comparison alone would pass both failures.

## When to reconsider

Revisit if a voltage loop legitimately varies the target, a step can be canceled or a reader can span multiple publications. Before any target implementation, establish atomicity, resource and timing bounds, restart behavior and the exact load condition. No such guarantees follow from Python assignment.

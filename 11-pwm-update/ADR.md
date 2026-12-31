# ADR 11 · Require both shadow updates at the same zero

**Accepted in the event model.** A source review showed a pair of ePWM modules, a baseline and an adjusted command. A clock assumption combined with a divider choice raised a possible conflict with the published limit. Without clock readback that remains conditional. No switching rate is inferred from it.

## Decision

Check the ePWM module clock before the local dividers. Use aligned up counters, one write per module and shadow loads at zero only. Assume an idealized output set at zero and cleared on an up compare. Round each compare down. Reject a write exactly at zero as ambiguous. Report both load times independently of prior compare values, which are unknown to this model.

## Why accept latency?

An immediate write could shorten a wait while moving a compare behind the running counter. A shared boundary makes it possible to reason about complete cycles. It cannot make two writes atomic. A coordinated global load could help with additional registers or modules after verifying participation, arming and synchronization on the target. It adds state that this experiment cannot observe.

## Revisit

Use a different model for phase offsets, multiple writes, shadow overwrite, synchronization loads or finite setup requirements. Add a separate absolute deadline when a matched but late pair is unacceptable. The current rule tests cohort membership only.

[Run the experiment](README.md) · [Article](ARTICLE.md)

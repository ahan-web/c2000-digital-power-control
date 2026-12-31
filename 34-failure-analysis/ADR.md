# Preserve the first observation without delaying protection

**Status** · Adopted for the host exercise only.

## Evidence and scope

Repeated component damage is historical. There is no incident-specific synchronized trace here. The evidence rules and both event windows are teaching examples.

## Decision

Separate inhibition from logging. Keep a first observed violation and a bounded pre-event and post-event history. Validate the entire submitted window before assigning the first sampled threshold violation. Preserve ties and report unknown for unsuitable evidence.

## Alternatives and costs

A last-error register is cheap but loses sequence. A first-event latch alone omits context. A ring adds write traffic, clock alignment, ownership and overflow handling. Whole-window rejection discards some valid local observations to avoid implying completeness.

## When to revisit

Revisit when the acquisition cadence, range flags, time uncertainty, retention guarantees and coverage of the proposed hypotheses are known. Never require a successful record write before the independent protective action.

See the [replay](README.md) and the [article with sources](ARTICLE.md).

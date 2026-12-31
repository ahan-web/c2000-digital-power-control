# Admit complete events before changing state

Digital Power Control on the TMS320F28377D · Part 13

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Lab](README.md)

## Decision for this exercise

In the firmware review an operating event could be registered before the reply. Step processing had its own conditional checks. A shared reply transport does not imply shared completion semantics. For this file exercise, append a recognized command only after its whole frame passes. Record damage even if parsing recovers. This keeps event order observable across arbitrary receive boundaries.

## Alternatives and costs

Dispatching directly from the receive loop saves a list and scheduling delay, but a long action can stall the next frame. Treating a read as a record loses partial commands. Stopping on first damage discards useful evidence about recovery. The chosen list grows with input and preserves duplicates. It deliberately leaves operation legality to another consumer.

## When to reconsider

Before using a bounded queue, define when insertion succeeds, how to report saturation and how to identify retries. Revisit marker handling for binary data and the failure policy if later events depend on rejected ones. The additive check cannot establish sender identity.

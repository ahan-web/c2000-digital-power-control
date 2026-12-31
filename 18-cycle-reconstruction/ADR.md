# ADR 18 · Retain every event in one bounded cycle

**Accepted for synthetic replay.** No target logging scheme or timing margin has been measured.

## Decision

Keep one complete ledger on a common tick scale. Include the request, receive and adoption boundaries, sample, consumed reference, fault status, calculation before and after limiting, write, intended load and report. Require a channel and an explicit generation where applicable. Reject an incomplete ledger as unknown before ranking discrepancies. Report every failing check at the earliest observed tick. Equal ticks imply no physical ordering. A same-tick sample is assumed available when read. Suppressing partial results on an incomplete trace costs diagnostic detail.

## Alternatives and costs

A continuous stream makes an earlier transition easier to trace but consumes memory and bandwidth and may change the timing under study. A circular buffer frozen around a trigger bounds storage. It may overwrite the command that explains a later failure. In such a recorder, retain a command snapshot plus wrap, loss and clock epoch markers. Size the history against the longest required lookback and budget for events after the trigger.

For a tiny offline example, storing the entire selected cycle is cheap. The price is a deliberately narrow question. There is no evidence about a previous cycle, the next load, or what a converter did. A missing write time blocks a full verdict even when the loaded generation is visibly wrong.

## Revisit

Use a multi-cycle representation when commands overlap, samples can be reused, loads have multiple eligible edges, or reports span channels. Require a clock alignment error bound before comparing timestamps from different producers.

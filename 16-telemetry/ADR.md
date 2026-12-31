# ADR 16 · Keep feedback, display history and fault evidence separate

**Accepted for the offline exercise.** The firmware review suggested a question about the origin of a reported value. It supplies no measured accuracy or implementation for this exercise.

## Decision

Keep a full interval table as the synthetic reference. Derive a separate stream from the delivered subset. Retain its unsmoothed voltage and current for a time-weighted estimate and apply smoothing only to the display branch. Compare against the reference before rounding. In a recorder, preserve any first-fault sample separately with its channel, generation, capture time, units and source. The lab models the first two paths. Part 17 tests retention of a cause, without simulating a fault recorder.

## Alternatives and consequences

One mutable current field is cheap to transmit and convenient to plot. Without a separate record, it can become impossible to determine which value a decision used after presentation logic has run. Sending every control sample would simplify this particular comparison, at the cost of sustained traffic and potential interference with the loop. The split design needs storage for timestamps, missing records, provenance and policy versions. A held estimate can still miss a transition. Its agreement on a plateau is weak evidence.

## Revisit

If a producer can supply interval integrals and coverage counters with defined reset and overflow behavior, compare those against the full table before replacing the hold estimate. Retain independent peak evidence if tracking remains a requirement.

# ADR 02 — Budget the read and the write separately

Accepted for this host exercise.

## Context

The TI buck HAL exposes a sampling trigger and a shadow transfer. Its interrupt configuration and first use of the result are separate points. A different application's timer and asynchronous acquisition make direct timing transfer unjustified.

## Decision

Allow an early handler entry in the exercise and require independent proof of a valid read and a strictly early write. Treat ready as the first readable tick by definition. Give no credit for a write coincident with load.

## Alternatives

Waiting until result availability simplifies reasoning and can cost compute time. Early entry can overlap independent work but requires a lower bound on time to the first dependent read. A handler-duration limit alone tests neither dependency.

## Cost and review trigger

One trace needs two reference events and a common clock. A passing trace has no jitter guarantee. Revisit the inequalities when hardware arbitration, synchronization windows, a documented setup time or multiple writes per load enter the problem.

[Article](ARTICLE.md) · [Guide](README.md)

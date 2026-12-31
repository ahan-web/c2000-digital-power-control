# ADR 29 · Test the first conversion separately from the block mean

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

Accepted for this teaching model.

## Context

My work joined analog conditioning to DSP inputs. Static review shows channel selection, acquisition, conversion coefficients and filters. There is no measured settling failure or validated bandwidth here.

## Decision

In the synthetic exercise keep a 2 µs period and allow 1.3 µs of acquisition. Require separate limits on the first residual, deterministic error of the mean and age of the oldest sample. Preserve the sign for a separate bias-only comparator. Sum absolute allocations conservatively and report independent random terms as RMS.

## Alternatives and cost

A longer acquisition reduces the time available for other work. If conversion and transfer cannot fit, a longer period will delay updates. A faster driver could shorten settling while preserving the schedule, but costs power and requires verification of stability with the switched load. Neither performance assumption is established by this example.

A larger average reduces the RMS estimate. It also delays a complete block and cannot retroactively validate the first observation. Discarding the first sample is plausible for some schedules but consumes another slot and requires a new timing budget.

## Revisit

Replace the single pole when a measured or specified response shows slew limiting, multiple time constants or renewed charge disturbance. Recompute noise with covariance for correlated samples. Use actual sample and application timestamps for a timing judgment.

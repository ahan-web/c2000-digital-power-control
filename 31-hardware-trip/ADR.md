# Test the output separately from the indication

**Status** · Adopted for the host exercise only.

## Evidence and scope

Software monitoring and output controls are evidence of a software path. A comparator route on a particular board remains unverified. This exercise compares two hypothetical latch policies.

## Decision

Use an independent event path and keep the ISR outside its state transition. Model both CBC with automatic release at a selected boundary and OST held until a separate review. Use the latter as the comparison for a condition that must stay inhibited pending review. Test the interval, indication and idle polarity independently.

## Alternatives and costs

Polling alone depends on sample and service latency. CBC can repeatedly resume into recurring conditions. OST needs state ownership and a recovery policy and can prolong an interruption after a nuisance event. A fast unfiltered signal may be more sensitive to noise.

## When to revisit

Revisit with a documented analog path, active levels, qualification and delay budget, actual trip configuration, downstream gate behavior and independent recovery requirements. Nothing here selects a safe output for hardware.

See the [replay](README.md) and the [article with sources](ARTICLE.md).

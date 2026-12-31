# ADR 10 · Remember a voltage takeover within one step

**Accepted for teaching.** Static evidence separates entry and running checks, a change of source and an indication. It does not establish exactly when a remote observer saw a change. The entry band, state preload and latch lifetime here are independent choices.

## Decision

Use an explicit direction and a new step identity. Start each step with a fresh latch. Permit a 0.05 V early takeover on entry in either direction. During the step use the target itself, including equality. At takeover preload the voltage controller to reproduce the signed CC request, skip integration on that sample and emit one local event. Limit every CV output, including the takeover sample, symmetrically to the CC magnitude.

## Alternatives and cost

Recomputing the mode each sample removes state but allows repeated handovers. Hysteresis permits return to CC but needs a second threshold and a rule for both integrators. A latch needs a dependable step boundary and can retain a spurious crossing. Preloading from the requested current can preserve a disagreement with delivered current. Limiting the output leaves the integral state free to accumulate.

## Revisit

Specify return conditions if voltage regulation can legitimately give up ownership. Require a sample qualification rule when a single bad reading matters. Revisit initialization for a changing current limit, a stale sample or a requirement for a one-sided current range.

[Run the experiment](README.md) · [Article](ARTICLE.md)

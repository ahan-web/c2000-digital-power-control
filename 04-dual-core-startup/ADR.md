# ADR 04 — Make readiness specific to a stage and boot

Accepted for this host exercise.

## Context

Shared entry code and separate links support different roles in a reviewed application. A repeated one-way notification does not by itself prove a two-way barrier. The supplied event names and generation field are new teaching devices.

## Decision

Check a run allocation before each copy, require a single selected PWM owner, separate registration from enable and bind peer readiness to the expected boot generation. Require both local enable and peer readiness at consumption. Reject a mismatched generation immediately for diagnosis.

## Alternatives

One reusable bit needs less state but can hide an old announcement. An unconditional barrier at every step can stall unrelated initialization and still needs a reset policy. In a live protocol a stale event might be discarded while waiting for a fresh one.

## Cost and review trigger

The trace needs more fields and a trusted expected generation. This checker neither assigns that generation nor solves wraparound, retries or mid-boot resets. Revisit for independently resetting peers, shared ownership transfers or a requirement for bounded startup.

[Article](ARTICLE.md) · [Guide](README.md)

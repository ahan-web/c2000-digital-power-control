# ADR 25 · Confirm a pair and ask both CPUs again after reset

**Status** · Adopted as a hypothetical recovery policy.

## Context

I could identify a CPU2 boot request and application version checks. These observations do not establish that both cores were updated together. [TI's SCI example, §§5.1.2–5.1.3](https://www.ti.com/lit/an/sprabv4i/sprabv4i.pdf) separates the two cores' programming and verification work. The following persistence policy is an independent exercise.

## Decision

Assume spare storage for an intact confirmed pair and a candidate pair plus a distinguishable commit record. Require per-image verification and an explicit compatibility entry before trial. Only both trial responses permit committing. A partial record leaves the previous pair selected if available. After every reset require fresh ordered replies from the selected pair before reporting joint availability. Otherwise wait.

## Alternatives and cost

Independent newest-image selection requires less shared metadata but can assemble a pair that was never tested. A minimal recovery environment could dispense with the spare pair and wait for another transfer. That reduces image storage at the cost of downtime and dependence on a working receiver. Keeping the old pair costs storage and a way to protect it while the candidate is incomplete. Waiting on a missing response sacrifices availability even when one core is healthy.

## Revisit

Revisit when storage capacity, reset domains, retry limits, application compatibility rules or durable write guarantees are known. A real design needs a recoverable selector, authenticated identities, freshness checks and evidence that interrupted writes cannot destroy the fallback. The [model](src/recovery.py) assumes those inputs or leaves them out. A pair decision carries no permission to energize hardware.

# ADR 22 · Close one offline batch before declaring a candidate

Accepted for the [host exercise](README.md).

## Context
The historical work involved receiving firmware from a PC over Ethernet. Transport details, image format and storage policy remain unknown. The exercise begins with decoded fragments and stops at a candidate.

## Decision
Keep one synthetic transfer in volatile host memory. Accept equal overlaps and reject contradictions, wrong targets and out-of-range spans. Compare the complete result with a separately supplied reference after the final row. Emit at most one candidate and perform no writes to a device.

## Alternatives
Counting arrival lengths is inexpensive and loses position information. Emitting on first coverage would miss later conflicting rows in the same batch. Given a full reference, comparing each incoming octet immediately and marking coverage in a bitmap could save staging space. That policy may report a content error before observing an overlap conflict. Bounded windows can reduce memory, but require rules for retransmissions outside the window, restart state and final commitment. Full staging retains evidence at a high memory cost and delays the decision until closure.

## Revisit
For bounded memory or live connections, define transfer identity, explicit closure, resource limits and interruption behavior. Publisher authorization and recovery require separate review. A reference file here is a test oracle, with no trust attached.

[TI SPRUJH3 §3](https://www.ti.com/lit/pdf/sprujh3) · [TI SPRABV4I §5](https://www.ti.com/lit/an/sprabv4i/sprabv4i.pdf)

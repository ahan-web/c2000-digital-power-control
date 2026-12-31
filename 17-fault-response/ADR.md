# ADR 17 · Preserve the first observed cause until explicit recovery

**Accepted for a host-side trace checker.** This policy is a teaching choice. The static review identified several software paths but established neither a trip configuration nor measured response times.

## Decision

Use a synchronous reference machine. Give faults priority over requests, record the first selected cause per episode, and test the permission bit separately from the reported phase. A healthy reset returns to idle. Starting again takes another request. The audit keeps a history across resets. A fixed tie rule makes repeated runs comparable even though physical precedence is unknown.

## Alternatives and consequences

A periodic application check can use mode, communication and channel context. It depends on scheduled execution and can miss a short excursion. A separately verified hardware trip could act independently of that software schedule. It needs a proven signal route, polarity, output action, coordination with software and release behavior. Neither the CSV nor a trip flag establishes those facts. This exercise checks the application contract only.

Overwriting the cause can make the current condition easier to display, but it obscures the initiating observation. A first-cause latch costs state and can hide subsequent conditions unless they remain separately visible. The input trace retains those observations.

## Revisit

Reconsider precedence and the reset contract if observations come from unsynchronized sources, independent protection is documented, or causes must survive a restart. Add an explicit unknown state for missing evidence before applying the checker to partial traces.

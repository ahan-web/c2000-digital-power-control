# 05 · Preserve slot identity across a missed update

**Accepted for this exercise.** The reviewed control path alternates channels. Neither the deployed timing nor its behavior after a missed interrupt was measured.

## Decision

Use a fixed schedule indexed by the original slot number. Compare each channel's update timestamps to its own period and check slot coverage independently. Use exact integer time so that the test for a delayed update has an unambiguous answer.

## Alternatives and costs

Servicing both channels at every tick would remove the deliberate one-slot offset. It puts both jobs inside one deadline and still leaves an order within the handler. Alternating on each successful invocation splits that load, but losing a call then changes which channel gets the next slot. Renumbering the observed rows would silently assume this second policy and obscure the lost opportunity.

A counter or mean alone is cheaper to store. A delayed update followed by an on-time update can preserve both the count and the mean while violating two consecutive intervals. Retaining slot IDs needs a schedule origin, a bounded observation window and a trustworthy event source.

## Revisit when

Use a dispatch-driven reference if the scheduler advances only on service. For a timed target study, establish clock resolution, permissible jitter, capture completeness and worst execution time before choosing any acceptance band. A slot audit cannot qualify either implementation.

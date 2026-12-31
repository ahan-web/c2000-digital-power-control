# ADR 12 · Audit each branch before accepting a total

**Accepted for synthetic snapshots.** A static review showed mode-dependent current requests, a parallel CC split, use of a representative voltage and conditional current summation. It did not identify simultaneous physical currents or prove that every mode uses parallel operation.

## Decision

Separate the signed total, the allocation and the observations. Exercise the same two-channel checker for all modes as a teaching extension. With initially idle channels use equal shares or weight by positive available capacities. Check the requests and the observations against symmetric limits and a sum requirement. A pulse owns a half-open interval. In this ideal snapshot the expected total outside it is zero.

## Alternatives and cost

Checking the sum alone hides branch overloads. Per-branch clipping can leave a deficit even when a different split would work. Capacity weighting needs fresh, direction-appropriate limits. It ignores efficiency, temperature history and existing load. An active balancing loop would require feedback timing and a separate stability analysis. No policy here guarantees equal tracking.

## Revisit

Add sample timestamps and an error budget for real observations. Replace the instantaneous pulse-end test when decay is possible. Revisit the objective if independent voltage limits, residual load or opposite branch currents matter. A zero sum can conceal circulating current.

[Run the experiment](README.md) · [Article](ARTICLE.md)

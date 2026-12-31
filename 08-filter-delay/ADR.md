# 08 · Select feedback by completed reports

**Accepted for this replay.** The reviewed path can overwrite a filtered value during an early operating stage. Its report counter and gain selection motivate this comparison. The specific state, thresholds, gains and noise here are invented.

## Decision

Update a private low-pass state and a separate history of converted inputs on every channel update. Read the average until two reports have completed, then read the low-pass state. Increment the counter after the read. Keep an independent gain switch so that changing gain alone cannot alter the input trace.

## Costs and alternatives

Always using the moving average needs only one history and avoids a selection discontinuity. It also retains a fixed window after the early interval. A permanent cascade smooths an already filtered signal and changes the transient. The chosen selector keeps both histories warm at a memory and compute cost. A delayed report stretches the early interval, and switching may expose a jump. A separate state avoids accidental feedback of an overwritten output into the next recursion.

## Revisit when

Trace the next read of filter state before modeling a shared state variable. Reconsider selection if report cadence changes, missing reports must be bounded, or a bumpless transfer is required. Evaluating stability would require a plant, controller, time base and actuation delay beyond this replay.

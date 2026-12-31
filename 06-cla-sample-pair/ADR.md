# 06 · Decide once at the consumer deadline

**Accepted for the host replay.** Static reading shows distinct acquisition tasks and a CPU handoff. The available evidence does not establish matched acquisitions or a runtime deadline. The tags and decision rule here are teaching choices.

## Options

One task could wait for both inputs, simplify ownership and publish once. A slow path would then delay the other and acquisition times could still differ. Alternating tasks permit separate acquisition paths but require explicit identity and timing checks at the join. Keeping the latest value of either kind would minimize waiting and make stale reuse hard to see.

## Decision and cost

Use two FIFO queues and bound the work per read to one head from each. Check channel, generation, age and skew before advancing the published generation. Drop an unmatched half even if its partner might arrive later. This deterministic loss policy makes a stale response visible and can also discard usable data. A backlog may cause further drops. A single reason describes only the first failed check.

## Reconsider if

If delayed matching is allowed, compare a bounded search with the loss rate and deadline of this policy. Establish a common time base, trustworthy acquisition tags, reset and wrap semantics, coherent publication and a response to missing feedback before applying any result to a controller. This replay decides only data eligibility.

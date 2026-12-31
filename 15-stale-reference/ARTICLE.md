# Why Did the Previous Current Reference Survive?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Step B requested at 2 and adopted at 5, yet the first load at 7 still carries A](cover.png)

*At the end of the replay the controller has the right current reference. Move the cursor back one control tick and it has the reference for a step that already ended.*

I can make two runs end with exactly the same line, `t=10 load=B/CC/6`. In both, the host requested step B. The receiving procedure adopted B. Both even show the right value at the last two observations. In one run the current calculation has already used a rest command in place of the requested charge command. A debugger stopped at the end would give me a very persuasive reason to close the issue.

The line I want to keep is the first one that disagrees. To get it, I need to decide in advance when the new reference is due and which piece of code is entitled to change it. Those two decisions turned out to be more useful for this investigation than adding precision to a current display.

## What survived from the original investigation

An earlier engineering record describes a target persisting across a step change. The investigation collected values at several points and repeated transitions until a value associated with an intermediate state could be picked out. It also describes writing the target again. In two firmware versions I reviewed separately, I found paths that compare a working reference with a target and reassign it when they differ.

This is where I have to keep two kinds of evidence apart. A comparison in source tells me what the program can do when execution reaches that branch. The older account tells me what someone observed during an investigation. I cannot establish a revision history connecting them, attribute the change to a particular person or show that the original issue was resolved. There is no synchronized trace here that would let me name the last writer in that incident.

So I built a small counterexample. Every value, event label and time below is invented. In particular, the late write is a fault I put in the example. Its value is that we can remove it, move it, or leave it exactly where it is and change who owns the reference.

## Make a list of writers before choosing a trigger

In Part 13 the host reply could follow registration of an event. In Part 14 the other processor could release a message buffer. Neither observation tells us which branch the control interrupt will take. For this simplified TMS320F28377D example, put host requests and step selection on CPU2. Give CPU1 both a procedure that manages transitions and a periodic calculation that consumes a reference. Even after the two processors agree, two execution contexts on the same processor still have to agree.

I start with the end of the outgoing step. Which path retires its target? Which path can still request a hold? For startup I would check any settling, ramp or relay wait states for writes. A readiness indication can travel back before the next operating request is selected. I also mark the open-circuit voltage observation state, often abbreviated OCV. Depending on the branch, software can request zero current or inhibit a gate signal. The label alone says very little about whether a terminal was electrically disconnected.

Next I mark entry into constant-current operation, or CC, and the places where the main loop can restore the target. Then I draw a vertical line where the periodic calculation actually takes its input. If a restoration is scheduled to the right of that line, it may improve the next calculation. It cannot edit the one on the left.

I deliberately chose CC. In constant-voltage operation a voltage loop may legitimately select a different current every tick. Comparing each selection with the host's current limit as though it were a fixed target would manufacture a fault. Part 10 explains that distinction.

## Give the old value a recognizable signature

The [input table](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/15-stale-reference/fixtures/late.csv) starts with step A ending at a reference of +3. At virtual time 1 a rest state supplies 0. At time 2 the host requests step B with a target of +6. The request is accepted at 3, received at 4 and adopted at 5. A and B identify successive steps here. Current uses arbitrary integer units, positive into the battery's positive terminal. Time is an ordering aid with no conversion to seconds.

I chose three distinct numbers so that zero would have a history. If I had used zero for both the outgoing step and the wait, a single watch on the reference could never separate them. The model carries a tuple of step, mode and target. Even if I reuse a number, the test can still detect an old step or the wrong mode. The tags are instrumentation for this exercise.

There are two rows at time 5. File order breaks the tie. First the procedure adopts `B/CC/6`. Then an outstanding write from the wait state offers `A/REST/0`. Under the rewrite policy both can write the copy used by the calculation. The procedure still has the correct target. Nothing more needs to go wrong in communication.

The first eligible calculation reads at 6. An abstract PWM load follows at 7. The main loop checks the working copy at 8, in time for the next read at 9 and load at 10. Those are the only two calculation ticks in this experiment. The checker compares every field at both ticks and keeps the first discrepancy even when the second tick passes.

## Three runs with the same ending

| Replay | Read at 6 | Load at 7 | Read at 9 | Load at 10 |
| --- | --- | --- | --- | --- |
| Clean | B/CC/6 | B/CC/6 | B/CC/6 | B/CC/6 |
| Late write, rewrite | A/REST/0 | A/REST/0 | B/CC/6 | B/CC/6 |
| Missed load | B/CC/6 | A/REST/0 | B/CC/6 | B/CC/6 |

The middle row fails with `t=6 read saw A/REST/0`. I can move the delayed write just ahead of adoption, keeping its timestamp and all the numbers unchanged. Now adoption wins and both ticks pass. This is why collecting a few more decimal places would not have helped. The distinguishing fact was the order of two writes within the same time label.

The last row uses a different [input](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/15-stale-reference/fixtures/missed.csv). The calculation gets B on both ticks. At 7 the exercise holds the previously active tag for one load. The first disagreement moves downstream to `t=7 load saw A/REST/0`. Rewriting the reference more often would address the wrong boundary.

The reason to keep that column comes from [TI's F2837xD technical reference manual, §15.5.3](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf). In shadow mode a write to a compare value and its transfer to the active register can occur at different times. A real investigation would need the selected load condition and the position of the write relative to it, as Part 11 describes. The exercise propagates a tag through that boundary. It never puts a current value into a PWM register or predicts a waveform.

## How far back can the evidence take us?

If acceptance already carries A, I would check command association first. If acceptance shows B but the receiver shows A, I would inspect the transfer and the receiving path. With B at reception and A at adoption, the next question concerns permission to enter the step. When adoption shows B and the read shows A, I want the writers between those observations. These are places to investigate. A mismatch at a boundary cannot tell me which instruction caused it.

There is an especially useful fourth run. Remove the adoption record. The [checker](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/15-stale-reference/src/reference.py) stops with `unknown: expected adopt before read`. A recorder that lost a row and a procedure that never ran can leave the same gap. The failure here is a failure to supply enough evidence. The [tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/15-stale-reference/tests/test_reference.py) also remove acceptance and change individual fields while keeping the others intact.

## Paying for a different ownership rule

Restoring a reference in the main loop has an attractive property. It can fit around existing writers with little extra storage. The price is the interval between a conflicting write and the next check. Without a bound on that interval relative to the control tick, I cannot promise even the first read will be correct.

For the second policy I give the procedure exclusive publication rights. It hands over a complete snapshot at the agreed boundary. A retired wait operation has no way to edit that snapshot. With the same delayed event, the [replay](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/15-stale-reference) now passes both ticks. Holding the load still fails. That second result matters as much as the first.

On a target I would have to pay for a prepared copy, a way to publish it coherently, and rules for cancellation, restart and reuse while a reader still holds the old copy. The [decision record](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/15-stale-reference/ADR.md) deliberately leaves those implementation questions open. The host model grants an indivisible handoff. It establishes no timing margin on a C28x.

The strongest conclusion I can draw from a clean run is remarkably narrow. The expected step reached both calculations and both modeled loads. I still need a current sample with a known origin and time to say anything about tracking. That is where I would start Part 16.

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/15-stale-reference/src/reference.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/15-stale-reference/tests/test_reference.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/15-stale-reference/src/reference.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/15-stale-reference/README.md)

# Can You Reconstruct One Control Cycle?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Early and late compare writes around the intended load event](cover.png)

*The host asked for 3 A and got a report of 1 A. The controller calculated the right compare value. Did the update arrive in time? In this exercise the same three facts survive a missed deadline.*

Take the last row of the normal trace and put it next to the last row of the late trace. Both say that channel L reported 1 A at tick 12 under command generation B. Even the compare write carries the same number in both files. The write timestamps differ. To see the consequence, ask what was active at tick 10.

This is the closing exercise of the basic sequence in *Digital Power Control on the TMS320F28377D*. Part 15 followed a reference across a step change, Part 16 questioned the origin of a displayed current and Part 17 separated a fault decision from output permission. Now we need all three ideas on one timeline. The challenge is to locate the first claim the evidence contradicts, even when the end of the story looks familiar.

## Decide which cycle you mean

A host request can arrive between control updates. A sample can already be waiting when the request is adopted. A new compare value can sit in a shadow register while the previous value still determines compare events. A report can leave much later carrying data acquired before the change. Grouping everything that happened between two host messages would mix several meanings of “this cycle.”

In the dual-core software examined for this series, the paths for receiving commands, collecting data, executing control and preparing reports had different scheduling conditions. Static inspection exposed those dependencies. It supplied no common timestamped trace proving the relative phase of the acquisition task, control timer and PWM time base. The exercise supplies the missing time base. Every event sits on one fictional clock.

I chose an intended PWM load as the anchor and asked which request and sample contributed to the update meant for that boundary. Each input file contains a single candidate cycle. Generation B is a label for a command, L identifies a logical channel, and neither identifies a physical battery terminal. Sample and fault observations carry a dash in the generation field. We associate them with this calculation by channel and the single-cycle scope of the file. If two samples were candidates, that convention would immediately become inadequate.

## Reconstruct the case that should pass

Open `fixtures/normal.csv`. The host asks for +3 A at tick 0. Positive current enters the positive battery terminal. The receiving side records the request at 2 and the procedure adopts it at 4. At 6 the control calculation reads +3 A under the same generation. Equal values alone would be weak evidence. Two consecutive steps could easily ask for the same current.

The feedback sample was acquired at 5 and contains +1 A. At the read its age is 6 − 5 = 1 tick. The exercise accepts ages through 2 ticks. A fault observation at the read must be clear for the running cycle under examination. If a fault is asserted, the checker rejects the running case. Part 17 is the place to ask how a locked state should evolve.

At tick 7 the model doubles the difference between reference and feedback to get 4 counts in this illustrative model. A limiter clips the result to +3 counts. Adding a bias of 10 produces a compare value of 13. Keeping the two intermediate numbers is worthwhile. The calculation always gives an even number of counts for integer inputs. A compare value of 13 alone cannot distinguish a demand of 4 counts from one of 6 or more. Both clip to the same limit. The example uses a single scalar compare to keep that distinction visible. It makes no prediction about the duty or voltage of a physical pair of outputs.

The write occurs at 8 and the intended load at 10 records 13 under generation B. The margin is 10 − 8 = 2 ticks. At 12 the report echoes the selected 1 A feedback sample. It says nothing about a fresh sample after the load. That is why the 2 A difference between the request and the report does not fail this particular audit. We are testing the provenance and timing of a calculation, with no model of how quickly a plant should respond.

Run `python3 -B src/cycle.py fixtures/normal.csv`. The result is `PASS channel=L generation=B age=1 slack=2 active=13 feedback=1A`. One of the tests reverses the row order in memory and expects the same answer. The event names and timestamps carry the ordering evidence.

## What does a write buy us?

TI's [F2837xD technical reference manual, SPRUHM8K §15.5.3](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf#page=1926) describes how shadowed compare values reach the active registers. Compare events use the active values. The [CMPCTL descriptions in Table 15-26](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf#page=2030) show why checking the load selection matters. The counter reaching 0 or its period value can trigger a load. Synchronization settings also matter. Our checker simply receives the intended load tick as evidence and requires a strictly earlier write. A tie fails by design. That convention supplies no silicon timing specification.

There is a useful comparison in TI's [DigitalPower SDK 26.01.00.00 buck.h, lines 353–399](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/source/buck/include/buck.h). In this F28004x example, `BUCK_logDutyUpdateMargin` reads the PWM counter after an update, accounts for rollover under an assumption about ISR duration and retains the minimum margin. A negative margin can mean that the intended update slips a cycle. Keeping the minimum makes a rare late update visible even after many comfortable ones. It does not enforce the deadline.

The exercise can subtract two timestamps directly because the clock never wraps in a file. It also includes an observation at the load. A margin estimate alone could not tell us whether another writer replaced the value before that load. Applying the example's counter arithmetic to a different timing arrangement would require checking the trigger, counting direction, load settings and execution bound again.

## Three ways to lose the same cycle

Replace the filename with `fixtures/old.csv`. Receipt still shows B and 3 A. At tick 4 the procedure adopts A and 2 A. The later arithmetic is consistent with that older request. The checker returns `first=4 reason=adopt-generation,adopt-target`. This narrows the first discrepancy to the adoption boundary. The file contains no evidence identifying a specific writer or explaining why the transition went wrong.

In `fixtures/stale.csv`, the feedback still reads 1 A but its timestamp is 1. At tick 6 its age is 5. The first violation is `stale-sample` at consumption. A sample acquired early is perfectly legitimate until someone tries to use it outside the allowed age. A range check on current would miss the problem entirely.

In `fixtures/late.csv` the calculation still produces 13. The write moves to tick 11. At tick 10 the active record shows generation A and count 12. The audit reports `load-generation,deadline,active-compare` together and slack of −1. The deadline is already missed at 10, even though the offending write appears later. The file ends without showing which value loads next.

## Keep the first discrepancy, including a tie

The combined input contains the older adoption, a stale sample and a late write. Run it with `fixtures/combined.csv`. The age is 5 and the slack is −1. The first discrepancy is still at 4. Sorting by the time a rule becomes testable avoids blaming the most visually dramatic symptom. If several checks fail at that instant, the program prints them together. The timestamp cannot rank them more finely.

Now remove the write time from the late trace, as in `fixtures/missing.csv`. The active generation is visibly different, yet the result is `UNKNOWN missing=write.tick`. The observation still matters. It cannot distinguish a late write from a timely write followed by some other change. The checker conservatively withholds the full verdict on an incomplete ledger. Both a contradiction and insufficient evidence return exit status 1, with different text so that automation can keep the cases separate.

Recording every event is cheap for one invented cycle. On a target a circular buffer could bound memory and preserve detail around a fault, but it might overwrite the command that started the story. I would reserve space for a command snapshot, clock identity and explicit loss markers before adding more signals. Without them the most honest conclusion after a long debugging session may be exactly what a missing timestamp tells us here. We know what was observed at the load. We do not know how it got there.

[Lab](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/18-cycle-reconstruction) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/18-cycle-reconstruction/src/cycle.py) · [Inputs](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/18-cycle-reconstruction/fixtures) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/18-cycle-reconstruction/tests/test_cycle.py) · [Decision](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/18-cycle-reconstruction/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/18-cycle-reconstruction/src/cycle.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/18-cycle-reconstruction/tests/test_cycle.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/18-cycle-reconstruction/src/cycle.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/18-cycle-reconstruction/README.md)

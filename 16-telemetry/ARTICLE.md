# Can Telemetry Prove Current Tracking?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Feedback and smoothed display values at matching times](cover.png)

*The display stays within 0.250 A of the request. The feedback misses by 1 A at every sample. Even the charge and energy totals agree. Which of those checks would catch a tracking problem?*

Start at the receiving end of a battery test. A host has a current request, a series of reported currents and a running total. Overlay the request and the reports. If they agree, the natural next step is to put an error band around the difference and count excursions. Before doing that, I want to know whether the request itself helped produce the second line.

This is Part 16 of *Digital Power Control on the TMS320F28377D*. Part 15 followed a request to the point where the loop adopted a reference. Here I grant that the loop received the right reference and follow the return path. That assumption removes one source of disagreement. It still leaves several ways to make a plot look excellent.

## Follow a single value back from the host

A static review of a dual-core application brought up an awkward detail. Under some constant-current conditions, the reporting path could use proximity to the target to move a value toward that target. Other branches depended on the previous value or the operating state. Those are useful clues about data provenance. The source alone cannot tell us which branch ran during an individual test, what the PC displayed or how closely a physical current followed its command.

Work backward one more step. CPU2 can receive a channel update, accumulate data and mark a report ready. These actions have separate meanings. The outgoing report can be deferred in an initial observation state. A fault report can carry a saved value from the event. Check whether the notification runs before or after the error and end checks for that pass. A controller could therefore send a perfectly consistent snapshot that still lacks the decision a reader expects to find alongside it.

Even the word “channel” needs a definition. CPU1 reports at selected intervals. For parallel operation, ask whether the receiving side sees a total or an individual contribution. Comparing a sum against the reference of one contributing loop would produce a plausible number in amperes and a meaningless tracking error. Record the scope of each signal, the generation of the command in force and the time of acquisition. A transport timestamp alone identifies none of those.

TI's [F2837xD technical reference manual, SPRUHM8K §7.6](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf#page=919) explains why a clean interprocessor handshake cannot settle the question. A receiver can acknowledge an IPC event and clear the corresponding flags. The sender can also cancel an event. Software assigns meaning to the data. Even a known receiver acknowledgment needs an application rule to say whether the receiver copied a sample, finished a calculation or prepared a message.

## Try a counterexample

The offline exercise uses a synthetic 4-second rectangular command. Positive current enters the positive battery terminal during charge. Request +3 A for 2 seconds and −1 A for 2 seconds. Hold the terminal voltage at 8 V throughout. Each row describes the interval beginning at its timestamp. All quantities, the display rule and the tolerance are teaching choices. The table contains no device measurements.

First run `python3 -B src/telemetry.py fixtures/square.csv` from the lab directory. Feedback equals the request on each interval. The signed area is 3 + 3 − 1 − 1 = 4 C. Multiply the current in each interval by the corresponding voltage and duration and the total comes to 32 J. Since the voltage happens to be constant, the energy check here supplies no independent evidence beyond the charge check.

Now keep every timestamp and replace the feedback with 4, 2, 0 and −2 A in `smooth.csv`. These samples average to the requested current on each plateau. Each individual sample misses by 1 A. A check of the two plateau averages would pass even before any display processing. A criterion on peak error over the recorded samples asks a different question.

For the first delivered point and each observed change in target, seed the display with the new target. Then give 3/4 of the weight to the previous display and 1/4 to the incoming current. The first two displayed points become 3.25 and 2.9375 A. At the reversal the seed changes to −1 A, giving −0.75 and −1.0625 A. The cover joins corresponding points to guide the eye. The integration uses rectangles. All three estimators use feedback before display smoothing. Integrating the four displayed values themselves would give 4.375 C and 35 J.

Run the same command with `fixtures/smooth.csv`. The output includes `peak_A=1/0.250` and `FAIL hidden-error`. Each branch is compared with an illustrative 0.30 A limit before rounding. The first peak comes from all feedback rows, the second from delivered display updates. Every report arrived. The discrepancy survives even with complete delivery because the display rule borrows information from the request and damps alternating errors.

Seeding a display this way is deliberately artificial. It makes the dependence easy to see in four rows. The firmware observation motivated the question. The arithmetic here is independent of that implementation. Even a display filter with no access to the request can hide a short excursion if its averaging window is long enough.

## Remove one delivery and keep the same current

The next experiment changes only the delivery flag for the interval beginning at 1 s in the original square wave. A receiver sees +3 A at 0 s, −1 A at 2 s and −1 A at 3 s. The exercise supplies the end of the observation window at 4 s. Without that last boundary even the duration of the final rectangle would be a guess.

Give each delivered report a nominal 1 s and the result is 1 C and 8 J. Hold the latest received current and power until the next delivery or the known end and the result is 4 C and 32 J. The command with `fixtures/gap.csv` exits with `FAIL fixed-bias`. A constant sample rate at the producer would be insufficient justification for counting arrivals at the receiver.

It is tempting to adopt the second estimator and close the issue. Move the missing report to 2 s instead. Now the held positive current extends across the reversal. The unit test calculates 8 C and 64 J for that estimate. The elapsed times are exact. What changed is our knowledge of the signal inside the gap. Another test changes just the unreported voltage to 9 V. Full charge remains 4 C while full energy becomes 35 J. Keeping an old power value loses that difference.

The lab can score these estimates because it retains the complete underlying table. A receiver that knows the reporting schedule or has sequence numbers could flag incomplete coverage and state the hold assumption. It could not recover the missing waveform just by improving timestamp precision.

## Decide what can be discarded

A single mutable field is attractive when bandwidth is scarce. It also makes a later investigation depend on which version of the value each function read. In the reviewed software, some checks refer to a received quantity while others use a processed value. Power and accumulated quantities can depend on processing and elapsed-time rules. Asking which current crossed a threshold means finding the specific reader, including the operating state in which that reader was active.

For this lab I keep the interval record and derive the display separately. For fault analysis I would also preserve the initiating sample with its source, units and time. Separate records cost memory. Sending them at full loop rate costs bandwidth and may change the scheduling under investigation. A producer that retains interval integrals, peaks and coverage counters could reduce traffic, provided the reset boundaries and treatment of missing samples remain auditable.

There is a useful stopping point for this investigation. The small display error supports a statement about the display algorithm. The complete table supports a statement about sampled feedback in an invented case. Neither establishes sensor accuracy or current between samples. When an error appears next to an apparently calm trace, the next question is which observation triggered it and what changed afterward. Part 17 follows that decision.

[Lab](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/16-telemetry) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/16-telemetry/src/telemetry.py) · [Inputs](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/16-telemetry/fixtures) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/16-telemetry/tests/test_telemetry.py) · [Decision](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/16-telemetry/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/16-telemetry/src/telemetry.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/16-telemetry/tests/test_telemetry.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/16-telemetry/src/telemetry.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/16-telemetry/README.md)

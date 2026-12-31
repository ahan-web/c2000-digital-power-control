# Who Owns the Current Reference in CV Mode?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![A voltage crossing transfers control once despite a second crossing](cover.png)

*Digital Power Control on the TMS320F28377D · 10. Two consecutive samples both say 2 A. The first is a constant-current request. The second is the first result of voltage control. What could an observer use to tell them apart?*

## The least visible moment in the trace

Read the first three lines of the synthetic run with the owner column covered. The terminal voltage starts at 4 V, moves to 4.18 V and reaches 4.2 V. The current request reads 2 A all the way across. If the only test for a change of mode is a falling current request, the test misses the very sample it was written to find.

Now uncover the column. The first two entries say CC, for constant current. The third says CV, for constant voltage. A separate event field goes high for that one row. The next request finally falls to 1.940 A. By then the voltage controller has already made its first decision.

What changed is the source of a number. The inner loop from part 09 can keep subtracting measured current from a reference. It needs that reference in amperes every time it runs. It has no way to tell from a value of 2 A whether an operator asked for it directly, a voltage loop calculated it, or a limit happened to return it.

## Follow the assignment that survives

A static review of a cascaded controller gave me a useful reading order. Start at the input to the current calculation and work backward to the last assignment on each path. In CC the direct current request wins even when voltage-related arithmetic is present. In CV a voltage error contributes to an integral state. A term proportional to measured voltage is subtracted and the resulting current request is bounded by the magnitude of the command.

That distinction has consequences for debugging. Seeing a voltage error equal to zero during CC could mean the voltage target used for a calculation was made equal to the measurement. Seeing a varying intermediate voltage-loop result does not show it reached the inner loop. I would look for the selector and the value *after* limiting before trying to explain either observation as successful regulation.

There is a similar question in TI’s [buck design guide, §§5.2 and 7.2](https://www.ti.com/lit/ug/tidu986a/tidu986a.pdf). Follow the output of the voltage compensator to the end of each diagram. In voltage mode it leads to duty. In peak-current mode it leads to the comparator reference. The corresponding branches in [the public buck source](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/source/buck/include/buck.h) are worth reading together. In our exercise the outer loop hands a signed current request to another sampled calculation. A peak threshold that ends a switching pulse would answer a different question.

## The comparison depends on when you ask

The voltage comparison depends on the context. First, a new step may begin with the battery already close to its target. Second, a running step can reach that target after spending time in CC. Applying an early-entry allowance on every sample changes where the running transition happens. It is easy to write tests for the second occasion and overlook the first.

The code review showed an entry comparison using a margin and separate running comparisons. During a charge the running test looked for voltage at or above the target. During a discharge it looked for voltage at or below it. An entry threshold formed by subtracting a margin deserves a separate check in each direction. Subtracting the same amount from both targets moves the threshold toward an approaching charge trajectory and away from an approaching discharge trajectory. The comparison operator and the starting point both matter.

For the lab I chose a symmetric policy and wrote it in terms of distance. This is an independent design choice. Assign s the value +1 for charging into the battery positive terminal and −1 for discharging. Compute `s × (sample − target)` in volts. With either direction a negative distance means there is still some way to go.

On the first row of a step, accept a distance of at least −0.05 V. On later rows require at least 0 V. Once accepted, remember CV until the step changes. The program uses decimal arithmetic so the equality cases in the table mean exactly what they say. The 0.05 V band is invented. No battery chemistry, sensor uncertainty or charging specification is encoded in it.

## Test the same voltage twice

Compare 4.18 V during the first charge step with 4.17 V at the start of the last step. The running charge is closer to 4.2 V, yet it remains in CC. The new step begins in CV because it qualifies for the entry allowance. A more pointed test would put 4.17 V in both places. At k=5 the same voltage appears after an earlier crossing, so the latch keeps CV. To test the running comparator alone, replace the 4.18 V sample at k=1 with 4.17 V and keep the expected owner unchanged.

On discharge the request is −2 A. The new step starts at 4 V with a target of 3.6 V. At 3.62 V it is still in CC. Equality at 3.6 V triggers the change, then a drop to 3.56 V makes the request less negative, −1.940 A. As the sample comes back to 3.61 V the owner stays put. A test also starts a fresh discharge at 3.65 V, right on the early-entry boundary.

These are sequences of imposed observations. They do not predict how terminal voltage will respond. In particular, a negative current here says nothing about the destination of energy.

## Make the first calculation boring

For a voltage controller with output `x − Kp × sample`, how should x be initialized? If the last selected request is available and still admissible, solve the equation backward. The fixture keeps a fixed CC request within each step and uses it as the value to match. With Kp of 1 A/V, a 2 A request and 4.2 V measured, load x with 6.2 A. Subtract the proportional term and the result is 2 A. On this row the program skips the ordinary integration update.

On subsequent CV rows it multiplies the voltage error by a discrete gain of 0.5 A/V per update and adds the result. That gain already includes the sample interval. At 4.24 V that takes 0.02 A out of the state. Subtract 4.24 A from 6.18 A and the current request becomes 1.940 A. At 4.19 V the calculation gives 1.995 A. At 4.17 V it asks for 2.030 A and the magnitude limit returns 2 A. That last 2 A has yet another explanation.

The state itself is free to accumulate behind the limit. Part 09 gives one approach to examining that cost. Also, a symmetric bound permits either sign. A requirement to forbid reversal would call for a different constraint. Matching the incoming request says nothing about actual current tracking, and a new step entering CV immediately may have no previous CC output to match. In that case the preload matches the incoming step’s nominal request.

## Three ways to fool a display

The `reverse` fault flips the signed distance. At k=0 it declares CV while the sample is still 0.2 V below the charging target. The first number can remain 2 A. The owner check catches it.

The `stale` fault preserves the preceding latch. At k=6 the discharge step inherits CV when it should start in CC. The old integral state carries over as well. The selected request is +2 A instead of −2 A. Counting transitions without checking which step they belong to makes this easy to miss.

With `cold`, the ownership decision at k=2 is correct. The zero state produces −4.2 A before limiting and −2 A afterward. A test that checks only the absolute current limit accepts a reversal. The independent expected first request catches it.

A stateless comparator would be shorter, and it would allow an immediate return to CC. Here I chose to remember the crossing because the experiment treats the transition as a one-way change within a step. That decision also makes a single erroneous crossing persistent. If return to CC is part of the specification, I would want a return threshold, a qualification interval and a rule for handing the state back.

A local event, an indicated mode and a selected current are three distinct observations. Static paths for setting a flag and sending an indication cannot establish how many notifications a receiver saw or when it saw them. This experiment records a local event only. In part 11 even a correctly selected request has one more wait ahead of it, between writing a compare value and using it.

[Lab](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/10-cc-cv-transition) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/10-cc-cv-transition/src/model.py) · [Fixture](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/10-cc-cv-transition/fixtures/steps.csv) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/10-cc-cv-transition/tests/test_model.py) · [Decision](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/10-cc-cv-transition/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/10-cc-cv-transition/src/takeover.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/10-cc-cv-transition/tests/test_takeover.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/10-cc-cv-transition/src/model.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/10-cc-cv-transition/README.md)

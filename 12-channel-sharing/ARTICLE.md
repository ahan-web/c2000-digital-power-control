# How Many Current Loops Are Running?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Two pairs sum to four amperes but only one respects both limits](cover.png)

*Digital Power Control on the TMS320F28377D · 12. The display says 4 A. One way to make that number is 2 A plus 2 A. Another is 3.25 A plus 0.75 A. Give each channel a 3 A limit and the same total leads to two different decisions.*

## Try to recover a missing current

Start with a single report of 4 A and assume for a moment that it is an exact sum of two simultaneous readings. Can you recover either reading? Pick any amount and add it to the first branch while subtracting it from the second. The report stays exactly the same. Even a perfectly calibrated sum has lost something that matters to a current controller.

This became a useful way to approach the question in the title. Counting PWM outputs would be misleading after part 11, where two modules contributed to a single differential command. Counting current fields in a report is equally risky. A single field may describe the result of combining several channels.

For the cascaded architecture in this series I would count independent current errors and the state updated from each error, then check which channels are enabled and when their calculations run. A shared function called with separate state can implement multiple loops. A collection of mode handlers that all feed the same current calculation may still leave just one inner loop per active channel. Proving how many actually ran during an interval would take execution evidence.

## Where the request becomes amperes

During a static code review, I found several routes to a current request. The constant-current path could distribute a request across channels. Other paths converted power using voltage or converted voltage using resistance. A pulse sequence gave the timing of changing requests. There were also paths for referring to a representative voltage and for summing currents under a reporting condition. Those observations leave open which combinations were active together and how old each measurement was when the currents were summed.

In the host experiment I make an explicit extension. All four request types feed the same two-channel checker. It audits requests and observations without executing a feedback controller or counting running loops. This lets us change one assumption at a time. Equal sharing in every mode is a property of certain fixture rows. It is not a claim about the modes supported by a particular converter.

For CC, the demand column already contains signed amperes. Positive current enters the positive terminal of the battery. The `equal` row asks for 4 A. The two requests are 2 A each. That takes us back to the 2 A input of part 09 and the start of part 10. The representative voltage is 4 V. These examples share numbers to make the handoff easy to check. They are independent snapshots, so there is no assumption that a simulated current has settled between articles.

In constant power mode, CP, the demand is in signed watts. Divide 16 W by 4 V and the same 4 A appears. In constant resistance mode, CR, the demand is a positive resistance. I chose a load drawing current from the battery, so 4 V across 1 Ω gives a request of −4 A. The sign comes from the load convention. Simply copying a sign operation from a CC branch could invert an already signed power request or turn a discharging load into a charging request.

## Ask when the division ran

Imagine the representative voltage falls from 4 V to 3.2 V. Holding the last 4 A request now corresponds to 12.8 W under the same ideal assumptions. Recomputing the power request would instead ask for 5 A. For the 1 Ω load the requested magnitude would drop to 3.2 A. The direction of change is opposite.

That small calculation is why I look for the assignment site as well as the formula. Is the value converted when a step is installed, when a fresh measurement arrives, or on every control tick? If an inner loop reads an unchanged reference for several updates, it could be doing exactly what it was asked to do. The outer calculation may be waiting on a different schedule. The fixture evaluates once per row. It offers no measured update rate.

CP and CR share one representative voltage sample. CP divides by it and CR uses it in the numerator. CC and the pulse request are independent of this sample. If branch voltages differ, total power generally requires summing the individual voltage-current products. A discrepancy between channel voltages could be invisible from that input alone. The `lowV` row uses 0.01 V as the denominator in P/V. The `lowR` row uses a resistance of 0.01 Ω. The lab rejects denominators below 0.1 V or 0.1 Ω before division. These are arbitrary exercise thresholds. A denominator just above either threshold can still produce an excessive request, which is why a separate branch check remains necessary.

## Split the request before looking at the measurements

Take a new pair of available capacities, 1.5 A and 2.5 A. Their sum is exactly enough for 4 A. The `infeasible` case divides by two anyway. Channel 1 gets a request of 2 A and fails before the checker evaluates the measured pair. The observations in that row are actually 1.5 A and 2.5 A. A good-looking outcome could conceal a request that was impossible for one branch.

One option is to clip the smaller branch to 1.5 A. Leaving the other at 2 A gives a 3.5 A total, leaving 0.5 A unused on the other branch. The `weighted` row instead assigns a fraction of the total equal to each channel’s share of the available capacity. With initially idle branches, the first fraction is 1.5 divided by 4. The two requests become 1.5 A and 2.5 A. The example consumes all the modeled capacity. It leaves no reserve.

This allocation has a price. Someone has to supply trustworthy limits in the requested direction at the time of the split. A nominal rating can differ from the remaining capacity of a loaded channel. An old limit can make a beautifully balanced calculation infeasible. If the total exceeds combined capacity, changing weights cannot solve the shortage. The lab reports the violation and has no policy for reducing the original demand.

## The other half of the audit

Return to two 3 A channels. The `over` row has valid requests of 2 A each. Its observations are 3.25 A and 0.75 A. The program prints `observed_sum=4` and then fails channel 1. That is a different failure from the impossible request we just saw. It directs attention to the observation and the path between request and sample.

Conversely, 2.5 A and 1.5 A pass the same sum and limit tests. Neither reading equals its 2 A request. A unit test preserves that result deliberately. If we need evidence of tracking, we need per-channel errors, an acceptable tolerance and a time window. If the readings were taken on alternating ticks, even the apparent total could mix two different instants. A sensor offset could also move one channel toward a limit while the other cancels it in the sum.

## Who owns the last tick?

The pulse example gives one queue entry a start of 5 and an exclusive end of 8. That entry owns ticks 5, 6 and 7. At tick 7 its 4 A request still divides into two 2 A requests. At tick 8 the entry has expired and there is no successor. The expected total is zero.

The `expired` row keeps the earlier pair of observations. The check fails. The `idle` row accepts two zeros at the same endpoint. This is an intentionally strict snapshot convention. It can expose reuse of an old pair in a synthetic trace. A nonzero measured current immediately after a real command ends could also reflect stored energy, delay or sample age. The mismatch alone cannot identify a queue bug.

TI’s [digital power introduction, slides 7–12](https://www.ti.com/lit/ml/sprb211/sprb211.pdf#page=7) separates sampling and modulation. The [buck design guide, Figure 6](https://www.ti.com/lit/ug/tidu986a/tidu986a.pdf#page=9) gives a concrete single-converter schedule to trace. When I move from that example to several logical channels I add three questions to the timeline. Which sample supplied the conversion? Which request did each inner loop adopt? Which observations were summed? The public example supplies a way to read the timing. The allocation policy here is entirely synthetic.

A 4 A report is useful once we know what went into it. I would keep the signed total, both requests, both limits, both measured currents, the sample times and the pulse interval together long enough to answer those questions. Part 13 moves upstream to a similarly short piece of evidence, the acknowledgment of a command.

[Lab](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/12-channel-sharing) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/12-channel-sharing/src/model.py) · [Fixture](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/12-channel-sharing/fixtures/sharing.csv) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/12-channel-sharing/tests/test_model.py) · [Decision](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/12-channel-sharing/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/12-channel-sharing/src/sharing.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/12-channel-sharing/tests/test_sharing.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/12-channel-sharing/src/model.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/12-channel-sharing/README.md)

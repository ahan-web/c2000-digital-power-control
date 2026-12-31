# Can a Trip Reach the PWM Without an ISR?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![One fault pulse keeps the PWM output low for different intervals under CBC and OST](cover.png)

*In this simulation, by the time the interrupt handler starts, the fault input has already returned to normal. The PWM output is still low. To explain both observations, I need a diagram that keeps the processor off the critical path.*

## The missing interval in a software trace

In Part 17 we followed the decision to stop an output. Imagine reviewing that logic and finding the current comparison, the fault indication and the call that changes the output. The order looks reasonable. Now put a short excursion between two executions of the comparison. Which part of the diagram still sees it?

Filtering can make this question even more interesting. A filter chosen to make a useful control estimate may deliberately attenuate the very excursion that matters to another function. Even an immediate response to a filtered threshold crossing says little about when the underlying analog quantity first departed from its usual range. One design question is how to regulate current over time. Another is which excursions need an independent response.

The firmware evidence here includes checks on filtered current and operations associated with PWM and gate control. I could not establish a complete route from a physical sensor to an on-chip comparator and onward to a particular output. That also leaves open the possibility of external protection. The following route is a teaching example drawn from the TMS320F28377D peripheral architecture. It makes no claim about a board's protection or recovery performance.

## Start on the analog side of the drawing

Part 26 traced a signed current back to a shunt. Positive current enters the positive battery terminal. That sign convention is useful in software but insufficient to determine comparator polarity without the analog transfer function. The amplifier can introduce an offset or reverse a slope. A rising physical current could produce a falling pin voltage. A single high threshold also leaves the opposite excursion to be considered separately.

There is an earlier question still. Does an analog representation reach a comparator input at all? A word arriving over SPI from an external converter is already digital. Its existence cannot establish an analog connection to a Comparator Subsystem, or CMPSS. I would leave the first segment of a route unresolved until I could identify the signal, its range and the physical input. All later boxes can be configured plausibly while that first segment is absent.

For the example, assume an available analog signal whose rise means a fault. The [F2837xD technical reference manual](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf), sections 13.1 and 13.5, gives us the comparator and digital filtering choices. Distinguish a comparator result from a filtered result and from a latched one. If an upstream latch stays set, a downstream circuit may still see an active request long after the analog excursion has ended. The release calculation changes immediately.

## Trace a route all the way to the output

Consider a hypothetical comparator high output. Table 9-2 lists `CMPSS1_CTRIPH` among the inputs to the ePWM crossbar. A table entry establishes an available choice. For a concrete route I would still need the mux selection, its enable, the resulting trip signal, and any inversion or additional sources combined with it. Another enabled source could keep the request active even if the signal I am watching falls.

Follow one such trip signal to the digital compare block of a selected ePWM. Imagine it feeding the high input of digital compare A. Specify which input level qualifies and whether the event follows the original or a conditioned signal. Sections 15.12 and 15.9.2 distinguish direct event action from using an event as a Trip Zone latch source. For the latter, the example uses DCAEVT2 for cycle-by-cycle operation and DCAEVT1 for one-shot operation in separate configurations.

That leaves the action. The basic trip controls can specify a response for each of the A and B outputs. In a review I would mark the source selection, the action on each output and the interrupt enable in separate columns. It is possible to reason correctly about the source and still be looking at an output for which no useful action was selected. A status bit can make that mistake surprisingly convincing.

The route can therefore change a PWM output without first running an interrupt service routine (ISR). The CPU still has a role in configuration, diagnosis and recovery policy. Following the peripheral output through a pin, external logic and a gate driver would require additional evidence. Even the meaning of a low level depends on that chain.

## A handler that arrives at 7

The [two-row input](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/31-hardware-trip/fixtures/normal.csv) describes independent alternatives in invented time slots. The pulse starts at 2 and disappears at 5. The handler arrives at 7, a selected counter boundary falls at 8, and a hypothetical review concludes at 11. The [replay](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/31-hardware-trip/src/check.py) uses ideal logic and a normally high output. It treats the incoming pulse as already qualified. Every time in this exercise is fictional, including the coincidence of pulse onset and output response.

Cycle-by-cycle protection, or CBC, holds the output low in slots 2 through 7. By the selected boundary the request is gone. At 8 the modeled output can resume. Read the next field of the result carefully. `flag=2..11` means the aggregate CBC indication is still visible at the end of this record. The manual describes a selectable latch reset boundary and separately cleared status flags. The example leaves that indication alone.

The one-shot (OST) alternative stays low through slot 10. At 11 the model represents an explicit clear after review, including the aggregate OST indication. This marker is a statement about the fictional policy. It supplies no rule for deciding whether a physical converter may restart. The source-specific flags and a fault persisting across the boundary are outside the replay.

At 7 the input is quiet and both alternatives are still holding the output low. An ISR reading only the instantaneous input could miss why it was called. By 8 an observer reading only the CBC flag could make the opposite error and infer that the output is still inhibited. Both mistakes come from discarding a time relationship.

## What an early action still fails to prove

The replay compares two instants. A physical requirement would usually compare an entire delay against a limit. Start that accounting at the variable of interest, then include the sensing chain, comparator response, any qualification, routing, output logic and downstream driver. The end point might be a change at the gate or a current falling into a specified range. Those endpoints make very different demands on the evidence.

Moving the ISR marker in the CSV is a useful check on the interpretation. Put it at the pulse onset and the strict comparison fails. Put it much later and the comparison becomes easier to pass, even though the model has done absolutely nothing to improve the output response. An interrupt delayed by unrelated work makes a poor reference for an absolute protection deadline.

The pulse also ends before the first recovery boundary by construction. If a qualification stage delayed the falling edge beyond that boundary, the CBC release drawn on the cover could move. I prefer rejecting that input in this small lab to quietly extending the picture into a case that requires the next counter event. The cost is that this example cannot evaluate a persistent fault or a succession of pulses.

## Three different repairs for three similar reports

In the [open route](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/31-hardware-trip/fixtures/open.csv), the event never reaches the latch. In the [inverted case](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/31-hardware-trip/fixtures/inverted.csv), the idle level already asserts it and the request is active again at the boundary. The short-pulse assumption describes the correctly polarized route. A check that merely asks whether the output is low during the pulse could pass that second case. Checking the onset against the expected edge exposes it. Finally the [missing action](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/31-hardware-trip/fixtures/flag_only.csv) leaves an OST indication with no low interval at all. The [tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/31-hardware-trip/tests/test_check.py) also reject an action simultaneous with ISR entry under the strict ordering requirement.

I would choose the [hold-until-review policy](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/31-hardware-trip/ADR.md) for this exercise when an unexplained event must stay visible as an inhibition. It costs availability after a nuisance event and demands a recovery owner. A recurring condition under CBC could instead produce repeated interruptions that an occasional observer barely notices. The choice depends on what repeated exposure means for the load. The [host lab](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/31-hardware-trip) lets us inspect that distinction while leaving electrical limits, propagation delay and actual gate behavior unresolved.

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/31-hardware-trip/src/trip.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/31-hardware-trip/tests/test_trip.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/31-hardware-trip/src/check.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/31-hardware-trip/README.md)

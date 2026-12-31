# Did the Math Accelerator Meet the Deadline?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![A faster average hides a write at 11 against a deadline of 10](cover.png)

*The candidate finishes sooner on average. It also delivers the second answer after the PWM needs it. I would keep both numbers on the first page of the review.*

## Where the stopwatch should stop

Suppose someone offers to shorten a division in a current controller. My first question used to be how many cycles the division took. For the TMS320F28377D loop in this series, I would start one line further down, at the write that hands the result to the PWM. What is the last instant at which that write can affect the intended pulse?

Part 05 separated the scheduler tick from the rate at which a particular channel runs. Part 11 added another boundary. In a shadowed compare scheme, the instant a processor writes a new value and the event that transfers it into active use can be different. Finish on either side of that event and two almost identical execution times can put the command in different switching cycles. The exact consequence depends on the load configuration and any later writes.

That gives a useful timing interval for an experiment. Start when the sample for this channel becomes available. Stop when the intended compare write has completed. Waiting to enter the routine counts. So does work between the divide and the write. A benchmark that starts at the first arithmetic instruction can be perfectly accurate and still leave most of my question unanswered.

## What the build tells me

The evidence that prompted this exercise is modest. A review of control firmware showed build support for FPU32 and the Trigonometric Math Unit, or TMU, together with an explicit single-precision divide operation. I have no matched before-and-after timing study, no confirmed instruction sequence for that calculation and no worst-case execution bound. In particular, I cannot attach a speedup to that project.

The name of the TMU makes division easy to overlook. In the [C28x compiler guide, SPRU514W](https://www.ti.com/lit/ug/spru514w/spru514w.pdf), sections 2.3.3 and 2.3.4 explain the link between TMU support and floating-point mode. Strict is the default in that guide. With TMU support and relaxed floating-point mode, the compiler can replace eligible run-time library operations, including floating-point division, with hardware instructions. TI also describes differences between the algorithms. Small numerical differences belong in the review.

There are two routes through the compiler documentation. For an ordinary expression I need its operand types, conversions, optimization context and the rules for automatic substitution. For an explicit intrinsic I would check its contract and availability in section 7.6.3. Inferring the floating-point mode of an entire application from one intrinsic would skip that distinction. I would follow each route into the final disassembly and check which library calls survived linking.

Part 19 complicates a comparison across builds. TI's [C2000 ABI migration guide](https://software-dl.ti.com/ccs/esd/documents/C2000_c28x_migration_from_coff_to_eabi.html) documents the change in `double` from 32 bits under COFF to 64 under EABI. A literal such as `0.8` in a C expression has type `double`. Where usual arithmetic conversions apply, mixing it with a float can change the precision of the calculation before assignment. A destination declared as float tells me very little about the intermediate work.

I would also keep the CLA assignment fixed. Asking the C28x to do an operation differently and moving work to the Control Law Accelerator change different parts of the schedule. A handoff introduces questions about sample identity, task release and when the consumer may read the result. If both changes go into the same trial, a faster write tells me little about which change helped.

## Four samples and two ways to lose

Open the [paired records](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/30-math-accelerators/fixtures/normal.csv). Each row represents one common input and the two pre-limit results associated with it. I made up every value and elapsed time. The point of using recorded decimal strings is to test a decision about evidence without asking a desktop Python interpreter to impersonate a C28x floating-point unit. The checker never times Python or predicts instruction latency.

The baseline takes 8, 9, 8 and 7 time units. The trial takes 4, 6, 5 and 5. In each row the budget is 10 from sample availability. I require a write strictly before the boundary, leaving a margin of 4 in the tightest trial row. This conservative convention avoids making a claim about the ordering of simultaneous events on silicon. The actual setup allowance would need its own evidence.

Now change a single field in the [late trace](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/30-math-accelerators/fixtures/late.csv). The second trial takes 11. The baseline mean remains 8.00 and the trial mean is 6.25. With a mean-only acceptance rule, the candidate still wins. The [checker](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/30-math-accelerators/src/check.py) prints `trial_min_slack=-1` and identifies tick 2. Time saved on the other three samples cannot be spent retroactively on that write.

This distinction also helps with a common disappointment in optimization work. A genuine reduction in execution time may leave the observed pulse exactly where it was. If both writes reached the same load event, the gain bought margin. That margin can be valuable even if the actuator never moves earlier. A report of margin and a report of reduced sample-to-actuation delay answer different engineering questions.

## The last decimal place can choose the next branch

Part 09 introduced a limiter. Here I use just its upper edge. A result greater than or equal to 0.8 enters the limiting branch. An absolute discrepancy of up to 0.000001 is acceptable only if both paths take the same branch. This is an invented review policy. It makes the comparison independent of whether the downstream display rounds both numbers to the same text.

In the [rounding example](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/30-math-accelerators/fixtures/rounding.csv), tick 2 pairs 0.7999998 with 0.8000000. Subtraction gives only 0.0000002. Even the maximum error printed for the entire run is unchanged from the passing case. The candidate alone enters the limiter. If a controller uses the limit decision to condition an integrator update, the next iteration could begin from a different state. This example flags that possibility without assuming a particular anti-windup implementation.

Why check the error as well? Two values far apart can both lie below the limit. A branch-only test would accept them. The [unit tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/30-math-accelerators/tests/test_check.py) deliberately change a value without crossing the threshold and also exercise equality, a nonfinite value and a baseline write exactly at the deadline. I want a failing test for the reference path too. Its label does not make it timely.

## Why the rows are paired

There is a subtle assumption in the first column. Tick 2 has to mean the same input, with the same entering state, on both sides. Sorting two duration lists and comparing their percentiles would throw that association away. Even two traces of equal length can be shifted by a sample. The checker detects a skipped number followed by a later row or a change of order. A missing final row needs an independent count. It has no way to discover that someone paired two unrelated values under one number.

There are two experiments I would keep separate here. In the first, restore the same controller state for every comparison. That isolates a local arithmetic discrepancy. In the second, let each version carry its own state forward while receiving the same sequence of external samples. That exposes accumulated differences. A mismatch in a later row of the second experiment may be an echo of an earlier decision. Calling it an independent rounding error each time would overcount the evidence.

The fixture answers only the first kind of question, and only at the level of supplied results. For a quick sensitivity check, read the trial value at tick 3 against the reference there. Both lie above the limit. Move either a little closer while keeping it on the same side and the decision holds. Subtracting 0.0000001 from the trial value at tick 3 still leaves it above the limit. Adding 0.0000001 to the original trial at tick 2 reaches the limit. Distance to a decision boundary belongs beside absolute error.

## What I would put beside a speed claim

The [exercise](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/30-math-accelerators) keeps its comparison narrow enough to audit by hand. I would expand a real evaluation in two directions. On the numerical side I would include values around both limits, small denominators, exceptional inputs and the controller state carried into subsequent samples. On the timing side I would match the binary, code placement, interrupt load and relevant PWM configuration to each record. A largest observed duration would still be a property of the covered cases.

There is a cost to the [decision to require agreement](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/30-math-accelerators/ADR.md). A tiny, harmless branch difference can reject a worthwhile optimization. I would reconsider the rule if a bounded difference in subsequent state and output were acceptable under a written control requirement. Until then, the row I want to see is the awkward one in the middle of the trace. It answers the two questions a build option leaves open. Did the calculation make the same choice, and did that choice arrive in time?

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/30-math-accelerators/src/deadline.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/30-math-accelerators/tests/test_deadline.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/30-math-accelerators/src/check.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/30-math-accelerators/README.md)

# Which PWM Cycle Gets the New Duty?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Two shadow writes straddle zero and load on different cycles](cover.png)

*Digital Power Control on the TMS320F28377D · 11. Delay the B write by 0.5 µs and the two compare values land a full period apart. If B already holds 320, its waveform could stay the same.*

## A failure that could leave no mark on a waveform

The host model prints the same compare pair twice, 545 and 320. In the first run the two values become active at 20,000 ns. In the second run the first becomes active at 20,000 ns and the second at 40,000 ns. The checker rejects that second pair. If the late module was already holding 320, what exactly failed?

The experiment asks whether two writes belonging to one calculation were eligible for the same load event. A constant baseline makes that a stricter question than whether the resulting waveform changed. It gives us a way to test a scheduling assumption even when the numeric output hides the mistake. It also sets a limit on what we can conclude from a failure. A missed scheduling condition alone does not establish a voltage transient.

After part 10 we have a source for the current reference. Part 09 took a 2 A request, a 1 A sample and a 4 V terminal measurement to a synthetic 4.5 V command. I want to keep that number intact while following it into the PWM time base. The question is when the peripheral can start using it.

## Count the modules before counting the edges

In a static review I could follow a logical channel to a pair of PWM modules. One leg held a baseline and the other used an adjustment. That is a useful starting point for a timing diagram. It leaves the physical terminal mapping and actual pin behavior unresolved.

On a single ePWM module, CMPA and CMPB provide compare events. To turn an event into a level you need the counter direction and the action-qualifier rules for the output. One event might clear an output while another triggers a conversion. Downstream dead-band logic can derive two related signals from a selected source. Counting two compare registers therefore tells you very little about the number of independent duty commands.

In the lab, A and B label **legs on separate modules**. Each gets one compare. Both counters run upward, both start at a common zero and both repeat with the same period. Each ideal output is set at zero and cleared on its up-count compare. Only interior compare values are used. This avoids having to settle event priority when a compare coincides with zero or period. No physical wiring follows from these labels.

For the device details I use the [F2837xD technical reference manual](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf), especially §§15.4–15.7 on the time base, compare, action qualifier and dead band. The counter-compare control register in Table 15-26 is worth keeping open. A shadow setting is only part of the answer. Which event transfers the value, and is synchronization involved?

## Check the clock before doing division

A surprisingly plausible period can come from an invalid clock chain. The [TMS320F28377D data sheet, §6.9.3.2.2.1](https://www.ti.com/lit/ds/symlink/tms320f28377d.pdf#page=65) gives a 100 MHz ceiling for EPWMCLK. Above 100 MHz SYSCLK, EPWMCLK must be half of SYSCLK. That rule applies before the local time-base dividers. A slow time base cannot repair an overclocked module upstream.

The assumed clock frequency and the selected divider in the reviewed code could violate this rule if both were in effect. The conditions actually in force were unverified. I left the frequency suggested by a comment out of the analysis. To resolve that question for a particular run would take evidence of the clock source and active divider settings from that run.

Here is an independent set of round numbers. Start at 160 MHz SYSCLK. Divide by 2 for 80 MHz EPWMCLK. Use local high-speed and regular division factors of 2 and 1 to obtain 40 MHz TBCLK. The input file stores decoded factors. A register encoding of zero need not mean a divisor of zero.

Each tick is 25 ns. With TBPRD set to 799 an up counter visits 0 through 799, so there are 800 ticks between zeros. The period is `(TBPRD + 1) / fTBCLK`, or 20 µs. Leaving out the extra count would place the predicted boundary 25 ns earlier each period. An up-down counter would require a different argument about endpoints. The `clock` row removes the first division. Although the local divide still produces a plausible 80 MHz time base, the checker stops at 160 MHz EPWMCLK.

## Turn volts into two counts

For this example only, take an ideal 16 V link and a baseline duty of 0.4. Each ideal leg switches between 0 V and the link voltage. The requested differential voltage is positive when the average voltage of A exceeds B. With the 4.5 V command the adjusted duty is `0.4 + 4.5 / 16 = 0.68125`. It fits the chosen range of 0.10 through 0.70. B remains at 0.4. Multiply by 800 and round down to get the two compare values. Both happen to be exact integers here.

As a cross-check, subtract the counts and divide by 800. Multiplying the result by 16 V returns 4.5 V. This closes the arithmetic under the assumed action rules. If the output were cleared at zero and set on compare, the meaning of the same counts would change. Dead time and polarity can further change the relation to the pins. Even a positive differential voltage does not establish a positive charging current, as part 03 showed.

The `link` case gives the normalizer zero volts. There is no duty to schedule in that case. I would prefer a separate failure here over silently substituting a small denominator, which could send the output straight to a clamp and make a missing measurement look like a valid large request. A positive bus reading can still be stale or implausible. The model only tests the arithmetic precondition.

## Draw the next zero for each write

In this experiment writes go to shadow storage and become active only at counter zero. Exactly one write arrives per module, and there are no synchronization loads, later overwrites or finite setup windows. A timestamp denotes completion at the module. The rule for a write strictly between boundaries is simple. Divide its time by the period, take the integer floor, add one and multiply by the period.

The `paired` row puts A at 18,250 ns and B at 19,750 ns. They have 1,750 ns and 250 ns left respectively. Both find the 20,000 ns boundary. In `split`, B completes at 20,250 ns. Its next zero is 40,000 ns. The write moved by 500 ns. The activation moved by 20,000 ns.

What about exactly 20,000 ns? Rounding a recorded timestamp to a tick can easily create that appearance. The `tie` row returns an unresolved ordering error. Assigning the write to either side would require more information than the timestamp gives us. Even a positive 250 ns allowance in this exercise is a mathematical difference, with no claim that an implementation can meet an electrical or peripheral timing requirement.

A unit test moves *both* writes past the first zero. Both then land at 40,000 ns and agree. A system requiring the earlier boundary needs a separate deadline check. The equality test alone cannot tell that both arrived late.

## What a common boundary buys

Immediate writes avoid waiting for a shadow transfer. They also allow a new compare to fall behind the current count after the counter has already passed it. Whether that matters depends on which event the output is waiting for. Waiting for zero gives the example a consistent compare for the entire cycle. It does nothing to prevent zero from occurring between two software writes.

TI’s [public buck header](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/source/buck/include/buck.h) includes a duty-update margin calculation near `BUCK_logDutyUpdateMargin`. I like the question it asks about time left before activation. In a two-module design I would keep a separate margin for each module along with the intended cycle, the command identity and both active values if observable. Equal frequencies alone leave phase unknown. A timer driving a control calculation at a familiar nominal rate supplies no proof of alignment.

If consistency across modules were mandatory, I would next examine coordinated load options, which registers participate and how the update is armed. A feature name would still leave the timing proof to be done. Here the small counterexample is enough. A completed calculation, a completed write and an active compare are three events. Even the last of them stops short of a measured gate transition.

[Lab](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/11-pwm-update) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/11-pwm-update/src/model.py) · [Fixture](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/11-pwm-update/fixtures/events.csv) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/11-pwm-update/tests/test_model.py) · [Decision](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/11-pwm-update/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/11-pwm-update/src/shadow.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/11-pwm-update/tests/test_shadow.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/11-pwm-update/src/model.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/11-pwm-update/README.md)

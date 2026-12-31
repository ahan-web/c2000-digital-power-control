# When Does a Sample Reach the PWM?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Read slack and write margin on a virtual clock](cover.png)

*I moved a read two ticks ahead of result availability. The PWM deadline report improved.*

The best-looking write margin in this exercise belongs to the run I would discard first. The code has eight ticks to spare before the PWM loads its compare value. It has also used a result two ticks before the new value is readable. The arithmetic can finish on time with the wrong input.

That contradiction is useful when reading a digital power example. An interrupt is a convenient place to start a stopwatch. It is a poor substitute for either end of the interval we care about. The analog input was already doing something before the handler began, and the output can remain unchanged long after the handler returns.

[Part 01](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/01-buck-basics) followed a duty request through an ideal buck. Here I want to attach a sample to that request. All ticks below are invented and share one clock. They have no conversion to a particular device’s microseconds.

## The first timestamp belongs to a request

Take a voltage channel on an analog-to-digital converter. A PWM counter reaches a compare value and issues a start-of-conversion request, often abbreviated SOC. A configured conversion needs a selected channel and an acquisition window. A trigger can also encounter a busy converter. A timestamp on the request alone gives me no observation of the instant the input stopped tracking.

During acquisition, the sampling network has time to approach the input voltage. At the end of that window the held value becomes the basis for conversion. The digital result still has to be produced and latched into a register. If the analog input changes while conversion is in progress, the register can become fresh in the digital sense while representing an earlier analog condition.

For this exercise I use the end of acquisition as the sample timestamp. That convention makes the age calculation reproducible. It leaves out aperture uncertainty, front-end settling and any analog filter delay. An error at the sampling capacitor will travel quite happily through a perfectly scheduled interrupt.

On the F2837xD, sections 11.3, 11.7 and 11.12 of the [technical reference manual](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf) are worth reading together. First identify the trigger and acquisition settings. Then look at the interrupt pulse position and the timing of the result latch. An early pulse can give the processor a head start. A read while the old result is still present can also produce an entirely plausible number, especially when the input barely moves between samples.

## Where the TI example spends its head start

There is a concrete example on a different C2000 family. In the F28004x DigitalPower SDK solution, open [buck_hal.c](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/f28004x/drivers/source/buck_hal.c) and follow the ADC trigger setup. The up-count match on CMPB generates SOCA. The voltage result has its own interrupt selection. Following the symbolic pulse setting to [buck_user_settings.h, line 156](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/f28004x/buck/buck_user_settings.h) resolves it to the end of the acquisition window.

Now follow the CPU path from [buck_main.c](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/f28004x/buck/buck_main.c) into [buck.h](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/source/buck/include/buck.h). In `BUCK_runIsr`, the counter observation at entry and the voltage read occupy different positions. The interval between a hardware pulse and a dependent read can include interrupt latency, entry instructions and independent work. A source listing can tell me where to look. To put a lower bound on that interval I would also need the selected build, instruction path and relevant clock relationships.

This is why I resist both easy conclusions about early interrupts. The early setting alone does not establish a stale read. Conversely, seeing several lines of C before the read gives me no guaranteed delay. The shortest path to the read is the one to check for freshness. For the write deadline I worry about the longest path. Optimizing away a little work at entry could help one check and hurt the other.

## The second timestamp belongs to hardware

A PWM compare register can have a shadow value waiting for a selected transfer event. With that arrangement software can finish a write while the current cycle continues using the active value. The transfer makes the new comparison eligible. A counter match and configured output action can occur later still.

The same TI HAL sets a period load for CMPA in its synchronous buck setup. In voltage mode the output action at zero and the up-count match on CMPA give the comparison a particular meaning. Follow `BUCK_logDutyUpdateMargin` in the loop header to see why the minimum remaining margin matters. A favorable average can conceal the one update that reached a boundary too late.

In the dual-output application behind this series, static configuration instead points to a zero-event shadow load. Its control path is timer-driven and uses separately collected results. I would carry over the question about the boundary and look up the answer again. Copying the example’s trigger and load positions into that path would produce a neat timeline for the wrong system.

TI’s [digital power lecture, slide 21](https://www.ti.com/lit/ml/sprb211/sprb211.pdf) offers another useful comparison. It budgets conversion and calculation ahead of a PWM reload and includes a PWM delay in a design example. Those assumptions help explain why the sampling point matters to a compensator. They are not a measurement of either code path.

## Reconstruct the shuffled rows

The small checker takes a file whose rows are deliberately out of order. It indexes the events by name and checks their causal constraints. The normal case gives this sequence when sorted by the virtual clock.

```text
tick     4      8     10     14     15     24     30     36
event  trigger hold  entry  ready  read  write   load   edge
```

At tick 10 the handler starts while conversion is still pending. The result becomes readable at 14. By the first dependent read at 15 the sample is seven ticks old, measured from hold at 8. The read has just one tick of slack relative to readiness. Age and slack answer different questions even though they end at the same instruction.

The write arrives at 24, leaving six ticks until load at 30. From hold to load the delay is 22 ticks. From hold to the candidate edge at 36 it is 28. If someone asks for “the latency,” I want to know which of those two endpoints will be used in the next calculation. The edge row is a proposed opportunity for a change. The exercise has no duty waveform, output override or transistor model to prove the edge occurred.

I made the two comparison rules deliberately asymmetric. Ready means the first tick at which reading is allowed, so equality passes. A write must arrive strictly before the intended load. A tie leaves no assured setup margin under this rule. Neither convention settles a real peripheral’s same-cycle arbitration.

## Two broken traces, two different repairs

The early file moves the read to 12 and the write to 22. The report is `read-ready=-2 load-write=+8 ticks` followed by `FAIL early read`. Moving the load later would buy even more write margin and leave the read wrong. One possible schedule would reserve the early instructions for independent work, then read only after validity is established.

The late file preserves the valid read at 15 and places the write at 30. The result is `read-ready=+1 load-write=+0 ticks` and `FAIL missed deadline`. The sorted display happens to print load first at the tie because of the row order. The deadline check uses the timestamps directly. Reversing the rows cannot rescue that write.

In a scratch copy, move only the late write to 29. The trace passes with one tick left. Now move the read back to 12 and the write out to 31. Both complaints should appear. A checker that stops after the first negative margin would leave the second defect waiting for another round of debugging.

In a repeating system a missed transfer can leave an older compare active. A later write might even replace the pending value before it ever takes effect. Counting exactly one extra cycle of delay requires more information about subsequent loads and writes. [Part 11](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/11-pwm-update) returns to that question.

For now I would keep four names beside every timing claim. Which sample was held, when was it first readable, which write used it and which hardware event could accept it? [Part 03](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/03-differential-output) adds a second leg. Even a perfectly timed pair of writes still needs a physical sign convention.

[Lab guide](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/02-sample-to-pwm) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/02-sample-to-pwm/src/timeline.py) · [Fixtures](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/02-sample-to-pwm/fixtures) · [Unit tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/02-sample-to-pwm/tests/test_timeline.py) · [Decision record](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/02-sample-to-pwm/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/02-sample-to-pwm/src/timeline.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/02-sample-to-pwm/tests/test_timeline.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/02-sample-to-pwm/src/timeline.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/02-sample-to-pwm/README.md)

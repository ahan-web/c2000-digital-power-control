# How Often Does Each Channel Run?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![A missing X update leaves 48 µs between visits while Y keeps its 24 µs cadence](cover.png)

*There is a tempting place to stop reading a timer initialization routine. You find the period, take its reciprocal and write a frequency next to the current loop. I would keep reading until I found the second update of the same channel.*

## Which two events belong on the ruler?

Part 04 asked which core could start the loop. Once that question is settled, a more subtle ambiguity remains. Two interrupts can arrive exactly on schedule while one channel does no work in the second interrupt. The processor can be busy throughout. Looking at a counter incremented on entry tells me very little about the time represented by a change to a particular integrator.

For this article I use one specific event. The channel reaches the point where its control state is updated. The next visit to that same point for that same channel ends the interval. Moving either endpoint to the timer request, the start of a conversion or the instant a duty takes effect would answer a different engineering question. All four events can move relative to one another.

That definition also tells me what to do with an early return. If a handler selects the right channel but an enable check bypasses the state update, I can count a dispatch and still record a missing update. If the state is deliberately frozen in that operating mode, I need a different expected schedule for that interval. A count without the mode can make an intended hold look like a timing failure.

## A period register and a stopped timer

Open TI's [F2837xD CPU timer support routine](https://github.com/TexasInstruments/c2000ware-core-sdk/blob/699b8c6aa190cf7430a36bdcf7f5b1ea2e928063/device_support/f2837xd/common/source/F2837xD_CpuTimers.c#L139-L169). In this version of ConfigCpuTimer, the frequency argument in MHz times the requested period in microseconds becomes an unsigned integer count. The function writes one less than that count into PRD and sets the prescaler for division by 1. It requests a reload, enables the timer interrupt and leaves the stop bit set. The start belongs elsewhere.

The counter description in the [F2837xD technical reference manual](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf), §3.8 and §3.17.2, helps explain the subtraction. On a running timer the count reaches 0 and the period value is reloaded on the following prescaled clock. For this setup, count PRD plus one timer clocks per steady interval. If a requested product has a fractional part, converting it to an integer can already change the period before any interrupt latency enters the picture.

I would check the clock source, actual divider and start path before using that arithmetic. Then I would follow the interrupt route into the build selected for each core. A timer interrupt enable can coexist with a masked interrupt farther along the route. A perfectly good vector can point at a handler that acknowledges the interrupt and performs no channel arithmetic at all.

Here is a pencil check using the exercise period and an assumed 80 MHz timer input. An interval of 12 µs corresponds to 960 clocks, so the register value would be 959 under this convention. Two visits to the same channel would be separated by 1920 clocks if two jobs alternate without interruption and the update offset within each tick stays fixed. That last number comes from the scheduler. You could change it by changing only the dispatch policy, leaving the timer setup untouched.

If a trace instead reported 12 µs between successive writes to one location, I would check the location before arguing with the arithmetic. A shared scratch variable may be written once per invocation and reused by the other channel. A per-channel state is a better witness, provided the update is observable even when its numerical value remains unchanged. Counting changes in value misses repeated writes of the same number.

## Follow the selector past the calculation

In a static review of a dual-core application, the useful clue was near the end of the CPU1 timer handler. A path through acquisition requests, measurement processing, control and reporting advanced a channel selector. The corresponding CPU2 handler retained the interrupt acknowledgment without that control work. A separate periodic path supplied a more general time count. Counting both cores or substituting that general count would give the wrong denominator.

This reading supports a conditional calculation. If N channels take turns, exactly one advances per tick and the update point stays at a fixed offset inside each tick, a given channel returns every N times the tick interval. A changing offset matters even with a flawless timer. Subtracting successive update times adds the new offset and subtracts the old one. A constant delay cancels. A changing delay appears as jitter.

An offset that cancels in this subtraction still matters to the sample's age. A late but perfectly regular calculation may repeatedly use an old result. This is why I keep a column for channel identity even when all I want at first is frequency. It lets me join the dispatch record to an acquisition record later without pretending the two clocks are the same.

## Remove one row and keep the slot numbers

The [host exercise](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/05-control-ticks) gives twelve scheduled opportunities numbered 0 through 11, spaced 12 µs apart. These are invented times for arithmetic on a laptop. X owns the even slots and Y owns the odd ones. Imagine an independent schedule marking each opportunity whether work succeeds or fails. In the regular trace X reaches the update at 0, 24, 48, 72, 96 and 120 µs. Y starts at 12 µs and finishes at 132 µs.

Before opening the [missing-row fixture](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/05-control-ticks/fixtures/missed.csv), predict the effect of removing slot 4. Do the following rows move up one place? They do in a spreadsheet. They keep their original timestamps and channel assignments here. That small distinction encodes a policy. A selector advanced only on completed calls could behave differently after a lost interrupt. The exercise leaves the schedule fixed so that a gap has an unambiguous owner.

Run `python3 -B src/ticks.py fixtures/missed.csv` from the exercise directory. The [checker](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/05-control-ticks/src/ticks.py) returns 1. It identifies X at slot 4 and prints `X 24->72 gap=48 expected=24 us`. Y still has six visits and a maximum interval of 24 µs. X has five visits spanning 120 µs. Dividing by its four observed intervals gives 30 µs, a number that describes none of those intervals.

The average does change in that example. For a stronger counterexample, keep every slot and move just the X update at 48 to 54 µs. Now its adjacent gaps are 30 and 18 µs. The mean is back to 24 µs, as is the nominal period, yet both intervals violate the schedule. The [tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/05-control-ticks/tests/test_ticks.py) also remove the last slot. With no following visit there is no long interval to measure. Only the known end of the observation window exposes the loss.

There is one more ambiguity in the missing row. The exact same CSV could result from a recorder dropping an event after the controller ran successfully. A separate sequence counter at the update point could help distinguish a capture gap from an omitted update. It would need a way to observe that counter independently of the failing record stream. In this exercise the missing update is injected by construction, so the distinction is known only to the person preparing the input.

## Put the interval back into the controller

Suppose an integrator adds a continuous-time gain times error times elapsed seconds on each visit. Under constant error a coefficient formed with 12 µs and applied every 24 µs gives half the intended accumulation per second. Before changing anything I would check whether the stored coefficient already includes the channel period. Multiplying a discrete coefficient by time a second time creates another scaling error. Neither correction follows from a comment about the timer.

A skipped visit raises a harder question. Multiplying the next error by the full gap assumes something about the unobserved error during that gap. Holding the previous command, freezing integration or rejecting stale feedback each changes the trajectory. The replay has no plant with which to rank those responses. It can tell me exactly where a fixed-period derivation lost one of its assumptions.

Processing every channel on every tick would reduce the deliberate spacing between channels. It would also put the sum of their work against a single deadline. Alternating spreads that work but gives each channel fewer opportunities. I would want worst-case execution times and permissible interchannel skew before choosing between them. No measured deadline margin, capture reliability or PWM synchronization follows from this static reading.

I would carry just one row into Part 06. At 72 µs, X ran again. Which voltage and current did that visit consume, and when were they acquired? Even a perfect answer to the scheduling question leaves both timestamps blank.

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/05-control-ticks/src/ticks.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/05-control-ticks/tests/test_ticks.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/05-control-ticks/src/ticks.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/05-control-ticks/README.md)

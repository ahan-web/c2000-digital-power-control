# What Did the Debugger Really Show?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![An event at slot 2 falls between display reads at 0 and 4](cover.png)

*The register window was one of the most useful tools I had for watching a running controller. To use that memory as engineering evidence today, I would want one more column beside every value. When was it captured?*

## A moving number is a good place to begin

I remember watching registers change during control operation in the Eclipse-based Code Composer Studio (CCS), using a dedicated hardware debugger. That view gave me something a source listing never could. A number was actually moving. If the immediate question was whether a piece of state ever changed, seeing two different values was a useful lead.

It is much harder to work backwards from two equal readings. A counter could have wrapped. A bit could have risen and fallen. A task might have written the same value twice using two different samples. The monitor might still be showing an older read. The set of possible histories gets larger as the interval between observations grows.

The available configuration gives clues about debug connectivity, real-time interrupt support and different emulation policies for a timer and a serial peripheral. It does not identify the probe I used, the exact CCS version or access mode, the refresh interval, or which peripherals actually continued in a particular session. I use the [CCS 12.8.0 guide](https://software-dl.ti.com/ccs/esd/documents/users_guide_12.8.0/ccs_debug-main.html#real-time-mode) as a documented example of the concepts.

## Four questions hiding in the word live

First, how did the debugger obtain the data? When supported, the debugger can read state while the program runs. The CCS guide also describes an access option that briefly halts the target, performs the access and resumes it. Those transactions have different implications for a timing-sensitive application. Seeing values refresh without pressing a halt button cannot tell me which sequence took place.

Second, what does a halt mean for the CPU? TI's [real-time debug introduction](https://downloads.ti.com/ccs/esd/documents/ccs_real-time-debug-introduction.pdf), pages 5–8, contrasts an ordinary stop with a real-time halt on the C28x. In the latter, selected time-critical interrupts can still receive service. Eligibility involves both IER and DBGIER. An interrupt must also actually arise and reach the core. A line enabling real-time debug in a program cannot prove that a particular handler ran.

Third, which peripheral clocks or counters kept advancing? A stopped foreground instruction stream is compatible with several answers. A serial transfer might progress while a timer appears stationary. A PWM counter may finish part of a cycle. If I choose the stopped timer as my only time reference, the most interesting interval in the investigation could appear to last 0 time units.

Fourth, when did the window request and present a new result? Continuous refresh is a display policy. The TI real-time debug introduction describes a configurable default interval of 500 ms for continuous refresh in the documented context. That example supplies neither the historical setting nor a sampling guarantee. Even with a known request interval, transport and read ordering can separate the acquisition times of values on one line. The window may display them later still.

## A stop can leave a PWM question open

The [F2837xD technical reference manual](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf), table 15-22, makes one distinction particularly concrete. The `FREE_SOFT` field in the ePWM time-base control register selects how the counter behaves on an emulation event. Its choices include stopping after the next increment or decrement, completing a cycle, or free running. A counter value read after a halt needs that context.

Part 31 gives a separate place to look for an output action. The manual describes EMUSTOP as a source for TZ6. Whether a particular PWM uses it and what the output does depend on the trip configuration. A counter frozen at a recognizable number tells me neither the downstream gate level nor the current through a load. I would never use a debugger halt as evidence of electrical isolation.

There is also a question of who made the access. Sections 3.11.1.2 and 3.11.1.3 describe access protection in the memory system. Success through a debug path is weak evidence for an intended CPU write. And before interpreting a register history I would check its read semantics. A register that consumes an entry on read would make the observer a participant. That is a reason to inspect the specific register description, without assuming such behavior for every status bit.

## Replay nine records with a perfect display

I gave the display every advantage in the [synthetic input](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/32-real-time-debug/fixtures/normal.csv). It reads instantaneously at slots 0, 4 and 8. There are no retries or transport delays. The event column is high only at slot 2 and it represents a fleeting level. Every displayed value is 0. The event survives in the slot record, which is why the [Python replay](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/32-real-time-debug/src/check.py) reports `unseen=[2]` even on a passing run.

A sticky indication like the CBC flag in Part 31 could change this outcome. If it remained set through the next read, the viewer could learn that at least one event occurred. A single bit cannot distinguish one event from several or locate the first edge between reads. A level, a latched indication and a count deserve different column labels.

Now compare slots 3 and 4. The foreground counter stays at 4 and the timer at 23. Serial progress moves from 33 to 34 and the PWM count from 43 to 44. At slot 5 the two moving counters advance again. The output `split=4,5` identifies the later end of each such transition. All counters here are invented progress markers. No particular emulation setting is inferred from their values.

In the [mixed read](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/32-real-time-debug/fixtures/mixed.csv), one field comes from slot 3 and another from slot 4. Matching foreground counts would admit the pair. Matching capture slots rejects it. That rule works here because I explicitly defined one slot as one atomic record. Giving two unrelated reads the same coarse timestamp on a real system would supply no such guarantee.

## A different refresh phase tells a different story

Try this on paper with the same nine records. Shift the first display observation from slot 0 to slot 2 and keep the spacing at 4. Within the window the display now reads slots 2 and 6. It sees the event once. Nothing changed in the controller, the pulse width or the rate at which the display asks for data. Only the phase changed. Two observers comparing notes could honestly report different experiences.

A repeated pattern can make the effect surprisingly persistent. If the event always occupies the same position relative to each refresh, watching for longer might add more copies of exactly the same observation. Running the viewer for an hour would sound like a stronger test. The extra time buys little coverage if the missing part of the cycle stays missing.

For a proposed pair I would ask a different question. Could a writer have updated one member while the reader was collecting the other? A sequence number sampled before and after a read can help only if the writer marks incomplete updates and the reader has a rule for rejecting them. A counter that increments once at the end of a long update can leave an apparently stable number around a partially written record.

## What I would keep from each view

The [quiet claim](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/32-real-time-debug/fixtures/quiet.csv) and [global freeze claim](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/32-real-time-debug/fixtures/frozen.csv) change the interpretation while preserving the underlying history. The [tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/32-real-time-debug/tests/test_check.py) reject both and accept a quiet claim after removal of the event. The distinction matters to me because a display can be working exactly as designed when the conclusion drawn from it is wrong.

For the trend questions of Parts 05 and 16, a live window is often where I would start. For ordering I would spend memory on a bounded history with a capture sequence, a known time reference and an explicit indication that each record is complete. A reader needs to detect an overwrite during a read. A writer needs a budget. The [design decision](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/32-real-time-debug/ADR.md) accepts those costs only when the order matters enough to justify them.

The [offline lab](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/32-real-time-debug) gives the record an ideal clock and the display an ideal read. Both can still miss an event shorter than their own sampling interval. The most useful addition to an observation may be a sentence about what could have happened between two rows. It keeps a genuinely useful debugging tool from carrying a claim it was never designed to prove.

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/32-real-time-debug/src/capture.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/32-real-time-debug/tests/test_capture.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/32-real-time-debug/src/check.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/32-real-time-debug/README.md)

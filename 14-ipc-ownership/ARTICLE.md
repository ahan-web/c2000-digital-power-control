# When Is an IPC Buffer Free?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![The second offer waits until A is released, one tick after the copy](cover.png)

*Two requests arrive together. The receiver has already copied the first one. The second still has to wait.*

At time 2 in a little interprocessor communication exercise, I know something the sender cannot know. The receiver has finished reading the slot. I wrote the schedule myself. If I let the sender reuse the memory right there, the example would work perfectly. It would also teach the sender to rely on information it does not have.

That one idle interval is the most interesting cost of the design. The reader finishes at 2, the acknowledgment arrives at 3, and the second request finally gets a turn. What should I do with that interval if the writer happens to be running in a control interrupt?

## Start with the direction of the write

Part 13 left us with a step request accepted by CPU2. To send a current reference to CPU1, the application needs to move information across a processor boundary. On the TMS320F28377D I find it useful to draw the path twice, once for the command and once for the return traffic. The words “shared RAM” are too vague for either drawing.

In the firmware I examined, one set of decisions assigns ownership of general-purpose shared memory. Directional message RAM provides another place to put data. For a command I mark which CPU writes the outgoing area and which CPU reads it. For a report traveling back I reverse the roles and identify the other area. Boot synchronization belongs on a separate line. Knowing that two processors reached a startup barrier tells me nothing about whether either has finished reading a particular operating request.

On the send side I look for the previous flag, the information describing the command, its destination channel and length, the payload copy and the notification. On the receiving side I follow the interrupt into dispatch, look for the last use of the original storage and then locate acknowledgment. A read of the header is an especially tempting place to stop looking. It may be followed by an entire body copy, or by a call that hands a pointer elsewhere.

This was a static review. It gave me places to ask about overlap between a main loop and an interrupt. I have no evidence of a particular collision or a measured maximum wait. That is why the exercise uses an explicit schedule instead of pretending to reproduce the timing of those paths.

## What exactly did the other processor acknowledge?

[TI's F2837xD technical reference manual, chapter 7](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf) describes IPC flags, status and acknowledgment. In the flag exchange, acknowledgment clears the corresponding flag and status bits. The application decides what work must precede that action. The hardware cannot follow a pointer someone saved for later.

There is a compact example worth reading from both ends. In the pinned C2000Ware [CPU1 source](https://github.com/TexasInstruments/c2000ware-core-sdk/blob/699b8c6aa190cf7430a36bdcf7f5b1ea2e928063/driverlib/f2837xd/examples/dual/ipc/ipc_ex3_basic_sysconfig_c28x1.c#L134-L145), the sender issues a command, waits for acknowledgment and reads the response. In the [CPU2 interrupt handler](https://github.com/TexasInstruments/c2000ware-core-sdk/blob/699b8c6aa190cf7430a36bdcf7f5b1ea2e928063/driverlib/f2837xd/examples/dual/ipc/ipc_ex3_basic_sysconfig_c28x2.c#L126-L172), the receiver checks data, sends a response, acknowledges the IPC flag and acknowledges the interrupt group. Here the command goes from CPU1 to CPU2. I am borrowing the questions to ask about ordering, even though our step request travels the other way.

Consider how many meanings can hide in the word “done.” The receiver may have finished copying. It may have produced a result saying the data failed a check. It may have acknowledged the interrupt group so further interrupts in that group can be serviced. A failed check and a perfectly valid buffer release can coexist. I would never infer the result of that check by counting how many slots were free.

For the [host exercise](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/14-ipc-ownership) I chose one narrow meaning. A matching ACK after the receiver's private copy lets the writer reclaim the slot. Nothing downstream retains a reference to the original. If I change the consumer to hold a pointer instead, the release point must move to its last use or I need a different arrangement for ownership.

## Let two requests compete for one slot

The [burst table](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/14-ipc-ownership/fixtures/burst.csv) describes one direction. A tag such as `1.B` combines a session number with a request label. B can represent the step we followed from the host. The tag, private copy, timing rules and reset policy are inventions for this exercise. The IPC flag itself does not carry that history.

At tick 0 the scheduler offers A and then B. Equal times are resolved in file order. The model serializes all offers. A busy check alone cannot enforce mutual exclusion between a main loop and an interrupt. A gets the slot. B gets a busy indication and stays with its caller. At tick 1 a poll finds A outstanding. The receiver copies A at 2 and acknowledges it at 3. The caller tries B again at 3, after the release. The receiver copies B at 4 and releases it at 5.

The [model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/14-ipc-ownership/src/slot.py) prints `publish 1.A | busy 1.B | copy 1.A | release 1.A | publish 1.B | copy 1.B | release 1.B`. That second offer is essential. The set of deferred tags in the checker remembers which requests still need a retry. It stores no payload and cannot send anything by itself. Delete the last three rows and the checker reports unfinished work, even though the slot is empty.

An empty slot looks like a natural end condition. In a design where the caller keeps rejected work, that condition can equally well describe a request quietly abandoned upstream.

## Three ways waiting can go wrong

I gave the example two independent limits. A release can take up to 3 virtual ticks from publication, inclusive. The second unsuccessful poll exhausts the polling budget. These small integers make the distinction easy to see. Neither is a device specification.

In the [late case](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/14-ipc-ownership/fixtures/late.csv), the copy is complete by 2, yet the acknowledgment at 4 fails with `late ACK 1.A age=4`. Moving it to 3 makes the run pass. If I were investigating the delay, I would now want to know how much time passed between the last read and the signaling operation. Making the copy faster may buy nothing.

In the [polling case](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/14-ipc-ownership/fixtures/spin.csv), two unsuccessful checks happen at time 1. The checker reports `poll budget exhausted slot=1.A` while the age is still within bounds. A loop count is a poor substitute for elapsed time. More importantly, running out of patience cannot make an occupied slot available. The checker stops without publishing B. A design that continues after a wait counter expires needs a separate proof that the storage is safe to reuse.

In the [restart case](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/14-ipc-ownership/fixtures/reset.csv), the new session reuses the letter B. Both copies have completed in their respective sessions. An old reply arrives while the new B is outstanding. The diagnostic is `stale ACK 1.B slot=2.B`. Matching the letter alone would have released the wrong request. The model assumes reset invalidates outstanding work and establishes a fresh session. A real pair of processors would need to agree on that transition and ensure old readers had stopped before reclaiming memory.

## Where to spend the wait

Polling a single slot can be reasonable when the producer has time to spare and the consumer can always run. If that same send is reachable from a time-critical interrupt, a slow peer can consume the margin meant for the next sample. In the exercise I return busy and make the caller responsible for resubmission. The cost shows up as extra state at the caller and the possibility of starvation. I have no bound on how soon a caller gets another turn.

A queue with several slots can absorb a burst. It costs memory for payloads and bookkeeping, a rule for ordering and recycling entries, and a decision about what to do when the queue fills. It also makes it easier to deliver a perfectly preserved command after the step that needed it has expired. The [decision record](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/14-ipc-ownership/ADR.md) and [tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/14-ipc-ownership/tests/test_slot.py) keep the smaller design so those costs are visible before adding capacity.

The next time I see a cleared IPC flag, I want two entries beside it. One identifies the transfer. The other says what the receiver promised to finish before clearing it. Even with both entries, I still cannot fill in the current reference used by the next control calculation. Part 15 starts in that gap.

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/14-ipc-ownership/src/slot.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/14-ipc-ownership/tests/test_slot.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/14-ipc-ownership/src/slot.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/14-ipc-ownership/README.md)

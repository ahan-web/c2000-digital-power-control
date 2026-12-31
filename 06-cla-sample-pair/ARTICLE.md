# Did the CLA Collect a Matching Pair?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Voltage at 100 µs and current at 102 µs reach one read at 109 µs](cover.png)

*At 109 µs the voltage and current occupy the right slots. The voltage sample is 9 µs old. The current sample is 7 µs old. Would you let a controller use them together?*

## Start with the read

These times come from a synthetic replay. I chose them because they force a decision that a tidy array of measurements can hide. One index identifies a channel. It says nothing about how many conversions have passed since either entry was replaced. Reading the two entries in adjacent instructions might narrow the time between reads while leaving the interval between acquisitions unchanged.

Imagine calculating terminal power while current is changing sign. Positive current in this series enters the positive battery terminal. A new voltage multiplied by a current from before the reversal can give a plausible magnitude and the wrong sign for the intended instant. Both conversions could be accurate individually. An error in pairing survives any improvement to their individual resolution.

The channel schedule from Part 05 supplies one timestamp, the consumer's visit. I want two more from the acquisition side and a way to associate each with the intended request. Before designing those tags it helps to ask what a Control Law Accelerator task actually promises when it finishes.

## 8 vectors, 2 enabled tasks

TI's [F2837xD CLA and ADC example](https://github.com/TexasInstruments/c2000ware-core-sdk/blob/699b8c6aa190cf7430a36bdcf7f5b1ea2e928063/device_support/f2837xd/examples/cpu1/cla_adc_fir32/cpu01/cla_adc_fir32_cpu01.c#L323-L414) makes a useful reading exercise. Look first at the Flash build path that copies CLA code into its run region. Follow the initialization of the two directions of message RAM and the waits for completion. Then find the local shared memory blocks selected for CLA program use. The linker placement, the copy and the memory configuration each answer a different question about whether an instruction can run where expected.

Keep going past the assignments to all 8 task vectors. The enable mask selects tasks 7 and 8. The CPU [forces task 8](https://github.com/TexasInstruments/c2000ware-core-sdk/blob/699b8c6aa190cf7430a36bdcf7f5b1ea2e928063/device_support/f2837xd/examples/cpu1/cla_adc_fir32/cpu01/cla_adc_fir32_cpu01.c#L259-L263) during setup. The example selects an ADCA interrupt as the trigger for task 7. In the [assembly implementation](https://github.com/TexasInstruments/c2000ware-core-sdk/blob/699b8c6aa190cf7430a36bdcf7f5b1ea2e928063/device_support/f2837xd/examples/cpu1/cla_adc_fir32/cpu01/fir32.asm#L118-L228), task 8 clears the delay line while task 7 reads an ADC result and performs the filter calculation. A list of vector addresses alone would have been a poor description of this data path.

The [F2837xD manual](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf), §§6.2–6.3, also separates task execution from access to shared resources. Arbitration can determine which access proceeds first. It cannot tell a reader whether two independently produced values describe one acquisition epoch. Even two successful reads of stable locations leave that question open.

There is another striking contrast in TI's [F28004x buck task source](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/f28004x/buck/buck_clatasks.cla). Under a build condition a CLA task calls the control routine itself. That file illustrates a possible division of labor on another device family. It gives no reason to presume that a CLA present in a different application runs its current regulator, or even that the conditional call made it into a given build.

## A task can finish while a pair is incomplete

In the acquisition path I reviewed statically, the CPU retained the control calculation. The CLA side had separate work for voltage and current from external converters. There were program and data roles for local shared memory, code and constant copies, and message storage in both directions. I could follow the intended placement. I could not establish the validity of the first data simply from those declarations or import the initialization waits from TI's example.

A software request started work. A completion interrupt handler acknowledged service and requested the other task. Inside the acquisition work, a converter BUSY condition and a receive FIFO condition guarded different parts of the read. One concerned conversion progress and the other concerned available serial data. After a read, a multiplexer selection helped choose the result slot. Meanwhile the CPU could already be preparing a request for another channel.

This is where I would draw a line between the requested multiplexer position and the identity of the returning sample. Writing a new selection does not relabel data already in transit. A task completion can witness the end of a piece of software without certifying which request produced the bytes it saw. I found no basis to quote a bound on that wait or a measured skew. The following tags are my way of making the missing evidence explicit in an independent model.

## Give the FIFO heads a deadline

In the [exercise](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/06-cla-sample-pair), each queue entry carries a channel, a generation number and an acquisition time on one virtual clock. A generation identifies one requested pair for that channel. Equal numerical measurements can belong to successive generations. Conversely, reading the same generation twice cannot establish a fresh acquisition even if the read time changes. The replay needs no amplitudes to test that distinction.

At each decision the [replay code](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/06-cla-sample-pair/src/pairs.py) consumes at most one entry from each queue. Each must match the requested channel and generation and be newer in generation than the last published pair for that channel. Both ages must lie between 0 and 12 µs inclusive. Their absolute acquisition-time difference must be at most 3 µs. These are deliberately small synthetic budgets, with no claim about acceptable errors in a physical system.

The opening pair passes. Voltage acquired at 100 and current at 102 give ages of 9 and 7 µs at the read, with 2 µs of skew. The next request accepts 111 and 114 at 121 µs, exactly on the skew boundary. A pair can also have 0 µs of skew and be far too old. Moving both acquisition times earlier by the same amount leaves the skew test unchanged.

How might a skew budget acquire physical meaning? Assume, just for this calculation, that the magnitude of the current slope is at most 0.04 A per microsecond throughout an interval. Referring a current sample to the voltage acquisition time could then cost up to 0.12 A at 3 µs separation. Referring that same current to the later control read can cost more. The 7 µs age in the opening example would allow a difference of up to 0.28 A under that assumption.

That calculation has a narrow use. It links a slope bound, a time interval and a possible current error. It says nothing about the voltage error or whether the assumed slope holds during a transient. A steep edge can make a pair unacceptable even when the queue logic works exactly as intended. This is why I would derive a budget from the quantity the consumer needs before optimizing task order.

## Read the rejections in order

Run `python3 -B src/pairs.py fixtures/faults.csv` on the [fault table](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/06-cla-sample-pair/fixtures/faults.csv). After one publication the current queue is empty for Y. The next X request finds an already published current generation. Then Y receives voltage tagged X. This models a response from an earlier multiplexer selection, although the tag alone establishes only a channel mismatch. Later a pair acquired at 146 and 152 µs is individually young enough at 157 µs, yet fails with 6 µs skew. The final voltage is 14 µs old. The model rejects 5 requests and the process exits 1.

The first failed check wins. An old duplicate can violate both generation and age rules. A stalled label means only that no entry was available at that decision. The [boundary tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/06-cla-sample-pair/tests/test_pairs.py) include a future timestamp and a queue with another channel waiting behind its head. They help distinguish a decision about the available evidence from a diagnosis of why a converter might be late.

A single task waiting for both inputs would simplify the handoff and make the faster path wait for the slower one. Separate tasks leave more decisions at the join. Here I discard even a valid half when its partner fails. That bounds work per decision and can waste useful samples. Waiting or searching deeper would change both the loss policy and the worst-case time. I have no measurements that would rank these choices.

A reader tempted to reuse a good half can try a smaller thought experiment. Leave the voltage from Y in its queue when current stalls. On the next X decision that voltage now blocks the front of the queue. Searching past it could rescue X, but then a later Y decision must distinguish the held voltage from a new one. A spare buffer alone has moved the problem from availability to identity.

The replay assumes the tags themselves are trustworthy and a published pair can be read coherently. Deriving acquisition times from a real source, handling counter wrap and keeping a producer from changing half a pair during a read are separate design problems. Part 07 takes the next step with a pair already accepted. What physical quantity does each code represent?

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/06-cla-sample-pair/src/pairs.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/06-cla-sample-pair/tests/test_pairs.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/06-cla-sample-pair/src/pairs.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/06-cla-sample-pair/README.md)

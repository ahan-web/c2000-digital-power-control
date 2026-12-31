# Which Firmware Pair Can Boot After an Interruption?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![A partial record at cut 8 leaves J and K selected. Only the seal at cut 9 selects M and N.](cover.png)

*CPU1 has finished verifying its new image. CPU2 still has the old one. If I had to write a recovery rule on the whiteboard, the first thing I would erase is the word “latest.”*

## The gap between two good images

Imagine a change to the way two processors exchange a control reference. In the old pair the receiver treats a field as a value. In the new pair the same field is an index into a table. Each sender can work perfectly with its intended receiver. Both program images can compare word for word with their respective files. An old receiver paired with a new sender can still give a perfectly ordinary number the wrong meaning.

This is a hypothetical example of a problem that starts where Part 14 left off. An acknowledgment can tell me that another CPU saw a message. Before I trust the exchange, I also need to know which two programs agreed on the meaning of that message.

Parts 22 through 24 followed one image through reception, placement and a flash operation. Part 25 of *Digital Power Control on the TMS320F28377D* takes a different unit of recovery. I want to recover a pair that was meant to work together, even if the last update ended between two otherwise successful operations.

I worked on an Ethernet update bootloader. In the application code I reviewed, I could trace a request to boot CPU2 and a comparison of software versions across the two CPUs. I cannot establish whether the updater handled both images, kept a spare copy or implemented rollback. The recovery scheme below is a design exercise.

## What the boot request can tell me

The first distinction is between getting the second CPU to start and getting two applications to agree that they are ready. The [F2837xD technical reference manual, SPRUHM8K §§4.3, 4.6 and 4.10.8.2](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf) describes CPU2 boot options and the conditions for accepting boot commands through interprocessor communication, or IPC. In particular, the ROM command path in Table 4-41 depends on CPU2 being in Wait Boot. A configured flash boot is a separate case. I would check the boot configuration before interpreting the absence of a command.

Now suppose I found a successful boot request in a trace. I would still want to see which application responded, whether its peer recognized it and whether the response belonged to this attempt. A reply left over from an earlier startup is particularly unhelpful when the same image is being tried again.

TI's [serial flash programming example, SPRABV4I §§5.1.2–5.1.3 and 6.2.4](https://www.ti.com/lit/an/sprabv4i/sprabv4i.pdf) gives the two CPUs separate kernel responsibilities and verification operations. Tables 5-3 and 5-4 are useful places to compare who does what. This is an SCI example. It provides a public comparison for the division of work without telling me how the Ethernet bootloader was built.

There is a physical reason to take the gap between operations seriously. Each CPU has its own flash bank, and the two share a pump for erase and programming, as described in §3.12.14 of the manual. The [Flash API guide, SPNU629A §3.5.2](https://www.ti.com/lit/ug/spnu629a/spnu629a.pdf) describes a comparison over a specified range. Neither resource ownership nor a successful comparison says which two images should become active together.

## Give the old pair somewhere to live

I will call the previously confirmed images J and K, in CPU order. The proposed replacements are M and N. These letters are invented identities. The compatibility list contains exactly J+K and M+N. I have deliberately left M+K out. A different project might support that combination after testing it, but a recovery routine should not have to guess.

For this exercise I assume the old pair stays intact while the candidate is being prepared. I also assume a small persistent record can be recognized as empty, partial or sealed. Those assumptions are expensive. The device having two CPU banks does not imply that either one has room for a second application. The ability to recognize a torn write would require its own storage design and evidence.

The rule is to keep selecting the old pair until a new record is sealed. When the old pair is unavailable the alternative is to wait in recovery. A trial starts the candidate for a limited exchange before confirmation. It has no authority to resume control. This distinction allows me to test a pair without first promising to choose it after a reset.

## Interrupt every transition

The [host model](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/25-dual-core-recovery) takes the [event list](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/25-dual-core-recovery/fixtures/cuts.json) and places an imaginary reset before the first event and after every subsequent one. Each reset is a separate experiment. If one restart gets no reply, that does not prevent us from studying a later cut in a different run.

The first four events receive and verify M, then receive and verify N. At cut 2 the first verification has succeeded. Choosing the newest verified image independently on each side would now give M+K. The previous record still selects J+K. At cut 4 both checks have passed, but we have yet to see the candidates exchange a single message.

Event 5 admits the candidate to trial only after both checks and the compatibility lookup. Events 6 and 7 record the trial responses from CPU1 and CPU2. At cut 7 both responses exist in the interrupted attempt. If we reset there, we lose that progress. A pair that just demonstrated readiness can still lose the selection to the previous pair.

Event 8 begins a new record. This is the point at which I most want to interrupt the design. The candidate has passed every application test in the model, and some persistent evidence of it now exists. The record is still partial. Only event 9 seals it.

The [replay code](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/25-dual-core-recovery/src/recovery.py) asks for fresh replies after each reset. The [normal case](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/25-dual-core-recovery/fixtures/cuts.json) produces the following line.

```text
PASS 0=J+K 1=J+K 2=J+K 3=J+K 4=J+K 5=J+K 6=WAIT 7=J+K 8=J+K 9=M+N
```

The interesting entry is 6. The old pair is still selected, but only J answers on that restart. Waiting is the expected result. PASS means the report described the decision correctly. It would be a mistake to count ten successful starts.

## Why I vary the replies as well as the record

In the [torn-record case](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/25-dual-core-recovery/fixtures/torn.json) I give the imagined restart at cut 8 replies from M and N. I also give it an optimistic report claiming M+N. The result is `FAIL cut=8 record=partial expected=WAIT claimed=M+N`. Even two matching candidate replies cannot complete an interrupted commit. Their identities disagree with the pair the record still selects. If J and K had answered, the decision at that same cut would have been J+K.

The other failures need less imagination. At cut 2 a report claims the mixed pair M+K. At cut 6 a report claims J+K despite the silence from the second CPU. The [tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/25-dual-core-recovery/tests/test_recovery.py) go one step further and return the old identities after the seal. Waiting is still the right answer. The direction of the mismatch makes no difference.

In the file, replies are fresh by construction. An actual implementation would need evidence tying each response to a particular boot attempt and to the intended images. Two version strings alone cannot do that. The compatibility list also needs an owner who can explain which interface changes were tested. Nothing in a flash comparison supplies that knowledge.

## The price of going back

Keeping a previous pair buys a local choice when an update stops early. It costs space for both images and a way to protect the old selection while writing the new one. A minimal recovery environment could use less space and require a new transfer instead. That makes the time to recover depend on access to a working sender and receiver. The test with no previous pair illustrates the cost in decisions. Every cut before the seal waits.

I would want storage limits, reset behavior and a policy for repeated failed trials before choosing between those approaches. This experiment covers individual boundaries and one explicitly partial record. It cannot tell me how a physical write fails, whether the selector itself survives or how long recovery takes.

The most useful result is a way to read a restart report. Which pair was selected from persistent evidence? Which two programs answered on this attempt? If the answers differ, the model waits. Even when they agree, the result says only that the two software identities met the exercise's conditions. Permission to energize a power stage requires separate evidence.

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/25-dual-core-recovery/src/recovery.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/25-dual-core-recovery/tests/test_recovery.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/25-dual-core-recovery/src/recovery.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/25-dual-core-recovery/README.md)

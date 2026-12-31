# Can Flash Be Updated While Code Is Running?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![A RAM interrupt handler reads a constant from the busy bank at tick 7, before ready at tick 9](cover.png)

*The interrupt handler is in RAM. So is the function it calls. The instruction that gives me pause is a perfectly ordinary load from a table.*

## A read that disappears from a call graph

Suppose an update program keeps a small status display alive. An interrupt arrives while flash programming is in progress. The handler selects a short message by index and returns. Every function on the call graph has been moved to RAM. Where did the characters come from?

A constant table might still be in the bank being programmed. In that case the CPU can fetch its instructions exactly where I intended and still try to read from a place it must leave alone. I would like a review to catch that conflict even if the display happened to stay quiet throughout a demonstration.

Part 22 stopped at a received image. Part 23 asked which instructions had evidence of execution in RAM. In Part 24 of *Digital Power Control on the TMS320F28377D*, I draw a time interval around a flash operation and look at everything the writer can read inside it.

I worked on receiving firmware over Ethernet. In the application I could identify flash initialization and the placement of RAM functions. I do not have the update kernel's link map or a record of the Flash API version, error handling or verification it used. The display and the failure below are invented. They let us examine a restriction that can be quite hard to see in a successful transfer.

## How long does the restriction last?

A call has a beginning and an end that fit neatly in a source listing. A flash operation has a different lifetime. The CPU can issue work to the flash state machine and get control back while that machine is still busy. One of the first things the CPU may do is fetch the next instruction in the caller.

The document I am using is TI's [F2837xD Flash API v1.54 reference, SPNU629A §2.3.3](https://www.ti.com/lit/ug/spnu629a/spnu629a.pdf). It describes the restriction on instruction fetches and data reads from the affected bank or OTP during erase or programming. It explicitly includes the application code calling the API and any interrupt handlers that execute. The waiting code matters for the same reason. An interruptible API still leaves the designer responsible for the memory references made during the interruption.

This changes how I read a map. I mark the API, then the return address, then any routine that can run while the state machine is busy. For an interrupt I follow the vector path, helper calls and data references. A switch can introduce a branch table. A diagnostic can introduce a string. A compiler can turn a small expression into a library call. The linked output and generated instructions can answer questions that a list of source functions leaves open.

There is also a difference between an interrupt that never occurred in a trace and one that cannot occur in the interval. An event log helps me find counterexamples. I would need a separate argument about reachability to call the list complete.

## Two banks and one pump

I find it useful to sketch two CPU columns with one shared resource between them. The [F2837xD technical reference manual, SPRUHM8K §§3.12.4 and 3.12.14](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf) describes a dedicated flash bank for each CPU and a common flash pump. Erase and programming require exclusive use of that pump. The other CPU can still execute from its own bank.

That gives me two questions to ask at the top of a trace. Is the writer targeting its own bank? Does it hold the shared pump exclusively? A positive answer to the second question gives the writer no new right to program the other CPU's bank. The fact that the two images have separate storage does nothing to create a second pump either.

For the exercise I call the banks A and B. These are labels on my sketch. The API guide's §3.2.1 describes one bank per flash memory controller, so these letters should never be read as API bank arguments. The model takes one writer and assumes its declared ownership lasts for the entire operation. It does not simulate arbitration between cores.

## A clock, an error code and a length

Before looking at the data I would check the assumptions under which the flash controller was initialized. Section 3.1.1 of the API guide ties initialization to the system clock frequency. It calls for reinitializing the API if that frequency or the flash wait-state setting (RWAIT) changes. My example uses a flag saying this review took place. It contains no recommended clock setting.

The error-correcting code, or ECC, introduces another boundary. Section 3.2.3 distinguishes modes in which the API generates ECC from modes in which the caller supplies it. The grouping of data into 64-bit units matters for ECC. A transport fragment can end in the middle of one of those units. Knowing the fragment length and checksum would still leave me asking how the image was assembled and which mode was used.

Finally, the size field for a data comparison deserves a unit in its name. Section 3.5.2 defines the length for `Fapi_doVerify` in 32-bit words. A pair of such words spans 64 bits. Passing a count copied from a table of 16-bit words would double the intended span. The opposite mistake is to declare too few words. Then the comparison can succeed on a prefix and say nothing about the tail.

The exercise uses a supplied ECC review flag and compares data words. The declared count defines the comparison. Shorten that count and both arrays together and the checker has no independent image length to expose the omission. It does not calculate ECC or read the ECC memory space. Those limits matter when interpreting a pass.

## The offending row is at tick 7

In the [local exercise](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/24-flash-execution), all ticks and values are synthetic. The [clear case](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/24-flash-execution/fixtures/clear.json) puts a manager in bank A at tick 2. CPU1 issues a command at 3. The API, caller and wait path are in RAM. An interrupt appears at 6, a table read at 7 and a helper at 8. The state machine is ready at 9. The manager can appear in A again at that boundary under the convention of the model.

The [checker](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/24-flash-execution/src/window.py) uses the interval `[3,9)`. It includes the issue tick and excludes the ready tick. This is a choice about ordered events in a file. It makes no claim about hardware cycle timing. Verification follows at 10 and acceptance at 11. With the expected and returned words both equal to `[37, 81]`, the result is `PASS CPU1 bank=A busy=[3,9) verified=2 words32`.

In the [constant case](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/24-flash-execution/fixtures/constant.json), only the table's region changes. The result is `FAIL tick=7 table reads busy bank A`. The instruction locations, pump holder and data comparison still look good. A review based entirely on function placement would have missed the one row that changed.

Three other edits answer different questions. Listing both CPUs as owners fails the pump check. Moving acceptance to tick 8 puts it before completion and comparison. Changing only the last returned word gives `FAIL word[1] expected=81 read=80`. The [tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/24-flash-execution/tests/test_window.py) also reject a missing writer path and a shortened verification range. No outcome here describes a physical failure mode of a particular board.

## Which part should stay resident?

I can make the dependency review smaller by loading a self-contained programming kernel into RAM. That requires space for the code, its data and a handoff before programming. TI's [bootloading guide, SPRUJH3 §§3.2 and 4](https://www.ti.com/lit/pdf/sprujh3) gives context for that arrangement. A smaller RAM worker with a resident flash manager saves some of that space. Then the boundary deserves special attention. Returning to the manager one call too early is enough to put an instruction fetch back in the busy bank.

For this exercise I keep the manager outside the interval and require the listed writer accesses inside it to use RAM. That deliberately narrow rule makes the table easy to challenge. It cannot discover an omitted reader. Nor does a ready indication guarantee a good result. I still need final status and a comparison over the intended range before reporting that this programming operation succeeded.

Even that report has a small scope. It describes one operation for one CPU. If power disappeared between that report and the corresponding work on the other CPU, which two images would meet at the next boot?

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/24-flash-execution/src/window.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/24-flash-execution/tests/test_window.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/24-flash-execution/src/window.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/24-flash-execution/README.md)

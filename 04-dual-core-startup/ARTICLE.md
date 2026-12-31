# Which Core Can Start the Loop?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![CPU1 enable and CPU2 readiness converge before first use](cover.png)

*Two projects contain the same call near the end of startup. I can account for the task behind it in only one of the two links.*

If I start at the shared entry point, it is tempting to draw two identical arrows from that call. Each would lead to a task, then a completion interrupt, then a useful measurement. The second arrow is where I run out of evidence.

The [TMS320F28377D product description](https://www.ti.com/product/TMS320F28377D) lists two C28x CPUs and two Control Law Accelerators, or CLAs. That makes a symmetric design possible. To show that a particular program uses such a design I would need to account for an executable task, accessible memory, setup and a trigger on each side. A common function call is a good reason to start that search.

After [Part 03](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/03-differential-output), we have two output potentials to keep straight. Here there is another pair of objects it would be easy to match by accident. Two processors and two power legs do not imply one processor per leg.

## Which image did I just read?

In the application that prompted this series, the two builds share entry code and select different bodies through preprocessor conditions. Following the timer handler in the control build leads to acquisition work, feedback processing and a possible update of a pair of PWM modules. In the peer build the same route through the source does not contain that control calculation. The peer has host communication and operating-state responsibilities of its own.

I start a review with a column for each image. In each column I record the active CPU selection, the linker command file, the objects included in the link and the sections that hold code and data. It is surprisingly easy to find a perfectly good file for a configuration that the build excluded. A directory labeled Debug can also contain a link intended to load from flash.

A saved linker map helps answer which sections were placed in that particular link. In this case the dates on saved maps and some available source files differ. A later file timestamp cannot tell me whether the relevant lines changed. Nor can it prove the source produced the saved map. I use those artifacts for separate questions and leave the identity of the deployed image open.

| Evidence | Narrow conclusion |
| --- | --- |
| Selected source branch | The build is intended to include this behavior |
| Link map | This link placed a particular object or section |
| Copy path | Code exists to prepare the run location |
| Ownership and enable settings | The intended consumer has a configured route |
| Execution record | Needed to show the route was actually taken |

## Follow the run address before the interrupt

Consider a routine with a load location in flash and a run location in RAM. A map can show space for both. The CPU or accelerator still needs the right contents at the run location before execution. I look for the startup transfer, its size and the point at which the destination becomes usable. Where code and constants move separately, finding one copy is only half the job.

In static review I could follow early section copies before the C runtime handoff and separate preparation of accelerator code and constants on the control side. For the latter, local shared memory has to serve the intended program or data role. A task vector needs a destination in the program area. Data exchange needs a region accessible in the right direction. The [F2837xD reference manual](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf), especially chapters 6 and 7, is a useful companion for checking those distinctions.

Next I mark the selected task enables and the source of the request. Several vectors can be assigned even when only a subset of tasks is enabled. A request issued in common startup code still leaves a question on the peer side if I cannot find corresponding task placement and initialization there. I can support the control-side path much further. I cannot infer what an unobserved request did on the other processor.

Even the control-side chain ends short of a valid measurement. A handler could be eligible to execute before the first useful inputs have arrived. [Part 06](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/06-cla-sample-pair) will ask whether a voltage and a current collected by separate tasks belong together.

## A notification can be true twice

The startup order made me look more closely at the word “ready.” In the reviewed source, driver setup and a synchronization call precede interrupt enable. Further initialization and core-specific work follow. Another synchronization call appears before a software task request. The control side also requests the peer’s startup in its initialization path.

At both synchronization points the peer can raise the same indication and the control side waits for it and acknowledges it. In that routine I cannot identify a separate generation number or a matching wait by the peer for every acknowledgment. There may be other sequencing constraints. This evidence alone is insufficient to draw a two-way barrier at each call.

Here is the ambiguity in a hypothetical system with a single level flag. A producer announces driver readiness. Before the consumer clears the flag, the producer also announces application readiness by setting the same bit. A later observer sees one set bit. How many announcements does it represent? Even if the producer never gets that far ahead, a restart introduces another question about which boot supplied the indication. Both are review questions. I have no trace establishing that either failure occurred.

TI’s public dual-core example makes a helpful comparison. In the [CPU1 source](https://github.com/TexasInstruments/c2000ware-core-sdk/blob/699b8c6aa190cf7430a36bdcf7f5b1ea2e928063/driverlib/f2837xd/examples/dual/ipc/ipc_ex3_basic_sysconfig_c28x1.c), follow synchronization, command submission, the wait for acknowledgment and the response read. In the [CPU2 source](https://github.com/TexasInstruments/c2000ware-core-sdk/blob/699b8c6aa190cf7430a36bdcf7f5b1ea2e928063/driverlib/f2837xd/examples/dual/ipc/ipc_ex3_basic_sysconfig_c28x2.c), follow command reception, data validation, response and flag acknowledgment. The receiver’s work gives that acknowledgment a particular scope. A different application can acknowledge entirely different work. Neither the shared RAM nor the spelling of an ACK defines “ready to control” for us.

## Give the consumer an explicit rule

I built a small host checker around a fictional startup contract. It reads one ordered event table and a separately supplied expected boot generation. A link row represents an allocated run section. A copy row claims that its contents have been prepared. The core named on these rows is the destination, so a loader can prepare CPU2 memory before the boot request in this model. CPU1 owns the modeled PWM and requests a peer boot. CPU2 can announce its host service after the modeled copy and boot request.

On the local side, registration gives the loop an entry. Enable requires registration, a prepared local run section and exclusive CPU1 ownership of the modeled PWM. Consumption needs both enable and the peer’s current announcement. Local enable can precede peer readiness as long as consumption waits. That is a design choice for this exercise. It makes it possible to ask which dependency really needs to block progress.

```text
epoch=7 PASS consumption allowed
```

The 7 is an invented generation supplied on the command line. The checker does not infer it from the notification being checked. Otherwise a complete old trace could nominate itself as current. In a real design I would still need to explain who establishes the generation, how it survives reset and what happens on wraparound.

## Remove one piece of evidence at a time

Delete the local link row but keep the copy. The checker reaches the copy and reports `missing run section for loop`. A matching function name somewhere else in the table cannot supply the missing allocation.

Next keep every local event and change the peer announcement to generation 6. The result is `stale ready`. The exercise rejects it immediately so that the first discrepancy remains visible. A deployed protocol might instead ignore an obsolete event and wait within a bounded interval.

In the third case the vector is registered and the peer is current, but local enable is absent. Consumption fails with `registered only`. Finally, give CPU2 a claim on the same PWM while CPU1 still owns it. The checker reports `conflicting PWM owners`. Each failing file exits with status 1. The normal file exits with 0.

A useful extra experiment is to move the good announcement after consumption. All the right names remain in the file. The first attempted use still fails with `peer not ready`. This is the advantage of checking a prefix of the trace at each use instead of comparing inventories at the end.

The exercise stops at permission to consume. It cannot show that a timer fired, that a first pair of samples was valid, that a gate was enabled or that current flowed. My answer to the opening question is correspondingly narrow. CPU1 is where I can follow the control calculation in the reviewed build structure. To say when that calculation first mattered, I still need a schedule and an input. [Part 05](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/05-control-ticks) starts with the schedule.

[Lab guide](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/04-dual-core-startup) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/04-dual-core-startup/src/startup.py) · [Fixtures](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/04-dual-core-startup/fixtures) · [Unit tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/04-dual-core-startup/tests/test_startup.py) · [Decision record](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/04-dual-core-startup/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/04-dual-core-startup/src/startup.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/04-dual-core-startup/tests/test_startup.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/04-dual-core-startup/src/startup.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/04-dual-core-startup/README.md)

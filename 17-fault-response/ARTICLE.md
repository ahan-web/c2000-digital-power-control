# What Actually Stopped the Output?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Fault, retained cause and output permission on a shared clock](cover.png)

*At tick 5 the host requests a normal finish. The same row records overcurrent. Two ticks later the heartbeat times out. Which event should the next person investigating the stop see first?*

Here is the most revealing change I could make to the synthetic trace for this article. Leave the error code alone. Leave the channel in its locked state. Change the last digit on a single row from 0 to 1. The fault still appears at the expected time, with the right cause, and the application still says it is locked. Yet the software still permits output on that tick.

Part 16 of *Digital Power Control on the TMS320F28377D* asked what a current report actually represented. Part 17 applies the same scrutiny to a much shorter message, “stopped.” That word might describe the end of a scheduled step, the acceptance of a pause request, a decision to inhibit control, an action at a PWM output or the disappearance of current. A fault log by itself can settle very little of that sequence.

## Read the exit paths separately

A step can finish successfully. Its end reason can lead to preparation of the next step. A pause usually invites a different question about which state can be resumed. A protection event raises a third question about what must remain prohibited after the initiating condition disappears. Merging the three paths into a single “inactive” status makes sense for a lamp. Try using that lamp to decide whether a delayed resume request should take effect.

In a static review of a dual-core control application, I could follow an overcurrent decision on CPU1 back to the magnitude of a filtered current. In the sign convention of this series positive current enters the battery's positive terminal. A magnitude check can therefore respond in either direction. It also matters when the check is eligible. Operating state, an enable condition and exceptions affect that decision. Parallel operation adds conditions involving the other channel. A large sample in a file does not establish that the relevant check evaluated it.

Following the decision forward reveals several more boundaries. A stop can be requested, an error and associated values passed to the other CPU, and a fault request returned to the control side. In some paths a zero current command precedes further processing in a main loop. A mode change and a change of output permission deserve their own observations. A zero reference can coexist with a measured current above or below 0 A even when the reference is applied correctly.

On CPU2 the questions range from voltage, current and accumulated capacity to temperature and fan status. The input to a check can be a received quantity or a processed one. There are also paths that preserve a value associated with overcurrent. When reviewing a named end condition, read the function body as well. An empty hook contributes no executable check. These are observations about possible paths through source code. They establish neither the order in one incident nor the response of any particular board.

## Silence has several meanings

A scheduler can watch for progress in a main loop. An application can separately watch for updates from the other CPU or activity from a host. Those mechanisms cover different failures. A live host could keep talking to a processor whose peer has stopped supplying fresh samples. A timer could keep firing while the code it supervises makes no progress.

The distinction matters when reading software watchdog logic. For example, check whether a data save changes when supervision applies. A timer-driven check depends on execution of that timer handler. Seeing recovery code for communications tells us what software can attempt. It says little about the maximum time to change an output. I would need the check's clock, the last qualifying event, the applicable exceptions and evidence of scheduled execution before turning a counter value into a time bound.

The lab collapses this variety into one invented heartbeat so that expiry is reproducible. One tick has no assigned duration. All observations share a clock. A beat updates the time before expiry is evaluated. Once the age reaches three ticks, silence is a fault. With no beat yet, the checker also considers the link expired. A unit test supplies a heartbeat exactly at the deadline. That single choice of ordering changes the verdict, so it belongs in the specification.

## A finish and a fault on the same row

Run `python3 -B src/response.py fixtures/sequence.csv`. The trace starts in idle, requests a start at tick 0, pauses at 1 and resumes at 2. A successful finish at 3 returns the model to idle. Another start at 4 is allowed. This short prelude matters because it demonstrates how an ordinary finish behaves before we complicate it.

At tick 5 another finish arrives with an asserted overcurrent flag. The checker gives a fault priority over a normal request. It enters the locked phase, retains the cause named `current` and expects software permission to be 0 on that row. This is an exact rule for a synchronous exercise. No interrupt latency or electrical response time is implied.

At 6 a reset request arrives while the overcurrent input is still present. At 7 that input has cleared, but the last heartbeat was at 4. Its age is now three ticks. The second reset must also fail. The active fault condition has changed. The reason the episode began remains visible. If both fault inputs first appear together, the checker selects overcurrent by convention. A tie in the record cannot tell us which physical event began first.

A fresh beat arrives with a start request at 8. The inputs look healthy again. The lock persists because a start cannot stand in for a reset. At 9 a healthy reset returns the model to idle with permission still at 0. A separate start at 10 begins a new run. At 13 silence alone starts a second episode. The program prints `PASS ticks=14 first=current@5,silence@13 end=locked`. A run that ends locked is exactly the outcome the test requires.

## Change one observation at a time

The CSV separates inputs from observations. The checker computes the expected state from requests and fault inputs, then compares the recorded cause, phase and permission in that order. It never takes the observed state as the next expected state. Otherwise one bad row could quietly redefine the policy for the rest of the trace.

Use `fixtures/permit.csv` to reproduce the one-digit change. The result includes `tick=5 permit expected=0 observed=1`. An audit limited to the status word would accept the row. With `fixtures/overwrite.csv`, the permission is correct throughout but the first cause changes to silence at tick 7. A technician looking only at that replacement could spend time investigating the link and miss the earlier input.

In `fixtures/restart.csv` the start at 8 clears the cause, changes phase and asserts permission. The first mismatch printed is the missing cause. The three errors share a timestamp. Their order in a diagnostic message reflects field comparison order. Each negative trace returns exit status 1. The tests also exercise expiry on a boundary and a reset that improperly grants permission.

## Where the evidence runs out

A periodic software check has access to operating context. It can distinguish a normal end from a pause and preserve the initiating sample. Its opportunity to act depends on scheduling. A separate hardware path would need evidence of its own. TI's [F2837xD technical reference manual, SPRUHM8K §15.9.2 and Table 15-12](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf#page=1955) describes cycle-by-cycle and one-shot trip behavior and selectable actions on the ePWM outputs. The available actions even include taking no trip-zone action on an output. That choice does not freeze the pin at a fixed logic level. A trip indication alone cannot identify the configured action.

To extend an investigation beyond the software record, I would look for existing evidence of the selected source, routing, polarity, output action and downstream signal path, then time-aligned evidence of current. The ability to change a PWM pin does not, by itself, identify every path through which current could continue. Part 31 looks at the peripheral question and Part 33 at the limits of interruption.

For this trace the answer is narrower. Overcurrent won the first decision, software permission was expected to drop, and the subsequent heartbeat timeout was visible in the inputs without replacing the initiating cause. Only the timeout after recovery began a new episode. The model cannot tell us what stopped a physical output. It can show exactly how an investigation would go wrong if the error message were the only record we kept.

[Lab](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/17-fault-response) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/17-fault-response/src/response.py) · [Inputs](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/17-fault-response/fixtures) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/17-fault-response/tests/test_response.py) · [Decision](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/17-fault-response/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/17-fault-response/src/response.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/17-fault-response/tests/test_response.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/17-fault-response/src/response.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/17-fault-response/README.md)

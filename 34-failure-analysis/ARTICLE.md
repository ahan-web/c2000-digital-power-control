# What Can a Damaged Power Stage Tell Us?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Two fictional incidents end at STOP after different first sampled violations](cover.png)

*I remember MOSFETs and capacitors being damaged more than once when control failed. The hardest sentence to write about those events is also the shortest. Which part failed first?*

## What survived the incident

A damaged component makes a compelling starting point for an investigation. It has a location and a function, and its condition may be immediately apparent. A command that arrived at the wrong moment, a sensor that briefly ran out of range or an interruption in a sequence of updates can leave much less visible evidence. That difference in visibility makes a damage report surprisingly easy to read backwards.

The evidence I have stops well short of a reconstruction. Firmware review shows limits on control values, monitoring and error reporting. I cannot associate an exact software build, component type, waveform or sequence of failures with an individual incident. I also cannot say whether a debugger was halted, whether an independent trip operated or what part any protective switch played. Those uncertainties apply separately to each event.

Part 17 asked what stopped the output. Part 18 put several steps of a control cycle in order. This final article asks a more limited forensic question. If two histories end with the same error message, what evidence would let a reviewer distinguish the earliest recorded violation in each? The distinction between that violation and the initiating physical fault will matter all the way through.

## A mark on a component has no timestamp

[Nexperia AN11243, revision 3.0](https://assets.nexperia.com/documents/application-note/AN11243.pdf) is worth reading for how it presents evidence. Sections 1.4.2 and 1.4.3 discuss results under overcurrent stress. Section 2.16, table 21, describes a particular example with secondary damage. When a manufacturer starts with a specified stress and examines the part afterwards, the direction of the experiment is known. In a field investigation we would be trying to invert that relationship with much less information.

For example, evidence of heating in a damaged assembly could reflect energy delivered after an initial failure changed the current path. Even a convincing match to a published photograph would leave unanswered which node moved first and how long the stress persisted. I would use a manufacturer's examples to generate questions for the record, with the component identity and relevant ratings attached to each question.

[Chemi-Con's failure-mode discussion](https://chemi-con.com/failure-modes) offers another caution. For aluminum electrolytic capacitors it lists excessive operating voltage and ripple current among the conditions relevant to short circuits. It also describes how heating and electrolyte loss can contribute to an open circuit. Even within that family, a short label such as “capacitor damage” discards useful distinctions. The capacitor technology in the incidents I remember is unknown. I cannot transfer those mechanisms directly to them.

## Write down what would weaken each hypothesis

I would organize existing records around propositions small enough to contradict. “Something went wrong in control” is hard to test. “A new reference took effect before the first current excursion” is much more useful. It names two events and requires a shared time base or at least bounded clock offsets. If their uncertainty intervals overlap, the ordering may have to stay unresolved.

The following questions concern hypothetical records. Evidence against one narrow sequence can still leave other versions of a hypothesis alive.

| Proposed sequence | Evidence to seek | Finding that weakens it |
| --- | --- | --- |
| A reference transition preceded the excursion | Accepted and applied command versions, signed current | A valid excursion predates both versions |
| The sensor clipped first | Raw code, range flag and independent channel | Both stay in their calibrated ranges through onset |
| A late compare delayed actuation | Write, active load and gate timestamps | The intended value and gate change arrived on time |
| Electrical stress preceded inhibition | In-range current and voltage, trip and gate history | Covered signals stay within relevant limits until inhibition |
| Heat accumulated before the event | Prior load, duration and thermal evidence | A validated temperature bound excludes the proposed rise |
| A debugger halt came first | Independent time reference and halt history | The earliest possible halt follows the excursion |

Part 26 adds a condition to the current column. Positive current enters the positive battery terminal. Any inference about an excursion needs the zero offset, range and bandwidth of that channel. A clipped sample may be good evidence that the acquisition path reached a limit while being poor evidence of the peak current. A valid voltage channel cannot repair the missing current magnitude.

Parts 31 through 33 also put distance between three records that might otherwise share one label. A trip indication, a gate observation and sustained interruption of a branch are separate facts. The [CCS real-time mode description](https://software-dl.ti.com/ccs/esd/documents/users_guide_12.8.0/ccs_debug-main.html#real-time-mode) and the [bidirectional switch examples](https://www.ti.com/lit/an/slva948/slva948.pdf) explain why a halted foreground or a PWM stop cannot close those gaps by itself.

## Two records ending in STOP

The [synthetic case file](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/34-failure-analysis/fixtures/normal.csv) contains two windows of four slots each. All quantities and timing are invented. Absolute current at or above 6 and voltage at or above 8 are markers in arbitrary units. They are chosen to make the arithmetic visible and have no connection to device ratings or trip settings. Each command tag identifies a version. The applied tag tells us which version is in effect in this simplified record.

In A the command advances at slot 1. The applied version catches up at 2, where current is 7 and voltage is 6. At 3 the voltage is 9 and the record shows a trip, a low gate marker and STOP. The [checker](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/34-failure-analysis/src/check.py) reports `I@2`. The fact that application and the current marker share a slot gives no order inside that slot. It would be premature even to say which of those two came first.

In B the command stays put. Voltage reaches 8 at slot 1, before the recorded current reaches 6 at slot 2. The last marker is again STOP. This time the result is `V@1`. The two final messages alone have lost exactly the distinction the reviewer wanted. The [tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/34-failure-analysis/tests/test_check.py) include a third possibility, simultaneous markers with negative current. The checker preserves the tie instead of letting the order of its comparisons invent a chronology.

## When a useful answer is unknown

Remove slot 1 from A in the [gap case](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/34-failure-analysis/fixtures/gap.csv). The surviving current value at 2 is still interesting. Calling it first would silently assume that the missing sample contained nothing earlier. The [range flag](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/34-failure-analysis/fixtures/clipped.csv) tells us a measurement is outside its valid range. The record cannot identify the channel or establish saturation. The [clock case](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/34-failure-analysis/fixtures/clock.csv) breaks synchronization in B. The [screen case](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/34-failure-analysis/fixtures/screen.csv) gives only display observations. Each affected window receives an unknown result and an explanation.

The [lab](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/34-failure-analysis) deliberately rejects a whole window even if only a later row is unsuitable. That conservative rule loses some usable local observations. A fuller investigation could retain verified fragments with narrower claims. The important choice is to keep a gap visible when exporting the record. Even a perfect sequence of slots leaves events between samples and before the window outside its reach.

## A small change in wording that protects the evidence

Consider three possible captions for case A. “Current caused the shutdown” requires a causal link the columns never provide. “Current rose first” reaches outside the recorded window and assumes more time resolution than the samples offer. “Current was the first monitored quantity to meet its marker in the accepted window” can be checked against every row. The last caption is longer, but it tells the next reviewer exactly what new evidence could change it.

I would keep the rejected rows alongside that caption. A missing sequence number may be the only surviving hint of a recorder overrun. A saturation flag may identify the interval in which a second measurement would have been most useful. Discarding rejected rows during export makes the remaining history look more certain precisely where it is weakest.

## The record worth keeping

I would separate the immediate protective action from the work of preserving evidence. The [design decision](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/34-failure-analysis/ADR.md) pairs a first-event indication with bounded history from before and after the event. A last-error register costs little but overwrites context. A first-event latch preserves a selection but cannot show what led up to it. A ring buffer adds memory traffic, timing uncertainty and the possibility of overwriting the very interval it was meant to save. Protection must never wait for a successful log write.

For the historical incidents, the next evidence I would want is an existing build record, identified components, synchronized pre-event measurements with range information and independent records of the command, trip, gate and halt. No repetition of damage belongs in this exercise. Until such records exist, the order of physical failures and the initiating cause remain unknown. That is where I would end the report, even with a photograph of the most visibly damaged part on its first page.

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/34-failure-analysis/src/window.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/34-failure-analysis/tests/test_window.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/34-failure-analysis/src/check.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/34-failure-analysis/README.md)

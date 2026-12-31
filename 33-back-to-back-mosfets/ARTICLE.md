# Why Can Current Still Flow With PWM Off?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![With Q1 shorted in a common-source pair the Q2 diode permits left-to-right conduction](cover.png)

*Take away every PWM edge in a drawing and leave the battery where it is. Before I call the circuit disconnected, I want to trace a path from left to right, then turn the page around and try again.*

## The switch I remember and the one I can draw

I remember a protective circuit with two MOSFETs arranged symmetrically. The firmware I could examine distinguishes controls associated with gate permission, PWM buffering and changes in parallel operation. Those are useful distinctions for reading the software. They leave me without a reliable mapping from a particular control to either transistor.

I cannot place that pair on a particular terminal, identify its device type or connection, establish independent gate control, rule out another path or say how well it interrupted current. There is a useful engineering question left even with all those blanks. What can two ordinary power MOSFETs in series do that one cannot, and which part of that advantage survives a single short?

For a drawing I can defend, I use the N-channel examples in [TI application report SLVA948](https://www.ti.com/lit/an/slva948/slva948.pdf), section 1, figures 7 and 8. They give us common-source and common-drain arrangements. The later application drawings discuss choices such as selecting batteries or separating a standby battery. These are useful examples of why voltage can appear on either side of a switch. They supply no wiring information about the system I remember.

## Three ways of saying off

Part 17 followed a stop decision in software. Part 31 followed a hypothetical trip as far as a PWM output. A third statement would be that a specified branch can block current under either polarity of applied voltage. The evidence needed for that third statement starts with the power path. It includes what happens when a gate is no longer enhancing a channel.

Consider a conventional power N-MOSFET. With adequate gate drive relative to its source, the enhanced channel can carry current in either direction. With the channel off, its intrinsic body diode still offers a path for conventional current from source to drain when forward biased. Reversing the voltage across a single off device can therefore change the answer completely.

Call the outside nodes L and R and the midpoint M. Q1 is always the device on the left. I use LR for a proposed path from L to R with L higher and RL for the reverse with R higher. Assume sufficient forward bias where a diode is needed, steady conditions within device ratings and no leakage, capacitive current, breakdown or bypass. A path means conduction is possible given a driving source and a return circuit. It gives no current magnitude.

These local arrows carry no assignment to charging or discharging. Part 03 defines positive current as entering the positive battery terminal. We would need to know where the switch sits before attaching that sign to LR. Even the sign of a measured current would leave the ultimate destination of the energy open.

## Walk the diodes in both directions

Start with the [single-device comparison](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/33-back-to-back-mosfets/fixtures/normal.csv). Its source is L and its drain R. With the channel off, LR follows the diode. RL meets it in reverse. Turning the device around trades one exposed polarity for the other. It may solve a one-direction requirement. It cannot give the symmetric result we are looking for here.

Now join the two sources at M. The left drain is at L and the right drain at R. The two forward diode directions are M to L and M to R. Trying LR from L, I encounter Q1 backwards immediately. Trying RL from R, I encounter Q2 backwards. Both paths are blocked in the ideal off state. The two diodes point away from the midpoint.

Join the drains instead and the arrows point inward, L to M and R to M. This time the first diode on an LR walk points the right way. Continue past M and Q2 blocks the remainder. On an RL walk Q1 blocks the second half. The result at the outside terminals is the same with healthy devices, although the identity of the blocking element has changed for each polarity.

With both channels fully enhanced, either arrangement admits both paths in this approximation. This series switch has a different job from the complementary devices of a synchronous buck. It also has a different job from the two output legs used to develop a differential voltage in Part 03. Counting transistors without identifying the nodes would blur all three functions.

## A fault that changes the answer in just one direction

The useful row in the [shorted example](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/33-back-to-back-mosfets/fixtures/short.csv) reads `source,short,off,neither`. It asks the common-source pair to block both directions when Q1 has become a drain-to-source short and Q2 is off. On paper, collapse L and M into one node. Q2 now has its source at L and its drain at R. Its diode is the same way round as the single-device example.

The [model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/33-back-to-back-mosfets/src/check.py) prints `LR=1 RL=0` and rejects the requested isolation with `FAIL source LR conducts`. It evaluates the direction of each element and requires a complete series path. Move the short to Q2 and RL becomes available. Keep Q1 shorted but use common drain and RL is again the available direction. The [tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/33-back-to-back-mosfets/tests/test_check.py) change the input fields to check both predictions.

An interesting ambiguity survives this calculation. In the common-source case, leaving Q1 on with Q2 off gives the same path result as the Q1 short. A path table alone cannot diagnose a failed device. If all we know is that PWM stopped, the channel states remain unknown. The [incomplete fixture](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/33-back-to-back-mosfets/fixtures/pwm_only.csv) models that lack of evidence. The checker refuses to certify either direction.

## A midpoint is more informative than a second off command

A compact way to audit the result is to write down the blocking element for each walk. For an all-off common-source pair, the ordered answers for LR and RL are Q1 and Q2. For common drain they are Q2 and Q1. Crossing one device off that list represents a short. The direction that lost its only blocker now has a path. This pencil check uses the identity of the missing barrier, while the program evaluates the continuity of the remaining elements.

Why bother to do both? An implementation can accidentally swap the labels of the two layouts and still pass every both-on and both-off example. Both versions conduct when commanded on and block when off. The asymmetric fault gives the two layouts different answers under the same request. It is a particularly valuable regression case because it checks the drawing as well as the Boolean logic.

There is a complementary limitation. Imagine both devices shorted. A test that requests conduction in both directions could pass even though the switch had lost all ability to interrupt this branch. The next question must involve a blocking demand and evidence of device state. Even a correct path answer for a single row cannot establish controllability across states.

## What the second transistor costs

When both channels conduct the same steady current, a first estimate of channel dissipation is `I² × (Ron1 + Ron2)`. The resistance values have to belong to the relevant temperature and gate drive. The expression leaves out switching losses and intervals of diode conduction. A common source gives the gates a shared voltage reference, which can itself move relative to the controller. A common drain requires attention to each source potential when evaluating gate drive.

The [decision record](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/33-back-to-back-mosfets/ADR.md) accepts the second device for the two-polarity exercise. It assigns no thermal shutdown, current sensing or single-fault guarantee to the pair. Functions packaged into an integrated protection device require their own evidence. So does the transient path for current already flowing in an inductor when a control changes.

Finally, a conducting branch can carry zero current when the loop has no net drive and no stored energy. A small voltage drop alone tells us very little. In an invented resistive example, 10 mV across 1 mΩ means 10 A. Add the zero offset and finite resolution discussed in Part 26 and several more states could produce the same reading. The [offline exercise](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/33-back-to-back-mosfets) ends with a narrower and more useful conclusion. For a specified connection, polarity and pair of device states, we can name the element that blocks the path or show exactly why none does.

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/33-back-to-back-mosfets/src/paths.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/33-back-to-back-mosfets/tests/test_paths.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/33-back-to-back-mosfets/src/check.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/33-back-to-back-mosfets/README.md)

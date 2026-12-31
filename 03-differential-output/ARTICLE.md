# Can a Positive Voltage Difference Discharge a Battery?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![A positive four-volt difference at two opposing EMFs](cover.png)

*The subtraction gives +4 V in both rows. One predicts charge and the other predicts discharge. Which voltage is missing from the comparison?*

When I describe a battery connected between two buck outputs, the first sketch people often reach for is a pair of phases feeding a common load. That sketch suggests adding currents. The calculation I need begins with subtracting two potentials. Getting the sketch wrong changes what I will ask the software to explain.

My recollection is of two buck outputs serving opposite battery terminals, supplied from an upstream inverter stage. In the control code I can identify a pair of PWM modules for a logical channel, a baseline duty on one leg and a limited adjustment on the other. Charge and discharge requests also carry different current signs. These observations fit a useful teaching model. They leave open the actual pin-to-terminal mapping, isolation, shared reference and reverse power path.

The numbers below belong entirely to that model. [Part 01](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/01-buck-basics) gives the single-buck approximation. [Part 02](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/02-sample-to-pwm) explains why I also need to know whether the two duties describe the same interval.

## Decide what each voltage measures

Assume two ideal averaged sources with the same DC bus and return. Call the source toward the positive battery terminal A and the one toward the negative terminal B. Assume the path allows current in either direction. Define positive current as current **entering the positive battery terminal**. This is the charging direction throughout the series.

Measure both source potentials relative to the same return. For the idealized buck outputs, `vA ≈ dA × Vbus` and `vB ≈ dB × Vbus`. Walking from B to A gives the applied differential voltage.

```text
vΔ = vA − vB ≈ (dA − dB) × Vbus
vCM = (vA + vB) / 2
```

The second expression tracks the average level of the two potentials relative to the chosen return. Keeping both expressions on the page prevents a common mistake. A change that disappears in the subtraction can still move both inputs of a voltage-sensing circuit.

In this model there is a series path between the ideal sources and a battery electromotive force E. Put the lumped resistance R and inductance L in that path. I deliberately distinguish the applied source difference from E. I also avoid treating either number as the reading at particular sense leads. That requires knowing where the drops lie relative to the leads.

## Walk the loop in the positive direction

Start at A and follow the positive current through the series elements and the battery toward B. With a positive E opposing that direction, the voltage left across the inductance determines the slope.

```text
L × di/dt = vΔ − E − R × i
i_steady = (vΔ − E) / R
```

The second line requires zero slope, constant sources and positive R. At equilibrium the comparison that decides direction is between the applied difference and the opposing EMF. The sign of the applied difference alone would work for a pure resistor in steady state. Removing E silently turns the battery into that simpler load.

Try an invented bus of 16 V. Duties 0.625 and 0.375 give potentials of 10 V and 6 V. Keep R at 2 ohms and L at 0.05 H. With E at 3 V, one volt remains to drive a steady +0.5 A. Raise E to 5 V without moving either duty. The same +4 V difference now supports −0.5 A. The source on the battery side can sustain current in the opposite direction because the model permits it.

| Case | A | B | E | Steady current |
| --- | --- | --- | --- | --- |
| low | 10 V | 6 V | 3 V | +0.5 A |
| high | 10 V | 6 V | 5 V | −0.5 A |
| shift | 12 V | 8 V | 5 V | −0.5 A |
| balance | 10 V | 6 V | 4 V | 0 A |

The shift row changes both duties by +0.125. The common level moves from 8 V to 10 V while the difference remains 4 V. The checker compares that difference with the first row in its group. If only A changes, a coarse direction label can stay correct while the voltage comparison fails. That is why the table tests both properties.

## A negative slope can accompany charging

The high row starts with +0.2 A, an arbitrary initial condition. At that instant the resistor drop is +0.4 V. The inductor sees `4 − 5 − 0.4 = −1.4 V`, giving −28 A/s. Current is still entering the positive terminal. The equilibrium is in the discharge direction, but the initial current has the opposite sign.

The program prints `high delta=4.00 V steady=-0.500 A slope=-28.0 A/s discharge PASS`. Read the word “discharge” against the steady column. The program evaluates a derivative and an equilibrium separately. It has no integration step and does not report a measured or simulated crossing time.

At zero current, holding that state in the ideal conducting path requires `vΔ = E`. Equal duties instead give zero applied difference. The equal row uses E of 4 V and starts at rest. Its initial slope is −80 A/s and the equilibrium is −2 A. A command for equal average potentials would be a very poor synonym for zero current under those assumptions. An open path would require a different circuit equation altogether.

## Give a wrong classifier its own input

In the fault file I supplied the prediction “charge” that a positive-voltage-only rule would make for the high case. The result ends in `discharge FAIL predicted charge` and returns status 1. The name of the row plays no part in the decision. Change only E to 3 V in a scratch copy and the prediction passes.

For labeling I chose an inclusive zero band of 0.001 A around the computed equilibrium. This prevents a tiny numerical difference from dominating the lesson. A real current measurement would need an uncertainty budget and a sign calibration. This threshold describes neither a sensor nor a protective limit.

I keep three columns in a review even when each appears to say “positive.”

| Record | What fixes the sign | What remains to check |
| --- | --- | --- |
| Requested current | Charge or discharge convention in the command path | Which reference was adopted |
| Model current | Arrow into the positive terminal | Whether the assumed path exists |
| Reported current | Sensor orientation, gain and offset | Independent polarity evidence |

A signed command in source is useful evidence for the first column of a trace. It cannot calibrate a sensor by itself. [Part 26](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/26-shunt-current) takes up that separate problem.

## Why hold one leg fixed?

For a requested difference, solving `dA = dB + vΔ / Vbus` is convenient. With B fixed at 0.375 and ideal duties between zero and one, the algebraic range is −6 V to +10 V on this invented bus. Real minimum pulses and other constraints could narrow it. This asymmetry is the price of a simple inversion.

Another option is to center both duties around a chosen common level and split the correction. That adds two limit checks and a timing obligation. Imagine moving from the high row to the shift row. If the new A becomes active while B still holds its old value, the temporary difference is 6 V. If B changes first it is 2 V. Either intermediate pair departs from the intended 4 V. This is an arithmetic counterexample to assuming that two acceptable endpoints guarantee an acceptable transition. It says nothing about whether that skew occurred in hardware.

TI’s [single-buck guide](https://www.ti.com/lit/ug/tidu986a/tidu986a.pdf) gives a useful reference for one output. Two complementary gate signals within a leg, two interleaved phases feeding one output, two terminal potentials and two logical channels operating in parallel represent four different design questions. Counting PWM signals cannot resolve them. [Part 12](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/12-channel-sharing) covers sharing across channels.

Finally, negative current at positive E means the ideal battery source delivers power under our sign convention. The model has no description of an upstream sink, storage, dissipation or connection to a grid. I can defend the current sign in the table. I cannot follow the energy beyond the boundary I drew.

[Lab guide](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/03-differential-output) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/03-differential-output/src/difference.py) · [Fixtures](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/03-differential-output/fixtures) · [Unit tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/03-differential-output/tests/test_difference.py) · [Decision record](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/03-differential-output/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/03-differential-output/src/difference.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/03-differential-output/tests/test_difference.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/03-differential-output/src/difference.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/03-differential-output/README.md)

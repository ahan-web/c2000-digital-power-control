# Where Does the Proportional Term Act?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Current reference step with a fixed I-P term and a moving PI term](cover.png)

*Digital Power Control on the TMS320F28377D · 09. I doubled the current request and the proportional term stayed at −1 V. The interesting question was how the output managed to change.*

## A step the sensor never sees

Take one row of a controller trace and duplicate it. Leave the measured current at 1 A and the battery terminal voltage at 4 V. On the second row change the reference from 1 A to 2 A. Positive current enters the positive terminal throughout this series. For this exercise the sensor has no chance to react. It reads exactly what we put in the table.

If you have just followed the filter selection in part 08, this might sound like throwing away the most interesting part of the signal. It buys a useful constraint. Changing a reference cannot move a term that depends only on the measurement. We can find out which signal a gain multiplies before getting into filter delay or asking how fast the current should rise.

I started with that question because a static reading of a current control path turned up several familiar ingredients in an unfamiliar arrangement. There was a current error feeding an accumulator, a term proportional to measured current subtracted from the result, and a terminal voltage added to the command. There was also a correction from an earlier limit. A place to store a derivative coefficient did not establish that a derivative was calculated on this path. This is evidence about arithmetic. It gives us neither a measured step response nor the tuning used on any particular board.

## Put units on the sum

Call the state x, in volts. For a teaching example I chose a proportional gain of 1 V/A and a discrete integral gain of 0.5 V/A per update. The latter already includes the sample interval. Multiplying it by the interval again would silently change the experiment. Start with x at 1 V and the previous limiting residual at zero.

```text
e[k] = reference[k] − current[k]
x[k] = x[k−1] + 0.5 e[k] + 0.5 residual[k−1]
raw[k] = terminal[k] + x[k] − 1.0 current[k]
limited[k] = clip(raw[k], −5 V, +5 V)
residual[k] = limited[k] − raw[k]
```

The two halves in the update carry different units. One converts amperes to volts. The other multiplies volts by a dimensionless fraction. The terminal measurement is a feedforward contribution. If the proportional and integral contributions cancel, the command still contains that voltage. Part 03 gives a reason to keep track of this offset. In the ideal differential model, holding zero current against an electromotive force requires a matching differential voltage. A terminal measurement under load need not equal that electromotive force.

On the first row the error is zero, the state stays at 1 V and the command is 4 V. On the second row the error adds 0.5 V to the state. The proportional contribution stays at −1 V, so the command becomes 4.5 V. This is integral action on error and proportional action on measurement, often called I-P. The update uses the new state. Using the previous state for this output would place even that half-volt change one sample later.

For comparison the PI column evaluates the proportional gain on error. Its contribution moves from 0 V to 1 V. Comparing *changes* matters. Giving both structures the same initial state at a nonzero operating point can give them different initial outputs. The PI column is a diagnostic calculation only. The replay uses I-P.

## What the limit remembers

At sample k=2 the table asks for 6 A, holding everything else fixed. Now x reaches 4 V, the raw sum reaches 7 V and the intermediate limit returns 5 V. The discrepancy is −2 V. If someone plots only the limited signal, the next calculation looks uneventful. It returns 5 V again.

Open the state column. At k=3 another 5 A of error adds 2.5 V. Half the previous discrepancy subtracts 1 V. Starting at 4 V gives 5.5 V. The accumulator is still growing. A correction that opposes windup need not make the state decrease while a large error persists.

Run the same fixture with `--reverse`. At k=2 nothing has yet gone wrong with the state. At k=3 the correction adds 1 V instead and the state becomes 7.5 V. The script stops at the first mismatch against the hand-calculated column. Both versions still ask the intermediate limiter for more than it can give. An output-only regression test could miss the first faulty update.

The clean run changes the request to −1 A at k=4. The current sample remains positive by construction. The raw sum is still 5.75 V. Only at k=5 does it fall to 4.375 V and leave the intermediate limit. This is a release in a sequence of calculations. It says nothing about the time a battery current would need to reverse.

## A second limit with no vote

The synthetic bus is 16 V. Hold one leg at duty 0.4, add the limited voltage divided by the bus to the other leg’s baseline, then constrain that result to 0.10 through 0.70. The 4.5 V example asks for 0.68125. At 5 V the request would be 0.7125 and the final duty stops at 0.70. Under the ideal averaging assumption the available difference is just 4.8 V.

Which of those voltages belongs in the correction? The exercise deliberately uses the intermediate result. At a raw request of 4.9 V its residual would be zero even though duty had run out. Tracking a voltage reconstructed from final duty could cover that missing range. It would make the correction depend on the bus sample, the other leg and the time at which the pair actually took effect. Part 11 examines that last dependency. I would keep both limits in a trace before tuning either one.

TI’s [digital power slides, 13–17](https://www.ti.com/lit/ml/sprb211/sprb211.pdf#page=13) introduce compensator states and saturation. The [buck example](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/source/buck/include/buck.h) is especially useful to read beside [TIDU986A, §§5.2 and 7.2](https://www.ti.com/lit/ug/tidu986a/tidu986a.pdf). Follow the closed-loop branches. The guide identifies a DF22 voltage compensator. The source separates the immediate calculation from a partial update gated by the clamp result. The voltage-mode path ultimately changes duty. The peak-current path changes a comparator reference. That distinction survives even when the compensator looks familiar. Neither path identifies the arithmetic of an average battery current regulator by itself.

## Give both controllers the same plant

A frozen sensor cannot tell us what we gave up by moving proportional action. The second experiment starts both controllers at zero deviation and applies a unit step to the same invented linear plant, `y[k+1] = 0.8 y[k] + 0.4 u[k]`. The constant voltage offset disappears in deviation coordinates. There are no limits here.

Five updates of I-P give 0.200, 0.440, 0.648, 0.802 and 0.903. PI gives 0.600, 0.920, 1.064, 1.109 and 1.105. In this small window PI gets closer sooner and passes the target. A different question is what happens to a disturbance at fixed reference. In this linear experiment both controllers have the same feedback factor, `1 + 0.5/(1 − z⁻¹)`. A difference in reference tracking alone would be a poor reason to claim better disturbance rejection.

## Spend a sample of phase

Multiply that feedback factor by `0.4/(z − 0.8)`. The script searches for unity magnitude on the unit circle. Crossover is about 0.0999 cycles per sample and phase margin is 59.28°. Adding one pure sample of delay leaves magnitude unchanged and subtracts about 35.96°, leaving 23.31°. In physical units an extra delay T at frequency f contributes −360° f T. The two margins and their difference are rounded independently. The plant already advances the output to the next index. The experiment adds a further delay.

If I use 45° as an illustrative minimum, the first calculation passes and the delayed one misses. [Slide 21](https://www.ti.com/lit/ml/sprb211/sprb211.pdf#page=21) makes a useful checklist for where time might go between sampling and PWM reload. Its example timing stays with its example. The linear margin here establishes no hardware stability result, and it cannot explain recovery while a limiter is active.

The next thing I want to know about the 2 A row is who supplied it. In part 10 the answer changes while the inner current calculation stays in place.

[Lab](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/09-current-loop) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/09-current-loop/src/model.py) · [Fixture](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/09-current-loop/fixtures/step.csv) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/09-current-loop/tests/test_model.py) · [Decision](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/09-current-loop/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/09-current-loop/src/current.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/09-current-loop/tests/test_current.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/09-current-loop/src/model.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/09-current-loop/README.md)

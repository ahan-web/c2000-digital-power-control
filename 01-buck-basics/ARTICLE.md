# What Does a Buck Converter Actually Control?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Ideal buck at fixed duty and after duty correction](cover.png)

*An interrupt reads the output voltage on every pass. If the input supply falls, which line of code will bring the output back?*

In the first lab of TI’s digital buck example I can follow a perfectly plausible feedback path halfway around the circuit. The PWM requests a measurement. The converter delivers a number. An interrupt service routine reads it and updates the PWM. All the pieces I would look for in a quick code review seem to be present.

Then I put a finger on the voltage read and try to follow its value into the duty calculation. In the selected open-loop path the trail runs out. I can change the measured voltage in my mental execution of the function, leave the duty request alone and get the same command. That small exercise changes how I read a much larger battery controller. Before discussing gains, I want to know which quantity a write can move and what would make the next write different.

## One switch node, two intervals

Start with a single ideal buck converter. Its high-side switch connects a switching node to the input supply for a fraction D of each switching period. During the rest of the period an ideal low-side path connects the node to the common return. An inductor connects that node to the output. A capacitor at the output can carry the difference between inductor current and load current.

Imagine looking at three traces with the same time base. The switch node jumps between two levels. Inductor current ramps because the voltage across the inductor changes. Output voltage moves as the capacitor gains or loses charge. Only the first trace has a high interval that you can read directly as a fraction of the period in this idealization. Calling all three traces “the PWM output” loses the distinction the controller needs.

Assume continuous inductor conduction, periodic steady state, a constant input and negligible output ripple for the interval calculation. Define inductor voltage from the switch node toward the output. During the high interval it is `Vin − Vo`. During the remaining interval it is `−Vo`. Both intervals matter. The current must return to its starting value after a period, so the integral of inductor voltage over that period is zero. Divide by the period and collect the terms.

```text
D × (Vin − Vo) + (1 − D) × (−Vo) = 0
Vo = D × Vin
```

This is a useful check on a proposed operating point. It tells me why a fraction can stand in for a voltage command if I know the input. It says nothing about the number of periods it takes to get there. Even the first change in current depends on the inductor and the voltage already present at the output.

## Two ways to keep a table honest

I used invented values so that the entire calculation fits in my head. At 15 V and 0.4 duty the predicted output is 6 V. The inductor sees +9 V for 0.4 of a period and −6 V for 0.6. The weighted contributions cancel. Now lower the hypothetical input to 12 V while the output is still near 6 V. The contributions become +2.4 V and −3.6 V after weighting. Their sum is −1.2 V. Current tends downward over that period.

That last number has two interpretations here, and confusing them makes for a bad transient model. It is the average inductor voltage under the frozen-output approximation. It also equals the difference between the new ideal equilibrium and the old target. It does **not** mean that the capacitor lost 1.2 V in one period. A transient calculation would need the inductor current, capacitance, load and time.

The host exercise only checks equilibria. It has two passing answers for the reduced supply because the questions differ. To predict what happens at unchanged duty, enter 4.8 V as the expected output. To request the old 6 V, solve for the required duty and enter 0.5. Each row starts fresh. Reading the rows as successive samples would invent a time response.

```text
base output=6.0000 V error=+0.0000 V PASS
adjusted output=6.0000 V error=+0.0000 V PASS
fixed output=4.8000 V error=+0.0000 V PASS
```

The other input file deliberately keeps 0.4 and still predicts 6 V. The checker reports `held output=4.8000 V error=-1.2000 V FAIL outside voltage tolerance` and exits with status 1. Its signed error is computed output minus prediction. A controller often uses the opposite sign for its tracking error. I label the subtraction before interpreting a negative number.

I chose an inclusive 0.001 V tolerance to give the comparison a boundary that a test can exercise. The extra digits show the arithmetic convention. They make no claim about converter resolution. In a copy of the passing file, increase the base prediction by exactly that amount and then by twice that amount. The verdict changes even though the modeled converter does precisely the same thing.

## What if the load changes instead?

A colleague looking only at the last equation could reasonably ask why we need feedback at all. In this ideal equilibrium a change of resistive load within continuous conduction changes the required average current. The predicted voltage at fixed input and duty is unchanged. A test that expects a permanent voltage drop from load alone would be asking this model to supply a loss mechanism it lacks.

During a sudden increase in load current the inductor cannot jump straight to its new current. The capacitor supplies the shortfall and the voltage can sag. In real hardware winding resistance and conduction drops can also shift the eventual voltage. At light load, a power stage that stops conducting for part of the period introduces a third interval. The two-interval derivation no longer covers that case.

Dividing a voltage target by measured input is a useful feedforward idea. It reacts to a line change without waiting for a large output error. But that input has a sampling time and a scale error, and some requested ratios are unreachable. A buck with a finite input cannot deliver an arbitrary voltage by choosing a larger fraction. Feedback can correct residual errors within the available range. How it behaves at a limit is a separate design question.

## Read the selected path in TI’s example

The public starting point is the F28004x solution for a **single synchronous buck**. In [TI’s design guide, TIDU986A](https://www.ti.com/lit/ug/tidu986a/tidu986a.pdf), compare the open voltage-mode experiment in section 4 with the closed one in section 5. Figure 6 is a useful place to mark the output sensor and the duty command in different colors. Keep the chip name in the margin. This example explains a control choice on another device.

In the DigitalPower SDK example, [buck_settings.h](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/f28004x/buck/buck_settings.h) selects Lab 1. Follow initialization and the CPU interrupt entry in [buck_main.c](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/f28004x/buck/buck_main.c), then look at `BUCK_runIsr` in [buck.h](https://dev.ti.com/tirex/explore/content/C2000Ware_DigitalPower_SDK_26_01_00_00/solutions/tidm_dc_dc_buck/source/buck/include/buck.h). Look for the point where the routine has read output voltage but still has a choice of what to send forward. The open voltage-mode path applies a duty command that can move gradually toward a request. A changing duty is therefore compatible with open-loop operation.

In the closed voltage-mode configuration, output voltage participates in an error calculation. A digital compensator and limits sit between that error and the duty update. Finding coefficients in a header is much weaker evidence than showing that the selected branch consumes them. For a quick review I ask what changes downstream if I perturb only the feedback variable, away from saturation and with controller history held fixed.

Sections 6 and 7 introduce another complication. In peak current mode the command can set a comparator threshold through a ramp reference. A current crossing can end a high-side pulse. That choice changes the meaning of the control output. A peak within one switching interval and the average current entering a battery are different measurements. The phrase “current control” alone cannot identify which error a loop is trying to remove.

## Add a second terminal

In the battery application that motivates this series, static review shows a baseline duty on one leg and a limited adjustment on another. A voltage term also enters the current-control path. The single-buck equation gives a way to ask what each idealized leg contributes. It cannot assign a physical terminal to a PWM module or prove an actual voltage waveform.

[Part 02](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/02-sample-to-pwm) follows the result read to a possible PWM update. [Part 03](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/03-differential-output) puts two average voltages on opposite sides of a battery model. Keep the failed row from this exercise nearby. The supply changed while the fraction stayed put. The next two questions are whether a correction arrived in time and which voltage difference it actually changed.

[Lab guide](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/01-buck-basics) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/01-buck-basics/src/buck.py) · [Fixtures](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/01-buck-basics/fixtures) · [Unit tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/01-buck-basics/tests/test_buck.py) · [Decision record](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/01-buck-basics/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/01-buck-basics/src/buck.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/01-buck-basics/tests/test_buck.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/01-buck-basics/src/buck.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/01-buck-basics/README.md)

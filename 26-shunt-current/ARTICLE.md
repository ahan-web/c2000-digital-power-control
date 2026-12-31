# How Does a Shunt Become a Signed Current?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![A signed current scale aligned with unsigned shunt codes](cover.png)

*Code 1248 looks harmless in an unsigned register. In this example it means four amperes are leaving the battery. I want to know what has to be true before I trust the minus sign.*

## Start with the direction of a mistake

Suppose a constant-current controller asks for a small discharge. The current shown to the controller is positive. I can make that happen in two quite different ways with the little model at the end of this article. I can reverse the polarity of the measurement, or I can move its zero by a few millivolts. Both changes produce a sign error. Only one makes a large charging current look like a large discharge.

That distinction is one reason I like following the signal all the way from the resistor to the arithmetic in the controller. I worked on the shunt sensing circuit, op amp signal conditioning and the path through an external converter to the DSP for current control. Reviewing the application later, I could follow the subtraction of a zero code, scaling, correction over different ranges and use of current feedback in the loop. The software gives me much better evidence for those operations than for the physical location of the resistor.

I cannot establish the original resistance, amplifier, bias, sense connections, isolation or measured accuracy from that review. I chose a fresh set of numbers to make the error visible without a bench. They belong to this exercise alone.

This is part 26 of Digital Power Control on the TMS320F28377D. Part 03 defined positive current as charge entering the positive battery terminal. Part 07 asked how to check a conversion against a point outside the calibration set. Here I need both ideas before I can interpret a single code.

## Decide which voltage has a sign

Label the shunt sense points so that positive current produces a positive difference. With a resistive shunt the model gives `vsh = i × Rsh`. Reversing the order of the points reverses the result even if the current stays exactly where it was. The battery terminal voltage can remain positive through the whole experiment. It is a different pair of points.

For the exercise I use 5 mΩ. At +4 A the shunt develops +20 mV. At −4 A it develops −20 mV. I give the difference stage a gain of 40 and put its nominal zero at 2.048 V. The assumed linear equation is `vsense = Vbias + G × vsh`. That puts the converter input at 2.848 V during charge and 1.248 V during discharge. Both inputs are positive.

The useful mental check is to put a finger on the zero-current voltage and measure excursions from there. It is tempting to call the middle code zero because the register is unsigned. The middle works here because I deliberately put the bias there. Move the bias, change the reference, or change the sense polarity and the meaning of the code changes with it.

[TI's difference amplifier example, SBOA274A, pages 1–2](https://www.ti.com/lit/an/sboa274a/sboa274a.pdf) shows how matched resistor ratios simplify the transfer function and where the reference enters. Its design notes also ask about the common-mode range and linear output swing. My ideal equation assumes both conditions hold. A voltage inside the converter span by itself cannot verify them.

## Spend the voltage drop once

There are two ways to get the same excursion in this arithmetic. A 10 mΩ shunt at gain 20 also gives 0.8 V at 4 A. If I stop at the converter input, the two designs look identical. At the shunt the drop has doubled from 20 to 40 mV. Dissipation, calculated as `i² × Rsh`, rises from 80 to 160 mW. Reverse the current and the heating stays.

There is a price for picking the smaller resistor. Imagine an input-referred differential offset of 50 µV in the amplifier. Dividing by 5 mΩ gives a 10 mA equivalent current error. With 10 mΩ the same offset costs 5 mA. Increasing gain after the offset enters amplifies both the useful signal and that offset. Increasing gain without reducing resistance also eats into the output swing in both directions. I kept the smaller shunt for the exercise so that the inverse calculation would have to account for that sensitivity.

The voltage drop I include in the measurement matters just as much. If a sense connection includes part of a current-carrying conductor, the voltage attributed to the shunt may include an extra resistive term. [TI's shunt selection brief, SBAA460, pages 1–2](https://www.ti.com/lit/ab/sbaa460/sbaa460.pdf) discusses dissipation and separate Kelvin sense connections. It gives me a reason to ask where the measurement begins and ends. I have no basis for assigning that wiring or the brief's isolation arrangement to the equipment I worked on.

## Read the five rows before fitting anything

I picked a deliberately coarse 12-bit quantizer with a 4.096 V span, so each count is 1 mV. This choice makes the arithmetic easy to inspect by hand. It says nothing about which converter was installed. With nearest-code rounding the inverse is

`i_est = (code × 0.001 V − 2.048 V) / (40 × 0.005 Ω)`.

Every count now moves the estimate by 5 mA. I allow half a count, 2.5 mA, for rounding. For a reference outside that band around zero I also require the correct sign. Inside the band a real nonzero input can legitimately round to zero. Rejecting it on sign alone would demand information finer than this quantizer supplies.

Running `python3 -B src/shunt.py clean` gives zero at 2048, +4.000 A at 2848 and −4.000 A at 1248. Those are easy points. They all land exactly on a code. The fourth row is where I learn more. A separate +1.237 A input lands at 2295, which comes back as +1.235 A. The 2 mA difference is within the allocation. I did not tune the scale with that point. The final row, −0.013 A, returns −0.015 A at 2045.

A calibration table could make a few selected points look excellent. It would also give me new obligations at every boundary. Does the result stay monotonic? Do neighboring ranges agree closely enough where the selection changes? I would first look at residuals across independent points and temperatures. The presence of a correction in the reviewed software cannot tell me how much error it removed.

## Three failures leave different evidence

Run the same command with `reverse`. Zero stays at 2048 while the two 4 A rows exchange codes. A zero-only check would sign off on that result. With `offset`, an extra 8 mV moves zero to 2056 and the feedback becomes +0.040 A there. The small discharge now reads +0.025 A, yet the larger discharge still reads −3.960 A. Seeing both amplitudes keeps me from diagnosing reversed connections on the strength of a single sign mismatch.

The `overdrive` case triples the forward gain while leaving the decoder unchanged. The two large inputs reach codes 4095 and 0. The program prints `invalid rail` for each and withholds the current. Even an exact endpoint is rejected in this example. That conservative choice loses an occasional valid value because the code alone cannot distinguish it from a larger input clipped to the same number. Fitting a more elaborate curve to that number would still leave multiple possible currents.

Each faulty run exits with 1. The checks compare the decoded samples with known inputs, a luxury the operating controller would rarely have. An error label here describes a failed comparison. It does not locate a defective component.

## Follow the error one more subtraction

Suppose the current reference is −0.013 A and the current really matches it. With the offset above, the error computed as reference minus feedback becomes −0.038 A. A controller integrating that discrepancy has a reason to change its command even though the physical current was already on target. How far it moves depends on the controller and plant. Neither is simulated here.

That last subtraction tells me what to keep in a diagnostic record. I want the raw code, the zero and scale used on that sample, its validity and the actual feedback that reached the calculation. When I turn to terminal voltage in part 27, I need one more piece of information. Where did the two sense points land relative to the battery?

[Lab guide](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/26-shunt-current) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/26-shunt-current/src/shunt.py) · [Input vectors](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/26-shunt-current/fixtures/shunt.csv) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/26-shunt-current/tests/test_shunt.py) · [Decision record](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/26-shunt-current/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/26-shunt-current/src/shunt.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/26-shunt-current/tests/test_shunt.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/26-shunt-current/src/shunt.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/26-shunt-current/README.md)

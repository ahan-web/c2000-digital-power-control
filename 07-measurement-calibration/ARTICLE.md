# What Makes an ADC Code a Measurement?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Independent checks at 1500 and 2100 counts show the error before and after residual correction](cover.png)

*My two calibration points agree perfectly. A third point is off by 50 mA. Before blaming the converter, I want to know which of those three results had any chance of surprising me.*

## Two points can only tell me so much

Draw a line through two distinct codes and their reference currents. Evaluating the line at those same codes returns the reference currents by construction, up to arithmetic precision. A clean table at the two ends can catch some transcription or implementation errors. It has almost no power to tell me how much the line misses in the middle.

The opening error belongs to an invented current channel. I will keep the same codes while changing just the conversion record. That makes it possible to separate three questions that often get bundled into one calibration result. Did the right conversion arrive? Did the software apply the intended scale and units? Does the chosen shape fit points that were held out of the fit?

## Which result is in the register?

Part 06 considered the age of an external voltage and current pair. A controller can also read an internal ADC for a different quantity such as a DC link voltage. It is easy to spot the same word, conversion, in both paths and assume a common acquisition instant. I would first draw two separate rows and fill in what triggered each acquisition and what told the reader the result was ready.

In TI's [F2837xD ePWM-triggered example](https://github.com/TexasInstruments/c2000ware-core-sdk/blob/699b8c6aa190cf7430a36bdcf7f5b1ea2e928063/device_support/f2837xd/examples/cpu1/adc_soc_epwm/cpu01/adc_soc_epwm_cpu01.c#L246-L314), follow the up-count compare event through SOCA to ADCA SOC0. The end of that conversion is selected for ADC interrupt 1. The interrupt routine reads result 0 and clears the flag. This gives a concrete chain to inspect, including the acquisition window configured on the start-of-conversion slot. A trigger by itself says nothing about the value already present in a result register.

One detail is worth calculating by hand. The example assigns ACQPS values of 14 or 63 according to the selected resolution. The [technical reference manual](https://www.ti.com/lit/ug/spruhm8k/spruhm8k.pdf), §§11.3 and 11.13.2, describes the acquisition window as (ACQPS + 1) system clock cycles. The two assignments therefore represent 15 or 64 cycles. A nearby comment suggests a different length. I would use the selected assignment and check the applicable timing and settling requirements against the [device data sheet](https://www.ti.com/lit/ds/symlink/tms320f28377d.pdf), §6.10.1.2, before claiming the input had settled.

In the application path I reviewed, a link measurement read an available internal result before requesting the next conversion. External terminal voltage and current came through a separate serial acquisition path and the CLA. A request made after a read cannot have produced that read. Without more timing evidence I would describe the internal value as a prior result and leave its exact age open. The external data also need their own framing and validity checks.

## Keep the units on the subtraction

The reviewed calibration logic accumulated readings at two conditions, used readiness checks before computing coefficients and requested storage. A restore path and defaults existed. In the measurement path I could trace a zero subtraction, scaling and optional correction over current ranges. These observations give a reading order for the software. They do not establish which coefficients survived a restart or how accurate any channel was.

For the [independent exercise](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/07-measurement-calibration) the first pair of readings is 1199 and 1201 counts at −3 A. The second is 2398 and 2402 counts at +3 A. Positive current enters the positive battery terminal. The means are 1200 and 2400 counts. Dividing the current span of 6 A by 1200 counts gives 0.005 A per count. The base line crosses zero at 1800 counts.

Write the result as `I = (code − 1800) × 0.005 A/count`, with the subtraction entirely in counts. The equivalent intercept is −9 A if the multiplication comes first. Storing an offset without its unit and the convention for applying it makes those two very different numbers look interchangeable. The intercept is an algebraic convenience. Code 0 lies outside this example's calibrated interval.

Why refuse closely spaced points? Suppose the estimated code span is wrong by one count while the reference span is exact. At 1200 counts the fractional change in the denominator is about 0.083 percent. At 10 counts it is 10 percent. The change in slope is reciprocal, so the sign and exact size depend on which way the span moved. Averaging repeated readings can reduce random variation but cannot create leverage between two nearby conditions.

## Ask a point the fit has never seen

Run `python3 -B src/calibrate.py fixtures/linear.json`. At code 1500 the line predicts −1.500 A against an independent reference of −1.450 A. Prediction minus reference is −0.050 A, beyond the synthetic absolute allowance of 0.030 A. At 2100 it predicts +1.500 A against +1.530 A. That error sits on the inclusive boundary. The process exits 1 and identifies the first code.

Now open the [corrected input table](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/07-measurement-calibration/fixtures/current.json). I stipulated a separate residual of +0.080 A at 1800 counts and 0 A at each anchor. Linear interpolation adds +0.040 A halfway along either segment. The two outputs become −1.460 and +1.540 A. The signed errors are −0.010 and +0.010 A. The [conversion code](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/07-measurement-calibration/src/calibrate.py) compares both outputs before and after an in-memory JSON round trip and returns 0 for this table.

There is an uncomfortable consequence. At the base zero, the corrected value is now +0.080 A. If zero current at that code were independently guaranteed, this table would be unacceptable despite passing both checks. Solving the first segment gives a crossing near 1784.4 counts. A decision based on current direction near zero deserves its own check. Two conveniently chosen interior points cannot certify it.

There is a simple way to check the direction of the shift. On the lower segment the correction rises by 0.080 A over 600 counts. Add that slope to 0.005 A per count, divide the 3 A climb from the lower anchor by the result and add 1200 counts. The two neighboring integer codes, 1784 and 1785, land on opposite sides of zero. Testing those integers is useful even if the software prints only a few decimal places.

How would I tell if the extra correction was worth keeping? I would reserve a zero-current reference and points on either side of each knot before looking at the residuals. A discrepancy that repeats with the same sign suggests a different question from one that changes sign between repeats. Fitting a knot to the latter may simply store the noise of one run. Nothing in the synthetic table supplies that repeatability evidence.

## What the record must preserve

The [tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/07-measurement-calibration/tests/test_calibrate.py) reject coincident means, a span below the invented 100-count minimum, descending knot positions and a unit label of mA where A is required. Even increasing knot positions can produce a decreasing corrected current. The checker therefore inspects the change in the combined output across every segment. Shared endpoints preserve continuity, though the slope may jump. The model refuses to extrapolate.

For a concrete monotonicity failure, keep the knots ordered and raise the middle correction to +4 A. The combined output at 1800 would then exceed the +3 A high anchor. Increasing the code over the upper segment would decrease the reported current. A check that sorted the input codes and stopped there would accept this record. One unit test changes only that middle value to catch the mistake.

I would prefer the line if repeated independent data supported it. Every extra knot has to be justified, stored, identified with the right channel and interpreted the same way after a software change. JSON equality here cannot detect an interrupted write, a mislabeled reference, drift or a different analog configuration. The residuals are invented to teach the decision. They provide no estimate of sensor accuracy.

I now have a number in amperes with a known sign convention and a record of the conversion used. Before comparing it with a current reference, I still need to find the last assignment to the feedback variable. That is where Part 08 begins.

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/07-measurement-calibration/src/calibrate.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/07-measurement-calibration/tests/test_calibrate.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/07-measurement-calibration/src/calibrate.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/07-measurement-calibration/README.md)

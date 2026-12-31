# Did the Analog Input Settle in Time?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Acquisition residual versus time for two voltage steps](cover.png)

*In the model I shortened the acquisition window and got a quieter average than a single reading. The measured voltage still crossed the CV threshold early. The most useful number turned out to be the voltage on the previous channel.*

## A perfectly decoded memory of the previous input

Part 28 ended with an exact count. Suppose every bit arrived intact and the conversion was associated with the right channel. I still want to ask what the sampling capacitor was holding when the converter stopped acquiring. If the signal had just changed, some of the previous voltage could have survived into the new observation. Averaging several readings might make the result look much steadier while leaving enough bias to change a decision.

I worked on analog conditioning and the DSP inputs used for current and voltage control. In the application I reviewed, I could follow channel selection, collected results, conversion coefficients and filtering that depended on the operating stage. That sequence tells me where to ask about settling. I have no measurement establishing a settling problem, amplifier bandwidth, effective number of bits or achieved accuracy on that hardware.

This is part 29 of Digital Power Control on the TMS320F28377D. Part 02 followed sample timing, parts 08–10 followed filtering and the feedback calculations, and parts 26–28 took two signals from the sense points into digital form. I will put those pieces together with an independent exercise. All the following timing, sensitivity and error allocations are synthetic.

## Stop the clock at the sampling instant

A SAR converter needs an interval in which its input network can acquire the signal. The available acquisition time depends on the converter and the schedule. The interval between results may also contain conversion and transfer activity. Treating the entire period as acquisition can give the analog path time it never had.

The timing tables and input discussion in [TI's ADS8881 data sheet, sections 8.6–8.8 and 10.3.1](https://www.ti.com/lit/ds/symlink/ads8881.pdf) are a useful public example of how to separate those intervals. I use an independent hypothetical converter here. There is no attempt to match a particular device's timing.

To keep the first calculation inspectable I assume a single time constant τ. The signed residual at the end of the first acquisition is

`r₁ = (previous − target) × exp(−tacq / τ)`.

The absolute value tells me how much of the step remains. The sign tells me which way the measurement will pull. Starting above the new target leaves a positive error. That sign matters to an upward voltage threshold. I want to keep it until I have asked the question about CV entry.

A single exponential is a deliberate simplification. [TI's SBAA178A, Figure 2-3 and sections 3–4](https://www.ti.com/lit/an/sbaa178a/sbaa178a.pdf) develops a second-order input model and examines the approximation that lets one term dominate. [SBOA443, sections 3 and 4](https://www.ti.com/lit/an/sboa443/sboa443.pdf) brings the current sense amplifier and stability into the discussion. Slew limiting, ringing and a fresh charge disturbance on each acquisition could all defeat the simple decay used here.

## Translate half a count into a time

For an 18-bit span of 4.096 V the nominal step is 15.625 µV. I give the first residual half a step, 7.8125 µV. This is an allocation for one error source. Rounding gets a separate allowance later. For a step larger than the allocation, solving the exponential gives a required acquisition interval of `τ × ln(|step| / 7.8125 µV)`.

With τ set to 0.1 µs, a 10 mV step needs about 0.715 µs. An 800 mV step needs about 1.154 µs. Both transitions can happen in the same schedule. Checking only the small change makes a window of 0.8 µs look quite reasonable.

Run `python3 -B src/settle.py clean`. At 1.3 µs the first current row leaves +0.023 µV at the converter and the second leaves +1.808 µV. The two voltage rows approach the same target from opposite sides and leave +1.808 and −1.808 µV. Each is within the allocation. The program also checks the deterministic error of the block and its age before returning success.

## Carry the sign through the average

In each row the target stays still for four observations. I assume the residual is held between acquisition windows and decays by the same factor in each new window. The block mean therefore contains the average of four successive residuals. I do not charge the first error four times. Nor do I assume averaging erases it.

Replace `clean` with `short`. At 0.8 µs the first 10 mV transition still passes with +3.355 µV. The 800 mV change leaves +268.370 µV on its first observation. The following residuals are much smaller. Their signed mean including the first is about +67.115 µV at the converter.

The current path in this exercise has a sensitivity of 0.2 V/A. The mean error corresponds to +335.575 µA of feedback bias. In the CC row the requested and actual currents agree. Subtracting feedback from the request now gives an error of −335.575 µA. That exceeds my 250 µA allowance even before adding any other contribution. The program reports `CC-error`. It stops before simulating a controller response.

For voltage I use a sensitivity of 0.5 V/V. The same mean residual contributes +134.230 µV at the terminals. The CV target in the input table is 2100000 µV at the converter and the comparison level is 2100050 µV. The gap of 50 µV there represents 100 µV at the terminals. The positive residual is enough to bridge it. The program flags `early-CV`. Approach from below and the absolute error is identical, but the premature upward crossing disappears.

That comparison isolates settling. It uses a continuous estimate before rounding or adding noise. It identifies a mechanism capable of changing the decision under the stated assumptions. It cannot predict the exact code an actual comparator would see.

## Give the other errors their own units

I keep a conservative sum of deterministic contributions referred to the converter input. Imagine translating a gain tolerance and a reference uncertainty into voltage at the operating point of interest. I allocate 8 and 6 µV respectively and 10 µV to offset. For current I allow another 5 µV for shunt tolerance and 4 µV for its temperature dependence. These allocations are fixed for this small exercise. In a wider sweep several of them would change with the signal or temperature.

I add a rounding allowance of 7.8125 µV and the magnitude of the mean residual, then divide by the appropriate sensitivity. For the large current step in the clean run the bound is 206.323 µA. For the positive residual on the voltage channel it is 64.529 µV at the terminals. Both pass their respective 250 µA and 100 µV limits. The short run raises them to 539.638 µA and 197.855 µV. A bound crossing a limit means the allocation fails even when one particular sign would help the comparator.

Random noise gets a separate calculation. Two independent sources with mean 0 and RMS levels of 3 and 4 µV combine to 5 µV RMS by the square root of the sum of squares. With independence across samples too, four observations bring that to 2.5 µV RMS at the ADC. That becomes 12.500 µA or 5.000 µV at the two physical inputs. These are statistical estimates. Adding an RMS number to a worst-case sum would need an explicit probability model or a chosen margin. The program prints RMS separately and makes no probability claim.

## The cost appears after acquisition

The period is 2 µs and the block result is applied 1 µs after its last sample. The oldest observation in a four-sample block is then 7 µs old. I allow 8 µs. This is an age check, distinct from the group delay of a sliding filter or a complete loop stability analysis.

Try `long`. Eight observations reduce the current noise estimate to 8.839 µA RMS and the voltage estimate to 3.536 µV RMS. The oldest input is now 15 µs old. Every row fails on age alone.

For the exercise I keep the longer acquisition and the shorter block. In a design review I would first ask whether the remaining period accommodates the real conversion and transfer schedule. If it does not, stretching the period reduces the update rate. A faster driver may preserve that rate at a cost in power and verification of stability under a switched load. The decision needs more than an ADC bit count. I would want the preceding channel, the first sample, the value actually used by the loop and the time it took to get there.

[Lab guide](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/29-settling-error) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/29-settling-error/src/settle.py) · [Input vectors](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/29-settling-error/fixtures/settle.csv) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/29-settling-error/tests/test_settle.py) · [Decision record](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/29-settling-error/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/29-settling-error/src/settle.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/29-settling-error/tests/test_settle.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/29-settling-error/src/settle.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/29-settling-error/README.md)

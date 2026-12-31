# Which Voltage Does the CV Loop See?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![Two equal terminal differences at different common-mode voltages](cover.png)

*In this simulation the first wrong decision appears at tick 2. The first wrong voltage appears at tick 0. I would miss two useful observations if I started the investigation at the switch to constant voltage.*

## Put the voltmeter in the sentence

“The voltage has reached the limit” sounds precise until I try to put the two ends of a voltmeter into that sentence. Across the battery terminals? Across the converter outputs, with the current path between them and the battery included? Across a shunt? Each is a legitimate difference of potentials. A controller can make a perfectly consistent decision about the wrong one.

I worked on voltage measurement and op amp signal conditioning for constant-current and constant-voltage control. The application I reviewed took terminal feedback through an external measurement path. A separate reading of the DC link from an internal ADC entered the calculation that translated a voltage command into duty. Both quantities have units of volts. One tells the voltage loop what it sees at its measurement point. The other helps express a command as a fraction of the available bus.

That division of labor survives in the software. I cannot recover the physical taps, divider, isolation, lead resistance or amplifier topology from it. I built a small numerical experiment where I can move the taps independently of the battery. The voltages and input windows below are invented for that experiment.

This is part 27 of Digital Power Control on the TMS320F28377D. Part 03 set the polarity of the two terminals. Part 10 followed the current reference as control moved from CC to CV. Part 26 used another pair of sense points to recover current. Here I am interested in the voltage just before the decision in part 10.

## Hold the difference still

Take two battery potentials relative to an imaginary common reference. In the first row they are 5200 and 1200 mV. Their difference is 4000 mV and their average is 3200 mV. Now add 2200 mV to both. The two numbers become 7400 and 3400 mV. The difference stays at 4000 mV. Their average is now 5400 mV.

The first subtraction seems to have disposed of the common voltage. The physical receiver still has to accept both inputs before it can perform that subtraction. This is why I keep two coordinates in the exercise. The differential coordinate is `p − m` and the common-mode coordinate is `(p + m) / 2`, where p and m denote the potentials at the sense points. Adding the same voltage to each moves only the second coordinate.

I assume a difference stage whose output in millivolts is `500 + 0.5 × (p − m)`. The 500 mV term is a bias. In both rows the output is 2500 mV. Subtracting the bias and dividing by 0.5 returns 4000 mV. That round trip looks almost too easy because I gave the forward and inverse transformations exactly matching coefficients. Its purpose is to expose what happens around them.

## Keep four limits on the same page

I write the input and output limits alongside the equation before I do the inverse. All four windows are inclusive for this synthetic model.

| Quantity checked | Allowed range | Tick 0 | Tick 1 |
|---|---:|---:|---:|
| Each tap, mV | 0–8000 | 5200, 1200 | 7400, 3400 |
| Average of taps, mV | 1000–6000 | 3200 | 5400 |
| Linear stage output, mV | 200–3100 | 2500 | 2500 |
| ADC input, mV | 0–3000 | 2500 | 2500 |

The average limit is a rule for this entire hypothetical front end. In a resistor network the actual op amp pins can see different potentials from the two external taps. [TI's SBOA422, page 1, equations 4 and 5](https://www.ti.com/lit/pdf/sboa422) shows why the network matters when checking the common-mode range. Page 2 goes further. Mismatched ratios can turn common-mode movement into an output error even before a limit is crossed. A zero adjustment at one common voltage cannot remove that dependence everywhere.

The stage output and ADC input checks deserve separate rows. An output of 3050 mV would still be linear by my assumption and already outside the ADC range. Conversely, a plausible ADC reading cannot show that the preceding amplifier was linear. [SBOA274A, Design Notes and Design Steps](https://www.ti.com/lit/an/sboa274a/sboa274a.pdf) is a useful companion when considering resistor matching and output swing.

Even the term “differential ADC” needs a location. [The F2837xD data sheet, section 6.10.1.1.1 and Figure 6-35](https://www.ti.com/lit/ds/symlink/tms320f28377d.pdf) describes the internal converter's differential inputs and their common-mode condition. That is a specification for a pair of MCU pins. It cannot establish where the external terminal sensing circuit took its signal.

## Move both taps and watch the first rejection

Run `python3 -B src/voltage.py clean`. The first two reconstructed voltages agree exactly at 4000 mV. The remaining rows rise to 4100 and 4200 mV. I use an inclusive upward boundary at 4200 mV for charge. The ideal comparator and its counterpart using feedback agree at every tick. The program prints `first_failure=none`.

Now run `lift` in place of `clean`. Every tap is 700 mV higher. At tick 0 the pair still fits. At tick 1 the upper tap reaches 8100 mV. The average reaches 6100 mV. Two limits have been exceeded, but the program reports `tap-range` because it checks the individual nodes first. The arithmetic difference would still be exactly 4000 mV. I withhold the result.

This is deliberately more information than a single ADC reading gives me. I know the two tap voltages because they are inputs to the exercise. In a design that digitizes only the difference, the processor may have no independent view of either tap. The range checks here express conditions a design must justify. They do not promise that firmware can recognize every violation.

## A valid answer to the wrong question

For the third run I leave the battery potentials alone. Positive current flows into the positive battery terminal during charge. I place the positive sense point upstream of a hypothetical 0.06 Ω section carrying that current and leave the negative sense point at its terminal. In this arrangement the positive tap reads high by `i × R`. The drop is in the current path. I am not assuming that the full charge current flows through a sense wire.

Run `python3 -B src/voltage.py lead`. At 1000 mA the extra drop is 60 mV. The first two feedback values are both 4060 mV. Both comparators still say the voltage is below the boundary. The program prints `agree` twice. If all I had saved were the decision bits, I would have lost the first clue.

At tick 2 the input row is 7700 mV, 3600 mV and 2000 mA. The battery difference is 4100 mV. The extra 120 mV raises the positive tap to 7820 mV. Its average with the other tap is 5710 mV. The stage delivers 2610 mV and the inverse returns 4220 mV. Every range check passes. The feedback has crossed the threshold while the battery is still 100 mV short. The first failure is `early-CV` at tick 2.

At tick 3 current is zero. The drop disappears and both sides report 4200 mV. A static check at that point could look impeccable. The exercise remembers the earlier disagreement. It compares independent decisions at each tick without simulating a latched mode, hysteresis, discharge or the next current command.

## What I give up by subtracting early

I chose a single ideal difference stage to keep the two experiments easy to separate. With two digital readings I could inspect each input afterward. I would also need enough range for each channel, two gain estimates and a way to account for sampling skew. If both nodes rise together but one is read later, the subtraction can include part of that rise. Part 06's question about sample age comes back in a different guise.

A single difference stage avoids that particular skew in the model. It places more responsibility on resistor matching, input range and common-mode rejection, and it hides the two absolute values. Neither approach corrects a choice of sense point by itself. The question I would bring to a CV review is therefore quite specific. At the first disputed decision, which two potentials contributed to the feedback, how much current was flowing, and did the receiver still have room to measure both?

[Lab guide](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/27-voltage-sensing) · [Model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/27-voltage-sensing/src/voltage.py) · [Input vectors](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/27-voltage-sensing/fixtures/voltage.csv) · [Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/27-voltage-sensing/tests/test_voltage.py) · [Decision record](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/27-voltage-sensing/ADR.md)

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/27-voltage-sensing/src/voltage.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/27-voltage-sensing/tests/test_voltage.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/27-voltage-sensing/src/voltage.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/27-voltage-sensing/README.md)

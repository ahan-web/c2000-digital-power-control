# Which Filter Did the Controller Read?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

![At update 2 the selected average reads 2 A while averaging the low-pass output gives 1 A](cover.png)

*Two filter calls appear in order. Drawing an arrow from the first to the second is almost automatic. Then a 6 A step arrives and the drawing predicts 1 A where the program reads 2 A.*

## Start at the subtraction

Part 07 left us with a calibrated current. Suppose the next calculation subtracts feedback from a reference. I would put a mark on the operand of that subtraction and work backward through every assignment that could reach it. This is a small change in reading order, but it changes the question from which filters ran to which value survived long enough to matter.

On one path I reviewed, a one-pole low-pass computation wrote a candidate. A history update took converted measurements as its inputs. Early in an operating stage, a moving average could overwrite the feedback. Later that overwrite no longer applied. A separate branch could also assign an integral gain for the current controller. Those are observations about the order of operations in source. They give no measured step response.

A second reader could reasonably ask where the low-pass state lives. If the next recursion reads the previous update's final feedback, an overwrite changes the next low-pass value. If the state lives separately, that same overwrite changes only the current selection. Looking at the final assignment cannot resolve the next read. I want both addresses, or an equivalent data-flow argument, before claiming to know the recurrence.

## A stage can have a clock of its own

The branch also depended on a count. Following its updates through reporting showed that the relevant count advanced with channel reports during operation. Treating it as a count of every control invocation would shorten the inferred early interval whenever reporting is slower. A variable that sounds like elapsed time may actually be counting opportunities to send data.

That distinction is especially easy to miss after working out a channel period in Part 05. Knowing how often a controller can run still leaves several choices for advancing a stage. Does a report count before this calculation or after it? Can a report be skipped? Is the counter reset at the start of a new stage? Each choice can move the boundary without changing a single filter coefficient.

I made the order explicit in the [host replay](https://github.com/ahan-web/c2000-digital-power-control/tree/f3679a91ffefd728da4abf92a5c91415d6803c58/08-filter-delay). A row represents one update of one channel. Its report flag takes effect after the feedback read and accumulation. The first two completed reports delimit the early interval. A single synthetic stage starts with a report count of 0. The first report comes after update 1 and the next after update 3, counting updates from 0. Thus update 3 still selects the early path.

## Calculate the first disagreement by hand

The [input table](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/08-filter-delay/fixtures/step.csv) contains 0, 0, 6, 6, 7, 5, 6 and 6 A. Positive current enters the positive terminal of the battery. The nominal 6 A step begins at update 2. I placed a small positive and negative disturbance after the first two high samples so the transition itself stays easy to calculate. Every run uses this exact sequence, including the disturbance.

The [model](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/08-filter-delay/src/filter.py) keeps a private low-pass state. Each update moves that state halfway from its previous value toward the new sample. A separate window holds the most recent three converted samples. Both histories begin at 0 A and continue to update even while the other branch supplies feedback. During the early interval the controller reads the mean of the window. Later it reads the low-pass state directly.

At update 2 the low-pass candidate is 3 A. The window holds 0, 0 and 6, so the selected feedback is 2 A. Feeding the low-pass candidate into that window instead would give 0, 0 and 3. The resulting 1 A is the first visible disagreement. There is no need to fit a time constant or compare long plots to distinguish the two interpretations.

One update later the low-pass state is 4.5 A. The correct window now averages 0, 6 and 6 to get 4 A. The cascaded alternative averages 0, 3 and 4.5 to get 2.5 A. Only after that read does the second report arrive. On update 4 both interpretations expose the same warm low-pass state, halfway between 4.5 and 7, which is 5.75 A.

Run `python3 -B src/filter.py fixtures/step.csv --cascade`. The option changes only the source feeding the window. The later selection still bypasses that window. The process exits 1 with `FAIL n=2 expected=2 got=1 A`. By the end, feedback is 5.84375 A in both runs. A test of the final value alone would accept the wrong connection.

There is a third plausible calculation. If the low-pass recurrence reused the previous selected value, its input state on update 3 would be 2 A. Moving halfway toward 6 A would produce 4 A. The early average would still read 4 A, masking the different state for another update. At update 4 the shared-state interpretation would finally yield 5.5 A instead of 5.75 A. This is a hand calculation for an alternative implementation, separate from the cascade option.

I would use those two sample numbers as a reading guide. A disagreement at update 2 sends me back to the source of the moving-average inputs. Agreement there followed by a disagreement at update 4 makes me inspect state ownership and report timing. Neither symptom uniquely identifies a defect. They narrow the list of assignments worth examining while the history is still short enough to reconstruct by hand.

## Two ways to change an accumulated error

To expose a consequence of that short disagreement, I added a deliberately plain sum. At each update it adds a gain times the difference between a fixed 6 A reference and the selected feedback. The reference is already present during the first two samples at 0 A. The gain is 0.25 early and 0.5 later, in arbitrary accumulator units per ampere. These numbers have no tuning significance.

The default run ends at 5.171875. The cascade run ends at 5.796875. Their difference is exactly 0.625. The early feedback differences of 1 and 1.5 A multiplied by the early gain explain all of it. Once the feedback paths rejoin, each subsequent addition is identical. The old discrepancy stays in the sum even though it disappears from the measurement display one might build from the final samples.

Now remove the cascade option and run with `--fixed-gain`. Holding the gain at 0.25 leaves every feedback value unchanged and lowers the final sum to 4.8359375. Both this run and the default exit 0 because the verdict concerns the feedback sequence and crossing time. No accumulated value drives a plant here. In a closed loop a changed control output could alter later measurements, so this isolation is a property of the experiment.

## Name the delay before quoting it

My delay measure is the index of the first feedback sample at or above 3 A minus the step index. The default first reaches at least 3 A at update 3, a delay of 1 update. The cascade reaches that threshold at update 4, a delay of 2 updates. These are first crossings on one noisy trace. They supply neither a frequency-dependent group delay nor a settling time. Converting them into seconds would also require the actual channel intervals.

TI's [Introduction to digital power control slides](https://www.ti.com/lit/ml/sprb211/sprb211.pdf), slides 7–12, place acquisition, quantization and PWM resolution in the same signal chain. Slide 21 builds a delay budget for a voltage-mode buck using an assumed conversion and execution interval and a PWM reload convention. The exercise here ends earlier, at a software read. Borrowing the slide's time estimate would silently add assumptions about a different controller.

One of the [tests](https://github.com/ahan-web/c2000-digital-power-control/blob/f3679a91ffefd728da4abf92a5c91415d6803c58/08-filter-delay/tests/test_filter.py) suppresses just the report after update 3. At update 4 the average is now 19/3 A instead of the selected 5.75 A in the original run. Always selecting the moving average would remove that dependence on reporting. A selector buys a different early response at the cost of two live histories and a possible jump at handoff. The next time a trace changes near a stage boundary, I would ask for the report event and the last feedback write alongside the gain.

## Source Code & Tests

- [C11 Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/08-filter-delay/src/filter.c)
- [C11 Unit Tests](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/08-filter-delay/tests/test_filter.c)
- [Python Reference Implementation](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/08-filter-delay/src/filter.py)
- [Build & Run Instructions](https://github.com/ahan-web/c2000-digital-power-control/blob/d0f7368ffc01002bfb9981d159b326e60547d096/08-filter-delay/README.md)

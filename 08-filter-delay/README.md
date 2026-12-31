# 08 · Trace the final feedback write

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

Run Python 3.8+ with the standard library from this directory. No plant, board or real clock is involved.

```sh
python3 -B -m unittest discover -s tests -v
python3 -B src/filter.py fixtures/step.csv
python3 -B src/filter.py fixtures/step.csv --fixed-gain
python3 -B src/filter.py fixtures/step.csv --cascade
```

Tests and the first two replays exit 0. The last replay intentionally exits 1. Selected outputs are shown below.

| Replay | Feedback at n=2,3 (A) | Final sum | Half-delay (updates) | Verdict |
| --- | --- | --- | --- | --- |
| Default | 2, 4 | 5.171875 | 1 | PASS |
| Fixed gain | 2, 4 | 4.8359375 | 1 | PASS |
| Cascade during early selection | 1, 2.5 | 5.796875 | 2 | FAIL n=2 expected=2 got=1 A |

## How to read a row

A is synthetic signed current, positive into the battery positive terminal. One step marker denotes the transition to nominal 6 A. Start both histories at zero. Update the one-pole state halfway toward the sample. With fewer than two prior reports select the last three inputs averaged with zero padding. Otherwise select the one-pole state. Count each report_after flag after the decision.

Accumulate k times (6 minus feedback) in arbitrary units. Scheduled k changes from 0.25 to 0.5 at the same boundary. Fixed gain keeps 0.25. Cascade feeds the history from the one-pole state. Only feedback and the first crossing of 3 A relative to the step determine the CLI verdict. Each expected_A entry is a hand-calculated reference, compared with 1e-9 A absolute tolerance. The crossing index must match exactly.

This fixture assumes one upward step with no earlier crossing. The half-delay is specific to this trace. The sum has no actuation, saturation or closed-loop dynamics.

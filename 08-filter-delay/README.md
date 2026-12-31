# 08 · Trace the final feedback write

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host exercise

[Source](src/filter.c) · [Types](src/filter.h) · [Tests](tests/test_filter.c)

Count reports after the read. At update 2 the default selects 2 A and reaches half the step one update later. With `--fault` the window takes low-pass outputs, giving `FAIL n=2 expected=2 got=1 A` and a two-update delay. Try `--fixed-gain` for unchanged feedback and a final sum of 4.8359375 (exit 0).

C and Python agree in all three modes on eight readings each, including the selected feedback, sum, crossing and verdict. The C trace holds at most eight updates with one step marker and rejects any earlier crossing. Host floating-point results and update counts give no C28x execution time or closed-loop response.

Run here with the built-in synthetic records, without Python or an SDK. Use a host with binary64 doubles. Compare the results with the [fixtures](fixtures/) and Python runs below. The default and tests exit 0. The last command intentionally exits 1.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-08.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

## Python reference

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

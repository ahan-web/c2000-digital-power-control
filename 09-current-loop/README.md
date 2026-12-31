# 09 · Where Does the Proportional Term Act?

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host lab

[Source](src/current.c) · [Types](src/current.h) · [Tests](tests/test_current.c)

Compare the I-P state with the clipped output. A duty clamp alone supplies no residual to the next update.

Run from this directory. The C example embeds synthetic inputs and needs no Python or SDK.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-09.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

Expect `PASS integrator trace`. Reversing the correction gives `FAIL k=3 integrator=7.5 expected=5.5` while both duties remain 0.70. The example and tests exit 0 on success. The final command intentionally exits 1.

Both signs of the correction matched Python over all seven typed rows, as did the two five-sample plant responses and the three margin results (absolute tolerance 1e-9). The two linear experiments omit saturation. Host `double` arithmetic and library calls give no C28x precision or timing guarantee.

## Three independent checks

The replay reads reference and measured current in amperes, terminal voltage in volts and a hand-calculated voltage state after each update. Positive current enters the battery positive terminal. Start with 1 V of state and zero residual. Integrate half the error per sample plus half the previous residual. The two P columns compare contributions only. The PI column does not drive the replay. Reverse the residual sign to see why the first bad state appears one row after clipping. Failure output below shows the tail.

The separate linear step experiment prints five current deviations for each controller. The margin calculation solves for unity gain in cycles per sample and subtracts one sample of phase. Its illustrative 45° target is tested separately. An empty trace or a state mismatch fails the replay. This exercise assumes well-formed rows and omits sampled hardware, battery dynamics and a closed-loop saturation recovery test.

## Run locally

Use Python 3.9+ with the standard library from this directory. [Inputs](fixtures/step.csv) are synthetic. No board or network is involved. Run each command separately.

```sh
python3 -B -m unittest discover -s tests -v
```

Expect `OK`. The [model](src/model.py) prints the following results. [Tests](tests/test_model.py) also exercise boundary cases.

## Passing cases (exit 0)

```sh
python3 -B src/model.py fixtures/step.csv
```

```text
I-P 0.200 0.440 0.648 0.802 0.903
PI 0.600 0.920 1.064 1.109 1.105
cycles/sample=0.0999 PM=59.28 delayed=23.31 deg
k x P_ip P_pi raw limited duty
0 1.0 -1.0 0.0 4.0 4.0 0.65
1 1.5 -1.0 1.0 4.5 4.5 0.68125
2 4.0 -1.0 5.0 7.0 5 0.7
3 5.5 -1.0 5.0 8.5 5 0.7
4 2.75 -1.0 -2.0 5.75 5 0.7
5 1.375 -1.0 -2.0 4.375 4.375 0.673438
6 1.375 -1.0 0.0 4.375 4.375 0.673438
PASS integrator trace
```

## Intentional failures (exit 1)

```sh
python3 -B src/model.py fixtures/step.csv --reverse
```

```text
3 7.5 -1.0 5.0 10.5 5 0.7
FAIL k=3 integrator=7.5 expected=5.5
```

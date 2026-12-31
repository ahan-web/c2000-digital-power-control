# What Does a Buck Converter Actually Control?

[Article](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host exercise

[Source](src/buck.c) · [Types](src/buck.h) · [Tests](tests/test_buck.c)

Keep the 1 mV limit exact. Multiply input millivolts by duty in thousandths to get microvolts, then subtract the target in the same units. The default shows both ways to handle the supply change, with outputs of 6.0000 and 4.8000 V. With `--fault`, holding duty and the old prediction gives `error=-1.2000 V FAIL outside voltage tolerance`.

C and Python agree on output, signed error and verdict for all five rows. The C inputs use integer millivolts and thousandths. Widen before multiplying, especially with 16-bit C28x integers. This equilibrium check has no switching or feedback timing.

Run here with the built-in synthetic records, without Python or an SDK. Use a host with 32-bit and 64-bit exact-width integers. Compare the results with the [fixtures](fixtures/) and Python runs below. The default and tests exit 0. The last command intentionally exits 1.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-01.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

## Python reference

Each row describes an independent, ideal continuous-conduction equilibrium. Enter positive input volts and a duty fraction strictly between 0 and 1. The target is a prediction in volts. Compare input times duty against the target with an inclusive absolute tolerance of 0.001 V using decimal arithmetic. Error means computed minus target.

The last passing row accepts the changed output. The failing row keeps the old prediction. Change only its target to 4.8 in a scratch copy to check which assumption failed. This exercise has no load dynamics, dead time, losses, ripple, discontinuous conduction or feedback implementation.

## Reproduce locally

Use Python 3.8 or later with its standard library, from this folder. All inputs are synthetic. No device is involved. Run the commands after the dollar signs. The exit lines give expected process status.

```text
$ python3 -B src/buck.py fixtures/normal.csv
base output=6.0000 V error=+0.0000 V PASS
adjusted output=6.0000 V error=+0.0000 V PASS
fixed output=4.8000 V error=+0.0000 V PASS
exit 0

$ python3 -B src/buck.py fixtures/fault.csv
base output=6.0000 V error=+0.0000 V PASS
held output=4.8000 V error=-1.2000 V FAIL outside voltage tolerance
exit 1
```

## Check the boundaries

```sh
python3 -B -m unittest discover -s tests -v
```

Expect 4 tests and OK. See [source](src/buck.py), [inputs](fixtures/) and [tests](tests/test_buck.py). Use complete nonempty tables in the supplied schema. Malformed files fall outside this exercise.

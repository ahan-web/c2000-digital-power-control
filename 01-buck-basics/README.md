# What Does a Buck Converter Actually Control?

[Article](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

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

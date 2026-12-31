# When Does a Sample Reach the PWM?

[Article](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host exercise

[Source](src/timeline.c) · [Types](src/timeline.h) · [Tests](tests/test_timeline.c)

Compare the first dependent read with readiness and the write with its intended load. A ready-time read passes, a load-time write fails. Expect **+1, +6** ticks and PASS. With `--fault` the margins improve on the write side but become **−2, +8** with `FAIL early read`. Try `--late` for **+1, +0** and `FAIL missed deadline` (exit 1).

C and Python agree across three traces on stable event order, margins and issues. Signed 32-bit ticks on one virtual clock are widened before subtraction. A C28x trace would need its own clock, wrap and same-cycle arbitration rules.

Run here with the built-in synthetic records, without Python or an SDK. Use a host with 32-bit and 64-bit exact-width integers. Compare the results with the [fixtures](fixtures/) and Python runs below. The default and tests exit 0. The last command intentionally exits 1.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-02.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

## Python reference

Use one row per event, shuffled, with integer ticks on a single invented clock. Trigger starts acquisition, hold ends it, ready denotes readable data, entry starts the handler and read is its first use of this result. Write means the shadow write has arrived. Load is the intended transfer. Edge is a candidate output event only.

Read at ready is accepted. Write at load fails the strict deadline. Printed order at a tie follows CSV order and has no hardware meaning. The early case buys spare ticks with an invalid read. The late case loses all write margin. Move write to 29 in a scratch copy of the latter and expect one tick of margin. This checks one result and one target boundary. It cannot resolve clock crossings, actual old data, overwritten registers, output qualification or gate motion.

## Reproduce locally

Use Python 3.8 or later with its standard library, from this folder. All inputs are synthetic. No device is involved. Run the commands after the dollar signs. The exit lines give expected process status.

```text
$ python3 -B src/timeline.py fixtures/normal.csv
trigger hold entry ready read write load edge
read-ready=+1 load-write=+6 ticks
PASS
exit 0

$ python3 -B src/timeline.py fixtures/early.csv
trigger hold entry read ready write load edge
read-ready=-2 load-write=+8 ticks
FAIL early read
exit 1

$ python3 -B src/timeline.py fixtures/late.csv
trigger hold entry ready read load write edge
read-ready=+1 load-write=+0 ticks
FAIL missed deadline
exit 1
```

## Check the boundaries

```sh
python3 -B -m unittest discover -s tests -v
```

Expect 6 tests and OK. See [source](src/timeline.py), [inputs](fixtures/) and [tests](tests/test_timeline.py). Use complete nonempty tables in the supplied schema. Malformed files fall outside this exercise.

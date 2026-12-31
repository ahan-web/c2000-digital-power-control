# Which Core Can Start the Loop?

[Article](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host exercise

[Source](src/startup.c) · [Types](src/startup.h) · [Tests](tests/test_startup.c)

Follow one boot in order. CPU1 enable and CPU2 readiness can trade places, but both must precede consumption. Expect `epoch=7 PASS consumption allowed`. With `--fault` only the ready generation changes to 6, producing `FAIL stale ready`. Try `--missing`, `--registered` and `--conflict` for the other three failures (each exits 1).

C and Python agree across five traces on the first violation or permission to consume. Records model two cores, loop and host run sections and a separate expected 32-bit epoch. Each trace assumes a single boot request. No C28x linker placement, memory transfer, IPC ordering or reset behavior is verified.

Run here with the built-in synthetic records, without Python or an SDK. Use a host with exact-width 32-bit integers. Compare the results with the [fixtures](fixtures/) and Python runs below. The default and tests exit 0. The last command intentionally exits 1.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-04.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

## Python reference

Use an ordered CSV with event, core, item and integer generation. For link and copy events, core identifies the target image, without specifying who prepares it. A loader may therefore prepare the CPU2 run area before the boot request in this exercise. The final CLI argument supplies the expected generation independently. Link rows stand for a run allocation, copy for preparation of that allocation. CPU1 requests peer boot and must exclusively own PWM in this example. The peer requires its host copy and a boot request before announcing readiness. CPU1 must register and enable its copied loop before consumption. Enable and ready can occur in either order.

The checker stops at the first violation. Delete the ready row in a scratch copy of normal to get “peer not ready”. The sole modeled consumer uses the first permitted input. No reset within a trace, address validation, interrupt masking model, boot ROM emulation, timeout, physical PWM action or proof of valid samples is included.

## Reproduce locally

Use Python 3.8 or later with its standard library, from this folder. All inputs are synthetic. No device is involved. Run the commands after the dollar signs. The exit lines give expected process status.

```text
$ python3 -B src/startup.py fixtures/normal.csv 7
epoch=7 PASS consumption allowed
exit 0

$ python3 -B src/startup.py fixtures/missing.csv 7
epoch=7 FAIL missing run section for loop
exit 1

$ python3 -B src/startup.py fixtures/stale.csv 7
epoch=7 FAIL stale ready
exit 1

$ python3 -B src/startup.py fixtures/registered.csv 7
epoch=7 FAIL registered only
exit 1

$ python3 -B src/startup.py fixtures/conflict.csv 7
epoch=7 FAIL conflicting PWM owners
exit 1
```

## Check the boundaries

```sh
python3 -B -m unittest discover -s tests -v
```

Expect 7 tests and OK. See [source](src/startup.py), [inputs](fixtures/) and [tests](tests/test_startup.py). Use complete nonempty tables in the supplied schema. Malformed files fall outside this exercise.

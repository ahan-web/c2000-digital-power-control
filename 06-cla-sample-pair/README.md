# 06 · Pair two timestamped FIFO streams

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host exercise

[Source](src/pairs.c) · [Types](src/pairs.h) · [Tests](tests/test_pairs.c)

Pop both heads before checking either one. The matched run publishes two pairs with 2 and 3 µs skew. With `--fault`, expect `rejected=5` from a stall, repeated generation, wrong channel, excess skew and expired voltage. A rejection never advances the published generation.

C and Python agree across both traces on all eight decisions, reported ages, skew and first failures. C owns two slots per queue and stops on overflow. Requests use X or Y and unsigned 32-bit generations and times without wrap. C28x and CLA shared-memory coherence and task timing require separate evidence.

Run here with the built-in synthetic records, without Python or an SDK. Use a host with exact-width 32-bit integers. Compare the results with the [fixtures](fixtures/) and Python runs below. The default and tests exit 0. The last command intentionally exits 1.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-06.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

## Python reference

From this directory use Python 3.8+ with the standard library. The queue entries are synthetic metadata. There are no peripheral accesses.

```sh
python3 -B -m unittest discover -s tests -v
python3 -B src/pairs.py fixtures/matched.csv
python3 -B src/pairs.py fixtures/faults.csv
```

Tests and matched input return 0. The last command returns 1 by design. The two outputs follow in order.

```text
X/1 PUBLISH ages=9,7 skew=2 us
Y/1 PUBLISH ages=10,7 skew=3 us
rejected=0
```

```text
X/1 PUBLISH ages=9,7 skew=2 us
Y/1 DROP I stalled
X/2 DROP I repeated or older
Y/2 DROP V channel mismatch
X/3 DROP skew=6 us
Y/3 DROP V age out of range
rejected=5
```

## Replay rules

Rows arrive in order. V and I groups each hold channel, generation and acquisition time in virtual microseconds. Blank groups enqueue nothing. A blank request means enqueue only. A request supplies the expected channel, generation and read time. After enqueuing, consume at most one head per stream, discarding both candidates on any rejection. Leftover entries fail the run.

Check V then I. Require the requested channel, a generation newer than the last published one for that channel and equal to the request, age in [0, 12] µs, then absolute skew at most 3 µs. Report the first violation per request. A stall means an empty queue at that deadline. There is no causal diagnosis, wraparound, retry, synchronization or device timing model. These invented tags and thresholds require independent justification in any other context.

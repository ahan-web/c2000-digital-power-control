# 22 · Close one offline batch before declaring a candidate

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host lab

[Implementation](src/receive.c) · [Record types](src/receive.h) · [Tests](tests/test_receive.c)

Count distinct positions separately from received octets. Keep the staged copy until the final fragment, since a late overlap can still contradict a complete batch. The default gives `CANDIDATE target=CPU2 unique=8 received=10 writes=0` (exit 0). With `--fault`, a repeat masks a hole and produces `REJECT gap at=2 unique=6 received=8` (exit 1).

Typed fragments cover all five Python batches and the same reference. Use a host with `uint8_t` and `int32_t`. This lab accepts CPU1 or CPU2 and stages up to 32 octets per call. A C28x C byte occupies 16 bits, so host byte indexing cannot be copied directly. No network, flash, authentication or boot path is involved.

Run from this directory. The tests exit 0 silently on success.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-22.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

`reference.csv` contains one target and the expected octets in hexadecimal. Its decoded length defines the permitted interval. The second CSV lists arrivals by target, zero-based octet offset and nonempty hexadecimal payload. One file represents one transfer ending at EOF. No network, device or persistent output is used.

## Reproduce

Run each command separately from this directory using Python 3.9+ and its standard library. All input is synthetic.

```sh
python3 -B -m unittest discover -s tests -v
```

Expect 8 passing tests and exit 0.

### Accept arrivals.csv (exit 0)

```sh
python3 -B src/receive.py fixtures/reference.csv fixtures/arrivals.csv
```

```text
CANDIDATE target=CPU2 unique=8 received=10 writes=0
```

### Reject gap.csv (exit 1)

```sh
python3 -B src/receive.py fixtures/reference.csv fixtures/gap.csv
```

```text
REJECT gap at=2 unique=6 received=8
```

### Reject conflict.csv (exit 1)

```sh
python3 -B src/receive.py fixtures/reference.csv fixtures/conflict.csv
```

```text
REJECT conflict at=3
```

### Reject wrong.csv (exit 1)

```sh
python3 -B src/receive.py fixtures/reference.csv fixtures/wrong.csv
```

```text
REJECT target=CPU1 expected=CPU2
```

### Reject corrupt.csv (exit 1)

```sh
python3 -B src/receive.py fixtures/reference.csv fixtures/corrupt.csv
```

```text
REJECT content at=7
```

## Interpretation and limits

The good batch has two repeated octets. In the gap case a repeat hides two absent positions. The conflict arrives after full coverage. The other cases demonstrate a mismatched destination and a changed final octet.

Target, range and overlap errors stop processing immediately. At EOF the first missing or unequal position in ascending order wins. Use well-formed CSV and hex. The in-memory dictionary grows with unique positions and the reference must fit locally. An exact fixture comparison supplies no identity, authorization, freshness, durability or boot evidence.

[TI SPRUJH3 §3](https://www.ti.com/lit/pdf/sprujh3) · [TI SPRABV4I §5](https://www.ti.com/lit/an/sprabv4i/sprabv4i.pdf)

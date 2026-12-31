# 20 · Specify wire fields in octets

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host lab

[Implementation](src/octets.c) · [Record types](src/octets.h) · [Tests](tests/test_octets.c)

Compare a direct big-endian encoding and a three-word split against literal octets. The three Python reference vectors each give `words=3 octets=6` (exit 0). With `--fault`, the two typed bug vectors report `sent=3 expected=6 octets` and `double_tag_offset=4 expected=8 octets` (exit 1). Only the separate packed double probe changes width with the modeled ABI.

Use a host with 8-bit C bytes, IEEE binary32 float and binary64 double, each in the byte order of its matching unsigned integer. Supply finite currents exactly representable in binary32. A C28x C byte is 16 bits. This host exercise models word splitting explicitly and makes no prediction about native struct padding.

Run from this directory. The tests exit 0 silently on success.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-20.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

Each row checks two separate records. `amps` is exactly representable in binary32 and positive into the battery’s positive terminal. `tag` is hexadecimal. `hex` is an independent big-endian reference for binary32 followed by a 16-bit tag. `sent_octets` counts that wire record. In the second record only, `abi` selects the width of a plain double and `tag_offset` is the zero-based octet position immediately after it.

## Reproduce

Run each command separately from this directory using Python 3.9+ and its standard library. All input is synthetic.

```sh
python3 -B -m unittest discover -s tests -v
```

Expect 6 passing tests and exit 0.

### Accept vectors.csv (exit 0)

```sh
python3 -B src/octets.py fixtures/vectors.csv
```

```text
PASS 3fc00000a17c words=3 octets=6 double_tag_offset=4
PASS c010000035e1 words=3 octets=6 double_tag_offset=8
PASS 000000007d04 words=3 octets=6 double_tag_offset=8
```

### Reject bugs.csv (exit 1)

```sh
python3 -B src/octets.py fixtures/bugs.csv
```

```text
sent=3 expected=6 octets
double_tag_offset=4 expected=8 octets
```

## Interpretation and limits

The first defect counts three words as three octets. The second applies the four-octet offset to an eight-octet scalar. Try correcting each independently, keeping the wire bytes fixed.

Use well-formed rows matching the supplied schema. Both encoders use Python’s IEEE packing. Golden bytes guard against common ordering errors. The packed probe ignores native padding, pointer units, compiler behavior and transport hardware. No conversion timing is implied.

[TI SPRU514W §6.3](https://www.ti.com/lit/ug/spru514w/spru514w.pdf) · [TI C28x COFF to EABI](https://software-dl.ti.com/ccs/esd/documents/C2000_c28x_migration_from_coff_to_eabi.html)

# Recover 18 signed bits from two host words

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [README](README.md) · [ADR](ADR.md)

Digital Power Control on the TMS320F28377D · 28

## Host C11 lab · Test the low bits and the sign boundary

[Source](src/decode.c) · [Types](src/decode.h) · [Tests](tests/test_decode.c)

The decoder validates two input words before shifting an unsigned 32-bit value. Clearing both low bits still preserves zero and the negative endpoint. Try the adjacent counts to see what disappeared.

Run this block here on a Unix-like host with C11 and 16- and 32-bit integer types. The C program embeds the synthetic inputs as typed records. Python reads the editable fixtures separately.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-28.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"             # exit 0, mismatches=0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"        # silent on success, exit 0
    "$out/lab" --fault     # exit 1, one expected=1 got=0, mismatches=6
)
```

All eight Python vectors are covered for clean, truncate (`--fault`), `shift`, `swap` and `offset`. The test also reconstructs all 262144 signed counts. On C28x a C byte and an unsigned int have 16 bits. Widen before shifting by 16. The records describe logical words only and omit receiver timing and alignment.

## Python exercise

[Input vectors](fixtures/decode.csv) contain two hexadecimal 16-bit integers and an independent decimal answer. The [decoder](src/decode.py) expects a synthetic first word with status A in bits 15–12, zeros in 11–2 and payload bits 17–16 in 1–0. The second word holds bits 15–0 of the payload. Interpret the result as 18-bit two's complement. Require exact equality for every vector.

[Tests](tests/test_decode.py) also exercise all 262144 signed counts by constructing words with division and remainder. The decoder reconstructs them using masks and shifts.

## Run locally

Use Python 3.8 or later with its standard library. Run each command independently from this directory. The fixtures are synthetic. The only input is a local CSV file.

~~~sh
python3 -B -m unittest discover -s tests -v
~~~

Expect five passing tests and exit 0. The following transcript includes exit codes for the supplied cases. Exit 1 indicates a failed check.

~~~text
$ python3 -B src/decode.py clean
zero expected=0 got=0
one expected=1 got=1
two expected=2 got=2
three expected=3 got=3
max expected=131071 got=131071
min expected=-131072 got=-131072
minus_one expected=-1 got=-1
split expected=65539 got=65539
mismatches=0
(exit 0)

$ python3 -B src/decode.py truncate
zero expected=0 got=0
one expected=1 got=0
two expected=2 got=0
three expected=3 got=0
max expected=131071 got=131068
min expected=-131072 got=-131072
minus_one expected=-1 got=-4
split expected=65539 got=65536
mismatches=6
(exit 1)

$ python3 -B src/decode.py shift
zero expected=0 got=0
one expected=1 got=0
two expected=2 got=1
three expected=3 got=1
max expected=131071 got=65535
min expected=-131072 got=65536
minus_one expected=-1 got=131071
split expected=65539 got=32769
mismatches=7
(exit 1)

$ python3 -B src/decode.py swap
zero expected=0 got=status
one expected=1 got=status
two expected=2 got=status
three expected=3 got=status
max expected=131071 got=status
min expected=-131072 got=status
minus_one expected=-1 got=status
split expected=65539 got=status
mismatches=8
(exit 1)

$ python3 -B src/decode.py offset
zero expected=0 got=-131072
one expected=1 got=-131071
two expected=2 got=-131070
three expected=3 got=-131069
max expected=131071 got=-1
min expected=-131072 got=0
minus_one expected=-1 got=131071
split expected=65539 got=-65533
mismatches=8
(exit 1)
~~~

## Interpretation and limits

Truncate clears both low bits. Shift moves the unsigned payload right once before sign interpretation. Swap reverses the input words before validation. Offset substitutes offset binary. A status error counts as a mismatch against a numeric answer. The status check detects swaps for this CSV only. A unit test shows a swap that passes the header check.

No wire timing, peripheral framing, real device status or calibration is inferred. This exercise ends at signed counts.

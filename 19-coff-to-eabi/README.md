# 19 · Review the selected inputs of each C28x link

[English](ARTICLE.md) · [한국어](ARTICLE.ko.md) · [Decision](ADR.md)

## C11 host lab

[Implementation](src/inventory.c) · [Record types](src/inventory.h) · [Tests](tests/test_inventory.c)

The C review counts entry and runtime units per image. It looks up each reference in that image alone and preserves exact names such as `_boot`. The clean inventory prints `PASS CPU1 CPU2 EABI inventories` (exit 0). With `--fault`, look for three independent findings, `abi=COFF`, `unresolved=_serve` and `unplaced=.bss` (exit 1).

Both Python CSV inventories have typed C equivalents. The small host model scans the table for each symbol and borrows valid strings for the call. It reads no C28x object files and makes no claim about the target link or startup.

Run from this directory. The tests exit 0 silently on success.

```sh
(
    set -e
    out=$(mktemp -d /tmp/c2000-19.XXXXXXXX)
    trap 'rm -rf "$out"' 0
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc src/*.c -lm -o "$out/lab"
    "$out/lab"
    cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -Isrc -DLAB_NO_MAIN src/*.c tests/*.c -lm -o "$out/test"
    "$out/test"
    "$out/lab" --fault
)
```

Each CSV stands in for both a build inventory and a simplified map. One selected unit per row declares one unique definition, zero or more space-separated references, an output section and a region label. An `entry` row names the chosen entry definition. The exercise requires exactly one entry and one runtime representative per core. `ROM` and `RAM` are abstract region labels.

## Reproduce

Run each command separately from this directory using Python 3.9+ and its standard library. All input is synthetic.

```sh
python3 -B -m unittest discover -s tests -v
```

Expect 7 passing tests and exit 0.

### Accept clean.csv (exit 0)

```sh
python3 -B src/audit.py fixtures/clean.csv
```

```text
PASS CPU1 CPU2 EABI inventories
```

### Reject mixed.csv (exit 1)

```sh
python3 -B src/audit.py fixtures/mixed.csv
```

```text
CPU1 math:offset abi=COFF
CPU2 runtime:init unresolved=_serve
CPU2 buffer unplaced=.bss
```

## Interpretation and limits

Compare the two tables. Replace the COFF member, align the spelling of the CPU2 service reference with its definition and restore the region for the buffer. Changing one field at a time clears one finding. Renaming an ABI label only simulates replacing the unit.

The checker assumes complete, well-formed inventories with nonempty symbols and section names. Symbol resolution is checked independently of ABI compatibility. A name supplied by an incompatible member can still match in this table. The checker tests the presence of a placement label only. It cannot inspect binaries, choose archive members, validate memory ranges or execute startup.

[TI SPRACQ1 §4.5](https://www.ti.com/lit/pdf/spracq1) · [TI C28x COFF to EABI](https://software-dl.ti.com/ccs/esd/documents/C2000_c28x_migration_from_coff_to_eabi.html)

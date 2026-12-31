"""Read an invented host record containing an 18-bit sample."""
import argparse
import csv
from pathlib import Path

SIGN = 1 << 17
MOD = 1 << 18


def decode(words, fault="clean"):
    if len(words) != 2 or any(not 0 <= w <= 0xffff for w in words):
        raise ValueError("length-or-width")
    hi, lo = words
    if fault == "swap":
        hi, lo = lo, hi
    if hi >> 12 != 0xa:
        raise ValueError("status")
    if hi & 0x0ffc:
        raise ValueError("padding")
    raw = ((hi & 3) << 16) | lo
    if fault == "truncate":
        raw &= ~3
    if fault == "shift":
        raw >>= 1
    if fault == "offset":
        return raw - SIGN
    return raw - MOD if raw & SIGN else raw


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", choices=["clean", "swap", "truncate", "shift", "offset"])
    args = parser.parse_args()
    errors = 0
    with (Path(__file__).parents[1] / "fixtures/decode.csv").open() as data:
        for row in csv.DictReader(data):
            words = [int(row[key], 16) for key in ("first", "second")]
            expected = int(row["expected"])
            try:
                result = decode(words, args.case)
            except ValueError as error:
                result = str(error)
            errors += result != expected
            print(f"{row['label']} expected={expected} got={result}")
    print(f"mismatches={errors}")
    return int(errors != 0)


if __name__ == "__main__":
    raise SystemExit(main())

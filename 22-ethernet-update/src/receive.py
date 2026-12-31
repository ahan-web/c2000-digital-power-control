"""Compare offline fragments to a separate, synthetic reference."""
import csv
import sys


def receive(target, reference, rows):
    if not reference:
        return "REJECT empty reference"
    staged = {}
    total = 0
    for row in rows:
        if row["target"] != target:
            return f'REJECT target={row["target"]} expected={target}'
        offset = int(row["offset"])
        payload = bytes.fromhex(row["hex"])
        if not payload or offset < 0 or offset + len(payload) > len(reference):
            return f"REJECT range at={offset}"
        total += len(payload)
        for pos, value in enumerate(payload, offset):
            if pos in staged and staged[pos] != value:
                return f"REJECT conflict at={pos}"
            staged[pos] = value
    for pos, expected in enumerate(reference):
        if pos not in staged:
            return f"REJECT gap at={pos} unique={len(staged)} received={total}"
        if staged[pos] != expected:
            return f"REJECT content at={pos}"
    return f"CANDIDATE target={target} unique={len(staged)} received={total} writes=0"


if __name__ == "__main__":
    with open(sys.argv[1], newline="", encoding="utf-8") as manifest:
        [spec] = csv.DictReader(manifest)
    with open(sys.argv[2], newline="", encoding="utf-8") as stream:
        result = receive(spec["target"], bytes.fromhex(spec["hex"]), csv.DictReader(stream))
    print(result)
    sys.exit(int(result.startswith("REJECT")))

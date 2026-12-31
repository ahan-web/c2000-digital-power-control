"""Audit a bounded, slot-indexed round robin in virtual microseconds."""
import csv
import sys
from statistics import mean

PERIOD = 12
CHANNELS = ("X", "Y")
SLOTS = 12


def audit(events):
    expected = PERIOD * len(CHANNELS)
    times = {ch: [] for ch in CHANNELS}
    errors = []
    last = -1
    seen = set()
    for slot, ch, stamp in events:
        if slot <= last or slot >= SLOTS or ch != CHANNELS[slot % len(CHANNELS)]:
            errors.append(f"invalid slot or channel at {slot}")
            continue
        last = slot
        seen.add(slot)
        times[ch].append(stamp)
        if stamp != slot * PERIOD:
            errors.append(f"{ch} slot={slot} offset={stamp - slot * PERIOD} us")
    for slot in sorted(set(range(SLOTS)) - seen):
        errors.append(f"missing slot={slot} channel={CHANNELS[slot % len(CHANNELS)]}")
    summary = []
    for ch, stamps in times.items():
        gaps = [b - a for a, b in zip(stamps, stamps[1:])]
        if gaps:
            summary.append(f"{ch} n={len(stamps)} mean={mean(gaps):.1f} max={max(gaps)} us")
            for a, b in zip(stamps, stamps[1:]):
                if b - a != expected:
                    errors.append(f"{ch} {a}->{b} gap={b - a} expected={expected} us")
    return summary, errors


if __name__ == "__main__":
    with open(sys.argv[1], newline="") as stream:
        rows = csv.DictReader(stream)
        summary, errors = audit((int(r["slot"]), r["channel"], int(r["us"])) for r in rows)
    for line in summary + errors:
        print(line)
    print("FAIL" if errors else "PASS")
    sys.exit(int(bool(errors)))

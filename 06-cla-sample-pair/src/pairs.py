"""One voltage and one current FIFO, each drained once per decision."""
import csv
import sys
from collections import deque
from typing import NamedTuple


class Sample(NamedTuple):
    channel: str
    generation: int
    acquired: int


def decide(request, generation, now, voltage, current, previous):
    for name, sample in (("V", voltage), ("I", current)):
        if sample is None:
            return f"{name} stalled"
        if sample.channel != request:
            return f"{name} channel mismatch"
        if sample.generation <= previous.get((name, request), -1):
            return f"{name} repeated or older"
        if sample.generation != generation:
            return f"{name} generation mismatch"
        if not 0 <= now - sample.acquired <= 12:
            return f"{name} age out of range"
    skew = abs(voltage.acquired - current.acquired)
    if skew > 3:
        return f"skew={skew} us"
    for name in ("V", "I"):
        previous[name, request] = generation
    return None


def enqueue(queue, row, name):
    if row[name]:
        queue.append(Sample(row[name], int(row[name + "_gen"]), int(row[name + "_us"])))


def replay(rows):
    voltage, current = deque(), deque()
    previous = {}
    rejected = 0
    for row in rows:
        enqueue(voltage, row, "V")
        enqueue(current, row, "I")
        if not row["request"]:
            continue
        v = voltage.popleft() if voltage else None
        i = current.popleft() if current else None
        ch, gen, now = row["request"], int(row["gen"]), int(row["read_us"])
        reason = decide(ch, gen, now, v, i, previous)
        if reason:
            rejected += 1
            print(f"{ch}/{gen} DROP {reason}")
        else:
            print(f"{ch}/{gen} PUBLISH ages={now-v.acquired},{now-i.acquired} "
                  f"skew={abs(v.acquired-i.acquired)} us")
    if voltage or current:
        print("DROP undrained FIFO")
        rejected += 1
    return rejected


if __name__ == "__main__":
    with open(sys.argv[1], newline="") as stream:
        rows = list(csv.DictReader(stream))
    if not any(r["request"] for r in rows):
        sys.exit("FAIL empty trace")
    failures = replay(rows)
    print(f"rejected={failures}")
    sys.exit(int(bool(failures)))

"""Offline exercise. Inputs and timing are synthetic."""
import csv
import sys


def replay(row):
    start, end, isr, boundary, review = (
        int(row[k]) for k in ("start", "end", "isr", "boundary", "review")
    )
    mode = row["mode"]
    for key in ("wired", "active_high", "force_low"):
        if row[key] not in {"0", "1"}:
            return [f"{mode} invalid {key} bit"]
    if mode not in ("CBC", "OST") or not 0 < start < end < boundary < review:
        return ["invalid pulse or recovery schedule"]
    held = flag = False
    low, flags = [], []
    for t in range(review + 1):
        pulse = start <= t < end
        event = row["wired"] == "1" and pulse == (row["active_high"] == "1")
        if event:
            held = flag = True
        elif mode == "CBC" and t == boundary:
            held = False
        elif mode == "OST" and t == review:
            held = flag = False
        if held and row["force_low"] == "1":
            low.append(t)
        if flag:
            flags.append(t)

    def span(times):
        return f"{times[0]}..{times[-1]}" if times else "none"

    print(f"{mode} low={span(low)} flag={span(flags)} ISR={isr}")
    if not flags:
        return [mode + " no routed event"]
    if flags[0] != start:
        return [mode + " wrong polarity or onset"]
    if not low:
        return [mode + " flag without output action"]
    if low[0] >= isr:
        return [mode + " action did not precede ISR"]
    release = boundary if mode == "CBC" else review
    if low != list(range(start, release)):
        return [mode + " incorrect hold interval"]
    expected_flags = list(range(start, review + int(mode == "CBC")))
    if flags != expected_flags:
        return [mode + " unexpected flag history"]
    return []


def check(rows):
    return [error for row in rows for error in replay(row)]


if __name__ == "__main__":
    with open(sys.argv[1], newline="", encoding="utf-8") as stream:
        data = list(csv.DictReader(stream))
    errors = check(data) if data else ["no records"]
    for error in errors:
        print("FAIL", error)
    if not errors:
        print("PASS")
    sys.exit(int(bool(errors)))

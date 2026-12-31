"""Audit a synthetic two-channel snapshot in quasi-steady conditions."""
import argparse
import csv
import math


def request(mode, demand, voltage, tick, start, end):
    if not math.isfinite(demand):
        raise ValueError("invalid demand")
    if mode in ("CR", "CP") and (not math.isfinite(voltage) or voltage <= 0):
        raise ValueError("invalid representative voltage")
    if mode == "CP":
        if voltage < 0.1:
            raise ValueError("voltage below 0.1 V")
        return demand / voltage
    if mode == "CR":
        if demand < 0.1:
            raise ValueError("resistance below 0.1 ohm")
        return -voltage / demand
    if mode == "PULSE":
        return demand if start <= tick < end else 0.0
    if mode == "CC":
        return demand
    raise ValueError("unknown mode")


def split(total, limits, policy):
    if not all(math.isfinite(limit) and limit > 0 for limit in limits):
        raise ValueError("invalid channel capacity")
    if policy not in ("equal", "weighted"):
        raise ValueError("unknown policy")
    weight = 0.5 if policy == "equal" else limits[0] / sum(limits)
    return total * weight, total * (1 - weight)


def audit(mode, total, limits, refs, observed):
    if mode == "PULSE" and total == 0 and any(observed):
        raise ValueError("nonzero sample outside commanded pulse or at zero demand")
    for kind, values in [("request", refs), ("sample", observed)]:
        for index, (value, limit) in enumerate(zip(values, limits), 1):
            if not math.isfinite(value):
                raise ValueError(f"invalid {kind} on channel {index}")
            if abs(value) > limit + 1e-9:
                raise ValueError(f"{kind} channel {index} over {limit:g} A")
        if not math.isclose(sum(values), total, rel_tol=0, abs_tol=1e-9):
            raise ValueError(f"{kind} sum mismatch")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("csv")
    parser.add_argument("case")
    args = parser.parse_args()
    with open(args.csv, newline="") as stream:
        row = next((r for r in csv.DictReader(stream) if r["case"] == args.case), None)
    if row is None:
        parser.error("unknown case")
    mode = row["mode"]
    try:
        limits = float(row["limit1_A"]), float(row["limit2_A"])
        observed = float(row["observed1_A"]), float(row["observed2_A"])
        total = request(mode, float(row["demand"]), float(row["volts"]),
                        int(row["tick"]), int(row["start"]), int(row["end"]))
        refs = split(total, limits, row["policy"])
        print(f"total={total:g} refs={refs[0]:g},{refs[1]:g} observed_sum={sum(observed):g} A")
        audit(mode, total, limits, refs, observed)
    except ValueError as error:
        print("FAIL", error)
        return 1
    print("PASS sums and channel limits")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

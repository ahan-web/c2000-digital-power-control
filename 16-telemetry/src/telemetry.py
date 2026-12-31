"""Audit one synthetic channel. Every row starts a held interval."""
import argparse
import csv
from fractions import Fraction


def audit(rows):
    if not rows or rows[0]["sent"] != 1:
        raise ValueError("a first report is required")
    q = energy = held_q = held_energy = fixed_q = fixed_energy = 0
    peak = shown_peak = lost = 0
    previous_target = None
    for index, row in enumerate(rows):
        start, end = row["start_s"], row["end_s"]
        dt = end - start
        if dt <= 0 or (index and start != rows[index - 1]["end_s"]):
            raise ValueError("expected adjoining positive intervals")
        if row["sent"] not in (0, 1):
            raise ValueError("sent must be 0 or 1")
        current, voltage, target = row["feedback_A"], row["voltage_V"], row["target_A"]
        q += current * dt
        energy += voltage * current * dt
        peak = max(peak, abs(current - target))
        if row["sent"]:
            if target != previous_target:
                shown = target
            shown = Fraction(3 * shown + current, 4)
            shown_peak = max(shown_peak, abs(shown - target))
            previous_target = target
            held = current
            power = voltage * held
            # Deliberately assume one second per delivered report.
            fixed_q += held
            fixed_energy += power
        else:
            lost += 1
        held_q += held * dt
        held_energy += power * dt
    errors = []
    if peak > Fraction(3, 10):
        errors.append("hidden-error" if shown_peak <= Fraction(3, 10) else "tracking-error")
    if (held_q, held_energy) != (q, energy):
        errors.append("hold-bias")
    if (fixed_q, fixed_energy) != (q, energy):
        errors.append("fixed-bias")
    return (f"peak_A={peak}/{float(shown_peak):.3f} lost={lost} "
            f"full={q}C,{energy}J hold={held_q}C,{held_energy}J "
            f"fixed={fixed_q}C,{fixed_energy}J"), errors


def read(path):
    with open(path, newline="", encoding="utf-8") as stream:
        return [{k: int(v) for k, v in row.items()} for row in csv.DictReader(stream)]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace")
    summary, errors = audit(read(parser.parse_args().trace))
    print(summary, "FAIL " + " ".join(errors) if errors else "PASS")
    raise SystemExit(int(bool(errors)))

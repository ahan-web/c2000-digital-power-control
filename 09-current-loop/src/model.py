"""I-P replay and a separate unsaturated small-signal experiment."""
import argparse
import cmath
import csv
import math


def replay(rows, reverse=False):
    kp = 1.0  # V/A
    x, residual = 1.0, 0.0
    for k, row in enumerate(rows):
        ref, current, volts, expected = map(float, row)
        error = ref - current
        x += 0.5 * error + (-0.5 if reverse else 0.5) * residual
        p = -kp * current
        p_pi = kp * error
        raw = volts + x + p
        limited = min(5, max(-5, raw))
        residual = limited - raw
        duty = min(0.70, max(0.10, 0.4 + limited / 16))
        yield k, x, p, p_pi, raw, limited, duty, expected


def response(w):
    z = cmath.exp(1j * w)
    return (1 + 0.5 / (1 - 1 / z)) * 0.4 / (z - 0.8)


def margins():
    lo, hi = 0.0, math.pi
    for _ in range(60):
        mid = (lo + hi) / 2
        if abs(response(mid)) > 1:
            lo = mid
        else:
            hi = mid
    pm = 180 + math.degrees(cmath.phase(response(mid)))
    return mid / (2 * math.pi), pm, pm - math.degrees(mid)


def plant(pi):
    # Deviations around equilibrium, one unit step, no clipping.
    y = x = 0.0
    for _ in range(5):
        x += 0.5 * (1 - y)
        u = x + (1 - y if pi else -y)
        y = 0.8 * y + 0.4 * u
        yield y


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("csv")
    parser.add_argument("--reverse", action="store_true")
    args = parser.parse_args()
    for pi in (False, True):
        print("PI" if pi else "I-P", *(f"{y:.3f}" for y in plant(pi)))
    f, pm, delayed = margins()
    print(f"cycles/sample={f:.4f} PM={pm:.2f} delayed={delayed:.2f} deg")
    print("k x P_ip P_pi raw limited duty")
    with open(args.csv, newline="") as stream:
        rows = csv.reader(stream)
        next(rows, None)
        rows = list(rows)
        if not rows:
            print("FAIL empty trace")
            return 1
        for k, x, p, p_pi, raw, limit, duty, expected in replay(rows, args.reverse):
            print(k, x, p, p_pi, raw, limit, round(duty, 6))
            if not math.isclose(x, expected, abs_tol=1e-9):
                print(f"FAIL k={k} integrator={x} expected={expected}")
                return 1
    print("PASS integrator trace")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

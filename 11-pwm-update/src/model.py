"""One isolated compare pair with aligned up counters and zero loads."""
import argparse
import csv
from fractions import Fraction


def evaluate(row):
    sysclk, div, hsp, clk, prd, bus, command, a, b = map(Fraction, row)
    if sysclk <= 0 or div not in (1, 2):
        raise ValueError("invalid clock input")
    if hsp <= 0 or clk <= 0 or prd < 2 or prd.denominator != 1:
        raise ValueError("invalid time base")
    epwm = sysclk / div
    if epwm > 100:
        raise ValueError(f"EPWMCLK={epwm} MHz violates module clock rule")
    if bus <= 0:
        raise ValueError("invalid link voltage")
    ticks = prd + 1
    period = ticks * hsp * clk * 1000 / epwm
    base = Fraction(2, 5)
    duty = min(Fraction(7, 10), max(Fraction(1, 10), base + command / bus))
    compares = (int(duty * ticks), int(base * ticks))
    if not all(0 < c < prd for c in compares):
        raise ValueError("compare outside interior range")
    if a % period == 0 or b % period == 0:
        raise ValueError("write on zero, ordering unresolved")
    loads = tuple((write // period + 1) * period for write in (a, b))
    return period, compares, loads


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("csv")
    parser.add_argument("case")
    args = parser.parse_args()
    with open(args.csv, newline="") as stream:
        rows = csv.reader(stream)
        next(rows)
        row = next((values for name, *values in rows if name == args.case), None)
    if row is None:
        parser.error("unknown case")
    try:
        period, (ca, cb), (la, lb) = evaluate(row)
    except ValueError as error:
        print("FAIL", error)
        return 1
    print(f"period_ns={period} compare={ca},{cb} loads_ns={la},{lb}")
    if la != lb:
        print("FAIL different load cycles")
        return 1
    print("PASS same zero")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

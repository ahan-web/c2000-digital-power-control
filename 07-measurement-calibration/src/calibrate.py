"""Synthetic two-point current calibration with optional residual knots."""
import json
import sys
from statistics import mean

TOLERANCE = 0.03


def fit(data):
    if data["unit"] != "A":
        raise ValueError("expected A")
    (low, a), (high, b) = data["anchors"]
    left, right = mean(low), mean(high)
    if right - left < 100 or b <= a:
        raise ValueError("invalid anchor span")
    slope = (b - a) / (right - left)
    zero = left - a / slope
    knots = data["residuals"]
    if knots and (knots[0] != [left, 0] or knots[-1] != [right, 0]):
        raise ValueError("residual endpoints must preserve anchors")
    for (x, u), (y, v) in zip(knots, knots[1:]):
        if y <= x:
            raise ValueError("unordered knots")
        if slope * (y - x) + v - u <= 0:
            raise ValueError("nonmonotone output")
    return dict(unit="A", slope=slope, zero=zero, residuals=knots, limits=[left, right])


def convert(record, code):
    left, right = record["limits"]
    if not left <= code <= right:
        raise ValueError("outside calibrated range")
    base = (code - record["zero"]) * record["slope"]
    knots = record["residuals"]
    for (x, u), (y, v) in zip(knots, knots[1:]):
        if x <= code <= y:
            return base + u + (v - u) * (code - x) / (y - x)
    return base


def verify(data):
    record = fit(data)
    restored = json.loads(json.dumps(record, allow_nan=False))
    if not data["checks"]:
        raise ValueError("no check points")
    print(f"slope={record['slope']:.6f} A/count zero={record['zero']:.2f} counts")
    errors = []
    for code, reference in data["checks"]:
        before = convert(record, code)
        after = convert(restored, code)
        error = after - reference
        print(f"{code} ref={reference:.3f} before={before:.3f} after={after:.3f} "
              f"error={error:+.3f} A")
        if before != after:
            errors.append(f"{code} round trip")
        if not abs(error) <= TOLERANCE + 1e-12:
            errors.append(f"{code} exceeds {TOLERANCE} A tolerance")
    if errors:
        raise ValueError(", ".join(errors))


if __name__ == "__main__":
    try:
        with open(sys.argv[1]) as stream:
            verify(json.load(stream))
    except ValueError as exc:
        sys.exit(f"FAIL {exc}")
    print("PASS")

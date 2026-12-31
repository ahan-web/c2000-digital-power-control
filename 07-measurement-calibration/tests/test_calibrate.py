import json
import unittest

from src.calibrate import convert, fit, verify


class Calibration(unittest.TestCase):
    def setUp(self):
        with open("fixtures/current.json") as stream:
            self.data = json.load(stream)

    def test_polarity_and_knots(self):
        rec = fit(self.data)
        for code, expected in [(1200, -3), (1500, -1.46), (1800, 0.08), (2400, 3)]:
            self.assertAlmostEqual(convert(rec, code), expected)

    def test_bad_records(self):
        for case in ("unit", "reversed", "coincident"):
            with self.subTest(case=case), open(f"fixtures/{case}.json") as stream:
                with self.assertRaises(ValueError):
                    fit(json.load(stream))

    def test_tight_span(self):
        self.data["anchors"][1][0] = [1299]
        with self.assertRaisesRegex(ValueError, "span"):
            fit(self.data)

    def test_decreasing_output(self):
        self.data["residuals"][1][1] = 4
        with self.assertRaisesRegex(ValueError, "nonmonotone"):
            fit(self.data)

    def test_range(self):
        with self.assertRaisesRegex(ValueError, "outside"):
            convert(fit(self.data), 2401)

    def test_round_trip(self):
        verify(self.data)
        self.data["residuals"] = []
        with self.assertRaisesRegex(ValueError, "tolerance"):
            verify(self.data)

    def test_corrected_zero(self):
        rec = fit(self.data)
        self.assertLess(convert(rec, 1784), 0)
        self.assertGreater(convert(rec, 1785), 0)
        self.assertAlmostEqual(convert(rec, 1200 + 3 / (0.005 + 0.08 / 600)), 0)

    def test_exact_tolerance(self):
        self.data["residuals"] = []
        self.data["checks"] = [[2100, 1.53]]
        verify(self.data)
        self.data["checks"] = [[2100, 1.530001]]
        with self.assertRaisesRegex(ValueError, "tolerance"):
            verify(self.data)

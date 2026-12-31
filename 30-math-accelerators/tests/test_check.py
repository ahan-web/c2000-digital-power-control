import csv
import unittest
from pathlib import Path

from src.check import check


def read(name="normal"):
    with (Path("fixtures") / (name + ".csv")).open(newline="") as stream:
        return list(csv.DictReader(stream))


class TestEvidence(unittest.TestCase):
    def test_normal(self):
        self.assertEqual(check(read()), [])


    def test_internal_gap(self):
        rows = read()
        del rows[1]
        self.assertIn("missing", check(rows)[0])

    def test_mean_can_hide_overrun(self):
        self.assertIn("trial_ticks=11", check(read("late"))[0])

    def test_in_tolerance_but_wrong_branch(self):
        self.assertEqual(check(read("rounding")), ["tick 2 limiter branch changed"])

    def test_equal_deadline_fails(self):
        rows = read()
        rows[0]["base_ticks"] = "10"
        self.assertIn("base_ticks", check(rows)[0])

    def test_error_without_crossing(self):
        rows = read()
        rows[0]["candidate"] = "0.27"
        self.assertIn("tolerance", check(rows)[0])

    def test_exact_limit(self):
        rows = read()
        rows[2]["candidate"] = "0.8"
        self.assertEqual(check(rows), [])

    def test_equal_tolerance(self):
        rows = read()
        rows[0]["candidate"] = "0.250001"
        self.assertEqual(check(rows), [])

    def test_trial_deadline_equality(self):
        rows = read()
        rows[0]["trial_ticks"] = "10"
        self.assertIn("trial_ticks", check(rows)[0])

    def test_nonfinite(self):
        rows = read()
        rows[1]["reference"] = "NaN"
        self.assertIn("nonfinite", check(rows)[0])

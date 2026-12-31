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


    def test_invalid_route_bits(self):
        for key in ("wired", "active_high", "force_low"):
            rows = read()
            rows[0][key] = "2"
            self.assertIn("invalid", check(rows)[0])

    def test_open(self):
        self.assertIn("no routed", check(read("open"))[0])

    def test_inverted(self):
        self.assertIn("polarity", check(read("inverted"))[0])

    def test_flag_only(self):
        self.assertEqual(check(read("flag_only")), ["OST flag without output action"])

    def test_coincident_isr(self):
        rows = read()
        rows[0]["isr"] = "2"
        self.assertIn("precede", check(rows)[0])

    def test_ost_simultaneous(self):
        rows = read()
        rows[1]["isr"] = "2"
        self.assertIn("precede", check(rows)[0])

    def test_boundary_equality(self):
        rows = read()
        rows[0]["end"] = rows[0]["boundary"]
        self.assertIn("schedule", check(rows)[0])

    def test_later_release(self):
        rows = read()
        rows[1]["review"] = "14"
        self.assertEqual(check(rows), [])

    def test_pulse_across_boundary_out_of_scope(self):
        rows = read()
        rows[0]["end"] = "9"
        self.assertIn("schedule", check(rows)[0])

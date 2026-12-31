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


    def test_two_shorts(self):
        rows = read()
        rows[1].update(q1="short", q2="short")
        self.assertEqual(check(rows), [])
        rows[1]["require"] = "neither"
        self.assertEqual(check(rows), ["source LR conducts", "source RL conducts"])

    def test_short_left(self):
        self.assertEqual(check(read("short")), ["source LR conducts"])

    def test_short_right(self):
        rows = read()
        rows[2]["q2"] = "short"
        self.assertEqual(check(rows), ["source RL conducts"])

    def test_drain_mirrors_source(self):
        rows = read()
        rows[4]["q1"] = "short"
        self.assertEqual(check(rows), ["drain RL conducts"])

    def test_drain_right_short(self):
        rows = read()
        rows[4]["q2"] = "short"
        self.assertEqual(check(rows), ["drain LR conducts"])

    def test_one_on(self):
        rows = read()
        rows[2]["q1"] = "on"
        self.assertEqual(check(rows), ["source LR conducts"])

    def test_pwm_is_insufficient(self):
        self.assertIn("unknown", check(read("pwm_only"))[0])

    def test_single_cannot_isolate(self):
        rows = read()
        rows[0]["require"] = "neither"
        self.assertEqual(check(rows), ["single LR conducts"])

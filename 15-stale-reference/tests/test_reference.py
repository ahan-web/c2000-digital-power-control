import csv
import unittest

from src.reference import replay


def read(name):
    with open(f"fixtures/{name}.csv", newline="") as file:
        rows = csv.reader(file)
        next(rows)
        return list(rows)


class TransitionTests(unittest.TestCase):
    def test_clean(self):
        for policy in ("rewrite", "snapshot"):
            self.assertFalse(replay(read("clean"), policy)[1])

    def test_recovery_does_not_erase_failure(self):
        trace, first = replay(read("late"), "rewrite")
        self.assertEqual(first, "t=6 read saw A/REST/0")
        self.assertEqual(trace[-1], "t=10 load=B/CC/6")

    def test_ownership(self):
        rows = read("late")
        self.assertFalse(replay(rows, "snapshot")[1])
        rows[5], rows[6] = rows[6], rows[5]
        self.assertFalse(replay(rows, "rewrite")[1])

    def test_first_boundary(self):
        for index, boundary in [(3, "accept"), (4, "receive"), (5, "procedure")]:
            rows = read("clean")
            rows[index][2:] = ["A", "REST", "0"]
            self.assertIn(boundary, replay(rows, "snapshot")[1])

    def test_missing_record(self):
        self.assertIn("unknown", replay(read("gap"), "rewrite")[1])

    def test_missing_accept(self):
        rows = read("clean")
        del rows[3]
        self.assertIn("expected accept", replay(rows, "rewrite")[1])

    def test_missed_load(self):
        self.assertEqual(replay(read("missed"), "snapshot")[1], "t=7 load saw A/REST/0")

    def test_each_field_matters(self):
        for field, new in [(2, "C"), (3, "REST"), (4, "0")]:
            rows = read("clean")
            rows[5][field] = new
            self.assertIn("procedure", replay(rows, "snapshot")[1])

    def test_discharge(self):
        rows = read("clean")
        for row in rows[2:6]:
            row[4] = "-4"
        self.assertFalse(replay(rows, "rewrite")[1])

    def test_truncated(self):
        self.assertIn("missing load", replay(read("clean")[:-1], "snapshot")[1])

    def test_missing_data(self):
        rows = read("clean")
        for row in rows[2:6]:
            row[2:] = ["-", "-", "-"]
        self.assertIn("unknown", replay(rows, "snapshot")[1])

    def test_failure_and_gap(self):
        problem = replay(read("late")[:-1], "rewrite")[1]
        self.assertIn("t=6 read saw A/REST/0", problem)
        self.assertIn("unknown: missing load", problem)

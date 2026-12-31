import csv
from decimal import Decimal
import unittest

from src.model import transitions


class Transfer(unittest.TestCase):
    def setUp(self):
        with open("fixtures/steps.csv", newline="") as stream:
            self.rows = list(csv.reader(stream))[1:]

    def test_one_event_per_step_and_bounded_trace(self):
        trace = list(transitions(self.rows))
        self.assertEqual([row[0] for row in trace if row[2]], [2, 8, 11])
        for k, _, event, mode, ref, owner, expected in trace:
            self.assertEqual(mode, owner)
            self.assertEqual(ref, expected)
            self.assertLessEqual(abs(ref), abs(Decimal(self.rows[k][4])))
            if event:
                self.assertEqual(ref, Decimal(self.rows[k][4]))

    def test_first_mismatch(self):
        for fault, index in [("reverse", 0), ("stale", 6), ("cold", 2)]:
            trace = transitions(self.rows, fault)
            first = next(k for k, _, _, mode, ref, owner, expected in trace
                         if mode != owner or ref != expected)
            self.assertEqual(first, index)

    def test_entry_bands(self):
        for direction, target, edge, outside, cc in [
            ("charge", "4.2", "4.15", "4.149", 2),
            ("discharge", "3.6", "3.65", "3.651", -2),
        ]:
            for volts, event in [(edge, True), (outside, False)]:
                row = (1, direction, target, volts, cc, "CV" if event else "CC", cc)
                self.assertEqual(next(transitions([row]))[2], event)

    def test_skip_integration_on_entry(self):
        row = (1, "charge", "4.2", "4.21", 2, "CV", 2)
        self.assertEqual(next(transitions([row]))[3:5], ("CV", Decimal(2)))

    def test_entry_vs_running(self):
        self.rows[1][3] = "4.17"
        trace = list(transitions(self.rows))
        self.assertEqual((trace[1][3], trace[11][3]), ("CC", "CV"))

    def test_cc_without_crossing(self):
        rows = [self.rows[0]] * 4
        self.assertFalse(any(row[2] for row in transitions(rows)))

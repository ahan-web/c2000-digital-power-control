import csv
from pathlib import Path
import unittest

from src.startup import check


def trace(name="normal"):
    with (Path(__file__).parents[1] / "fixtures" / (name + ".csv")).open() as stream:
        return list(csv.reader(stream))[1:]


class StartupTests(unittest.TestCase):
    def test_valid_new_epoch(self):
        self.assertIsNone(check([r[:3] + ["23"] for r in trace()], 23))

    def test_injected_faults(self):
        for name, issue in [("missing", "missing run section for loop"),
                            ("stale", "stale ready"), ("registered", "registered only"),
                            ("conflict", "conflicting PWM owners")]:
            with self.subTest(name=name):
                self.assertEqual(check(trace(name), 7), issue)

    def test_enable_before_peer_ready(self):
        rows = trace()
        rows[-2], rows[-3] = rows[-3], rows[-2]
        self.assertIsNone(check(rows, 7))

    def test_late_notification(self):
        rows = trace()
        rows.append(rows.pop(-3))
        self.assertEqual(check(rows, 7), "peer not ready")

    def test_wrong_owner(self):
        rows = trace()
        rows[4][1] = "CPU2"
        self.assertEqual(check(rows, 7), "loop prerequisites missing")

    def test_peer_copy(self):
        rows = trace()
        del rows[3]
        self.assertEqual(check(rows, 7), "peer not initialized")

    def test_empty(self):
        self.assertEqual(check([], 7), "no consumption")

import csv
import unittest
from pathlib import Path

from src.ownership import review


def trace(name="ready.csv"):
    with (Path(__file__).resolve().parents[1] / "fixtures" / name).open() as stream:
        return list(csv.DictReader(stream))


class OwnershipTests(unittest.TestCase):
    def test_two_cores(self):
        self.assertEqual(review(trace()), [])

    def test_interrupt_just_before_vector(self):
        rows = trace()
        rows[-2], rows[-1] = rows[-1], rows[-2]
        self.assertEqual(review(rows), [
            "15 net CM empty vector", "net incomplete service"])

    def test_race_history_survives_later_success(self):
        self.assertEqual(review(trace("race.csv")), [
            "7 sample CPU1 duplicate init", "13 net CM before init",
            "17 net CM empty vector"])

    def test_wrong_pin_authority(self):
        rows = trace()
        rows[0]["actor"] = "CPU2"
        self.assertIn("1 sample CPU2 expected CPU1 for pins", review(rows))
        self.assertIn("6 sample CPU2 missing pins", review(rows))

    def test_unavailable_memory_and_clock(self):
        rows = [r for r in trace() if r["action"] not in ("buffer", "clock")]
        self.assertIn("4 sample CPU2 missing buffer,clock", review(rows))

    def test_service_offline(self):
        rows = trace()
        del rows[10]
        self.assertIn("11 net CM service core offline", review(rows))

    def test_wrong_interrupt_destination(self):
        rows = trace()
        rows[-1]["actor"] = "CPU2"
        self.assertEqual(review(rows), [
            "16 net CPU2 expected CM for irq", "net incomplete service"])

    def test_missing_lane(self):
        self.assertEqual(review(trace()[:8]), ["net incomplete service"])

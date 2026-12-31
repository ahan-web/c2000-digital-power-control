import unittest

from src.ticks import audit


class Cadence(unittest.TestCase):
    def setUp(self):
        self.trace = [(k, "XY"[k % 2], k * 12) for k in range(12)]

    def test_regular(self):
        lines, errors = audit(self.trace)
        self.assertFalse(errors)
        self.assertEqual(lines[1], "Y n=6 mean=24.0 max=24 us")

    def test_missing_y(self):
        del self.trace[7]
        lines, errors = audit(self.trace)
        self.assertIn("Y 60->108 gap=48 expected=24 us", errors)
        self.assertEqual(lines[0], "X n=6 mean=24.0 max=24 us")

    def test_mean_hides_jitter(self):
        self.trace[4] = (4, "X", 54)
        lines, errors = audit(self.trace)
        self.assertIn("mean=24.0 max=30", lines[0])
        self.assertEqual(errors, [
            "X slot=4 offset=6 us",
            "X 24->54 gap=30 expected=24 us",
            "X 54->72 gap=18 expected=24 us",
        ])

    def test_missing_endpoint(self):
        self.assertIn("missing slot=11 channel=Y", audit(self.trace[:-1])[1])

    def test_wrong_channel(self):
        self.trace[4] = (4, "Y", 48)
        self.assertTrue(audit(self.trace)[1])

    def test_published_trace(self):
        import csv

        with open("fixtures/missed.csv", newline="") as stream:
            rows = csv.DictReader(stream)
            lines, errors = audit((int(r["slot"]), r["channel"], int(r["us"])) for r in rows)
        self.assertEqual(lines, ["X n=5 mean=30.0 max=48 us", "Y n=6 mean=24.0 max=24 us"])
        self.assertEqual(errors, ["missing slot=4 channel=X", "X 24->72 gap=48 expected=24 us"])

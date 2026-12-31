import unittest

from src.pairs import Sample, decide


class Pairing(unittest.TestCase):
    def setUp(self):
        self.seen = {}
        self.v = Sample("P", 5, 10)
        self.i = Sample("P", 5, 13)

    def check(self, i, now=22):
        return decide("P", 5, now, self.v, i, self.seen)

    def test_inclusive_limits_and_duplicate(self):
        self.assertIsNone(self.check(self.i))
        self.assertEqual(self.check(self.i), "V repeated or older")

    def test_empty_does_not_advance(self):
        self.assertEqual(self.check(None), "I stalled")
        self.assertFalse(self.seen)

    def test_skew(self):
        self.assertEqual(self.check(Sample("P", 5, 14)), "skew=4 us")

    def test_future_and_expired(self):
        for t in (12, 23):
            self.assertIn("age", self.check(self.i, t))

    def test_wrong_tag(self):
        self.assertIn("channel mismatch", self.check(Sample("Q", 5, 13)))
        self.assertIn("generation", self.check(Sample("P", 6, 13)))

    def test_fifo_order(self):
        import csv
        from src.pairs import replay

        rows = csv.DictReader([
            "request,gen,read_us,V,V_gen,V_us,I,I_gen,I_us",
            ",,,X,1,90,,,",
            "X,1,99,Y,1,94,X,1,91",
            "Y,1,101,,,,Y,1,96",
        ])
        self.assertEqual(replay(rows), 0)

    def test_mismatched_head_blocks_good_sample(self):
        import csv
        import io
        from contextlib import redirect_stdout
        from src.pairs import replay

        rows = csv.DictReader([
            "request,gen,read_us,V,V_gen,V_us,I,I_gen,I_us",
            ",,,Y,1,90,,,",
            "X,1,99,X,1,94,X,1,95",
        ])
        output = io.StringIO()
        with redirect_stdout(output):
            self.assertEqual(replay(rows), 2)
        self.assertEqual(output.getvalue().splitlines(), [
            "X/1 DROP V channel mismatch", "DROP undrained FIFO",
        ])

import unittest
from pathlib import Path

from src.stream import parse


class StreamTests(unittest.TestCase):
    def test_every_single_cut(self):
        data = "~2PA91!~2PB92!~2GO96!"
        for cut in range(len(data) + 1):
            self.assertEqual(parse([data[:cut], data[cut:]]),
                             (["PA", "PB", "GO"], []))

    def test_recovery(self):
        data = Path("fixtures/damage.csv").read_text().splitlines()[1:]
        self.assertEqual(parse(data), (["PB", "GO"], ["truncated", "checksum"]))

    def test_eof(self):
        self.assertEqual(parse(["~2PB92"]), ([], ["truncated"]))

    def test_length(self):
        self.assertEqual(parse(["~3PB92!"]), ([], ["length"]))

    def test_checksum_collision(self):
        self.assertEqual(parse(["~2BP92!"]), ([], ["unknown"]))

    def test_repeat_is_visible(self):
        self.assertEqual(parse(["~2GO96!" * 2]), (["GO", "GO"], []))

    def test_overflow(self):
        events, errors = parse(["~" + "x" * 30 + "~2PA91!"])
        self.assertEqual(events, ["PA"])
        self.assertIn("oversize", errors)

    def test_empty(self):
        self.assertEqual(parse([]), ([], ["empty"]))

    def test_admissions_by_read(self):
        parts = Path("fixtures/reads.csv").read_text().splitlines()[1:]
        counts = [len(parse(parts[:i])[0]) for i in range(4)]
        self.assertEqual([b - a for a, b in zip(counts, counts[1:])], [0, 2, 1])

    def test_separate_noise(self):
        self.assertEqual(parse(["xx~2PA91!y"]), (["PA"], ["noise", "noise"]))

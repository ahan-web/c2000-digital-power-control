import csv
import unittest
from pathlib import Path

from src.octets import check, through_words, read_words


def vectors(filename):
    with (Path(__file__).resolve().parents[1] / "fixtures" / filename).open() as stream:
        return list(csv.DictReader(stream))


class OctetTests(unittest.TestCase):
    def test_known_answers(self):
        for row in vectors("vectors.csv"):
            with self.subTest(row=row):
                self.assertTrue(check(row).startswith("PASS "))

    def test_negative(self):
        self.assertEqual(read_words(bytes.fromhex("c010000035e1")), (-2.25, 0x35e1))

    def test_nonzero_low_word(self):
        self.assertEqual(through_words(1.0001220703125, 1),
                         ((0x3f80, 0x0400, 1), bytes.fromhex("3f8004000001")))

        self.assertEqual(read_words(bytes.fromhex("3f8004000001")),
                         (1.0001220703125, 1))

    def test_wrong_unit_and_stale_offset(self):
        self.assertEqual([check(row) for row in vectors("bugs.csv")], [
            "sent=3 expected=6 octets", "double_tag_offset=4 expected=8 octets"])

    def test_octet_swap(self):
        row = vectors("vectors.csv")[0]
        row["hex"] = "c03f0000a17c"
        self.assertEqual(check(row), "reference mismatch")

    def test_same_bits_wrong_location(self):
        row = vectors("vectors.csv")[2]
        row.update(tag="0000", hex="000000000000", tag_offset="4")
        self.assertEqual(check(row), "double_tag_offset=4 expected=8 octets")

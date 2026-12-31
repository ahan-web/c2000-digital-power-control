import unittest
from src.decode import decode


class DecodeTests(unittest.TestCase):
    def test_all_signed_counts(self):
        for value in range(-131072, 131072):
            upper, lower = divmod(value % 262144, 65536)
            self.assertEqual(decode([0xa000 + upper, lower]), value)

    def test_reject_invalid(self):
        for words, reason in [([0xa000], "length"), ([0xa000, 65536], "width"),
                              ([0xb000, 0], "status"), ([0xa004, 0], "padding")]:
            with self.assertRaisesRegex(ValueError, reason):
                decode(words)

    def test_distinct_low_bits(self):
        for fault, values in [("clean", [0, 1, 2, 3]), ("truncate", [0, 0, 0, 0]),
                              ("shift", [0, 0, 1, 1])]:
            self.assertEqual([decode([0xa000, i], fault) for i in range(4)], values)

    def test_other_interpretations(self):
        self.assertEqual(decode([0xa002, 0], "offset"), 0)
        with self.assertRaisesRegex(ValueError, "status"):
            decode([0xa001, 3], "swap")
        self.assertEqual(decode([0xa000, 0xa001], "swap"), 106496)

    def test_vector_mismatch_counts(self):
        from pathlib import Path
        import subprocess
        import sys
        program = Path(__file__).parents[1] / "src/decode.py"
        for case, count in [("clean", 0), ("truncate", 6), ("shift", 7),
                            ("swap", 8), ("offset", 8)]:
            run = subprocess.run([sys.executable, "-B", program, case],
                                 capture_output=True, text=True)
            self.assertEqual(run.returncode, int(count > 0))
            self.assertEqual(run.stdout.splitlines()[-1], f"mismatches={count}")

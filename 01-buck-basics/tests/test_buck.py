from decimal import Decimal as D
import unittest

from src.buck import check


class BuckTests(unittest.TestCase):
    def test_another_setpoint(self):
        self.assertEqual(check(D(8), D(".25"), D(2)), (2, 0, True))

    def test_line_drop(self):
        self.assertEqual(check(D(12), D(".4"), D(6)), (D("4.8"), D("-1.2"), False))

    def test_both_tolerance_edges(self):
        for delta in (D("0.001"), D("-0.001")):
            self.assertTrue(check(D(15), D(".4"), 6 + delta)[2])
            self.assertFalse(check(D(15), D(".4"), 6 + 2 * delta)[2])

    def test_excludes_rails(self):
        for duty in (0, 1):
            with self.assertRaises(ValueError):
                check(12, duty, 6)

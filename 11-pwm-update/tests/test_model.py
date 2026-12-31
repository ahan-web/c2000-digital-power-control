import unittest

from src.model import evaluate


class Shadows(unittest.TestCase):
    def setUp(self):
        self.row = [160, 2, 2, 1, 799, 16, "4.5", 18250, 19750]

    def test_period_and_compares(self):
        self.assertEqual(evaluate(self.row), (20000, (545, 320), (20000, 20000)))

    def test_straddle_by_one_ns(self):
        self.row[-2:] = [19999, 20001]
        self.assertEqual(evaluate(self.row)[2], (20000, 40000))

    def test_both_late(self):
        self.row[-2:] = [21000, 22000]
        self.assertEqual(evaluate(self.row)[2], (40000, 40000))

    def test_tie(self):
        for index in (-1, -2):
            row = self.row.copy()
            row[index] = 20000
            with self.assertRaisesRegex(ValueError, "ordering"):
                evaluate(row)

    def test_invalid_clock_inputs(self):
        for index in range(5):
            row = self.row.copy()
            row[index] = 0
            with self.assertRaises(ValueError):
                evaluate(row)

    def test_compare_edges(self):
        self.row[6] = 9
        self.assertEqual(evaluate(self.row)[1], (560, 320))
        self.row[6] = "4.519"
        self.assertEqual(evaluate(self.row)[1], (545, 320))
        self.row[4:7] = [4, 16, -12]
        with self.assertRaisesRegex(ValueError, "interior"):
            evaluate(self.row)

    def test_bad_clock_before_prescale(self):
        self.row[1] = 1
        with self.assertRaisesRegex(ValueError, "EPWMCLK"):
            evaluate(self.row)

    def test_link_and_clipping(self):
        self.row[6] = -12
        self.assertEqual(evaluate(self.row)[1], (80, 320))
        self.row[5] = 0
        with self.assertRaisesRegex(ValueError, "link"):
            evaluate(self.row)

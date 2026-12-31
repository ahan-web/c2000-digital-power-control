import math
import unittest
from src.settle import budget


class SettlingTests(unittest.TestCase):
    def test_no_step(self):
        self.assertEqual(budget("CC", 100, 100, 100, 1.3, 4),
                         (0, 0, 204.0625, 12.5, 7, []))

    def test_step_size(self):
        small = budget("CC", 1210000, 1200000, 1200000, 0.8, 4)
        large = budget("CC", 2000000, 1200000, 1200000, 0.8, 4)
        self.assertAlmostEqual(large[0], 800000 / math.exp(8))
        self.assertAlmostEqual(large[0] / small[0], 80)
        self.assertEqual(small[-1], [])
        self.assertEqual(large[-1], ["settling", "budget", "CC-error"])

    def test_sign(self):
        up = budget("CV", 2900000, 2100000, 2100050, 0.8, 4)
        down = budget("CV", 1300000, 2100000, 2100050, 0.8, 4)
        self.assertAlmostEqual(up[1], -down[1])
        self.assertIn("early-CV", up[-1])
        self.assertNotIn("early-CV", down[-1])

    def test_age(self):
        short = budget("CV", 2900000, 2100000, 2100050, 1.3, 4)
        long = budget("CV", 2900000, 2100000, 2100050, 1.3, 8)
        self.assertEqual(short[-1], [])
        self.assertEqual(long[-1], ["age"])
        self.assertAlmostEqual(long[3], short[3] / math.sqrt(2))

    def test_first_sample_can_fail_alone(self):
        result = budget("CC", 2000000, 1200000, 1200000, 1.0, 4)
        self.assertEqual(result[-1], ["settling"])
        self.assertLess(result[2], 250)

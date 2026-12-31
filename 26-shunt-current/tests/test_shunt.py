import unittest
from src.shunt import assess, sample


class ShuntTests(unittest.TestCase):
    def test_unsigned_codes(self):
        for ref, expected in [(0, 2048), (4, 2848), (-4, 1248), (1.237, 2295)]:
            code, feedback = sample(ref)
            self.assertEqual(code, expected)
            self.assertEqual(assess(ref, feedback), "ok")

    def test_sign_and_offset(self):
        self.assertEqual(assess(-4, sample(-4, polarity=-1)[1]), "polarity")
        self.assertEqual(assess(0, sample(0, drift=0.008)[1]), "zero-offset")
        self.assertEqual(assess(4, 4.003), "magnitude")

    def test_boundary(self):
        self.assertEqual(assess(1, 1.0025), "ok")
        self.assertEqual(assess(1, 1.00251), "magnitude")
        self.assertEqual(assess(0.002, 0), "ok")

    def test_endpoints_invalid(self):
        for ref, code in [(11, 4095), (-11, 0), (-10.24, 0)]:
            self.assertEqual(sample(ref), (code, None))
            self.assertEqual(assess(ref, None), "rail")

    def test_rounding_and_zero_shift(self):
        for current in [-0.0025, 0.0025]:
            _, value = sample(current)
            self.assertEqual(assess(current, value), "ok")
            self.assertLessEqual(abs(value - current), 0.0025 + 1e-12)
        self.assertEqual(sample(10.235), (4095, None))
        self.assertAlmostEqual(sample(-0.013, drift=0.008)[1], 0.025)

import unittest

from src.model import audit, request, split


class Sharing(unittest.TestCase):
    def test_signed_modes(self):
        self.assertEqual(request("CP", -16, 4, 0, 0, 0), -4)
        self.assertEqual(request("CR", 1, 4, 0, 0, 0), -4)
        self.assertEqual(request("CC", 4, 4, 0, 0, 0), 4)

    def test_denominators(self):
        for mode, demand, volts in [("CP", 4, 0), ("CR", 0.09, 4)]:
            with self.assertRaises(ValueError):
                request(mode, demand, volts, 0, 0, 0)

    def test_denominator_equality(self):
        self.assertEqual(request("CP", 1, 0.1, 0, 0, 0), 10)
        self.assertEqual(request("CR", 0.1, 1, 0, 0, 0), -10)

    def test_invalid_snapshot(self):
        for limits in [(0, 0), (float("nan"), 1)]:
            with self.assertRaisesRegex(ValueError, "capacity"):
                split(2, limits, "equal")
        with self.assertRaisesRegex(ValueError, "voltage"):
            request("CR", 1, -1, 0, 0, 0)
        with self.assertRaisesRegex(ValueError, "invalid sample"):
            audit("CC", 2, (1, 1), (1, 1), (1, float("nan")))

    def test_edges(self):
        self.assertEqual([request("PULSE", 4, 4, t, 5, 8) for t in range(4, 9)],
                         [0, 4, 4, 4, 0])
        with self.assertRaisesRegex(ValueError, "pulse"):
            audit("PULSE", 0, (3, 3), (0, 0), (2, 2))

    def test_split(self):
        limits = (1.5, 2.5)
        self.assertEqual(split(-4, limits, "weighted"), (-1.5, -2.5))
        with self.assertRaisesRegex(ValueError, "request"):
            audit("CC", 4, limits, split(4, limits, "equal"), limits)

    def test_same_sum(self):
        audit("CC", 4, (3, 3), (2, 2), (2.5, 1.5))
        with self.assertRaisesRegex(ValueError, "sample channel 1"):
            audit("CC", -4, (3, 3), (-2, -2), (-3.25, -0.75))

    def test_shortfall(self):
        with self.assertRaisesRegex(ValueError, "sum mismatch"):
            audit("CC", 4, (3, 3), (2, 2), (2, 1.5))

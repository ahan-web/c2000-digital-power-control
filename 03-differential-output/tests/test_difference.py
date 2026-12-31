from contextlib import redirect_stdout
from decimal import Decimal
from io import StringIO
from pathlib import Path
import unittest

from src.difference import evaluate, main


def run_case(a="0.625", b="0.375", emf="5", initial="0.2"):
    return evaluate(*map(Decimal, ("16", a, b, emf, "2", ".05", initial)))


class DifferenceTests(unittest.TestCase):
    def test_initial_sign_is_independent(self):
        self.assertEqual(run_case(), (4, Decimal("-.5"), -28, "discharge"))

    def test_common_shift(self):
        self.assertEqual(run_case(), run_case(".75", ".5"))

    def test_one_leg_shift(self):
        path = Path(__file__).parents[1] / "fixtures" / "drift.csv"
        output = StringIO()
        with redirect_stdout(output):
            self.assertEqual(main(path), 1)
        self.assertIn("discharge FAIL difference changed", output.getvalue())

    def test_equal_duties(self):
        self.assertEqual(run_case(".3", ".3", "4", "0"), (0, -2, -80, "discharge"))

    def test_boundary(self):
        self.assertEqual(run_case(emf="4.002")[3], "zero")
        self.assertEqual(run_case(emf="3.997")[3], "charge")
        self.assertEqual(run_case(emf="4.003")[3], "discharge")

    def test_invalid_duty(self):
        with self.assertRaises(ValueError):
            run_case("1.01")

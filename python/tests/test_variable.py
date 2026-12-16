"""Unit tests for printemps.Variable (one test method per exposed method)."""

from __future__ import annotations

import pytest

import printemps


def _quiet_option() -> printemps.Option:
    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off
    return opt


class TestVariable:
    def test_value(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, -10, 10)
        assert x(0).value() == 0

    def test_set_value(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, -10, 10)
        x(0).set_value(7)
        assert x(0).value() == 7

    def test_fix(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x(0).set_value(4)
        x(0).fix()
        assert x(0).is_fixed() is True
        assert x(0).value() == 4

    def test_unfix(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x(0).fix_by(3)
        assert x(0).is_fixed() is True
        x(0).unfix()
        assert x(0).is_fixed() is False

    def test_is_fixed(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        assert x(0).is_fixed() is False
        x(0).fix()
        assert x(0).is_fixed() is True

    def test_fix_by(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 2, 0, 10)
        x(0).fix_by(6)
        assert x(0).is_fixed() is True
        assert x(0).value() == 6
        model.minimize(x(0) + x(1))
        res = model.solve(_quiet_option())
        assert res.solution.variables("x")(0) == 6
        assert res.solution.variables("x")(1) == 0

    def test_lower_bound(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, -5, 12)
        assert x(0).lower_bound() == -5

    def test_upper_bound(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, -5, 12)
        assert x(0).upper_bound() == 12

    def test_set_bound(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, -5, 12)
        x(0).set_bound(2, 8)
        assert x(0).lower_bound() == 2
        assert x(0).upper_bound() == 8

    def test_to_expression(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x(0).set_value(5)
        expr = x(0).to_expression()
        assert isinstance(expr, printemps.Expression)
        assert expr.evaluate() == 5.0

    def test_neg(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x(0).set_value(3)
        expr = -x(0)
        assert isinstance(expr, printemps.Expression)
        assert expr.evaluate() == -3.0

    def test_pos(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x(0).set_value(3)
        expr = +x(0)
        assert isinstance(expr, printemps.Expression)
        assert expr.evaluate() == 3.0

    def test_add(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 2, 0, 10)
        x(0).set_value(2)
        x(1).set_value(5)
        assert (x(0) + x(1)).evaluate() == 7.0
        assert (x(0) + 3).evaluate() == 5.0
        assert (x(0) + 1.5).evaluate() == pytest.approx(3.5)
        with pytest.raises(TypeError):
            _ = x(0) + "invalid"

    def test_radd(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x(0).set_value(4)
        assert (3 + x(0)).evaluate() == 7.0
        assert (1.5 + x(0)).evaluate() == pytest.approx(5.5)

    def test_sub(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 2, 0, 10)
        x(0).set_value(8)
        x(1).set_value(3)
        assert (x(0) - x(1)).evaluate() == 5.0
        assert (x(0) - 2).evaluate() == 6.0
        assert (x(0) - 0.5).evaluate() == pytest.approx(7.5)

    def test_rsub(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x(0).set_value(3)
        assert (10 - x(0)).evaluate() == 7.0
        assert (10.5 - x(0)).evaluate() == pytest.approx(7.5)

    def test_mul(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x(0).set_value(4)
        assert (x(0) * 3).evaluate() == 12.0
        assert (x(0) * 2.5).evaluate() == pytest.approx(10.0)

    def test_rmul(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x(0).set_value(4)
        assert (3 * x(0)).evaluate() == 12.0
        assert (2.5 * x(0)).evaluate() == pytest.approx(10.0)

    def test_le(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        c = x(0) <= 4
        assert isinstance(c, printemps.Constraint)
        model.create_constraint("c", c)
        model.maximize(x(0))
        res = model.solve(_quiet_option())
        assert res.solution.variables("x")(0) == 4

    def test_ge(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        c = x(0) >= 6
        assert isinstance(c, printemps.Constraint)
        model.create_constraint("c", c)
        model.minimize(x(0))
        res = model.solve(_quiet_option())
        assert res.solution.variables("x")(0) == 6

    def test_eq(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        c = x(0) == 5
        assert isinstance(c, printemps.Constraint)
        model.create_constraint("c", c)
        model.minimize(x(0))
        res = model.solve(_quiet_option())
        assert res.solution.variables("x")(0) == 5

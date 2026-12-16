"""Unit tests for printemps.Expression (one test method per exposed method)."""

from __future__ import annotations

import pytest

import printemps


def _quiet_option() -> printemps.Option:
    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off
    return opt


class TestExpression:
    def test_init(self):
        expr = printemps.Expression()
        assert expr.value() == 0.0
        assert expr.constant_value() == 0.0
        assert expr.is_enabled() is True

    def test_value(self):
        expr = printemps.Expression()
        assert expr.value() == 0.0

    def test_evaluate(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 2, 0, 10)
        x[0] = 3
        x[1] = 4
        expr = 2 * x(0) + 5 * x(1) + 1
        assert expr.evaluate() == 27.0

    def test_constant_value(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        expr = 2 * x(0) + 7.5
        assert expr.constant_value() == pytest.approx(7.5)

    def test_is_enabled(self):
        expr = printemps.Expression()
        assert expr.is_enabled() is True
        expr.disable()
        assert expr.is_enabled() is False

    def test_enable(self):
        expr = printemps.Expression()
        expr.disable()
        assert expr.is_enabled() is False
        expr.enable()
        assert expr.is_enabled() is True

    def test_disable(self):
        expr = printemps.Expression()
        assert expr.is_enabled() is True
        expr.disable()
        assert expr.is_enabled() is False

    def test_copy(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 2
        e1 = 3 * x(0) + 1
        e2 = e1.copy()
        e2 += 10
        assert e1.evaluate() == 7.0
        assert e2.evaluate() == 17.0

    def test_neg(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 3
        expr = -(2 * x(0) + 1)
        assert expr.evaluate() == -7.0

    def test_pos(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 3
        expr = +(2 * x(0) + 1)
        assert expr.evaluate() == 7.0

    def test_add(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 2, 0, 10)
        x[0] = 2
        x[1] = 5
        e = x(0) + 1
        assert (e + x(1)).evaluate() == 8.0
        assert (e + 4).evaluate() == 7.0
        assert (e + 0.5).evaluate() == pytest.approx(3.5)
        with pytest.raises(TypeError):
            _ = e + "invalid"

    def test_radd(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 3
        e = 2 * x(0)
        assert (5 + e).evaluate() == 11.0
        assert (1.5 + e).evaluate() == pytest.approx(7.5)

    def test_sub(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 2, 0, 10)
        x[0] = 5
        x[1] = 2
        e = 2 * x(0)
        assert (e - x(1)).evaluate() == 8.0
        assert (e - 3).evaluate() == 7.0
        assert (e - 0.5).evaluate() == pytest.approx(9.5)

    def test_rsub(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 3
        e = 2 * x(0)
        assert (10 - e).evaluate() == 4.0
        assert (10.5 - e).evaluate() == pytest.approx(4.5)

    def test_mul(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 3
        e = x(0) + 1
        assert (e * 3).evaluate() == 12.0
        assert (e * 2.5).evaluate() == pytest.approx(10.0)

    def test_rmul(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 3
        e = x(0) + 1
        assert (3 * e).evaluate() == 12.0
        assert (2.5 * e).evaluate() == pytest.approx(10.0)

    def test_truediv(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 6
        e = 2 * x(0) + 4
        assert (e / 2).evaluate() == pytest.approx(8.0)
        assert (e / 4.0).evaluate() == pytest.approx(4.0)

    def test_iadd(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 2, 0, 10)
        x[0] = 2
        x[1] = 3
        e = printemps.Expression()
        e += x(0)
        e += 2 * x(1)
        e += 1
        assert e.evaluate() == 9.0

    def test_isub(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 3
        e = 5 * x(0) + 2
        e -= x(0)
        e -= 1
        assert e.evaluate() == 13.0

    def test_imul(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 2
        e = x(0) + 1
        e *= 3
        assert e.evaluate() == 9.0
        e *= 0.5
        assert e.evaluate() == pytest.approx(4.5)

    def test_le(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        c = (2 * x(0) + 1) <= 7
        assert isinstance(c, printemps.Constraint)
        model.create_constraint("c", c)
        model.maximize(x(0))
        res = model.solve(_quiet_option())
        assert res.solution.variables("x")(0) == 3

    def test_ge(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        c = (2 * x(0) + 1) >= 7
        assert isinstance(c, printemps.Constraint)
        model.create_constraint("c", c)
        model.minimize(x(0))
        res = model.solve(_quiet_option())
        assert res.solution.variables("x")(0) == 3

    def test_eq(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        c = (2 * x(0) + 1) == 9
        assert isinstance(c, printemps.Constraint)
        model.create_constraint("c", c)
        model.minimize(x(0))
        res = model.solve(_quiet_option())
        assert res.solution.variables("x")(0) == 4

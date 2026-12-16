"""Unit tests for printemps.ExpressionProxy (one test method per exposed method)."""

from __future__ import annotations

import pytest

import printemps


def _quiet_option() -> printemps.Option:
    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off
    return opt


class TestExpressionProxy:
    def test_number_of_elements(self):
        model = printemps.IPModel()
        f = model.create_expressions("f", [2, 3])
        assert f.number_of_elements() == 6

    def test_number_of_dimensions(self):
        model = printemps.IPModel()
        f = model.create_expressions("f", [2, 3, 4])
        assert f.number_of_dimensions() == 3

    def test_shape(self):
        model = printemps.IPModel()
        f = model.create_expressions("f", [2, 3])
        assert f.shape() == [2, 3]

    def test_disable(self):
        model = printemps.IPModel()
        f = model.create_expressions("f", 2)
        f.disable()
        assert f(0).is_enabled() is False
        assert f(1).is_enabled() is False

    def test_enable(self):
        model = printemps.IPModel()
        f = model.create_expressions("f", 2)
        f.disable()
        f.enable()
        assert f(0).is_enabled() is True
        assert f(1).is_enabled() is True

    def test_call(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 2, 0, 10)
        x[0] = 3
        f = model.create_expressions("f", [2, 2])
        f(1, 0).__iadd__(2 * x(0))
        assert f(1, 0).evaluate() == 6.0
        with pytest.raises(IndexError):
            _ = f(2, 0)
        with pytest.raises(IndexError):
            _ = f(-1, 0)
        with pytest.raises(IndexError):
            _ = f(0)

    def test_getitem(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 4
        f = model.create_expressions("f", [2, 2])
        f[1, 1] = x(0) + 1
        assert f[1, 1].evaluate() == 5.0
        assert f[[1, 1]].evaluate() == 5.0
        with pytest.raises(IndexError):
            _ = f[2, 0]
        with pytest.raises(IndexError):
            _ = f[-1, 0]
        with pytest.raises(TypeError):
            _ = f["bad"]

    def test_setitem(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 5
        f = model.create_expressions("f", 2)
        f[0] = 2 * x(0)
        f[1] = 3
        assert f(0).evaluate() == 10.0
        assert f(1).evaluate() == 3.0
        with pytest.raises(IndexError):
            f[2] = x(0)
        with pytest.raises(IndexError):
            f[-1] = x(0)

    def test_sum(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 2, 0, 10)
        x[0] = 2
        x[1] = 3
        f = model.create_expressions("f", 2)
        f[0] = x(0) + 1
        f[1] = 2 * x(1)
        assert f.sum().evaluate() == 9.0

    def test_to_expression(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 4
        f = model.create_expression("f", 2 * x(0) + 1)
        expr = f.to_expression()
        assert isinstance(expr, printemps.Expression)
        assert expr.evaluate() == 9.0

    def test_iadd(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 2, 0, 10)
        x[0] = 2
        x[1] = 5
        f = model.create_expression("f")
        f += x(0)
        f += 2 * x(1)
        assert f.to_expression().evaluate() == 12.0

    def test_neg(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 3
        f = model.create_expression("f", 2 * x(0))
        assert (-f).evaluate() == -6.0

    def test_pos(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 3
        f = model.create_expression("f", 2 * x(0))
        assert (+f).evaluate() == 6.0

    def test_add(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 3
        f = model.create_expression("f", x(0))
        g = model.create_expression("g", 2 * x(0))
        assert (f + g).evaluate() == 9.0
        assert (f + 4).evaluate() == 7.0

    def test_radd(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 3
        f = model.create_expression("f", x(0))
        assert (5 + f).evaluate() == 8.0
        assert (1.5 + f).evaluate() == pytest.approx(4.5)

    def test_sub(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 5
        f = model.create_expression("f", 2 * x(0))
        assert (f - 3).evaluate() == 7.0
        assert (f - x(0)).evaluate() == 5.0

    def test_rsub(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 3
        f = model.create_expression("f", x(0))
        assert (10 - f).evaluate() == 7.0
        assert (10.5 - f).evaluate() == pytest.approx(7.5)

    def test_mul(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 3
        f = model.create_expression("f", x(0) + 1)
        assert (f * 3).evaluate() == 12.0
        assert (f * 0.5).evaluate() == pytest.approx(2.0)

    def test_rmul(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        x[0] = 3
        f = model.create_expression("f", x(0) + 1)
        assert (3 * f).evaluate() == 12.0
        assert (0.5 * f).evaluate() == pytest.approx(2.0)

    def test_le(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        f = model.create_expression("f", x(0))
        model.create_constraint("c", f <= 4)
        model.maximize(x(0))
        res = model.solve(_quiet_option())
        assert res.solution.variables("x")(0) == 4

    def test_ge(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        f = model.create_expression("f", x(0))
        model.create_constraint("c", f >= 6)
        model.minimize(x(0))
        res = model.solve(_quiet_option())
        assert res.solution.variables("x")(0) == 6

    def test_eq(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        f = model.create_expression("f", x(0))
        model.create_constraint("c", f == 5)
        model.minimize(x(0))
        res = model.solve(_quiet_option())
        assert res.solution.variables("x")(0) == 5

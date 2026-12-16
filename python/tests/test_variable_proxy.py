"""Unit tests for printemps.VariableProxy (one test method per exposed method)."""

from __future__ import annotations

import pytest

import printemps


def _quiet_option() -> printemps.Option:
    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off
    return opt


class TestVariableProxy:
    def test_number_of_elements(self):
        model = printemps.IPModel()
        x = model.create_variables("x", [2, 3], 0, 1)
        assert x.number_of_elements() == 6

    def test_number_of_dimensions(self):
        model = printemps.IPModel()
        x = model.create_variables("x", [2, 3, 4], 0, 1)
        assert x.number_of_dimensions() == 3

    def test_shape(self):
        model = printemps.IPModel()
        x = model.create_variables("x", [2, 3], 0, 1)
        assert x.shape() == [2, 3]

    def test_set_bound(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 3, 0, 1)
        x.set_bound(-2, 5)
        for i in range(3):
            assert x(i).lower_bound() == -2
            assert x(i).upper_bound() == 5

    def test_call(self):
        model = printemps.IPModel()
        x = model.create_variables("x", [2, 3], 0, 10)
        x(1, 2).set_value(7)
        assert x(1, 2).value() == 7
        with pytest.raises(IndexError):
            _ = x(2, 0)
        with pytest.raises(IndexError):
            _ = x(-1, 0)
        with pytest.raises(IndexError):
            _ = x(0)

    def test_getitem(self):
        model = printemps.IPModel()
        x1 = model.create_variables("x1", 3, 0, 10)
        x2 = model.create_variables("x2", [2, 2], 0, 10)
        x1[1].set_value(4)
        assert x1[1].value() == 4
        x2[1, 0].set_value(9)
        assert x2[1, 0].value() == 9
        assert x2[[1, 0]].value() == 9
        with pytest.raises(IndexError):
            _ = x1[3]
        with pytest.raises(IndexError):
            _ = x1[-1]
        with pytest.raises(TypeError):
            _ = x1["bad"]

    def test_setitem(self):
        model = printemps.IPModel()
        x1 = model.create_variables("x1", 3, 0, 10)
        x2 = model.create_variables("x2", [2, 2], 0, 10)
        x1[2] = 6
        assert x1(2).value() == 6
        x2[0, 1] = 8
        assert x2(0, 1).value() == 8
        with pytest.raises(IndexError):
            x1[5] = 1
        with pytest.raises(IndexError):
            x1[-1] = 1

    def test_sum(self):
        model = printemps.IPModel()
        x = model.create_variables("x", [2, 3], 0, 10)
        for i in range(2):
            for j in range(3):
                x[i, j] = i * 3 + j + 1
        assert x.sum().evaluate() == 21.0
        assert x.sum([0, printemps.ALL]).evaluate() == 6.0
        assert x.sum([printemps.ALL, 2]).evaluate() == 9.0

    def test_dot(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 3, 0, 10)
        x[0] = 1
        x[1] = 2
        x[2] = 3
        assert x.dot([2, 3, 4]).evaluate() == 20.0
        assert x.dot([0.5, 1.5, 2.0]).evaluate() == pytest.approx(9.5)

        y = model.create_variables("y", [2, 2], 0, 10)
        y[0, 0] = 1
        y[0, 1] = 2
        y[1, 0] = 3
        y[1, 1] = 4
        assert y.dot([0, printemps.ALL], [10, 20]).evaluate() == 50.0
        assert y.dot([printemps.ALL, 1], [0.5, 1.5]).evaluate() == pytest.approx(7.0)

    def test_selection(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 3, 0, 1)
        c1 = x.selection()
        assert isinstance(c1, printemps.Constraint)
        model.create_constraint("sel", c1)
        model.minimize(10 * x(0) + 5 * x(1) + 20 * x(2))
        res = model.solve(_quiet_option())
        assert res.solution.is_feasible()
        assert res.solution.objective() == 5.0

        model2 = printemps.IPModel()
        y = model2.create_variables("y", [2, 2], 0, 1)
        g = model2.create_constraints("g", 2)
        for i in range(2):
            g[i] = y.selection([i, printemps.ALL])
        model2.minimize(y(0, 0) + 5 * y(0, 1) + 4 * y(1, 0) + y(1, 1))
        res2 = model2.solve(_quiet_option())
        assert res2.solution.is_feasible()
        assert res2.solution.objective() == 2.0

    def test_value(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        assert a.value() == 0

    def test_set_value(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        a.set_value(7)
        assert a.value() == 7

    def test_fix_by(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        a.fix_by(4)
        model.minimize(a)
        res = model.solve(_quiet_option())
        assert res.solution.variables("a").value() == 4

    def test_to_expression(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        a.set_value(5)
        expr = a.to_expression()
        assert isinstance(expr, printemps.Expression)
        assert expr.evaluate() == 5.0

    def test_neg(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        a.set_value(4)
        assert (-a).evaluate() == -4.0

    def test_pos(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        a.set_value(4)
        assert (+a).evaluate() == 4.0

    def test_add(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        b = model.create_variable("b", 0, 10)
        a.set_value(2)
        b.set_value(3)
        assert (a + b).evaluate() == 5.0
        assert (a + 4).evaluate() == 6.0

    def test_radd(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        a.set_value(3)
        assert (4 + a).evaluate() == 7.0
        assert (1.5 + a).evaluate() == pytest.approx(4.5)

    def test_sub(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        b = model.create_variable("b", 0, 10)
        a.set_value(7)
        b.set_value(2)
        assert (a - b).evaluate() == 5.0
        assert (a - 3).evaluate() == 4.0

    def test_rsub(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        a.set_value(3)
        assert (10 - a).evaluate() == 7.0
        assert (10.5 - a).evaluate() == pytest.approx(7.5)

    def test_mul(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        a.set_value(3)
        assert (a * 4).evaluate() == 12.0
        assert (a * 1.5).evaluate() == pytest.approx(4.5)

    def test_rmul(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        a.set_value(3)
        assert (4 * a).evaluate() == 12.0
        assert (1.5 * a).evaluate() == pytest.approx(4.5)

    def test_le(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        model.create_constraint("c", a <= 3)
        model.maximize(a)
        res = model.solve(_quiet_option())
        assert res.solution.variables("a").value() == 3

    def test_ge(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        model.create_constraint("c", a >= 6)
        model.minimize(a)
        res = model.solve(_quiet_option())
        assert res.solution.variables("a").value() == 6

    def test_eq(self):
        model = printemps.IPModel()
        a = model.create_variable("a", 0, 10)
        model.create_constraint("c", a == 5)
        model.minimize(a)
        res = model.solve(_quiet_option())
        assert res.solution.variables("a").value() == 5

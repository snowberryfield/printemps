"""Unit tests for printemps.IntValueProxy and printemps.DoubleValueProxy."""

from __future__ import annotations

import pytest

import printemps


def _solve_2d_model() -> printemps.NamedSolution:
    model = printemps.IPModel("value_proxy_test")
    a = model.create_variable("a", 2, 5)
    x = model.create_variables("x", [2, 3], 0, 1)
    f_scalar = model.create_expression("f_scalar", 2 * a + 1)
    f_grid = model.create_expressions("f_grid", [2, 3])
    for i in range(2):
        for j in range(3):
            f_grid[i, j] = (i * 3 + j + 1) * x(i, j) + 0.5
    model.create_constraint("c_sum", x.sum() >= 2)
    model.minimize(f_scalar + f_grid.sum())

    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off
    return model.solve(opt).solution


class TestIntValueProxy:
    def test_number_of_elements(self):
        sol = _solve_2d_model()
        assert sol.variables("x").number_of_elements() == 6

    def test_number_of_dimensions(self):
        sol = _solve_2d_model()
        assert sol.variables("x").number_of_dimensions() == 2

    def test_shape(self):
        sol = _solve_2d_model()
        assert sol.variables("x").shape() == [2, 3]

    def test_value(self):
        sol = _solve_2d_model()
        assert sol.variables("a").value() == 2

    def test_flat_indexed_values(self):
        sol = _solve_2d_model()
        flat = sol.variables("x").flat_indexed_values()
        assert len(flat) == 6
        assert sum(flat) == 2

    def test_call(self):
        sol = _solve_2d_model()
        vx = sol.variables("x")
        assert vx(0, 0) in (0, 1)
        with pytest.raises(IndexError):
            _ = vx(2, 0)
        with pytest.raises(IndexError):
            _ = vx(-1, 0)
        with pytest.raises(IndexError):
            _ = vx(0)

    def test_values(self):
        sol = _solve_2d_model()
        vx = sol.variables("x")
        assert vx.values([0, 0]) == vx(0, 0)
        with pytest.raises(IndexError):
            _ = vx.values([2, 0])
        with pytest.raises(IndexError):
            _ = vx.values([0])

    def test_getitem(self):
        sol = _solve_2d_model()
        vx = sol.variables("x")
        assert vx[0, 1] == vx(0, 1)
        assert vx[[0, 1]] == vx(0, 1)
        with pytest.raises(IndexError):
            _ = vx[2, 0]
        with pytest.raises(IndexError):
            _ = vx[-1, 0]
        with pytest.raises(TypeError):
            _ = vx["bad"]


class TestDoubleValueProxy:
    def test_number_of_elements(self):
        sol = _solve_2d_model()
        assert sol.expressions("f_grid").number_of_elements() == 6

    def test_number_of_dimensions(self):
        sol = _solve_2d_model()
        assert sol.expressions("f_grid").number_of_dimensions() == 2

    def test_shape(self):
        sol = _solve_2d_model()
        assert sol.expressions("f_grid").shape() == [2, 3]

    def test_value(self):
        sol = _solve_2d_model()
        assert sol.expressions("f_scalar").value() == pytest.approx(5.0)

    def test_flat_indexed_values(self):
        sol = _solve_2d_model()
        flat = sol.expressions("f_grid").flat_indexed_values()
        assert len(flat) == 6
        assert all(isinstance(v, float) for v in flat)

    def test_call(self):
        sol = _solve_2d_model()
        fg = sol.expressions("f_grid")
        assert isinstance(fg(0, 0), float)
        with pytest.raises(IndexError):
            _ = fg(2, 0)
        with pytest.raises(IndexError):
            _ = fg(-1, 0)
        with pytest.raises(IndexError):
            _ = fg(0)

    def test_values(self):
        sol = _solve_2d_model()
        fg = sol.expressions("f_grid")
        assert fg.values([0, 0]) == pytest.approx(fg(0, 0))
        with pytest.raises(IndexError):
            _ = fg.values([2, 0])
        with pytest.raises(IndexError):
            _ = fg.values([0])

    def test_getitem(self):
        sol = _solve_2d_model()
        fg = sol.expressions("f_grid")
        assert fg[0, 1] == pytest.approx(fg(0, 1))
        assert fg[[0, 1]] == pytest.approx(fg(0, 1))
        with pytest.raises(IndexError):
            _ = fg[2, 0]
        with pytest.raises(IndexError):
            _ = fg[-1, 0]
        with pytest.raises(TypeError):
            _ = fg["bad"]

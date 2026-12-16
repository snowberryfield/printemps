"""Unit tests for printemps.ConstraintProxy (one test method per exposed method)."""

from __future__ import annotations

import pytest

import printemps


class TestConstraintProxy:
    def test_number_of_elements(self):
        model = printemps.IPModel()
        g = model.create_constraints("g", [2, 3])
        assert g.number_of_elements() == 6

    def test_number_of_dimensions(self):
        model = printemps.IPModel()
        g = model.create_constraints("g", [2, 3, 4])
        assert g.number_of_dimensions() == 3

    def test_shape(self):
        model = printemps.IPModel()
        g = model.create_constraints("g", [2, 3])
        assert g.shape() == [2, 3]

    def test_disable(self):
        model = printemps.IPModel()
        g = model.create_constraints("g", 2)
        g.disable()
        assert g(0).is_enabled() is False
        assert g(1).is_enabled() is False

    def test_enable(self):
        model = printemps.IPModel()
        g = model.create_constraints("g", 2)
        g.disable()
        g.enable()
        assert g(0).is_enabled() is True
        assert g(1).is_enabled() is True

    def test_call(self):
        model = printemps.IPModel()
        g = model.create_constraints("g", [2, 2])
        assert g(1, 0).is_enabled() is True
        with pytest.raises(IndexError):
            _ = g(2, 0)
        with pytest.raises(IndexError):
            _ = g(-1, 0)
        with pytest.raises(IndexError):
            _ = g(0)

    def test_getitem(self):
        model = printemps.IPModel()
        g = model.create_constraints("g", [2, 2])
        assert g[0, 1].is_enabled() is True
        assert g[[0, 1]].is_enabled() is True
        with pytest.raises(IndexError):
            _ = g[2, 0]
        with pytest.raises(IndexError):
            _ = g[-1, 0]
        with pytest.raises(TypeError):
            _ = g["bad"]

    def test_setitem(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 2, 0, 10)
        g = model.create_constraints("g", 2)
        g[0] = x(0) >= 3
        g[1] = x(1) >= 4
        with pytest.raises(IndexError):
            g[2] = x(0) >= 0
        with pytest.raises(IndexError):
            g[-1] = x(0) >= 0

        model.minimize(x(0) + x(1))
        opt = printemps.Option()
        opt.output.verbose = printemps.Verbose.Off
        res = model.solve(opt)
        assert res.solution.variables("x")(0) == 3
        assert res.solution.variables("x")(1) == 4

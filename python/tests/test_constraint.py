"""Unit tests for printemps.Constraint (one test method per exposed method)."""

from __future__ import annotations

import printemps


class TestConstraint:
    def test_init(self):
        c = printemps.Constraint()
        assert c.name() == ""
        assert c.is_enabled() is True

    def test_name(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        g = model.create_constraint("my_cons", x(0) <= 5)
        model.minimize(x(0))
        opt = printemps.Option()
        opt.output.verbose = printemps.Verbose.Off
        model.solve(opt)
        assert g(0).name() == "my_cons"

    def test_is_enabled(self):
        c = printemps.Constraint()
        assert c.is_enabled() is True
        c.disable()
        assert c.is_enabled() is False

    def test_enable(self):
        c = printemps.Constraint()
        c.disable()
        assert c.is_enabled() is False
        c.enable()
        assert c.is_enabled() is True

    def test_disable(self):
        model = printemps.IPModel()
        x = model.create_variables("x", 1, 0, 10)
        g = model.create_constraint("c", x(0) >= 8)
        g(0).disable()
        assert g(0).is_enabled() is False
        model.minimize(x(0))
        opt = printemps.Option()
        opt.output.verbose = printemps.Verbose.Off
        res = model.solve(opt)
        assert res.solution.variables("x")(0) == 0

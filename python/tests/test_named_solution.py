"""Unit tests for printemps.NamedSolution (one test method per exposed method)."""

from __future__ import annotations

import json
from pathlib import Path

import printemps


def _solve_sample(name: str = "sol_sample") -> printemps.Result:
    model = printemps.IPModel(name)
    x = model.create_variables("x", 2, 0, 5)
    f = model.create_expression("f", 2 * x(0) + 3 * x(1))
    g = model.create_constraints("g", 2)
    g[0] = x(0) + x(1) >= 3
    g[1] = x(0) >= 1
    model.minimize(f)

    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off
    return model.solve(opt)


class TestNamedSolution:
    def test_repr(self):
        sol = _solve_sample().solution
        text = repr(sol)
        assert "printemps.NamedSolution" in text
        assert "status=" in text
        assert "objective=" in text
        assert "violation=" in text

    def test_name(self):
        sol = _solve_sample("named_sol").solution
        assert sol.name() == "named_sol"

    def test_number_of_variables(self):
        sol = _solve_sample().solution
        assert sol.number_of_variables() == 2

    def test_number_of_constraints(self):
        sol = _solve_sample().solution
        assert sol.number_of_constraints() == 2

    def test_objective(self):
        sol = _solve_sample().solution
        assert sol.objective() == 6.0

    def test_total_violation(self):
        sol = _solve_sample().solution
        assert sol.total_violation() == 0.0

    def test_is_feasible(self):
        sol = _solve_sample().solution
        assert sol.is_feasible() is True

    def test_termination_status(self):
        sol = _solve_sample().solution
        assert isinstance(sol.termination_status(), printemps.TerminationStatus)

    def test_is_proven_infeasible(self):
        sol_feas = _solve_sample().solution
        assert sol_feas.is_proven_infeasible() is False

        model = printemps.IPModel("infeas")
        x = model.create_variables("x", 2, 0, 1)
        model.create_constraint("c1", x(0) + x(1) <= 0)
        model.create_constraint("c2", x(0) + x(1) >= 2)
        model.minimize(x(0) + x(1))
        opt = printemps.Option()
        opt.output.verbose = printemps.Verbose.Off
        opt.cdcl.is_enabled = True
        sol_inf = model.solve(opt).solution
        assert sol_inf.is_proven_infeasible() is True

    def test_variables(self):
        sol = _solve_sample().solution
        vx = sol.variables("x")
        assert isinstance(vx, printemps.IntValueProxy)
        assert vx(0) == 3
        assert vx(1) == 0

    def test_expressions(self):
        sol = _solve_sample().solution
        ef = sol.expressions("f")
        assert isinstance(ef, printemps.DoubleValueProxy)
        assert ef.value() == 6.0

    def test_constraints(self):
        sol = _solve_sample().solution
        cg = sol.constraints("g")
        assert isinstance(cg, printemps.DoubleValueProxy)
        assert cg.shape() == [2]

    def test_violations(self):
        sol = _solve_sample().solution
        vg = sol.violations("g")
        assert isinstance(vg, printemps.DoubleValueProxy)
        assert vg(0) == 0.0
        assert vg(1) == 0.0

    def test_print_variable_values(self):
        _solve_sample().solution.print_variable_values()

    def test_print_expression_values(self):
        _solve_sample().solution.print_expression_values()

    def test_print_constraint_values(self):
        _solve_sample().solution.print_constraint_values()

    def test_print_violation_values(self):
        _solve_sample().solution.print_violation_values()

    def test_write_json_by_name(self, tmp_path: Path):
        sol = _solve_sample("json_name_sol").solution
        path = tmp_path / "sol_by_name.json"
        sol.write_json_by_name(str(path))
        data = json.loads(path.read_text())
        assert data["name"] == "json_name_sol"

    def test_write_json_by_array(self, tmp_path: Path):
        sol = _solve_sample("json_array_sol").solution
        path = tmp_path / "sol_by_array.json"
        sol.write_json_by_array(str(path))
        data = json.loads(path.read_text())
        assert data["name"] == "json_array_sol"

    def test_write_solution(self, tmp_path: Path):
        sol = _solve_sample("sol_file").solution
        path = tmp_path / "incumbent.sol"
        sol.write_solution(str(path))
        text = path.read_text()
        assert "x" in text

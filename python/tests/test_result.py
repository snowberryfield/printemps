"""Unit tests for printemps.Result."""

from __future__ import annotations

import printemps


def _solve_sample() -> printemps.Result:
    model = printemps.IPModel("result_sample")
    x = model.create_variables("x", 2, 0, 1)
    model.create_constraint("c", x(0) + x(1) >= 1)
    model.minimize(2 * x(0) + 3 * x(1))

    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off
    return model.solve(opt)


class TestResult:
    def test_repr(self):
        result = _solve_sample()
        text = repr(result)
        assert "printemps.Result" in text
        assert "status=" in text
        assert "objective=" in text
        assert "feasible=True" in text

    def test_solution(self):
        result = _solve_sample()
        assert isinstance(result.solution, printemps.NamedSolution)
        assert result.solution.objective() == 2.0

    def test_status(self):
        result = _solve_sample()
        assert isinstance(result.status, printemps.Status)
        assert result.status.objective == 2.0

    def test_feasible_solution_archive(self):
        result = _solve_sample()
        assert isinstance(
            result.feasible_solution_archive, printemps.SolutionArchive
        )

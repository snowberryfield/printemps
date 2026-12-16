"""Unit tests for printemps.SparseSolution."""

from __future__ import annotations

import printemps


def _solve_with_archive() -> printemps.SolutionArchive:
    model = printemps.IPModel("sparse_sol_test")
    x = model.create_variables("x", 4, 0, 1)
    model.create_constraint("cap", 2 * x(0) + 3 * x(1) + 4 * x(2) + 5 * x(3) <= 7)
    model.maximize(3 * x(0) + 4 * x(1) + 5 * x(2) + 6 * x(3))

    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off
    opt.output.is_enabled_store_feasible_solutions = True
    opt.output.feasible_solutions_capacity = 20
    return model.solve(opt).feasible_solution_archive


class TestSparseSolution:
    def test_attributes(self):
        archive = _solve_with_archive()
        assert archive.size() > 0
        sol = archive.solutions()[0]
        assert isinstance(sol, printemps.SparseSolution)
        assert isinstance(sol.objective, float)
        assert isinstance(sol.total_violation, float)
        assert isinstance(sol.global_augmented_objective, float)
        assert sol.is_feasible is True
        assert isinstance(sol.variables, dict)

    def test_distance(self):
        archive = _solve_with_archive()
        assert archive.size() > 0
        sols = archive.solutions()
        assert sols[0].distance(sols[0]) == 0
        if len(sols) > 1:
            assert sols[0].distance(sols[1]) >= 0

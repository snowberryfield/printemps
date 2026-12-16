"""Unit tests for printemps.SolutionArchive (one test method per exposed method)."""

from __future__ import annotations

import json
from pathlib import Path

import printemps


def _solve_with_archive(
    name: str = "archive_test", capacity: int = 20
) -> printemps.SolutionArchive:
    model = printemps.IPModel(name)
    x = model.create_variables("x", 4, 0, 1)
    model.create_constraint("cap", 2 * x(0) + 3 * x(1) + 4 * x(2) + 5 * x(3) <= 7)
    model.maximize(3 * x(0) + 4 * x(1) + 5 * x(2) + 6 * x(3))

    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off
    opt.output.is_enabled_store_feasible_solutions = True
    opt.output.feasible_solutions_capacity = capacity
    return model.solve(opt).feasible_solution_archive


class TestSolutionArchive:
    def test_size(self):
        archive = _solve_with_archive()
        assert archive.size() >= 1

    def test_len(self):
        archive = _solve_with_archive()
        assert len(archive) == archive.size()

    def test_max_size(self):
        archive = _solve_with_archive(capacity=15)
        assert archive.max_size() == 15

    def test_sort_mode(self):
        archive = _solve_with_archive()
        assert isinstance(archive.sort_mode(), printemps.SortMode)

    def test_name(self):
        archive = _solve_with_archive(name="my_archive")
        assert archive.name() == "my_archive"

    def test_number_of_variables(self):
        archive = _solve_with_archive()
        assert archive.number_of_variables() == 4

    def test_number_of_constraints(self):
        archive = _solve_with_archive()
        assert archive.number_of_constraints() == 1

    def test_solutions(self):
        archive = _solve_with_archive()
        sols = archive.solutions()
        assert len(sols) == archive.size()
        assert all(isinstance(s, printemps.SparseSolution) for s in sols)

    def test_has_feasible_solution(self):
        archive = _solve_with_archive()
        assert archive.has_feasible_solution() is True

    def test_write_solutions_json(self, tmp_path: Path):
        archive = _solve_with_archive(name="archive_json")
        path = tmp_path / "feasible.json"
        archive.write_solutions_json(str(path))
        data = json.loads(path.read_text())
        assert data["name"] == "archive_json"

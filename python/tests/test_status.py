"""Unit tests for printemps.Status."""

from __future__ import annotations

import json
from pathlib import Path

import printemps


def _solve_sample(name: str = "status_sample") -> printemps.Status:
    model = printemps.IPModel(name)
    x = model.create_variables("x", 3, 0, 1)
    model.create_constraint("cap", 2 * x(0) + 3 * x(1) + 4 * x(2) <= 5)
    model.maximize(3 * x(0) + 4 * x(1) + 5 * x(2))

    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off
    return model.solve(opt).status


class TestStatus:
    def test_repr(self):
        status = _solve_sample()
        text = repr(status)
        assert "printemps.Status" in text
        assert "status=" in text
        assert "objective=" in text
        assert "elapsed_time=" in text

    def test_attributes(self):
        status = _solve_sample("status_attrs")
        assert status.name == "status_attrs"
        assert isinstance(status.start_date_time, str)
        assert isinstance(status.finish_date_time, str)
        assert status.objective == 7.0
        assert status.total_violation == 0.0
        assert status.is_found_feasible_solution is True
        assert isinstance(status.termination_status, printemps.TerminationStatus)
        assert status.elapsed_time >= 0.0
        assert status.number_of_variables == 3
        assert status.number_of_constraints == 1
        assert status.number_of_pdlp_runs >= 0
        assert status.number_of_cdcl_runs >= 0
        assert status.number_of_lagrange_dual_runs >= 0
        assert status.number_of_local_search_runs >= 0
        assert status.number_of_tabu_search_runs >= 0
        assert status.number_of_pdlp_iterations >= 0
        assert status.number_of_cdcl_iterations >= 0
        assert status.number_of_lagrange_dual_iterations >= 0
        assert status.number_of_local_search_iterations >= 0
        assert status.number_of_tabu_search_iterations >= 0
        assert status.number_of_tabu_search_loops >= 0
        assert status.number_of_evaluated_moves >= 0
        assert status.averaged_inner_iteration_speed >= 0.0
        assert status.averaged_move_evaluation_speed >= 0.0
        assert status.averaged_number_of_threads_move_evaluation >= 0.0
        assert status.evaluation_cache_hits >= 0
        assert status.evaluation_cache_misses >= 0
        assert status.evaluation_cache_hit_rate >= 0.0

    def test_is_proven_infeasible(self):
        status_feas = _solve_sample()
        assert status_feas.is_proven_infeasible is False

        model = printemps.IPModel("infeas_status")
        x = model.create_variables("x", 2, 0, 1)
        model.create_constraint("c1", x(0) + x(1) <= 0)
        model.create_constraint("c2", x(0) + x(1) >= 2)
        model.minimize(x(0) + x(1))
        opt = printemps.Option()
        opt.output.verbose = printemps.Verbose.Off
        opt.cdcl.is_enabled = True
        status_inf = model.solve(opt).status
        assert status_inf.is_proven_infeasible is True

    def test_write_json_by_name(self, tmp_path: Path):
        status = _solve_sample("status_json_name")
        path = tmp_path / "status_by_name.json"
        status.write_json_by_name(str(path))
        data = json.loads(path.read_text())
        assert data["name"] == "status_json_name"

    def test_write_json_by_array(self, tmp_path: Path):
        status = _solve_sample("status_json_array")
        path = tmp_path / "status_by_array.json"
        status.write_json_by_array(str(path))
        data = json.loads(path.read_text())
        assert data["name"] == "status_json_array"

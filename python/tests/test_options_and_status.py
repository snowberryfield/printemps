"""Tests for Python bindings: enums, options, status, and archive."""

from __future__ import annotations

import json
from pathlib import Path

import pytest

import printemps


def test_public_exports_and_version():
    assert isinstance(printemps.__version__, str)
    assert len(printemps.__version__) > 0
    for name in printemps.__all__:
        assert hasattr(printemps, name), f"Missing exported symbol: {name}"


def test_enums():
    assert list(printemps.AlgorithmType.__members__.keys()) == [
        "PDLP",
        "CDCL",
        "LagrangeDual",
        "LocalSearch",
        "TabuSearch",
    ]
    assert list(printemps.TabuSearchRestartMode.__members__.keys()) == [
        "Simple",
        "Smart",
    ]
    assert list(printemps.ChainMoveReduceMode.__members__.keys()) == [
        "OverlapRate",
        "Shuffle",
    ]
    assert list(printemps.ImprovabilityScreeningMode.__members__.keys()) == [
        "Off",
        "Soft",
        "Aggressive",
        "Intensive",
        "Automatic",
    ]
    assert list(printemps.PDLPTarget.__members__.keys()) == [
        "Binary",
        "All",
    ]
    assert list(printemps.SortMode.__members__.keys()) == [
        "Off",
        "Ascending",
        "Descending",
    ]


def test_option_defaults_and_mutations():
    opt = printemps.Option()

    # GeneralOption (including AlgorithmType vector)
    assert opt.general.algorithm_sequence == [
        printemps.AlgorithmType.PDLP,
        printemps.AlgorithmType.LagrangeDual,
        printemps.AlgorithmType.CDCL,
        printemps.AlgorithmType.LocalSearch,
        printemps.AlgorithmType.TabuSearch,
    ]
    opt.general.algorithm_sequence = [
        printemps.AlgorithmType.CDCL,
        printemps.AlgorithmType.TabuSearch,
    ]
    assert opt.general.algorithm_sequence == [
        printemps.AlgorithmType.CDCL,
        printemps.AlgorithmType.TabuSearch,
    ]

    # PDLP / LagrangeDual / CDCL defaults
    assert opt.pdlp.is_enabled is False
    assert opt.pdlp.target == printemps.PDLPTarget.Binary
    opt.pdlp.target = printemps.PDLPTarget.All
    assert opt.pdlp.target == printemps.PDLPTarget.All
    assert opt.pdlp.number_of_ruiz_scaling >= 0
    assert isinstance(opt.pdlp.is_enabled_pock_chambolle_scaling, bool)

    assert opt.lagrange_dual.is_enabled is False
    assert opt.lagrange_dual.queue_size > 0
    assert opt.lagrange_dual.tolerance > 0.0

    assert opt.cdcl.is_enabled_dual_bound_constraint is False
    opt.cdcl.is_enabled_dual_bound_constraint = True
    assert opt.cdcl.is_enabled_dual_bound_constraint is True

    # TabuSearch / Neighborhood / Parallel / Penalty / Preprocess / Output
    opt.tabu_search.restart_mode = printemps.TabuSearchRestartMode.Smart
    assert opt.tabu_search.restart_mode == printemps.TabuSearchRestartMode.Smart
    assert opt.tabu_search.log_interval >= 0
    assert opt.tabu_search.number_of_initial_modification >= 0

    opt.neighborhood.chain_move_reduce_mode = (
        printemps.ChainMoveReduceMode.Shuffle
    )
    assert (
        opt.neighborhood.chain_move_reduce_mode
        == printemps.ChainMoveReduceMode.Shuffle
    )
    opt.neighborhood.improvability_screening_mode = (
        printemps.ImprovabilityScreeningMode.Automatic
    )
    assert (
        opt.neighborhood.improvability_screening_mode
        == printemps.ImprovabilityScreeningMode.Automatic
    )
    assert isinstance(opt.neighborhood.is_enabled_two_flip_move, bool)
    assert isinstance(
        opt.neighborhood.is_enabled_partial_feasible_enumeration_move, bool
    )

    assert isinstance(opt.parallel.is_enabled_preprocess_parallelization, bool)
    assert isinstance(opt.parallel.number_of_threads_preprocess, int)
    opt.parallel.number_of_threads_preprocess = 2
    assert opt.parallel.number_of_threads_preprocess == 2

    assert opt.penalty.penalty_coefficient_relaxing_rate_increase_rate > 0.0
    assert opt.penalty.penalty_coefficient_relaxing_rate_decrease_rate > 0.0

    assert isinstance(
        opt.preprocess.is_enabled_extract_dependent_using_partial_feasible_enumeration,
        bool,
    )

    opt.output.is_enabled_store_feasible_solutions = True
    opt.output.feasible_solutions_capacity = 10
    assert opt.output.is_enabled_store_feasible_solutions is True
    assert opt.output.feasible_solutions_capacity == 10

    # initialize() resets mutations back to defaults
    opt.initialize()
    assert opt.pdlp.target == printemps.PDLPTarget.Binary
    assert opt.cdcl.is_enabled_dual_bound_constraint is False
    assert opt.output.is_enabled_store_feasible_solutions is False
    opt.print()


def test_status_and_feasible_solution_archive(tmp_path: Path):
    model = printemps.IPModel("knapsack_small")
    x = model.create_variables("x", 3, 0, 1)
    model.create_constraint("cap", 2 * x(0) + 3 * x(1) + 4 * x(2) <= 5)
    model.maximize(3 * x(0) + 4 * x(1) + 5 * x(2))

    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off
    opt.output.is_enabled_store_feasible_solutions = True
    opt.output.feasible_solutions_capacity = 20

    result = printemps.solve(model, opt)
    status = result.status

    assert status.name == "knapsack_small"
    assert isinstance(status.start_date_time, str)
    assert isinstance(status.finish_date_time, str)
    assert status.is_found_feasible_solution is True
    assert status.objective == 7.0
    assert status.number_of_pdlp_runs >= 0
    assert status.number_of_cdcl_runs >= 0
    assert status.number_of_lagrange_dual_runs >= 0
    assert status.number_of_local_search_runs >= 0
    assert status.number_of_tabu_search_runs >= 0
    assert status.number_of_pdlp_iterations >= 0
    assert status.number_of_cdcl_iterations >= 0
    assert status.number_of_tabu_search_loops >= 0
    assert status.number_of_evaluated_moves >= 0
    assert status.averaged_inner_iteration_speed >= 0.0
    assert status.averaged_move_evaluation_speed >= 0.0
    assert status.averaged_number_of_threads_move_evaluation >= 0.0
    assert status.evaluation_cache_hits >= 0
    assert status.evaluation_cache_misses >= 0
    assert status.evaluation_cache_hit_rate >= 0.0

    by_name = tmp_path / "status_name.json"
    by_array = tmp_path / "status_array.json"
    status.write_json_by_name(str(by_name))
    status.write_json_by_array(str(by_array))
    assert json.loads(by_name.read_text())["name"] == "knapsack_small"
    assert json.loads(by_array.read_text())["name"] == "knapsack_small"

    archive = result.feasible_solution_archive
    assert archive.name() == "knapsack_small"
    assert archive.size() == len(archive)
    assert archive.max_size() == 20
    assert isinstance(archive.has_feasible_solution(), bool)
    if archive.size() > 0:
        sol0 = archive.solutions()[0]
        assert sol0.is_feasible is True
        assert sol0.distance(sol0) == 0
    archive_path = tmp_path / "feasible.json"
    archive.write_solutions_json(str(archive_path))
    assert json.loads(archive_path.read_text())["name"] == "knapsack_small"


def test_model_solve_and_resolve_forbidden():
    model = printemps.IPModel("model_solve_test")
    x = model.create_variables("x", 2, 0, 1)
    model.create_constraint("c", x(0) + x(1) >= 1)
    model.minimize(2 * x(0) + 3 * x(1))

    assert model.is_solved() is False
    assert model.is_minimization() is True
    assert model.is_defined_objective() is True

    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off

    result = model.solve(opt)
    assert model.is_solved() is True
    assert result.solution.is_feasible() is True
    assert result.solution.objective() == 2.0
    assert (
        result.solution.termination_status()
        == result.status.termination_status
    )
    assert isinstance(
        result.solution.termination_status(), printemps.TerminationStatus
    )

    with pytest.raises(RuntimeError):
        model.solve(opt)
    with pytest.raises(RuntimeError):
        model.solve()
    with pytest.raises(RuntimeError):
        printemps.solve(model, opt)


def test_model_read_files(tmp_path: Path):
    opt = printemps.Option()
    opt.output.verbose = printemps.Verbose.Off

    lp_path = tmp_path / "sample.lp"
    lp_path.write_text(
        "Minimize\n"
        " obj: 2 x0 + 3 x1\n"
        "Subject To\n"
        " c0: x0 + x1 >= 1\n"
        "Binary\n"
        " x0 x1\n"
        "End\n"
    )
    m_lp = printemps.IPModel()
    m_lp.read_lp(str(lp_path))
    assert m_lp.name() == "sample"
    res_lp = m_lp.solve(opt)
    assert res_lp.solution.is_feasible() is True
    assert res_lp.solution.objective() == 2.0

    m_auto = printemps.IPModel()
    m_auto.read_file(str(lp_path))
    res_auto = m_auto.solve(opt)
    assert res_auto.solution.objective() == 2.0

    opb_path = tmp_path / "sample.opb"
    opb_path.write_text(
        "* #variable= 2 #constraint= 1\n"
        "min: +2 x1 +3 x2 ;\n"
        "+1 x1 +1 x2 >= 1 ;\n"
    )
    m_opb = printemps.IPModel()
    m_opb.read_opb(str(opb_path))
    res_opb = m_opb.solve(opt)
    assert res_opb.solution.objective() == 2.0

    wcnf_path = tmp_path / "sample.wcnf"
    wcnf_path.write_text("h 1 2 0\n2 -1 0\n3 -2 0\n")
    m_wcnf = printemps.IPModel()
    m_wcnf.read_wcnf(str(wcnf_path))
    res_wcnf = m_wcnf.solve(opt)
    assert res_wcnf.solution.objective() == 2.0

    with pytest.raises(RuntimeError):
        printemps.IPModel().read_file(str(tmp_path / "unsupported.txt"))

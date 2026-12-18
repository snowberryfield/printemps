"""Unit tests for printemps.Option and all 12 nested option structs."""

from __future__ import annotations

import json
from pathlib import Path

import pytest

import printemps


class TestOption:
    def test_init(self, tmp_path: Path):
        opt = printemps.Option()
        assert opt.general.time_max > 0.0

        json_path = tmp_path / "opt.json"
        json_path.write_text(json.dumps({"general": {"time_max": 12.5, "seed": 42}}))
        opt_from_json = printemps.Option(str(json_path))
        assert opt_from_json.general.time_max == pytest.approx(12.5)
        assert opt_from_json.general.seed == 42

        with pytest.raises(RuntimeError):
            printemps.Option(str(tmp_path / "nonexistent.json"))

    def test_repr(self):
        opt = printemps.Option()
        text = repr(opt)
        assert "printemps.Option" in text
        assert "time_max=" in text
        assert "seed=" in text

    def test_initialize(self):
        opt = printemps.Option()
        default_time = opt.general.time_max
        opt.general.time_max = 1.0
        opt.pdlp.target = printemps.PDLPTarget.All
        opt.cdcl.is_enabled_dual_bound_constraint = True
        opt.output.is_enabled_store_feasible_solutions = True

        opt.initialize()
        assert opt.general.time_max == default_time
        assert opt.pdlp.target == printemps.PDLPTarget.Binary
        assert opt.cdcl.is_enabled_dual_bound_constraint is False
        assert opt.output.is_enabled_store_feasible_solutions is False

    def test_print(self):
        opt = printemps.Option()
        opt.print()

    def test_setup(self, tmp_path: Path):
        opt = printemps.Option()
        json_path = tmp_path / "setup.json"
        json_path.write_text(
            json.dumps(
                {
                    "general": {"time_max": 7.5, "seed": 99},
                    "output": {"verbose": "Off"},
                }
            )
        )
        opt.setup(str(json_path))
        assert opt.general.time_max == pytest.approx(7.5)
        assert opt.general.seed == 99
        assert opt.output.verbose == printemps.Verbose.Off

        with pytest.raises(RuntimeError):
            opt.setup(str(tmp_path / "missing.json"))

    def test_general_option(self):
        opt = printemps.Option()
        g = opt.general
        assert isinstance(g, printemps.GeneralOption)
        assert g.algorithm_sequence == [
            printemps.AlgorithmType.PDLP,
            printemps.AlgorithmType.LagrangeDual,
            printemps.AlgorithmType.CDCL,
            printemps.AlgorithmType.LocalSearch,
            printemps.AlgorithmType.TabuSearch,
        ]
        g.time_max = 30.0
        g.target_objective_value = -5.0
        g.seed = 123
        g.algorithm_sequence = [
            printemps.AlgorithmType.CDCL,
            printemps.AlgorithmType.TabuSearch,
        ]
        assert g.time_max == pytest.approx(30.0)
        assert g.target_objective_value == pytest.approx(-5.0)
        assert g.seed == 123
        assert g.algorithm_sequence == [
            printemps.AlgorithmType.CDCL,
            printemps.AlgorithmType.TabuSearch,
        ]

    def test_output_option(self):
        opt = printemps.Option()
        o = opt.output
        assert isinstance(o, printemps.OutputOption)
        o.verbose = printemps.Verbose.Debug
        o.is_enabled_write_trend = True
        o.is_enabled_store_feasible_solutions = True
        o.feasible_solutions_capacity = 25
        o.is_enabled_print_search_behavior_summary = True
        o.is_enabled_print_tree_summary = True
        o.is_enabled_print_thread_count_optimizer_summary = True
        o.is_enabled_print_variable_update_summary = True
        o.is_enabled_print_constraint_violation_summary = True
        o.is_enabled_print_violation_and_penalty_summary = True
        o.is_enabled_print_tabu_search_parameter = True

        assert o.verbose == printemps.Verbose.Debug
        assert o.is_enabled_write_trend is True
        assert o.is_enabled_store_feasible_solutions is True
        assert o.feasible_solutions_capacity == 25
        assert o.is_enabled_print_search_behavior_summary is True
        assert o.is_enabled_print_tree_summary is True
        assert o.is_enabled_print_thread_count_optimizer_summary is True
        assert o.is_enabled_print_variable_update_summary is True
        assert o.is_enabled_print_constraint_violation_summary is True
        assert o.is_enabled_print_violation_and_penalty_summary is True
        assert o.is_enabled_print_tabu_search_parameter is True

    def test_neighborhood_option(self):
        opt = printemps.Option()
        n = opt.neighborhood
        assert isinstance(n, printemps.NeighborhoodOption)
        bool_fields = [
            "is_enabled_binary_move",
            "is_enabled_integer_move",
            "is_enabled_exclusive_or_move",
            "is_enabled_exclusive_nor_move",
            "is_enabled_inverted_integers_move",
            "is_enabled_balanced_integers_move",
            "is_enabled_constant_sum_integers_move",
            "is_enabled_constant_difference_integers_move",
            "is_enabled_constant_ratio_integers_move",
            "is_enabled_aggregation_move",
            "is_enabled_precedence_move",
            "is_enabled_variable_bound_move",
            "is_enabled_trinomial_exclusive_nor_move",
            "is_enabled_soft_selection_move",
            "is_enabled_chain_move",
            "is_enabled_two_flip_move",
            "is_enabled_partial_feasible_enumeration_move",
            "is_enabled_integer_step_size_adjuster",
        ]
        for field in bool_fields:
            orig = getattr(n, field)
            assert isinstance(orig, bool)
            setattr(n, field, not orig)
            assert getattr(n, field) is (not orig)

        n.chain_move_capacity = 64
        n.chain_move_reduce_mode = printemps.ChainMoveReduceMode.Shuffle
        n.chain_move_overlap_rate_threshold = 0.25
        n.selection_mode = printemps.SelectionMode.Defined
        n.improvability_screening_mode = (
            printemps.ImprovabilityScreeningMode.Automatic
        )
        assert n.chain_move_capacity == 64
        assert n.chain_move_reduce_mode == printemps.ChainMoveReduceMode.Shuffle
        assert n.chain_move_overlap_rate_threshold == pytest.approx(0.25)
        assert n.selection_mode == printemps.SelectionMode.Defined
        assert (
            n.improvability_screening_mode
            == printemps.ImprovabilityScreeningMode.Automatic
        )

    def test_tabu_search_option(self):
        opt = printemps.Option()
        t = opt.tabu_search
        assert isinstance(t, printemps.TabuSearchOption)
        t.is_enabled = False
        t.outer_iteration_max = 100
        t.inner_iteration_max = 200
        t.outer_time_max = 5.0
        t.inner_time_max = 2.0
        t.log_interval = 10
        t.initial_tabu_tenure = 7
        t.tabu_tenure_randomize_rate = 0.2
        t.initial_modification_fixed_rate = 0.3
        t.initial_modification_randomize_rate = 0.4
        t.tabu_mode = printemps.TabuMode.Any
        t.restart_mode = printemps.TabuSearchRestartMode.Smart
        t.move_preserve_rate = 0.5
        t.frequency_penalty_coefficient = 0.1
        t.lagrangian_penalty_coefficient = 0.2
        t.pruning_rate_threshold = 0.8
        t.is_enabled_shuffle = False
        t.is_enabled_move_curtail = False
        t.is_enabled_automatic_tabu_tenure_adjustment = False
        t.is_enabled_automatic_iteration_adjustment = False
        t.is_enabled_initial_modification = False
        t.intensity_increase_count_threshold = 3
        t.intensity_decrease_count_threshold = 4
        t.iteration_increase_rate = 1.5
        t.is_enabled_ignore_tabu_if_global_incumbent = False
        t.number_of_initial_modification = 8

        assert t.is_enabled is False
        assert t.outer_iteration_max == 100
        assert t.inner_iteration_max == 200
        assert t.outer_time_max == pytest.approx(5.0)
        assert t.inner_time_max == pytest.approx(2.0)
        assert t.log_interval == 10
        assert t.initial_tabu_tenure == 7
        assert t.tabu_tenure_randomize_rate == pytest.approx(0.2)
        assert t.initial_modification_fixed_rate == pytest.approx(0.3)
        assert t.initial_modification_randomize_rate == pytest.approx(0.4)
        assert t.tabu_mode == printemps.TabuMode.Any
        assert t.restart_mode == printemps.TabuSearchRestartMode.Smart
        assert t.move_preserve_rate == pytest.approx(0.5)
        assert t.frequency_penalty_coefficient == pytest.approx(0.1)
        assert t.lagrangian_penalty_coefficient == pytest.approx(0.2)
        assert t.pruning_rate_threshold == pytest.approx(0.8)
        assert t.is_enabled_shuffle is False
        assert t.is_enabled_move_curtail is False
        assert t.is_enabled_automatic_tabu_tenure_adjustment is False
        assert t.is_enabled_automatic_iteration_adjustment is False
        assert t.is_enabled_initial_modification is False
        assert t.intensity_increase_count_threshold == 3
        assert t.intensity_decrease_count_threshold == 4
        assert t.iteration_increase_rate == pytest.approx(1.5)
        assert t.is_enabled_ignore_tabu_if_global_incumbent is False
        assert t.number_of_initial_modification == 8

    def test_parallel_option(self):
        opt = printemps.Option()
        p = opt.parallel
        assert isinstance(p, printemps.ParallelOption)
        p.is_enabled_move_evaluation_parallelization = False
        p.is_enabled_cdcl_parallelization = False
        p.is_enabled_preprocess_parallelization = False
        p.number_of_threads_move_evaluation = 2
        p.number_of_threads_cdcl = 3
        p.number_of_threads_preprocess = 4
        p.is_enabled_thread_count_optimization = False
        p.thread_count_optimization_decay_factor = 0.75

        assert p.is_enabled_move_evaluation_parallelization is False
        assert p.is_enabled_cdcl_parallelization is False
        assert p.is_enabled_preprocess_parallelization is False
        assert p.number_of_threads_move_evaluation == 2
        assert p.number_of_threads_cdcl == 3
        assert p.number_of_threads_preprocess == 4
        assert p.is_enabled_thread_count_optimization is False
        assert p.thread_count_optimization_decay_factor == pytest.approx(0.75)

    def test_penalty_option(self):
        opt = printemps.Option()
        p = opt.penalty
        assert isinstance(p, printemps.PenaltyOption)
        p.penalty_coefficient_relaxing_rate = 0.9
        p.penalty_coefficient_tightening_rate = 1.2
        p.penalty_coefficient_pullback_rate = 0.8
        p.penalty_coefficient_updating_balance = 0.5
        p.initial_penalty_coefficient = 10.0
        p.penalty_coefficient_relaxing_rate_min = 0.5
        p.penalty_coefficient_relaxing_rate_max = 0.99
        p.penalty_coefficient_relaxing_rate_increase_rate = 0.25
        p.penalty_coefficient_relaxing_rate_decrease_rate = 0.95
        p.inner_stagnation_threshold = 5
        p.outer_stagnation_threshold = 10
        p.is_enabled_inner_stagnation_breaker = False
        p.is_enabled_group_penalty_coefficient = False
        p.is_enabled_shrink_penalty_coefficient = False

        assert p.penalty_coefficient_relaxing_rate == pytest.approx(0.9)
        assert p.penalty_coefficient_tightening_rate == pytest.approx(1.2)
        assert p.penalty_coefficient_pullback_rate == pytest.approx(0.8)
        assert p.penalty_coefficient_updating_balance == pytest.approx(0.5)
        assert p.initial_penalty_coefficient == pytest.approx(10.0)
        assert p.penalty_coefficient_relaxing_rate_min == pytest.approx(0.5)
        assert p.penalty_coefficient_relaxing_rate_max == pytest.approx(0.99)
        assert p.penalty_coefficient_relaxing_rate_increase_rate == pytest.approx(0.25)
        assert p.penalty_coefficient_relaxing_rate_decrease_rate == pytest.approx(0.95)
        assert p.inner_stagnation_threshold == 5
        assert p.outer_stagnation_threshold == 10
        assert p.is_enabled_inner_stagnation_breaker is False
        assert p.is_enabled_group_penalty_coefficient is False
        assert p.is_enabled_shrink_penalty_coefficient is False

    def test_preprocess_option(self):
        opt = printemps.Option()
        p = opt.preprocess
        assert isinstance(p, printemps.PreprocessOption)
        fields = [
            "is_enabled_presolve",
            "is_enabled_remove_duplicated_constraints",
            "is_enabled_remove_implicit_fixed_variables",
            "is_enabled_remove_redundant_set_variables",
            "is_enabled_remove_redundant_set_constraints",
            "is_enabled_extract_implicit_equality_constraints",
            "is_enabled_online_bounding",
            "is_enabled_initial_value_correction",
            "is_enabled_partial_feasible_enumeration",
            "is_enabled_extract_dependent_exclusive_or",
            "is_enabled_extract_dependent_exclusive_nor",
            "is_enabled_extract_dependent_inverted_integers",
            "is_enabled_extract_dependent_balanced_integers",
            "is_enabled_extract_dependent_constant_sum_integers",
            "is_enabled_extract_dependent_constant_difference_integers",
            "is_enabled_extract_dependent_constant_ratio_integers",
            "is_enabled_extract_dependent_trinomial_exclusive_nor",
            "is_enabled_extract_dependent_all_or_nothing",
            "is_enabled_extract_dependent_intermediate",
            "is_enabled_extract_dependent_using_partial_feasible_enumeration",
        ]
        for field in fields:
            orig = getattr(p, field)
            assert isinstance(orig, bool)
            setattr(p, field, not orig)
            assert getattr(p, field) is (not orig)

    def test_cdcl_option(self):
        opt = printemps.Option()
        c = opt.cdcl
        assert isinstance(c, printemps.CDCLOption)
        c.is_enabled = True
        c.iteration_max = 500
        c.time_max = 3.0
        c.log_interval = 50
        c.conflict_max = 1000
        c.is_enabled_restart = False
        c.restart_mode = printemps.CDCLRestartMode.Luby
        c.initial_conflict_limit = 64
        c.restart_exponential_increase_rate = 1.5
        c.restart_adaptive_window = 32
        c.restart_adaptive_literal_block_distance_ratio_threshold = 1.25
        c.is_enabled_learned_constraint_reduction = False
        c.learned_constraint_capacity = 2000
        c.learned_constraint_reduction_rate = 0.4
        c.literal_block_distance_protection_threshold = 4
        c.variable_activity_decay_rate = 0.9
        c.variable_activity_feedback_rate = 0.2
        c.is_enabled_phase_saving = False
        c.is_enabled_clause_minimization = False
        c.random_variable_selection_rate = 0.05
        c.initial_activity_noise_ratio = 0.1
        c.initial_phase_perturbation_rate = 0.15
        c.is_enabled_evaluate_full_solutions = False
        c.is_enabled_pure_slack_variable_relaxation = False
        c.is_enabled_dual_bound_constraint = True

        assert c.is_enabled is True
        assert c.iteration_max == 500
        assert c.time_max == pytest.approx(3.0)
        assert c.log_interval == 50
        assert c.conflict_max == 1000
        assert c.is_enabled_restart is False
        assert c.restart_mode == printemps.CDCLRestartMode.Luby
        assert c.initial_conflict_limit == 64
        assert c.restart_exponential_increase_rate == pytest.approx(1.5)
        assert c.restart_adaptive_window == 32
        assert (
            c.restart_adaptive_literal_block_distance_ratio_threshold
            == pytest.approx(1.25)
        )
        assert c.is_enabled_learned_constraint_reduction is False
        assert c.learned_constraint_capacity == 2000
        assert c.learned_constraint_reduction_rate == pytest.approx(0.4)
        assert c.literal_block_distance_protection_threshold == 4
        assert c.variable_activity_decay_rate == pytest.approx(0.9)
        assert c.variable_activity_feedback_rate == pytest.approx(0.2)
        assert c.is_enabled_phase_saving is False
        assert c.is_enabled_clause_minimization is False
        assert c.random_variable_selection_rate == pytest.approx(0.05)
        assert c.initial_activity_noise_ratio == pytest.approx(0.1)
        assert c.initial_phase_perturbation_rate == pytest.approx(0.15)
        assert c.is_enabled_evaluate_full_solutions is False
        assert c.is_enabled_pure_slack_variable_relaxation is False
        assert c.is_enabled_dual_bound_constraint is True

    def test_pdlp_option(self):
        opt = printemps.Option()
        p = opt.pdlp
        assert isinstance(p, printemps.PDLPOption)
        assert p.is_enabled is False
        assert p.target == printemps.PDLPTarget.Binary
        p.is_enabled = True
        p.target = printemps.PDLPTarget.All
        p.iteration_max = 1000
        p.time_max = 4.0
        p.tolerance = 1e-4
        p.step_size_extend_exponent = -0.5
        p.step_size_reduce_exponent = -0.2
        p.restart_threshold_sufficient = 0.2
        p.restart_threshold_necessary = 0.8
        p.restart_threshold_artificial = 0.36
        p.restart_check_interval = 20
        p.convergence_check_interval = 40
        p.number_of_ruiz_scaling = 5
        p.is_enabled_pock_chambolle_scaling = False
        p.log_interval = 100

        assert p.is_enabled is True
        assert p.target == printemps.PDLPTarget.All
        assert p.iteration_max == 1000
        assert p.time_max == pytest.approx(4.0)
        assert p.tolerance == pytest.approx(1e-4)
        assert p.step_size_extend_exponent == pytest.approx(-0.5)
        assert p.step_size_reduce_exponent == pytest.approx(-0.2)
        assert p.restart_threshold_sufficient == pytest.approx(0.2)
        assert p.restart_threshold_necessary == pytest.approx(0.8)
        assert p.restart_threshold_artificial == pytest.approx(0.36)
        assert p.restart_check_interval == 20
        assert p.convergence_check_interval == 40
        assert p.number_of_ruiz_scaling == 5
        assert p.is_enabled_pock_chambolle_scaling is False
        assert p.log_interval == 100

    def test_lagrange_dual_option(self):
        opt = printemps.Option()
        ld = opt.lagrange_dual
        assert isinstance(ld, printemps.LagrangeDualOption)
        assert ld.is_enabled is False
        ld.is_enabled = True
        ld.iteration_max = 200
        ld.time_max = 2.5
        ld.step_size_extend_rate = 1.2
        ld.step_size_reduce_rate = 0.5
        ld.tolerance = 1e-3
        ld.queue_size = 16
        ld.log_interval = 25

        assert ld.is_enabled is True
        assert ld.iteration_max == 200
        assert ld.time_max == pytest.approx(2.5)
        assert ld.step_size_extend_rate == pytest.approx(1.2)
        assert ld.step_size_reduce_rate == pytest.approx(0.5)
        assert ld.tolerance == pytest.approx(1e-3)
        assert ld.queue_size == 16
        assert ld.log_interval == 25

    def test_local_search_option(self):
        opt = printemps.Option()
        ls = opt.local_search
        assert isinstance(ls, printemps.LocalSearchOption)
        ls.is_enabled = False
        ls.iteration_max = 150
        ls.time_max = 1.5
        ls.log_interval = 15

        assert ls.is_enabled is False
        assert ls.iteration_max == 150
        assert ls.time_max == pytest.approx(1.5)
        assert ls.log_interval == 15

    def test_evaluation_cache_option(self):
        opt = printemps.Option()
        ec = opt.evaluation_cache
        assert isinstance(ec, printemps.EvaluationCacheOption)
        ec.is_enabled = False
        ec.max_edge_count = 50000
        ec.survival_rate_threshold = 0.6
        ec.screening_rate_threshold = 0.4
        ec.dense_variable_rate_threshold = 0.3

        assert ec.is_enabled is False
        assert ec.max_edge_count == 50000
        assert ec.survival_rate_threshold == pytest.approx(0.6)
        assert ec.screening_rate_threshold == pytest.approx(0.4)
        assert ec.dense_variable_rate_threshold == pytest.approx(0.3)

    def test_constrained_value_validation(self):
        opt = printemps.Option()
        with pytest.raises(RuntimeError):
            opt.parallel.number_of_threads_cdcl = 0
        with pytest.raises(RuntimeError):
            opt.parallel.number_of_threads_cdcl = -2
        with pytest.raises(RuntimeError):
            opt.pdlp.log_interval = 0
        with pytest.raises(RuntimeError):
            opt.cdcl.variable_activity_decay_rate = 1.0
        with pytest.raises(RuntimeError):
            opt.general.time_max = float("inf")
        with pytest.raises(RuntimeError):
            opt.general.time_max = float("nan")

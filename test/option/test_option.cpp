/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;

/*****************************************************************************/
TEST(TestOption, setup) {
    using namespace printemps::option;

    {
        Option option;
        option.setup("./dat/option/option_00.json");

        /// general
        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.general.time_max);

        EXPECT_DOUBLE_EQ(  //
            1E100,         //
            option.general.target_objective_value);

        EXPECT_EQ(  //
            2,      //
            option.general.seed);

        ASSERT_EQ(3u, option.general.algorithm_sequence.size());
        EXPECT_EQ(algorithm_type::AlgorithmType::CDCL,
                  option.general.algorithm_sequence[0]);
        EXPECT_EQ(algorithm_type::AlgorithmType::LocalSearch,
                  option.general.algorithm_sequence[1]);
        EXPECT_EQ(algorithm_type::AlgorithmType::TabuSearch,
                  option.general.algorithm_sequence[2]);

        /// penalty
        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.penalty.penalty_coefficient_relaxing_rate);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.penalty.penalty_coefficient_tightening_rate);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.penalty.penalty_coefficient_pullback_rate);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.penalty.penalty_coefficient_updating_balance);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.penalty.initial_penalty_coefficient);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.penalty.penalty_coefficient_relaxing_rate_min);

        EXPECT_DOUBLE_EQ(  //
            0.9,           //
            option.penalty.penalty_coefficient_relaxing_rate_max);

        EXPECT_DOUBLE_EQ(  //
            1.0,           //
            option.penalty.penalty_coefficient_relaxing_rate_increase_rate);

        EXPECT_DOUBLE_EQ(  //
            0.5,           //
            option.penalty.penalty_coefficient_relaxing_rate_decrease_rate);

        EXPECT_EQ(  //
            50,     //
            option.penalty.inner_stagnation_threshold);

        EXPECT_EQ(  //
            50,     //
            option.penalty.outer_stagnation_threshold);

        EXPECT_FALSE(option.penalty.is_enabled_inner_stagnation_breaker);

        EXPECT_EQ(  //
            true,   //
            option.penalty.is_enabled_group_penalty_coefficient);

        EXPECT_FALSE(option.penalty.is_enabled_shrink_penalty_coefficient);

        /// parallel
        EXPECT_FALSE(
            option.parallel.is_enabled_move_evaluation_parallelization);

        EXPECT_FALSE(option.parallel.is_enabled_cdcl_parallelization);

        EXPECT_EQ(  //
            2,      //
            option.parallel.number_of_threads_move_evaluation);

        EXPECT_EQ(  //
            2,      //
            option.parallel.number_of_threads_cdcl);

        EXPECT_FALSE(option.parallel.is_enabled_thread_count_optimization);

        EXPECT_DOUBLE_EQ(  //
            0.6,           //
            option.parallel.thread_count_optimization_decay_factor);

        /// preprocess
        EXPECT_FALSE(option.preprocess.is_enabled_presolve);

        EXPECT_FALSE(
            option.preprocess.is_enabled_remove_duplicated_constraints);

        EXPECT_FALSE(
            option.preprocess.is_enabled_remove_implicit_fixed_variables);

        EXPECT_FALSE(
            option.preprocess.is_enabled_remove_redundant_set_variables);

        EXPECT_FALSE(
            option.preprocess.is_enabled_remove_redundant_set_constraints);

        EXPECT_FALSE(
            option.preprocess.is_enabled_extract_implicit_equality_constraints);

        EXPECT_FALSE(option.preprocess.is_enabled_online_bounding);

        EXPECT_FALSE(option.preprocess.is_enabled_initial_value_correction);

        EXPECT_EQ(  //
            false, option.preprocess.is_enabled_partial_feasible_enumeration);

        EXPECT_FALSE(
            option.preprocess.is_enabled_extract_dependent_exclusive_or);

        EXPECT_EQ(  //
            true,   //
            option.preprocess.is_enabled_extract_dependent_exclusive_nor);

        EXPECT_FALSE(
            option.preprocess.is_enabled_extract_dependent_inverted_integers);

        EXPECT_EQ(  //
            true,   //
            option.preprocess.is_enabled_extract_dependent_balanced_integers);

        EXPECT_FALSE(option.preprocess
                         .is_enabled_extract_dependent_constant_sum_integers);

        EXPECT_FALSE(
            option.preprocess
                .is_enabled_extract_dependent_constant_difference_integers);

        EXPECT_FALSE(option.preprocess
                         .is_enabled_extract_dependent_constant_ratio_integers);

        EXPECT_EQ(  //
            false, option.preprocess
                       .is_enabled_extract_dependent_trinomial_exclusive_nor);

        EXPECT_EQ(  //
            false,
            option.preprocess.is_enabled_extract_dependent_all_or_nothing);

        EXPECT_EQ(  //
            false, option.preprocess.is_enabled_extract_dependent_intermediate);

        EXPECT_EQ(  //
            false,
            option.preprocess
                .is_enabled_extract_dependent_using_partial_feasible_enumeration);

        /// neighborhood
        EXPECT_FALSE(option.neighborhood.is_enabled_binary_move);

        EXPECT_FALSE(option.neighborhood.is_enabled_integer_move);

        EXPECT_FALSE(option.neighborhood.is_enabled_exclusive_or_move);

        EXPECT_FALSE(option.neighborhood.is_enabled_exclusive_nor_move);

        EXPECT_FALSE(option.neighborhood.is_enabled_inverted_integers_move);

        EXPECT_FALSE(option.neighborhood.is_enabled_balanced_integers_move);

        EXPECT_FALSE(option.neighborhood.is_enabled_constant_sum_integers_move);

        EXPECT_FALSE(
            option.neighborhood.is_enabled_constant_difference_integers_move);

        EXPECT_FALSE(
            option.neighborhood.is_enabled_constant_ratio_integers_move);

        EXPECT_FALSE(option.neighborhood.is_enabled_aggregation_move);

        EXPECT_FALSE(option.neighborhood.is_enabled_precedence_move);

        EXPECT_FALSE(option.neighborhood.is_enabled_variable_bound_move);

        EXPECT_FALSE(
            option.neighborhood.is_enabled_trinomial_exclusive_nor_move);

        EXPECT_FALSE(option.neighborhood.is_enabled_soft_selection_move);

        EXPECT_FALSE(option.neighborhood.is_enabled_chain_move);

        EXPECT_EQ(  //
            true,   //
            option.neighborhood.is_enabled_two_flip_move);

        EXPECT_FALSE(
            option.neighborhood.is_enabled_partial_feasible_enumeration_move);

        EXPECT_EQ(  //
            1,      //
            option.neighborhood.chain_move_capacity);

        EXPECT_EQ(  //
            1,      //
            option.neighborhood.chain_move_reduce_mode);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.neighborhood.chain_move_overlap_rate_threshold);

        EXPECT_EQ(  //
            0,      //
            option.neighborhood.selection_mode);

        EXPECT_EQ(  //
            0,      //
            option.neighborhood.improvability_screening_mode);

        EXPECT_EQ(  //
            true,   //
            option.neighborhood.is_enabled_integer_step_size_adjuster);

        /// output
        EXPECT_EQ(  //
            0,      //
            option.output.verbose);

        EXPECT_EQ(  //
            true,   //
            option.output.is_enabled_write_trend);

        EXPECT_EQ(  //
            true,   //
            option.output.is_enabled_store_feasible_solutions);

        EXPECT_EQ(  //
            1,      //
            option.output.feasible_solutions_capacity);

        EXPECT_FALSE(option.output.is_enabled_print_search_behavior_summary);

        EXPECT_FALSE(option.output.is_enabled_print_tree_summary);

        EXPECT_FALSE(
            option.output.is_enabled_print_thread_count_optimizer_summary);

        EXPECT_FALSE(option.output.is_enabled_print_variable_update_summary);

        EXPECT_FALSE(
            option.output.is_enabled_print_constraint_violation_summary);

        EXPECT_FALSE(
            option.output.is_enabled_print_violation_and_penalty_summary);

        EXPECT_FALSE(option.output.is_enabled_print_tabu_search_parameter);

        /// pdlp
        EXPECT_FALSE(option.pdlp.is_enabled);

        EXPECT_EQ(             //
            pdlp_target::All,  //
            option.pdlp.target);

        EXPECT_EQ(  //
            1,      //
            option.pdlp.iteration_max);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.pdlp.time_max);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.pdlp.tolerance);

        EXPECT_DOUBLE_EQ(  //
            -0.1,          //
            option.pdlp.step_size_extend_exponent);

        EXPECT_DOUBLE_EQ(  //
            -0.1,          //
            option.pdlp.step_size_reduce_exponent);

        EXPECT_DOUBLE_EQ(  //
            0.2,           //
            option.pdlp.restart_threshold_sufficient);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.pdlp.restart_threshold_necessary);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.pdlp.restart_threshold_artificial);

        EXPECT_EQ(  //
            1,      //
            option.pdlp.restart_check_interval);

        EXPECT_EQ(  //
            1,      //
            option.pdlp.convergence_check_interval);

        EXPECT_EQ(  //
            1,      //
            option.pdlp.number_of_ruiz_scaling);

        EXPECT_FALSE(option.pdlp.is_enabled_pock_chambolle_scaling);

        EXPECT_EQ(  //
            1,      //
            option.pdlp.log_interval);

        /// cdcl
        EXPECT_FALSE(option.cdcl.is_enabled);

        EXPECT_EQ(  //
            1,      //
            option.cdcl.iteration_max);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.cdcl.time_max);

        EXPECT_EQ(  //
            1,      //
            option.cdcl.log_interval);

        EXPECT_EQ(  //
            1,      //
            option.cdcl.conflict_max);

        EXPECT_FALSE(option.cdcl.is_enabled_restart);

        EXPECT_EQ(                        //
            cdcl_restart_mode::Adaptive,  //
            option.cdcl.restart_mode);

        EXPECT_EQ(  //
            1,      //
            option.cdcl.initial_conflict_limit);

        EXPECT_DOUBLE_EQ(  //
            1.1,           //
            option.cdcl.restart_exponential_increase_rate);

        EXPECT_EQ(  //
            1,      //
            option.cdcl.restart_adaptive_window);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.cdcl
                .restart_adaptive_literal_block_distance_ratio_threshold);

        EXPECT_FALSE(option.cdcl.is_enabled_learned_constraint_reduction);

        EXPECT_EQ(  //
            1,      //
            option.cdcl.learned_constraint_capacity);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.cdcl.learned_constraint_reduction_rate);

        EXPECT_EQ(  //
            1,      //
            option.cdcl.literal_block_distance_protection_threshold);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.cdcl.variable_activity_decay_rate);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.cdcl.variable_activity_feedback_rate);

        EXPECT_FALSE(option.cdcl.is_enabled_phase_saving);

        EXPECT_FALSE(option.cdcl.is_enabled_clause_minimization);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.cdcl.random_variable_selection_rate);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.cdcl.initial_activity_noise_ratio);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.cdcl.initial_phase_perturbation_rate);

        EXPECT_EQ(  //
            true,   //
            option.cdcl.is_enabled_evaluate_full_solutions);

        /// lagrange_dual
        EXPECT_TRUE(option.lagrange_dual.is_enabled);

        EXPECT_EQ(  //
            1,      //
            option.lagrange_dual.iteration_max);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.lagrange_dual.time_max);

        EXPECT_DOUBLE_EQ(  //
            1.1,           //
            option.lagrange_dual.step_size_extend_rate);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.lagrange_dual.step_size_reduce_rate);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.lagrange_dual.tolerance);

        EXPECT_EQ(  //
            1,      //
            option.lagrange_dual.log_interval);

        /// local_search
        EXPECT_FALSE(option.local_search.is_enabled);

        EXPECT_EQ(  //
            1,      //
            option.local_search.iteration_max);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.local_search.time_max);

        EXPECT_EQ(  //
            1,      //
            option.local_search.log_interval);

        /// tabu_search
        EXPECT_FALSE(option.tabu_search.is_enabled);

        EXPECT_EQ(  //
            1,      //
            option.tabu_search.outer_iteration_max);

        EXPECT_EQ(  //
            2,      //
            option.tabu_search.inner_iteration_max);

        EXPECT_DOUBLE_EQ(  //
            0.2,           //
            option.tabu_search.outer_time_max);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.tabu_search.inner_time_max);

        EXPECT_EQ(  //
            1,      //
            option.tabu_search.log_interval);

        EXPECT_EQ(  //
            1,      //
            option.tabu_search.initial_tabu_tenure);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.tabu_search.tabu_tenure_randomize_rate);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.tabu_search.initial_modification_fixed_rate);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.tabu_search.initial_modification_randomize_rate);

        EXPECT_EQ(  //
            1,      //
            option.tabu_search.tabu_mode);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.tabu_search.move_preserve_rate);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.tabu_search.frequency_penalty_coefficient);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.tabu_search.lagrangian_penalty_coefficient);

        EXPECT_DOUBLE_EQ(  //
            0.1,           //
            option.tabu_search.pruning_rate_threshold);

        EXPECT_FALSE(option.tabu_search.is_enabled_shuffle);

        EXPECT_EQ(  //
            true,   //
            option.tabu_search.is_enabled_move_curtail);

        EXPECT_FALSE(
            option.tabu_search.is_enabled_automatic_tabu_tenure_adjustment);

        EXPECT_FALSE(
            option.tabu_search.is_enabled_automatic_iteration_adjustment);

        EXPECT_FALSE(option.tabu_search.is_enabled_initial_modification);

        EXPECT_EQ(  //
            1,      //
            option.tabu_search.intensity_increase_count_threshold);

        EXPECT_EQ(  //
            1,      //
            option.tabu_search.intensity_decrease_count_threshold);

        EXPECT_DOUBLE_EQ(  //
            1.1,           //
            option.tabu_search.iteration_increase_rate);

        EXPECT_FALSE(
            option.tabu_search.is_enabled_ignore_tabu_if_global_incumbent);

        EXPECT_EQ(  //
            1,      //
            option.tabu_search.number_of_initial_modification);

        /// evaluation_cache
        EXPECT_FALSE(option.evaluation_cache.is_enabled);

        EXPECT_EQ(    //
            1000000,  //
            option.evaluation_cache.max_edge_count);

        EXPECT_DOUBLE_EQ(  //
            0.8,           //
            option.evaluation_cache.survival_rate_threshold);

        EXPECT_DOUBLE_EQ(  //
            0.8,           //
            option.evaluation_cache.screening_rate_threshold);

        EXPECT_DOUBLE_EQ(  //
            0.4,           //
            option.evaluation_cache.dense_variable_rate_threshold);
    }

    {
        Option option;
        option.setup("./dat/option/option_01.json");

        /// restart
        EXPECT_EQ(                             //
            tabu_search_restart_mode::Simple,  //
            option.tabu_search.restart_mode);

        EXPECT_EQ(                                //
            chain_move_reduce_mode::OverlapRate,  //
            option.neighborhood.chain_move_reduce_mode);

        EXPECT_EQ(                //
            selection_mode::Off,  //
            option.neighborhood.selection_mode);

        EXPECT_EQ(                              //
            improvability_screening_mode::Off,  //
            option.neighborhood.improvability_screening_mode);

        EXPECT_EQ(         //
            verbose::Off,  //
            option.output.verbose);

        EXPECT_EQ(           //
            tabu_mode::All,  //
            option.tabu_search.tabu_mode);

        EXPECT_EQ(                    //
            cdcl_restart_mode::Luby,  //
            option.cdcl.restart_mode);
    }

    {
        Option option;
        option.setup("./dat/option/option_02.json");

        /// restart
        EXPECT_EQ(                            //
            tabu_search_restart_mode::Smart,  //
            option.tabu_search.restart_mode);

        EXPECT_EQ(                            //
            chain_move_reduce_mode::Shuffle,  //
            option.neighborhood.chain_move_reduce_mode);

        EXPECT_EQ(                        //
            selection_mode::Independent,  //
            option.neighborhood.selection_mode);

        EXPECT_EQ(                                    //
            improvability_screening_mode::Automatic,  //
            option.neighborhood.improvability_screening_mode);

        EXPECT_EQ(           //
            verbose::Debug,  //
            option.output.verbose);

        EXPECT_EQ(           //
            tabu_mode::Any,  //
            option.tabu_search.tabu_mode);

        EXPECT_EQ(                         //
            cdcl_restart_mode::Geometric,  //
            option.cdcl.restart_mode);
    }

    /**
     * Setup directly from a partial JSONObject: specified fields are applied
     * and omitted sections retain their default values.
     */
    {
        utility::json::JSONObject general_object;
        general_object.emplace_back("seed", 123);
        general_object.emplace_back("time_max", 45.5);

        utility::json::JSONObject output_object;
        output_object.emplace_back("verbose", std::string("Minimal"));

        utility::json::JSONObject evaluation_cache_object;
        evaluation_cache_object.emplace_back("max_edge_count",
                                             static_cast<int64_t>(5000000));

        utility::json::JSONObject option_object;
        option_object.emplace_back("general", general_object);
        option_object.emplace_back("output", output_object);
        option_object.emplace_back("evaluation_cache", evaluation_cache_object);

        Option option;
        option.tabu_search.inner_iteration_max = 9999;
        option.setup(option_object);

        EXPECT_EQ(123, option.general.seed);
        EXPECT_DOUBLE_EQ(45.5, option.general.time_max);
        EXPECT_EQ(verbose::Minimal, option.output.verbose);
        EXPECT_EQ(5000000, option.evaluation_cache.max_edge_count);
        EXPECT_EQ(TabuSearchOption::DEFAULT_INNER_ITERATION_MAX,
                  option.tabu_search.inner_iteration_max);
    }
}

/*****************************************************************************/
TEST(TestOption, to_json) {
    using namespace printemps::option;

    Option option;
    option.setup("./dat/option/option_00.json");
    auto object = option.to_json();

    auto to_int    = [](auto v) { return std::any_cast<int>(v); };
    auto to_int64  = [](auto v) { return std::any_cast<int64_t>(v); };
    auto to_double = [](auto v) { return std::any_cast<double>(v); };
    auto to_bool   = [](auto v) { return std::any_cast<bool>(v); };
    auto to_str    = [](auto v) { return std::any_cast<std::string>(v); };

    /// general
    auto general =
        std::any_cast<utility::json::JSONObject>(object.at("general"));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(general.at("time_max")));

    EXPECT_DOUBLE_EQ(  //
        1E100,         //
        to_double(general.at("target_objective_value")));

    EXPECT_EQ(  //
        2,      //
        to_int(general.at("seed")));

    auto algorithm_sequence = std::any_cast<utility::json::JSONArray>(
        general.at("algorithm_sequence"));
    ASSERT_EQ(3u, algorithm_sequence.body.size());
    EXPECT_EQ("CDCL", algorithm_sequence.get<std::string>(0));
    EXPECT_EQ("LocalSearch", algorithm_sequence.get<std::string>(1));
    EXPECT_EQ("TabuSearch", algorithm_sequence.get<std::string>(2));

    /// penalty
    auto penalty =
        std::any_cast<utility::json::JSONObject>(object.at("penalty"));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(penalty.at("penalty_coefficient_relaxing_rate")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(penalty.at("penalty_coefficient_tightening_rate")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(penalty.at("penalty_coefficient_updating_balance")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(penalty.at("initial_penalty_coefficient")));

    EXPECT_EQ(  //
        true,   //
        to_bool(penalty.at("is_enabled_group_penalty_coefficient")));

    /// parallel
    auto parallel =
        std::any_cast<utility::json::JSONObject>(object.at("parallel"));

    EXPECT_FALSE(
        to_bool(parallel.at("is_enabled_move_evaluation_parallelization")));

    EXPECT_FALSE(to_bool(parallel.at("is_enabled_cdcl_parallelization")));

    EXPECT_EQ(  //
        2,      //
        to_int(parallel.at("number_of_threads_move_evaluation")));

    EXPECT_EQ(  //
        2,      //
        to_int(parallel.at("number_of_threads_cdcl")));

    EXPECT_FALSE(to_bool(parallel.at("is_enabled_thread_count_optimization")));

    EXPECT_EQ(  //
        0.6,    //
        to_double(parallel.at("thread_count_optimization_decay_factor")));

    /// preprocess
    auto preprocess =
        std::any_cast<utility::json::JSONObject>(object.at("preprocess"));

    EXPECT_FALSE(to_bool(preprocess.at("is_enabled_presolve")));

    EXPECT_FALSE(
        to_bool(preprocess.at("is_enabled_remove_duplicated_constraints")));

    EXPECT_FALSE(
        to_bool(preprocess.at("is_enabled_remove_implicit_fixed_variables")));

    EXPECT_FALSE(
        to_bool(preprocess.at("is_enabled_remove_redundant_set_variables")));

    EXPECT_FALSE(
        to_bool(preprocess.at("is_enabled_remove_redundant_set_constraints")));

    EXPECT_FALSE(to_bool(
        preprocess.at("is_enabled_extract_implicit_equality_constraints")));

    EXPECT_FALSE(to_bool(preprocess.at("is_enabled_online_bounding")));

    EXPECT_FALSE(to_bool(preprocess.at("is_enabled_initial_value_correction")));

    EXPECT_FALSE(
        to_bool(preprocess.at("is_enabled_extract_dependent_exclusive_or")));

    EXPECT_EQ(  //
        true,   //
        to_bool(preprocess.at("is_enabled_extract_dependent_exclusive_nor")));

    EXPECT_FALSE(to_bool(
        preprocess.at("is_enabled_extract_dependent_inverted_integers")));

    EXPECT_EQ(  //
        true,   //
        to_bool(
            preprocess.at("is_enabled_extract_dependent_balanced_integers")));

    EXPECT_FALSE(to_bool(
        preprocess.at("is_enabled_extract_dependent_constant_sum_integers")));

    EXPECT_FALSE(to_bool(preprocess.at(
        "is_enabled_extract_dependent_constant_difference_integers")));

    EXPECT_FALSE(to_bool(
        preprocess.at("is_enabled_extract_dependent_constant_ratio_integers")));

    EXPECT_FALSE(to_bool(
        preprocess.at("is_enabled_extract_dependent_trinomial_exclusive_nor")));

    EXPECT_FALSE(
        to_bool(preprocess.at("is_enabled_extract_dependent_all_or_nothing")));

    EXPECT_FALSE(
        to_bool(preprocess.at("is_enabled_extract_dependent_intermediate")));

    EXPECT_FALSE(
        to_bool(preprocess.at("is_enabled_partial_feasible_enumeration")));

    /// neighborhood
    auto neighborhood =
        std::any_cast<utility::json::JSONObject>(object.at("neighborhood"));

    EXPECT_FALSE(to_bool(neighborhood.at("is_enabled_binary_move")));

    EXPECT_FALSE(to_bool(neighborhood.at("is_enabled_integer_move")));

    EXPECT_FALSE(to_bool(neighborhood.at("is_enabled_exclusive_or_move")));

    EXPECT_FALSE(to_bool(neighborhood.at("is_enabled_exclusive_or_move")));

    EXPECT_FALSE(to_bool(neighborhood.at("is_enabled_inverted_integers_move")));

    EXPECT_FALSE(to_bool(neighborhood.at("is_enabled_balanced_integers_move")));

    EXPECT_FALSE(
        to_bool(neighborhood.at("is_enabled_constant_sum_integers_move")));

    EXPECT_FALSE(to_bool(
        neighborhood.at("is_enabled_constant_difference_integers_move")));

    EXPECT_FALSE(
        to_bool(neighborhood.at("is_enabled_constant_ratio_integers_move")));

    EXPECT_FALSE(to_bool(neighborhood.at("is_enabled_aggregation_move")));

    EXPECT_FALSE(to_bool(neighborhood.at("is_enabled_precedence_move")));

    EXPECT_FALSE(to_bool(neighborhood.at("is_enabled_variable_bound_move")));

    EXPECT_FALSE(
        to_bool(neighborhood.at("is_enabled_trinomial_exclusive_nor_move")));

    EXPECT_FALSE(to_bool(neighborhood.at("is_enabled_soft_selection_move")));

    EXPECT_FALSE(to_bool(neighborhood.at("is_enabled_chain_move")));

    EXPECT_EQ(  //
        true,   //
        to_bool(neighborhood.at("is_enabled_two_flip_move")));

    EXPECT_FALSE(to_bool(
        neighborhood.at("is_enabled_partial_feasible_enumeration_move")));

    EXPECT_EQ(  //
        1,      //
        to_int(neighborhood.at("chain_move_capacity")));

    EXPECT_EQ(      //
        "Shuffle",  //
        to_str(neighborhood.at("chain_move_reduce_mode")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(neighborhood.at("chain_move_overlap_rate_threshold")));

    EXPECT_EQ(  //
        "Off",  //
        to_str(neighborhood.at("selection_mode")));

    EXPECT_EQ(  //
        "Off",  //
        to_str(neighborhood.at("improvability_screening_mode")));

    /// output
    auto output = std::any_cast<utility::json::JSONObject>(object.at("output"));

    EXPECT_EQ(  //
        "Off",  //
        to_str(output.at("verbose")));

    EXPECT_EQ(  //
        true,   //
        to_bool(output.at("is_enabled_write_trend")));

    EXPECT_EQ(  //
        true,   //
        to_bool(output.at("is_enabled_store_feasible_solutions")));

    EXPECT_EQ(  //
        1,      //
        to_int(output.at("feasible_solutions_capacity")));

    /// pdlp
    auto pdlp = std::any_cast<utility::json::JSONObject>(object.at("pdlp"));

    EXPECT_FALSE(to_bool(pdlp.at("is_enabled")));

    EXPECT_EQ(  //
        "All",  //
        to_str(pdlp.at("target")));

    /// cdcl
    auto cdcl = std::any_cast<utility::json::JSONObject>(object.at("cdcl"));

    EXPECT_FALSE(to_bool(cdcl.at("is_enabled")));

    EXPECT_EQ(  //
        1,      //
        to_int(cdcl.at("iteration_max")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(cdcl.at("time_max")));

    EXPECT_EQ(  //
        1,      //
        to_int(cdcl.at("log_interval")));

    EXPECT_EQ(  //
        1,      //
        to_int(cdcl.at("conflict_max")));

    EXPECT_FALSE(to_bool(cdcl.at("is_enabled_restart")));

    EXPECT_EQ(       //
        "Adaptive",  //
        to_str(cdcl.at("restart_mode")));

    EXPECT_EQ(  //
        1,      //
        to_int(cdcl.at("initial_conflict_limit")));

    EXPECT_DOUBLE_EQ(  //
        1.1,           //
        to_double(cdcl.at("restart_exponential_increase_rate")));

    EXPECT_EQ(  //
        1,      //
        to_int(cdcl.at("restart_adaptive_window")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(cdcl.at(
            "restart_adaptive_literal_block_distance_ratio_threshold")));

    EXPECT_FALSE(to_bool(cdcl.at("is_enabled_learned_constraint_reduction")));

    EXPECT_EQ(  //
        1,      //
        to_int(cdcl.at("learned_constraint_capacity")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(cdcl.at("learned_constraint_reduction_rate")));

    EXPECT_EQ(  //
        1,      //
        to_int(cdcl.at("literal_block_distance_protection_threshold")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(cdcl.at("variable_activity_decay_rate")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(cdcl.at("variable_activity_feedback_rate")));

    EXPECT_FALSE(to_bool(cdcl.at("is_enabled_phase_saving")));

    EXPECT_FALSE(to_bool(cdcl.at("is_enabled_clause_minimization")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(cdcl.at("random_variable_selection_rate")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(cdcl.at("initial_activity_noise_ratio")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(cdcl.at("initial_phase_perturbation_rate")));

    EXPECT_EQ(  //
        true,   //
        to_bool(cdcl.at("is_enabled_evaluate_full_solutions")));

    /// lagrange_dual
    auto lagrange_dual =
        std::any_cast<utility::json::JSONObject>(object.at("lagrange_dual"));

    EXPECT_TRUE(to_bool(lagrange_dual.at("is_enabled")));

    EXPECT_EQ(  //
        1,      //
        to_int(lagrange_dual.at("iteration_max")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(lagrange_dual.at("time_max")));

    EXPECT_DOUBLE_EQ(  //
        1.1,           //
        to_double(lagrange_dual.at("step_size_extend_rate")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(lagrange_dual.at("step_size_reduce_rate")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(lagrange_dual.at("tolerance")));

    EXPECT_EQ(  //
        1,      //
        to_int(lagrange_dual.at("log_interval")));

    /// local_search
    auto local_search =
        std::any_cast<utility::json::JSONObject>(object.at("local_search"));

    EXPECT_FALSE(to_bool(local_search.at("is_enabled")));

    EXPECT_EQ(  //
        1,      //
        to_int(local_search.at("iteration_max")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(local_search.at("time_max")));

    EXPECT_EQ(  //
        1,      //
        to_int(local_search.at("log_interval")));

    /// tabu_search
    auto tabu_search =
        std::any_cast<utility::json::JSONObject>(object.at("tabu_search"));

    EXPECT_FALSE(to_bool(tabu_search.at("is_enabled")));

    EXPECT_EQ(  //
        1,      //
        to_int(tabu_search.at("outer_iteration_max")));

    EXPECT_EQ(  //
        2,      //
        to_int(tabu_search.at("inner_iteration_max")));

    EXPECT_DOUBLE_EQ(  //
        0.2,           //
        to_double(tabu_search.at("outer_time_max")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(tabu_search.at("inner_time_max")));

    EXPECT_EQ(  //
        1,      //
        to_int(tabu_search.at("log_interval")));

    EXPECT_EQ(  //
        1,      //
        to_int(tabu_search.at("initial_tabu_tenure")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(tabu_search.at("tabu_tenure_randomize_rate")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(tabu_search.at("initial_modification_fixed_rate")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(tabu_search.at("initial_modification_randomize_rate")));

    EXPECT_EQ(  //
        "Any",  //
        to_str(tabu_search.at("tabu_mode")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(tabu_search.at("move_preserve_rate")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(tabu_search.at("frequency_penalty_coefficient")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(tabu_search.at("lagrangian_penalty_coefficient")));

    EXPECT_DOUBLE_EQ(  //
        0.1,           //
        to_double(tabu_search.at("pruning_rate_threshold")));

    EXPECT_FALSE(to_bool(tabu_search.at("is_enabled_shuffle")));

    EXPECT_EQ(  //
        true,   //
        to_bool(tabu_search.at("is_enabled_move_curtail")));

    EXPECT_FALSE(
        to_bool(tabu_search.at("is_enabled_automatic_tabu_tenure_adjustment")));

    EXPECT_FALSE(
        to_bool(tabu_search.at("is_enabled_automatic_iteration_adjustment")));

    EXPECT_FALSE(to_bool(tabu_search.at("is_enabled_initial_modification")));

    EXPECT_EQ(  //
        1,      //
        to_int(tabu_search.at("intensity_increase_count_threshold")));

    EXPECT_EQ(  //
        1,      //
        to_int(tabu_search.at("intensity_decrease_count_threshold")));

    EXPECT_DOUBLE_EQ(  //
        1.1,           //
        to_double(tabu_search.at("iteration_increase_rate")));

    EXPECT_FALSE(
        to_bool(tabu_search.at("is_enabled_ignore_tabu_if_global_incumbent")));

    EXPECT_EQ(  //
        1,      //
        to_int(tabu_search.at("number_of_initial_modification")));

    /// evaluation_cache
    auto evaluation_cache =
        std::any_cast<utility::json::JSONObject>(object.at("evaluation_cache"));

    EXPECT_FALSE(to_bool(evaluation_cache.at("is_enabled")));

    EXPECT_EQ(    //
        1000000,  //
        to_int64(evaluation_cache.at("max_edge_count")));

    EXPECT_DOUBLE_EQ(  //
        0.8,           //
        to_double(evaluation_cache.at("survival_rate_threshold")));

    EXPECT_DOUBLE_EQ(  //
        0.8,           //
        to_double(evaluation_cache.at("screening_rate_threshold")));

    EXPECT_DOUBLE_EQ(  //
        0.4,           //
        to_double(evaluation_cache.at("dense_variable_rate_threshold")));
}

/*****************************************************************************/
TEST(TestOption, setup_throws) {
    // Forbidden thread count 0 and out-of-range -2 via JSON
    {
        utility::json::JSONObject parallel_object;
        parallel_object.emplace_back("number_of_threads_cdcl", 0);
        utility::json::JSONObject root_object;
        root_object.emplace_back("parallel", parallel_object);

        option::Option option;
        EXPECT_THROW(option.setup(root_object), std::runtime_error);
    }

    {
        utility::json::JSONObject parallel_object;
        parallel_object.emplace_back("number_of_threads_move_evaluation", -2);
        utility::json::JSONObject root_object;
        root_object.emplace_back("parallel", parallel_object);

        option::Option option;
        EXPECT_THROW(option.setup(root_object), std::runtime_error);
    }

    // Zero log_interval rejected across solvers
    {
        option::Option option;
        EXPECT_THROW(option.pdlp.log_interval = 0, std::runtime_error);
        EXPECT_THROW(option.cdcl.log_interval = 0, std::runtime_error);
        EXPECT_THROW(option.lagrange_dual.log_interval = 0, std::runtime_error);
        EXPECT_THROW(option.local_search.log_interval = 0, std::runtime_error);
        EXPECT_THROW(option.tabu_search.log_interval = 0, std::runtime_error);
    }

    // High-risk crash / UB / NaN inputs rejected on direct assignment
    {
        option::Option option;
        EXPECT_THROW(option.pdlp.restart_check_interval = 0,
                     std::runtime_error);
        EXPECT_THROW(option.pdlp.convergence_check_interval = 0,
                     std::runtime_error);
        EXPECT_THROW(option.neighborhood.chain_move_capacity = -1,
                     std::runtime_error);
        EXPECT_THROW(option.cdcl.learned_constraint_reduction_rate = 1.1,
                     std::runtime_error);
        EXPECT_THROW(option.tabu_search.move_preserve_rate = 1.1,
                     std::runtime_error);
        EXPECT_THROW(option.cdcl.variable_activity_decay_rate = 1.0,
                     std::runtime_error);
        EXPECT_THROW(option.penalty.penalty_coefficient_relaxing_rate = -0.1,
                     std::runtime_error);
        EXPECT_THROW(option.pdlp.step_size_reduce_exponent = 0.0,
                     std::runtime_error);
        EXPECT_THROW(
            option.general.time_max = std::numeric_limits<double>::infinity(),
            std::runtime_error);
        EXPECT_THROW(
            option.general.time_max = std::numeric_limits<double>::quiet_NaN(),
            std::runtime_error);
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

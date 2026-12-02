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
class TestOption : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestOption, setup) {
    using namespace printemps::option;

    {
        Option option;
        option.setup("./dat/option/option_00.json");

        /// general
        EXPECT_EQ(  //
            1,      //
            option.general.iteration_max);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.general.time_max);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.general.time_offset);

        EXPECT_FLOAT_EQ(  //
            1E100,        //
            option.general.target_objective_value);

        EXPECT_EQ(  //
            2,      //
            option.general.seed);

        /// penalty
        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.penalty.penalty_coefficient_relaxing_rate);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.penalty.penalty_coefficient_tightening_rate);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.penalty.penalty_coefficient_pullback_rate);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.penalty.penalty_coefficient_updating_balance);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.penalty.initial_penalty_coefficient);

        EXPECT_FLOAT_EQ(  //
            0.0,          //
            option.penalty.penalty_coefficient_relaxing_rate_min);

        EXPECT_FLOAT_EQ(  //
            2.0,          //
            option.penalty.penalty_coefficient_relaxing_rate_max);

        EXPECT_FLOAT_EQ(  //
            1.0,          //
            option.penalty.penalty_coefficient_relaxing_rate_increase_rate);

        EXPECT_FLOAT_EQ(  //
            0.5,          //
            option.penalty.penalty_coefficient_relaxing_rate_decrease_rate);

        EXPECT_FLOAT_EQ(  //
            50,           //
            option.penalty.inner_stagnation_threshold);

        EXPECT_EQ(  //
            50,     //
            option.penalty.outer_stagnation_threshold);

        EXPECT_FLOAT_EQ(  //
            false,        //
            option.penalty.is_enabled_inner_stagnation_breaker);

        EXPECT_EQ(  //
            false,  //
            option.penalty.is_enabled_outer_stagnation_breaker);

        EXPECT_EQ(  //
            true,   //
            option.penalty.is_enabled_group_penalty_coefficient);

        EXPECT_EQ(  //
            false,  //
            option.penalty.is_enabled_shrink_penalty_coefficient);

        /// parallel
        EXPECT_EQ(  //
            false,  //
            option.parallel.is_enabled_move_evaluation_parallelization);

        EXPECT_EQ(  //
            false,  //
            option.parallel.is_enabled_cdcl_parallelization);

        EXPECT_EQ(  //
            2,      //
            option.parallel.number_of_threads_move_evaluation);

        EXPECT_EQ(  //
            2,      //
            option.parallel.number_of_threads_cdcl);

        EXPECT_EQ(  //
            false,  //
            option.parallel.is_enabled_thread_count_optimization);

        EXPECT_FLOAT_EQ(  //
            0.6,          //
            option.parallel.thread_count_optimization_decay_factor);

        /// preprocess
        EXPECT_EQ(  //
            false,  //
            option.preprocess.is_enabled_presolve);

        EXPECT_EQ(  //
            false,  //
            option.preprocess.is_enabled_remove_duplicated_constraints);

        EXPECT_EQ(  //
            false,  //
            option.preprocess.is_enabled_remove_implicit_fixed_variables);

        EXPECT_EQ(  //
            false,  //
            option.preprocess.is_enabled_remove_redundant_set_variables);

        EXPECT_EQ(  //
            false,  //
            option.preprocess.is_enabled_remove_redundant_set_constraints);

        EXPECT_EQ(  //
            false,  //
            option.preprocess.is_enabled_extract_implicit_equality_constraints);

        EXPECT_EQ(  //
            false,  //
            option.preprocess.is_enabled_online_bounding);

        EXPECT_EQ(  //
            false,  //
            option.preprocess.is_enabled_initial_value_correction);

        EXPECT_EQ(  //
            false, option.preprocess.is_enabled_partial_feasible_enumeration);

        EXPECT_EQ(  //
            false,  //
            option.preprocess.is_enabled_extract_dependent_exclusive_or);

        EXPECT_EQ(  //
            true,   //
            option.preprocess.is_enabled_extract_dependent_exclusive_nor);

        EXPECT_EQ(  //
            false,  //
            option.preprocess.is_enabled_extract_dependent_inverted_integers);

        EXPECT_EQ(  //
            true,   //
            option.preprocess.is_enabled_extract_dependent_balanced_integers);

        EXPECT_EQ(  //
            false,  //
            option.preprocess
                .is_enabled_extract_dependent_constant_sum_integers);

        EXPECT_EQ(  //
            false,  //
            option.preprocess
                .is_enabled_extract_dependent_constant_difference_integers);

        EXPECT_EQ(  //
            false,  //
            option.preprocess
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
        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_binary_move);

        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_integer_move);

        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_exclusive_or_move);

        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_exclusive_or_move);

        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_inverted_integers_move);

        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_balanced_integers_move);

        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_constant_sum_integers_move);

        EXPECT_EQ(
            false,
            option.neighborhood.is_enabled_constant_difference_integers_move);

        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_constant_ratio_integers_move);

        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_aggregation_move);

        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_precedence_move);

        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_variable_bound_move);

        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_trinomial_exclusive_nor_move);

        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_soft_selection_move);

        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_chain_move);

        EXPECT_EQ(  //
            true,   //
            option.neighborhood.is_enabled_two_flip_move);

        EXPECT_EQ(  //
            false,  //
            option.neighborhood.is_enabled_partial_feasible_enumeration_move);

        EXPECT_EQ(  //
            1,      //
            option.neighborhood.chain_move_capacity);

        EXPECT_EQ(  //
            1,      //
            option.neighborhood.chain_move_reduce_mode);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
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

        EXPECT_EQ(  //
            false,  //
            option.output.is_enabled_print_search_behavior_summary);

        EXPECT_EQ(  //
            false,  //
            option.output.is_enabled_print_tree_summary);

        EXPECT_EQ(  //
            false,  //
            option.output.is_enabled_print_thread_count_optimizer_summary);

        EXPECT_EQ(  //
            false,  //
            option.output.is_enabled_print_variable_update_summary);

        EXPECT_EQ(  //
            false,  //
            option.output.is_enabled_print_constraint_violation_summary);

        EXPECT_EQ(  //
            false,  //
            option.output.is_enabled_print_violation_and_penalty_summary);

        EXPECT_EQ(  //
            false,  //
            option.output.is_enabled_print_tabu_search_parameter);

        /// pdlp
        EXPECT_EQ(  //
            false,  //
            option.pdlp.is_enabled);

        EXPECT_EQ(  //
            1,      //
            option.pdlp.iteration_max);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.pdlp.time_max);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.pdlp.time_offset);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.pdlp.tolerance);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.pdlp.step_size_extend_exponent);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.pdlp.step_size_reduce_exponent);

        EXPECT_FLOAT_EQ(  //
            0.2,          //
            option.pdlp.restart_threshold_sufficient);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.pdlp.restart_threshold_necessary);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.pdlp.restart_threshold_artificial);

        EXPECT_EQ(  //
            1,      //
            option.pdlp.restart_check_interval);

        EXPECT_EQ(  //
            1,      //
            option.pdlp.convergence_check_interval);

        EXPECT_EQ(  //
            1,      //
            option.pdlp.counts_of_ruiz_scaling);

        EXPECT_EQ(  //
            false,  //
            option.pdlp.is_enabled_pock_chambolle_scaling);

        EXPECT_EQ(  //
            1,      //
            option.pdlp.log_interval);

        /// cdcl
        EXPECT_EQ(  //
            false,  //
            option.cdcl.is_enabled);

        EXPECT_EQ(  //
            1,      //
            option.cdcl.iteration_max);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.cdcl.time_max);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.cdcl.time_offset);

        EXPECT_EQ(  //
            1,      //
            option.cdcl.log_interval);

        EXPECT_EQ(  //
            1,      //
            option.cdcl.conflict_max);

        EXPECT_EQ(  //
            2,      //
            option.cdcl.seed);

        EXPECT_EQ(  //
            false,  //
            option.cdcl.is_enabled_restart);

        EXPECT_EQ(                        //
            cdcl_restart_mode::Adaptive,  //
            option.cdcl.restart_mode);

        EXPECT_EQ(  //
            1,      //
            option.cdcl.initial_conflict_limit);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.cdcl.restart_exponential_increase_rate);

        EXPECT_EQ(  //
            1,      //
            option.cdcl.restart_adaptive_window);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.cdcl
                .restart_adaptive_literal_block_distance_ratio_threshold);

        EXPECT_EQ(  //
            false,  //
            option.cdcl.is_enabled_learned_constraint_reduction);

        EXPECT_EQ(  //
            1,      //
            option.cdcl.learned_constraint_capacity);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.cdcl.learned_constraint_reduction_rate);

        EXPECT_EQ(  //
            1,      //
            option.cdcl.literal_block_distance_protection_threshold);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.cdcl.variable_activity_decay_rate);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.cdcl.variable_activity_feedback_rate);

        EXPECT_EQ(  //
            false,  //
            option.cdcl.is_enabled_phase_saving);

        EXPECT_EQ(  //
            false,  //
            option.cdcl.is_enabled_clause_minimization);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.cdcl.random_variable_selection_rate);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.cdcl.initial_activity_noise_ratio);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.cdcl.initial_phase_perturbation_rate);

        EXPECT_EQ(  //
            true,   //
            option.cdcl.is_enabled_evaluate_full_solutions);

        /// lagrange_dual
        EXPECT_EQ(  //
            true,   //
            option.lagrange_dual.is_enabled);

        EXPECT_EQ(  //
            1,      //
            option.lagrange_dual.iteration_max);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.lagrange_dual.time_max);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.lagrange_dual.time_offset);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.lagrange_dual.step_size_extend_rate);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.lagrange_dual.step_size_reduce_rate);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.lagrange_dual.tolerance);

        EXPECT_EQ(  //
            1,      //
            option.lagrange_dual.log_interval);

        /// local_search
        EXPECT_EQ(  //
            false,  //
            option.local_search.is_enabled);

        EXPECT_EQ(  //
            1,      //
            option.local_search.iteration_max);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.local_search.time_max);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.local_search.time_offset);

        EXPECT_EQ(  //
            1,      //
            option.local_search.log_interval);

        /// tabu_search
        EXPECT_EQ(  //
            1,      //
            option.tabu_search.iteration_max);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.tabu_search.time_max);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.tabu_search.time_offset);

        EXPECT_EQ(  //
            1,      //
            option.tabu_search.log_interval);

        EXPECT_EQ(  //
            1,      //
            option.tabu_search.initial_tabu_tenure);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.tabu_search.tabu_tenure_randomize_rate);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.tabu_search.initial_modification_fixed_rate);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.tabu_search.initial_modification_randomize_rate);

        EXPECT_EQ(  //
            1,      //
            option.tabu_search.tabu_mode);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.tabu_search.move_preserve_rate);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.tabu_search.frequency_penalty_coefficient);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.tabu_search.lagrangian_penalty_coefficient);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.tabu_search.pruning_rate_threshold);

        EXPECT_EQ(  //
            false,  //
            option.tabu_search.is_enabled_shuffle);

        EXPECT_EQ(  //
            true,   //
            option.tabu_search.is_enabled_move_curtail);

        EXPECT_EQ(
            false,
            option.tabu_search.is_enabled_automatic_tabu_tenure_adjustment);

        EXPECT_EQ(  //
            false,  //
            option.tabu_search.is_enabled_automatic_iteration_adjustment);

        EXPECT_EQ(  //
            false,  //
            option.tabu_search.is_enabled_initial_modification);

        EXPECT_EQ(  //
            1,      //
            option.tabu_search.intensity_increase_count_threshold);

        EXPECT_EQ(  //
            1,      //
            option.tabu_search.intensity_decrease_count_threshold);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.tabu_search.iteration_increase_rate);

        EXPECT_FLOAT_EQ(  //
            0.1,          //
            option.tabu_search.iteration_decrease_rate);

        EXPECT_EQ(  //
            false,  //
            option.tabu_search.ignore_tabu_if_global_incumbent);

        EXPECT_EQ(  //
            1,      //
            option.tabu_search.number_of_initial_modification);

        EXPECT_EQ(  //
            2,      //
            option.tabu_search.seed);

        /// evaluation_cache
        EXPECT_EQ(  //
            false,  //
            option.evaluation_cache.is_enabled);

        EXPECT_EQ(    //
            1000000,  //
            option.evaluation_cache.max_edge_count);

        EXPECT_FLOAT_EQ(  //
            0.8,          //
            option.evaluation_cache.survival_rate_threshold);

        EXPECT_FLOAT_EQ(  //
            0.8,          //
            option.evaluation_cache.screening_rate_threshold);

        EXPECT_FLOAT_EQ(  //
            0.4,          //
            option.evaluation_cache.dense_variable_rate_threshold);
    }

    {
        Option option;
        option.setup("./dat/option/option_01.json");

        /// restart
        EXPECT_EQ(                 //
            restart_mode::Simple,  //
            option.restart.restart_mode);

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

        EXPECT_FLOAT_EQ(     //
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
        EXPECT_EQ(                //
            restart_mode::Smart,  //
            option.restart.restart_mode);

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

        EXPECT_FLOAT_EQ(     //
            tabu_mode::Any,  //
            option.tabu_search.tabu_mode);

        EXPECT_EQ(                         //
            cdcl_restart_mode::Geometric,  //
            option.cdcl.restart_mode);
    }

    /**
     * Setup directly from a partial JsonObject: specified fields are applied
     * and omitted sections retain their default values.
     */
    {
        utility::json::JsonObject general_object;
        general_object.emplace_back("iteration_max", 123);
        general_object.emplace_back("time_max", 45.5);

        utility::json::JsonObject output_object;
        output_object.emplace_back("verbose", std::string("Minimal"));

        utility::json::JsonObject evaluation_cache_object;
        evaluation_cache_object.emplace_back("max_edge_count",
                                             static_cast<int64_t>(5000000));

        utility::json::JsonObject option_object;
        option_object.emplace_back("general", general_object);
        option_object.emplace_back("output", output_object);
        option_object.emplace_back("evaluation_cache", evaluation_cache_object);

        Option option;
        option.tabu_search.iteration_max = 9999;
        option.setup(option_object);

        EXPECT_EQ(123, option.general.iteration_max);
        EXPECT_DOUBLE_EQ(45.5, option.general.time_max);
        EXPECT_EQ(verbose::Minimal, option.output.verbose);
        EXPECT_EQ(5000000, option.evaluation_cache.max_edge_count);
        EXPECT_EQ(TabuSearchOption::DEFAULT_ITERATION_MAX,
                  option.tabu_search.iteration_max);
    }
}

/*****************************************************************************/
TEST_F(TestOption, to_json) {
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
        std::any_cast<utility::json::JsonObject>(object.at("general"));

    EXPECT_EQ(  //
        1,      //
        to_int(general.at("iteration_max")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(general.at("time_max")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(general.at("time_offset")));

    EXPECT_FLOAT_EQ(  //
        1E100,        //
        to_double(general.at("target_objective_value")));

    EXPECT_EQ(  //
        2,      //
        to_int(general.at("seed")));

    /// penalty
    auto penalty =
        std::any_cast<utility::json::JsonObject>(object.at("penalty"));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(penalty.at("penalty_coefficient_relaxing_rate")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(penalty.at("penalty_coefficient_tightening_rate")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(penalty.at("penalty_coefficient_updating_balance")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(penalty.at("initial_penalty_coefficient")));

    EXPECT_EQ(  //
        true,   //
        to_bool(penalty.at("is_enabled_group_penalty_coefficient")));

    /// parallel
    auto parallel =
        std::any_cast<utility::json::JsonObject>(object.at("parallel"));

    EXPECT_EQ(  //
        false,  //
        to_bool(parallel.at("is_enabled_move_evaluation_parallelization")));

    EXPECT_EQ(  //
        false,  //
        to_bool(parallel.at("is_enabled_cdcl_parallelization")));

    EXPECT_EQ(  //
        2,      //
        to_int(parallel.at("number_of_threads_move_evaluation")));

    EXPECT_EQ(  //
        2,      //
        to_int(parallel.at("number_of_threads_cdcl")));

    EXPECT_EQ(  //
        false,  //
        to_bool(parallel.at("is_enabled_thread_count_optimization")));

    EXPECT_EQ(  //
        0.6,    //
        to_double(parallel.at("thread_count_optimization_decay_factor")));

    /// preprocess
    auto preprocess =
        std::any_cast<utility::json::JsonObject>(object.at("preprocess"));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at("is_enabled_presolve")));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at("is_enabled_remove_duplicated_constraints")));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at("is_enabled_remove_implicit_fixed_variables")));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at("is_enabled_remove_redundant_set_variables")));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at("is_enabled_remove_redundant_set_constraints")));

    EXPECT_EQ(  //
        false,  //
        to_bool(
            preprocess.at("is_enabled_extract_implicit_equality_constraints")));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at("is_enabled_online_bounding")));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at("is_enabled_initial_value_correction")));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at("is_enabled_extract_dependent_exclusive_or")));

    EXPECT_EQ(  //
        true,   //
        to_bool(preprocess.at("is_enabled_extract_dependent_exclusive_nor")));

    EXPECT_EQ(  //
        false,  //
        to_bool(
            preprocess.at("is_enabled_extract_dependent_inverted_integers")));

    EXPECT_EQ(  //
        true,   //
        to_bool(
            preprocess.at("is_enabled_extract_dependent_balanced_integers")));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at(
            "is_enabled_extract_dependent_constant_sum_integers")));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at(
            "is_enabled_extract_dependent_constant_difference_integers")));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at(
            "is_enabled_extract_dependent_constant_ratio_integers")));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at(
            "is_enabled_extract_dependent_trinomial_exclusive_nor")));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at("is_enabled_extract_dependent_all_or_nothing")));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at("is_enabled_extract_dependent_intermediate")));

    EXPECT_EQ(  //
        false,  //
        to_bool(preprocess.at("is_enabled_partial_feasible_enumeration")));

    /// neighborhood
    auto neighborhood =
        std::any_cast<utility::json::JsonObject>(object.at("neighborhood"));

    EXPECT_EQ(  //
        false,  //
        to_bool(neighborhood.at("is_enabled_binary_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(neighborhood.at("is_enabled_integer_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(neighborhood.at("is_enabled_exclusive_or_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(neighborhood.at("is_enabled_exclusive_or_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(neighborhood.at("is_enabled_inverted_integers_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(neighborhood.at("is_enabled_balanced_integers_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(neighborhood.at("is_enabled_constant_sum_integers_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(
            neighborhood.at("is_enabled_constant_difference_integers_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(neighborhood.at("is_enabled_constant_ratio_integers_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(neighborhood.at("is_enabled_aggregation_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(neighborhood.at("is_enabled_precedence_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(neighborhood.at("is_enabled_variable_bound_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(neighborhood.at("is_enabled_trinomial_exclusive_nor_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(neighborhood.at("is_enabled_soft_selection_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(neighborhood.at("is_enabled_chain_move")));

    EXPECT_EQ(  //
        true,   //
        to_bool(neighborhood.at("is_enabled_two_flip_move")));

    EXPECT_EQ(  //
        false,  //
        to_bool(
            neighborhood.at("is_enabled_partial_feasible_enumeration_move")));

    EXPECT_EQ(  //
        1,      //
        to_int(neighborhood.at("chain_move_capacity")));

    EXPECT_EQ(      //
        "Shuffle",  //
        to_str(neighborhood.at("chain_move_reduce_mode")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(neighborhood.at("chain_move_overlap_rate_threshold")));

    EXPECT_EQ(  //
        "Off",  //
        to_str(neighborhood.at("selection_mode")));

    EXPECT_EQ(  //
        "Off",  //
        to_str(neighborhood.at("improvability_screening_mode")));

    /// output
    auto output = std::any_cast<utility::json::JsonObject>(object.at("output"));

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

    /// cdcl
    auto cdcl = std::any_cast<utility::json::JsonObject>(object.at("cdcl"));

    EXPECT_EQ(  //
        false,  //
        to_bool(cdcl.at("is_enabled")));

    EXPECT_EQ(  //
        1,      //
        to_int(cdcl.at("iteration_max")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(cdcl.at("time_max")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(cdcl.at("time_offset")));

    EXPECT_EQ(  //
        1,      //
        to_int(cdcl.at("log_interval")));

    EXPECT_EQ(  //
        1,      //
        to_int(cdcl.at("conflict_max")));

    EXPECT_EQ(  //
        2,      //
        to_int(cdcl.at("seed")));

    EXPECT_EQ(  //
        false,  //
        to_bool(cdcl.at("is_enabled_restart")));

    EXPECT_EQ(       //
        "Adaptive",  //
        to_str(cdcl.at("restart_mode")));

    EXPECT_EQ(  //
        1,      //
        to_int(cdcl.at("initial_conflict_limit")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(cdcl.at("restart_exponential_increase_rate")));

    EXPECT_EQ(  //
        1,      //
        to_int(cdcl.at("restart_adaptive_window")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(cdcl.at(
            "restart_adaptive_literal_block_distance_ratio_threshold")));

    EXPECT_EQ(  //
        false,  //
        to_bool(cdcl.at("is_enabled_learned_constraint_reduction")));

    EXPECT_EQ(  //
        1,      //
        to_int(cdcl.at("learned_constraint_capacity")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(cdcl.at("learned_constraint_reduction_rate")));

    EXPECT_EQ(  //
        1,      //
        to_int(cdcl.at("literal_block_distance_protection_threshold")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(cdcl.at("variable_activity_decay_rate")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(cdcl.at("variable_activity_feedback_rate")));

    EXPECT_EQ(  //
        false,  //
        to_bool(cdcl.at("is_enabled_phase_saving")));

    EXPECT_EQ(  //
        false,  //
        to_bool(cdcl.at("is_enabled_clause_minimization")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(cdcl.at("random_variable_selection_rate")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(cdcl.at("initial_activity_noise_ratio")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(cdcl.at("initial_phase_perturbation_rate")));

    EXPECT_EQ(  //
        true,   //
        to_bool(cdcl.at("is_enabled_evaluate_full_solutions")));

    /// lagrange_dual
    auto lagrange_dual =
        std::any_cast<utility::json::JsonObject>(object.at("lagrange_dual"));

    EXPECT_EQ(  //
        true,   //
        to_bool(lagrange_dual.at("is_enabled")));

    EXPECT_EQ(  //
        1,      //
        to_int(lagrange_dual.at("iteration_max")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(lagrange_dual.at("time_max")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(lagrange_dual.at("time_offset")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(lagrange_dual.at("step_size_extend_rate")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(lagrange_dual.at("step_size_reduce_rate")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(lagrange_dual.at("tolerance")));

    EXPECT_EQ(  //
        1,      //
        to_int(lagrange_dual.at("log_interval")));

    /// local_search
    auto local_search =
        std::any_cast<utility::json::JsonObject>(object.at("local_search"));

    EXPECT_EQ(  //
        false,  //
        to_bool(local_search.at("is_enabled")));

    EXPECT_EQ(  //
        1,      //
        to_int(local_search.at("iteration_max")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(local_search.at("time_max")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(local_search.at("time_offset")));

    EXPECT_EQ(  //
        1,      //
        to_int(local_search.at("log_interval")));

    /// tabu_search
    auto tabu_search =
        std::any_cast<utility::json::JsonObject>(object.at("tabu_search"));

    EXPECT_EQ(  //
        1,      //
        to_int(tabu_search.at("iteration_max")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(tabu_search.at("time_max")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(tabu_search.at("time_offset")));

    EXPECT_EQ(  //
        1,      //
        to_int(tabu_search.at("log_interval")));

    EXPECT_EQ(  //
        1,      //
        to_int(tabu_search.at("initial_tabu_tenure")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(tabu_search.at("tabu_tenure_randomize_rate")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(tabu_search.at("initial_modification_fixed_rate")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(tabu_search.at("initial_modification_randomize_rate")));

    EXPECT_EQ(  //
        "Any",  //
        to_str(tabu_search.at("tabu_mode")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(tabu_search.at("move_preserve_rate")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(tabu_search.at("frequency_penalty_coefficient")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(tabu_search.at("lagrangian_penalty_coefficient")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(tabu_search.at("pruning_rate_threshold")));

    EXPECT_EQ(  //
        false,  //
        to_bool(tabu_search.at("is_enabled_shuffle")));

    EXPECT_EQ(  //
        true,   //
        to_bool(tabu_search.at("is_enabled_move_curtail")));

    EXPECT_EQ(  //
        false,  //
        to_bool(tabu_search.at("is_enabled_automatic_tabu_tenure_adjustment")));

    EXPECT_EQ(  //
        false,  //
        to_bool(tabu_search.at("is_enabled_automatic_iteration_adjustment")));

    EXPECT_EQ(  //
        false,  //
        to_bool(tabu_search.at("is_enabled_initial_modification")));

    EXPECT_EQ(  //
        1,      //
        to_int(tabu_search.at("intensity_increase_count_threshold")));

    EXPECT_EQ(  //
        1,      //
        to_int(tabu_search.at("intensity_decrease_count_threshold")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(tabu_search.at("iteration_increase_rate")));

    EXPECT_FLOAT_EQ(  //
        0.1,          //
        to_double(tabu_search.at("iteration_decrease_rate")));

    EXPECT_EQ(  //
        false,  //
        to_bool(tabu_search.at("ignore_tabu_if_global_incumbent")));

    EXPECT_EQ(  //
        1,      //
        to_int(tabu_search.at("number_of_initial_modification")));

    EXPECT_EQ(  //
        2,      //
        to_int(tabu_search.at("seed")));

    /// evaluation_cache
    auto evaluation_cache =
        std::any_cast<utility::json::JsonObject>(object.at("evaluation_cache"));

    EXPECT_EQ(  //
        false,  //
        to_bool(evaluation_cache.at("is_enabled")));

    EXPECT_EQ(    //
        1000000,  //
        to_int64(evaluation_cache.at("max_edge_count")));

    EXPECT_FLOAT_EQ(  //
        0.8,          //
        to_double(evaluation_cache.at("survival_rate_threshold")));

    EXPECT_FLOAT_EQ(  //
        0.8,          //
        to_double(evaluation_cache.at("screening_rate_threshold")));

    EXPECT_FLOAT_EQ(  //
        0.4,          //
        to_double(evaluation_cache.at("dense_variable_rate_threshold")));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
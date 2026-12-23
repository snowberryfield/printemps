/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver;

/*****************************************************************************/
/// Covers: constructor, initialize(), averaged_*() on empty state
TEST(TestExecutionStatistics, initialize) {
    ExecutionStatistics statistics;
    statistics.record_pdlp_run(10, 0.5);
    statistics.record_tabu_search_run_start();
    statistics.record_tabu_search_run_finish(2, 100, 500, 1.0, 50.0, 250.0,
                                             2.0);
    statistics.initialize();
    EXPECT_EQ(0, statistics.number_of_pdlp_runs);
    EXPECT_EQ(0, statistics.number_of_cdcl_runs);
    EXPECT_EQ(0, statistics.number_of_lagrange_dual_runs);
    EXPECT_EQ(0, statistics.number_of_local_search_runs);
    EXPECT_EQ(0, statistics.number_of_tabu_search_runs);
    EXPECT_TRUE(statistics.executed_algorithms.empty());
    EXPECT_FALSE(statistics.last_executed_algorithm.has_value());
    EXPECT_TRUE(statistics.has_other_solver_since_last_tabu_search);
    EXPECT_DOUBLE_EQ(0.0, statistics.averaged_inner_iteration_speed());
    EXPECT_DOUBLE_EQ(0.0, statistics.averaged_move_evaluation_speed());
    EXPECT_DOUBLE_EQ(0.0,
                     statistics.averaged_number_of_threads_move_evaluation());
}

/*****************************************************************************/
/// Covers: record_pdlp_run(), record_cdcl_run(), record_lagrange_dual_run(),
/// record_local_search_run(), number_of_runs()
TEST(TestExecutionStatistics, record_pdlp_run) {
    ExecutionStatistics statistics;

    statistics.record_pdlp_run(10, 0.5);
    statistics.record_cdcl_run(20, 1.0);
    statistics.record_lagrange_dual_run(30, 1.5);
    statistics.record_local_search_run(40, 2.0);

    EXPECT_EQ(1, statistics.number_of_runs(
                     option::algorithm_type::AlgorithmType::PDLP));
    EXPECT_EQ(1, statistics.number_of_runs(
                     option::algorithm_type::AlgorithmType::CDCL));
    EXPECT_EQ(1, statistics.number_of_runs(
                     option::algorithm_type::AlgorithmType::LagrangeDual));
    EXPECT_EQ(1, statistics.number_of_runs(
                     option::algorithm_type::AlgorithmType::LocalSearch));
    EXPECT_EQ(10, statistics.number_of_pdlp_iterations);
    EXPECT_EQ(20, statistics.number_of_cdcl_iterations);
    EXPECT_EQ(30, statistics.number_of_lagrange_dual_iterations);
    EXPECT_EQ(40, statistics.number_of_local_search_iterations);
    EXPECT_DOUBLE_EQ(0.5, statistics.total_pdlp_elapsed_time);
    EXPECT_DOUBLE_EQ(1.0, statistics.total_cdcl_elapsed_time);
    EXPECT_DOUBLE_EQ(1.5, statistics.total_lagrange_dual_elapsed_time);
    EXPECT_DOUBLE_EQ(2.0, statistics.total_local_search_elapsed_time);
    EXPECT_EQ(4U, statistics.executed_algorithms.size());
    EXPECT_EQ(option::algorithm_type::AlgorithmType::LocalSearch,
              statistics.last_executed_algorithm.value());
    EXPECT_TRUE(statistics.has_other_solver_since_last_tabu_search);
}

/*****************************************************************************/
/// Covers: record_tabu_search_run_start(), record_tabu_search_run_finish(),
/// averaged_inner_iteration_speed(), averaged_move_evaluation_speed(),
/// averaged_number_of_threads_move_evaluation()
TEST(TestExecutionStatistics, record_tabu_search_run_finish) {
    ExecutionStatistics statistics;

    statistics.record_tabu_search_run_start();
    statistics.record_tabu_search_run_finish(2, 200, 1000, 1.0, 100.0, 500.0,
                                             2.0);

    statistics.record_tabu_search_run_start();
    statistics.record_tabu_search_run_finish(6, 600, 3000, 3.0, 300.0, 1500.0,
                                             4.0);

    EXPECT_EQ(2, statistics.number_of_runs(
                     option::algorithm_type::AlgorithmType::TabuSearch));
    EXPECT_EQ(8, statistics.number_of_tabu_search_outer_iterations);
    EXPECT_EQ(800, statistics.number_of_tabu_search_inner_iterations);
    EXPECT_EQ(4000, statistics.number_of_tabu_search_evaluated_moves);
    EXPECT_DOUBLE_EQ(4.0, statistics.total_tabu_search_elapsed_time);
    EXPECT_DOUBLE_EQ(250.0, statistics.averaged_inner_iteration_speed());
    EXPECT_DOUBLE_EQ(1250.0, statistics.averaged_move_evaluation_speed());
    EXPECT_DOUBLE_EQ(3.5,
                     statistics.averaged_number_of_threads_move_evaluation());
    EXPECT_EQ(option::algorithm_type::AlgorithmType::TabuSearch,
              statistics.last_executed_algorithm.value());
    EXPECT_FALSE(statistics.has_other_solver_since_last_tabu_search);

    statistics.record_pdlp_run(5, 0.2);
    EXPECT_TRUE(statistics.has_other_solver_since_last_tabu_search);

    // Zero outer iterations must not corrupt weighted averages or divide by 0
    {
        ExecutionStatistics zero_statistics;
        zero_statistics.record_tabu_search_run_start();
        zero_statistics.record_tabu_search_run_finish(0, 0, 0, 0.1, 100.0,
                                                      200.0, 2.0);
        EXPECT_DOUBLE_EQ(0.0, zero_statistics.averaged_inner_iteration_speed());
        EXPECT_DOUBLE_EQ(0.0, zero_statistics.averaged_move_evaluation_speed());
        EXPECT_DOUBLE_EQ(
            0.0, zero_statistics.averaged_number_of_threads_move_evaluation());
        EXPECT_EQ(0,
                  zero_statistics.number_of_runs(
                      static_cast<option::algorithm_type::AlgorithmType>(999)));
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

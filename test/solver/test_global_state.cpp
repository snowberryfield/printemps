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
TEST(TestGlobalState, is_proven_infeasible) {
    GlobalState<int, double> state;

    state.termination_status = TerminationStatus::INFEASIBLE;
    EXPECT_TRUE(state.is_proven_infeasible());

    state.termination_status = TerminationStatus::OPTIMAL;
    EXPECT_FALSE(state.is_proven_infeasible());

    state.termination_status = TerminationStatus::FEASIBLE;
    EXPECT_FALSE(state.is_proven_infeasible());
}

/*****************************************************************************/
TEST(TestGlobalState, is_proven_optimal) {
    GlobalState<int, double> state;
    EXPECT_FALSE(state.is_proven_optimal());

    state.termination_status = TerminationStatus::OPTIMAL;
    EXPECT_TRUE(state.is_proven_optimal());
}

/*****************************************************************************/
TEST(TestGlobalState, initialize) {
    GlobalState<int, double> state;
    state.termination_status = TerminationStatus::TIME_OVER;
    state.initialize();

    EXPECT_EQ(state.model_ptr, nullptr);
    EXPECT_EQ(state.solver_ptr, nullptr);
    EXPECT_EQ(state.termination_status, TerminationStatus::UNKNOWN);
    EXPECT_FALSE(state.is_proven_infeasible());
    EXPECT_TRUE(state.minimal_progress_tracker.is_improved(false, 0.0, 1.0));
}

/*****************************************************************************/
TEST(TestGlobalState, update_feasible_solution_archive) {
    GlobalState<int, double> state;
    state.feasible_solution_archive.setup(10, solution::SortMode::Ascending,
                                          "feasible", 2, 0);

    state.update_feasible_solution_archive({});
    EXPECT_EQ(state.feasible_solution_archive.solutions().size(), 0U);

    solution::SparseSolution<int, double> solution_0;
    solution_0.variables["x_0"]           = 1;
    solution_0.variables["x_1"]           = 0;
    solution_0.is_feasible                = true;
    solution_0.objective                  = 5.0;
    solution_0.global_augmented_objective = 5.0;

    state.update_feasible_solution_archive({solution_0});
    EXPECT_EQ(state.feasible_solution_archive.solutions().size(), 1U);
}

/*****************************************************************************/
TEST(TestGlobalState, update_incumbent_solution_archive_and_search_tree) {
    GlobalState<int, double> state;
    state.incumbent_solution_archive.setup(10, solution::SortMode::Ascending,
                                           "incumbent", 2, 0);

    state.update_incumbent_solution_archive_and_search_tree({});
    EXPECT_EQ(state.incumbent_solution_archive.solutions().size(), 0U);

    solution::SparseSolution<int, double> infeasible_solution;
    infeasible_solution.variables["x_0"]           = 0;
    infeasible_solution.variables["x_1"]           = 0;
    infeasible_solution.is_feasible                = false;
    infeasible_solution.objective                  = 10.0;
    infeasible_solution.global_augmented_objective = 20.0;

    state.update_incumbent_solution_archive_and_search_tree(
        {infeasible_solution});
    EXPECT_EQ(state.incumbent_solution_archive.solutions().size(), 1U);
    EXPECT_FALSE(state.incumbent_solution_archive.has_feasible_solution());

    solution::SparseSolution<int, double> feasible_solution;
    feasible_solution.variables["x_0"]           = 1;
    feasible_solution.variables["x_1"]           = 0;
    feasible_solution.is_feasible                = true;
    feasible_solution.objective                  = 5.0;
    feasible_solution.global_augmented_objective = 5.0;

    state.update_incumbent_solution_archive_and_search_tree(
        {feasible_solution});
    EXPECT_TRUE(state.incumbent_solution_archive.has_feasible_solution());
    EXPECT_EQ(state.incumbent_solution_archive.solutions().size(), 1U);
}

/*****************************************************************************/
TEST(TestGlobalState, print_incumbent_summary) {
    GlobalState<int, double> state;

    testing::internal::CaptureStdout();
    state.print_incumbent_summary(false);
    const std::string OUTPUT_DISABLED = testing::internal::GetCapturedStdout();
    EXPECT_TRUE(OUTPUT_DISABLED.empty());

    testing::internal::CaptureStdout();
    state.print_incumbent_summary(true);
    const std::string OUTPUT_ENABLED = testing::internal::GetCapturedStdout();
    EXPECT_NE(std::string::npos, OUTPUT_ENABLED.find("Incumbent objective:"));
    EXPECT_NE(std::string::npos, OUTPUT_ENABLED.find("Incumbent violation:"));
}

/*****************************************************************************/
TEST(TestGlobalState, print_dual_bound) {
    GlobalState<int, double> state;

    testing::internal::CaptureStdout();
    state.print_dual_bound(false);
    const std::string OUTPUT_DISABLED = testing::internal::GetCapturedStdout();
    EXPECT_TRUE(OUTPUT_DISABLED.empty());

    testing::internal::CaptureStdout();
    state.print_dual_bound(true);
    const std::string OUTPUT_ENABLED = testing::internal::GetCapturedStdout();
    EXPECT_NE(std::string::npos, OUTPUT_ENABLED.find("Dual bound:"));
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

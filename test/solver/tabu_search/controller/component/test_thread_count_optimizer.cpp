/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::tabu_search::controller;

/*****************************************************************************/
/// Covers: setup(), update(), learn(), update_parallelization(),
/// apply_to_option(), learner()
TEST(TestTabuSearchControllerThreadCountOptimizer, update) {
    // Case 1: Parallelization disabled -> fixed at 1 thread
    {
        option::Option option;
        option.parallel.is_enabled_move_evaluation_parallelization = false;

        component::ThreadCountOptimizer optimizer;
        component::ThreadCountState     state;
        optimizer.setup(option, &state);

        EXPECT_EQ(1, state.number_of_threads_move_evaluation);
        EXPECT_FALSE(state.is_enabled_move_evaluation_parallelization);

        solver::tabu_search::core::TabuSearchCoreResult core_result;
        core_result.number_of_evaluated_moves        = 100;
        core_result.elapsed_time_for_move_evaluation = 0.01;
        optimizer.update(core_result, 0, &state);
        optimizer.update(core_result, 1, &state);

        EXPECT_EQ(2, state.total_number_of_threads_move_evaluation);
        EXPECT_DOUBLE_EQ(1.0, state.averaged_number_of_threads_move_evaluation);

        option::Option applied_option = option;
        optimizer.apply_to_option(state, &applied_option);
        EXPECT_EQ(1, applied_option.parallel.number_of_threads_move_evaluation);
        EXPECT_FALSE(
            applied_option.parallel.is_enabled_move_evaluation_parallelization);
    }

    // Case 2: Parallelization enabled with UCB1 thread count optimization
    {
        option::Option option;
        option.parallel.is_enabled_move_evaluation_parallelization = true;
        option.parallel.is_enabled_thread_count_optimization       = true;
        option.parallel.number_of_threads_move_evaluation          = 2;

        component::ThreadCountOptimizer optimizer;
        component::ThreadCountState     state;
        optimizer.setup(option, &state);

        solver::tabu_search::core::TabuSearchCoreResult core_result;
        core_result.number_of_evaluated_moves        = 1000;
        core_result.elapsed_time_for_move_update     = 0.005;
        core_result.elapsed_time_for_move_evaluation = 0.005;

        optimizer.update(core_result, 0, &state);
        EXPECT_GE(state.total_number_of_threads_move_evaluation, 1);
        EXPECT_GT(state.averaged_number_of_threads_move_evaluation, 0.0);
#ifdef _OPENMP
        EXPECT_FALSE(optimizer.learner().actions().empty());
        EXPECT_EQ(1, optimizer.learner().total_number_of_samples());
#endif
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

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
TEST(TestTabuSearchControllerState, initialize) {
    TabuSearchControllerState<int, double> state;
    state.total_elapsed_time       = 5.0;
    state.iteration                = 10;
    state.penalty.relaxation_count = 2;
    state.initialize();

    EXPECT_DOUBLE_EQ(state.total_elapsed_time, 0.0);
    EXPECT_DOUBLE_EQ(state.tabu_search_elapsed_time, 0.0);
    EXPECT_EQ(state.iteration, 0);
    EXPECT_EQ(state.penalty.relaxation_count, 0);
    EXPECT_EQ(state.restart.restart_count, 0);
    EXPECT_EQ(state.observation.total_number_of_inner_iterations, 0);
    EXPECT_EQ(state.observation.total_number_of_evaluated_moves, 0);
    EXPECT_DOUBLE_EQ(state.observation.averaged_inner_iteration_speed, 0.0);
    EXPECT_DOUBLE_EQ(state.observation.averaged_move_evaluation_speed, 0.0);
    EXPECT_DOUBLE_EQ(state.observation.current_primal_intensity, 0.0);
    EXPECT_DOUBLE_EQ(state.observation.current_dual_intensity, 0.0);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

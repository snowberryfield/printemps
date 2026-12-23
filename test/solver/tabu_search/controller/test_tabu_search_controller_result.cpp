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
TEST(TestTabuSearchControllerResult, constructor) {
    TabuSearchControllerState<int, double> state;
    state.observation.total_update_status = 3;
    state.iteration                       = 15;

    TabuSearchControllerResult<int, double> result(state);

    EXPECT_EQ(result.update_status, 3);
    EXPECT_EQ(result.state.iteration, 15);
}

/*****************************************************************************/
TEST(TestTabuSearchControllerResult, initialize) {
    TabuSearchControllerResult<int, double> result;
    result.update_status   = 3;
    result.state.iteration = 15;
    result.initialize();

    EXPECT_EQ(result.update_status,
              solution::IncumbentHolderConstant::STATUS_NOT_UPDATED);
    EXPECT_EQ(result.state.iteration, 0);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

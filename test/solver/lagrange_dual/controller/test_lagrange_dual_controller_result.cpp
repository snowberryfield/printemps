/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::lagrange_dual::core;
using namespace printemps::solver::lagrange_dual::controller;

/*****************************************************************************/
TEST(TestLagrangeDualControllerResult, constructor) {
    LagrangeDualCoreResult core_result;
    core_result.total_update_status  = 2;
    core_result.number_of_iterations = 30;
    core_result.elapsed_time         = 1.5;
    core_result.termination_status =
        LagrangeDualCoreTerminationStatus::CONVERGE;

    LagrangeDualControllerResult result(core_result);

    EXPECT_EQ(result.core.total_update_status, 2);
    EXPECT_EQ(result.core.number_of_iterations, 30);
    EXPECT_DOUBLE_EQ(result.core.elapsed_time, 1.5);
    EXPECT_EQ(result.core.termination_status,
              LagrangeDualCoreTerminationStatus::CONVERGE);
}

/*****************************************************************************/
TEST(TestLagrangeDualControllerResult, initialize) {
    LagrangeDualControllerResult result;
    result.core.total_update_status  = 2;
    result.core.number_of_iterations = 5;
    result.initialize();

    EXPECT_EQ(result.core.total_update_status, 0);
    EXPECT_EQ(result.core.number_of_iterations, 0);
    EXPECT_DOUBLE_EQ(result.core.elapsed_time, 0.0);
    EXPECT_EQ(result.core.termination_status,
              LagrangeDualCoreTerminationStatus::ITERATION_OVER);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

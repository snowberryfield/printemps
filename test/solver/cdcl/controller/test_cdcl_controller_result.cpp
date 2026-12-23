/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::cdcl::core;
using namespace printemps::solver::cdcl::controller;

/*****************************************************************************/
TEST(TestCDCLControllerResult, constructor) {
    CDCLCoreResult core_result;
    core_result.termination_status = CDCLCoreTerminationStatus::FEASIBLE;
    core_result.solution           = {1, 0};

    CDCLControllerResult result(core_result);

    EXPECT_EQ(result.core.termination_status,
              CDCLCoreTerminationStatus::FEASIBLE);
    EXPECT_EQ(result.core.solution.size(), 2U);
}

/*****************************************************************************/
TEST(TestCDCLControllerResult, initialize) {
    CDCLControllerResult result;
    result.core.termination_status = CDCLCoreTerminationStatus::FEASIBLE;
    result.core.solution           = {1, 0};
    result.initialize();

    EXPECT_EQ(result.core.termination_status,
              CDCLCoreTerminationStatus::NOT_SOLVED);
    EXPECT_TRUE(result.core.solution.empty());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

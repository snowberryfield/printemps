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
class TestMIPObjective : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestMIPObjective, initialize) {
    mip::MIPObjective objective;
    EXPECT_TRUE(objective.is_minimization);
    EXPECT_EQ("", objective.name);
    EXPECT_TRUE(objective.sensitivities.empty());
    EXPECT_DOUBLE_EQ(0.0, objective.constant);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

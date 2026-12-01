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
class TestEvaluationScoreDiff : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestEvaluationScoreDiff, constructor) {
    solution::EvaluationScoreDiff diff;

    EXPECT_DOUBLE_EQ(0.0, diff.diff_local_augmented_objective);
    EXPECT_DOUBLE_EQ(0.0, diff.diff_global_augmented_objective);
    EXPECT_EQ(0u, diff.flags);
    EXPECT_FALSE(diff.is_objective_improvable());
    EXPECT_FALSE(diff.is_feasibility_improvable());
    EXPECT_FALSE(diff.is_improvable());
}

/*****************************************************************************/
TEST_F(TestEvaluationScoreDiff, is_objective_improvable) {
    solution::EvaluationScoreDiff diff;
    EXPECT_FALSE(diff.is_objective_improvable());

    diff.flags = solution::EvaluationScoreDiff::FLAG_OBJECTIVE_IMPROVABLE;
    EXPECT_TRUE(diff.is_objective_improvable());
    EXPECT_FALSE(diff.is_feasibility_improvable());
    EXPECT_TRUE(diff.is_improvable());
}

/*****************************************************************************/
TEST_F(TestEvaluationScoreDiff, is_feasibility_improvable) {
    solution::EvaluationScoreDiff diff;
    EXPECT_FALSE(diff.is_feasibility_improvable());

    diff.flags = solution::EvaluationScoreDiff::FLAG_FEASIBILITY_IMPROVABLE;
    EXPECT_FALSE(diff.is_objective_improvable());
    EXPECT_TRUE(diff.is_feasibility_improvable());
    EXPECT_TRUE(diff.is_improvable());
}

/*****************************************************************************/
TEST_F(TestEvaluationScoreDiff, is_improvable) {
    solution::EvaluationScoreDiff diff;
    EXPECT_FALSE(diff.is_improvable());

    diff.flags = solution::EvaluationScoreDiff::FLAG_FEASIBLE;
    EXPECT_FALSE(diff.is_improvable());

    diff.flags = solution::EvaluationScoreDiff::FLAG_IMPROVABLE;
    EXPECT_TRUE(diff.is_objective_improvable());
    EXPECT_TRUE(diff.is_feasibility_improvable());
    EXPECT_TRUE(diff.is_improvable());
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

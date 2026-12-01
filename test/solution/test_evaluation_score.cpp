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
class TestEvaluationScore : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestEvaluationScore, constructor) {
    solution::EvaluationScore score;

    EXPECT_DOUBLE_EQ(0.0, score.local_augmented_objective);
    EXPECT_DOUBLE_EQ(0.0, score.global_augmented_objective);
    EXPECT_EQ(0u, score.flags);
    EXPECT_FALSE(score.is_feasible());
    EXPECT_FALSE(score.is_objective_improvable());
    EXPECT_FALSE(score.is_feasibility_improvable());
    EXPECT_FALSE(score.is_improvable());
}

/*****************************************************************************/
TEST_F(TestEvaluationScore, is_feasible) {
    solution::EvaluationScore score;
    EXPECT_FALSE(score.is_feasible());

    score.flags = solution::EvaluationScore::FLAG_FEASIBLE;
    EXPECT_TRUE(score.is_feasible());
    EXPECT_FALSE(score.is_objective_improvable());
    EXPECT_FALSE(score.is_feasibility_improvable());
    EXPECT_FALSE(score.is_improvable());
}

/*****************************************************************************/
TEST_F(TestEvaluationScore, is_objective_improvable) {
    solution::EvaluationScore score;
    EXPECT_FALSE(score.is_objective_improvable());

    score.flags = solution::EvaluationScore::FLAG_OBJECTIVE_IMPROVABLE;
    EXPECT_FALSE(score.is_feasible());
    EXPECT_TRUE(score.is_objective_improvable());
    EXPECT_FALSE(score.is_feasibility_improvable());
    EXPECT_TRUE(score.is_improvable());
}

/*****************************************************************************/
TEST_F(TestEvaluationScore, is_feasibility_improvable) {
    solution::EvaluationScore score;
    EXPECT_FALSE(score.is_feasibility_improvable());

    score.flags = solution::EvaluationScore::FLAG_FEASIBILITY_IMPROVABLE;
    EXPECT_FALSE(score.is_feasible());
    EXPECT_FALSE(score.is_objective_improvable());
    EXPECT_TRUE(score.is_feasibility_improvable());
    EXPECT_TRUE(score.is_improvable());
}

/*****************************************************************************/
TEST_F(TestEvaluationScore, is_improvable) {
    solution::EvaluationScore score;
    EXPECT_FALSE(score.is_improvable());

    score.flags = solution::EvaluationScore::FLAG_IMPROVABLE;
    EXPECT_TRUE(score.is_objective_improvable());
    EXPECT_TRUE(score.is_feasibility_improvable());
    EXPECT_TRUE(score.is_improvable());

    score.flags = solution::EvaluationScore::FLAG_FEASIBLE |
                  solution::EvaluationScore::FLAG_OBJECTIVE_IMPROVABLE;
    EXPECT_TRUE(score.is_feasible());
    EXPECT_TRUE(score.is_improvable());
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

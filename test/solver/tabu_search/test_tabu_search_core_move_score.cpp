/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::tabu_search::core;

/*****************************************************************************/
class TestTabuSearchCoreMoveScore : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveScore, initialize) {
    TabuSearchCoreMoveScore score;

    EXPECT_FALSE(score.is_permissible);
    EXPECT_DOUBLE_EQ(score.frequency_penalty, 0.0);
    EXPECT_DOUBLE_EQ(score.lagrangian_penalty, 0.0);
}

/*****************************************************************************/
class TestTabuSearchCoreMoveSelectionResult : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveSelectionResult, initialize) {
    TabuSearchCoreMoveSelectionResult result;

    EXPECT_EQ(0, result.selected_move_index);
    EXPECT_FALSE(result.is_aspirated);
    EXPECT_FALSE(result.has_permissible);
    EXPECT_DOUBLE_EQ(-1.0, result.cache_hit_rate);
    EXPECT_FALSE(result.selected_solution_score.is_feasible);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
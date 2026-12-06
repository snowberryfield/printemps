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
class TestQLearningAction : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestQLearningAction, initialize) {
    utility::q_learning::Action<int, int> action;
    EXPECT_EQ(nullptr, action.state_ptr);
    EXPECT_DOUBLE_EQ(0.0, action.q_value);

    utility::q_learning::Action<int, int> action_with_body(42);
    EXPECT_EQ(nullptr, action_with_body.state_ptr);
    EXPECT_EQ(42, action_with_body.body);
    EXPECT_DOUBLE_EQ(0.0, action_with_body.q_value);

    action_with_body.q_value = 3.5;
    action_with_body.initialize();
    EXPECT_EQ(nullptr, action_with_body.state_ptr);
    EXPECT_DOUBLE_EQ(0.0, action_with_body.q_value);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

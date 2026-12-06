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
class TestQLearningState : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestQLearningState, initialize) {
    utility::q_learning::State<int, int> state;
    EXPECT_EQ(nullptr, state.learner_ptr);
    EXPECT_TRUE(state.actions.empty());
    EXPECT_EQ(nullptr, state.best_action_ptr);

    utility::q_learning::State<int, int> state_with_body(7);
    EXPECT_EQ(7, state_with_body.body);
    EXPECT_EQ(nullptr, state_with_body.learner_ptr);
}

/*****************************************************************************/
TEST_F(TestQLearningState, update_best_action) {
    utility::q_learning::State<int, int> state(1);
    state.add_action(10).add_action(20).add_action(30);
    state.actions[0].q_value = 1.0;
    state.actions[1].q_value = 5.0;
    state.actions[2].q_value = 2.0;

    state.update_best_action();
    EXPECT_EQ(&state.actions[1], state.best_action_ptr);
}

/*****************************************************************************/
TEST_F(TestQLearningState, observe) {
    utility::q_learning::Learner<int, int> learner;
    learner.add_state(0).add_action(100).add_action(200);
    learner.setup();

    learner.states()[0].observe(10.0, 0.5, 0.9);
    EXPECT_DOUBLE_EQ(5.0, learner.states()[0].actions[0].q_value);
    EXPECT_EQ(&learner.states()[0].actions[0],
              learner.states()[0].best_action_ptr);
}

/*****************************************************************************/
TEST_F(TestQLearningState, add_action) {
    utility::q_learning::State<int, int> state(1);
    state.add_action(10).add_action(20);
    EXPECT_EQ(2u, state.actions.size());
    EXPECT_EQ(10, state.actions[0].body);
    EXPECT_EQ(20, state.actions[1].body);
    EXPECT_EQ(&state, state.actions[0].state_ptr);
    EXPECT_EQ(&state, state.actions[1].state_ptr);
}

/*****************************************************************************/
TEST_F(TestQLearningState, epsilon_greedy_selected_action_ptr) {
    utility::q_learning::State<int, int> state(1);
    state.add_action(10).add_action(20);
    state.actions[0].q_value = 1.0;
    state.actions[1].q_value = 5.0;
    state.update_best_action();

    std::mt19937 generator(0);
    /// With ratio = 1.0, always selects best_action_ptr
    for (int i = 0; i < 10; i++) {
        EXPECT_EQ(&state.actions[1],
                  state.epsilon_greedy_selected_action_ptr(1.0, &generator));
    }

    /// With ratio = 0.0, explores actions
    int count_first  = 0;
    int count_second = 0;
    for (int i = 0; i < 20; i++) {
        auto* selected_ptr =
            state.epsilon_greedy_selected_action_ptr(0.0, &generator);
        if (selected_ptr == &state.actions[0]) {
            count_first++;
        } else if (selected_ptr == &state.actions[1]) {
            count_second++;
        }
    }
    EXPECT_GT(count_first, 0);
    EXPECT_GT(count_second, 0);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

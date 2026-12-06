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
class TestQLearningLearner : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestQLearningLearner, set_seed) {
    utility::q_learning::Learner<int, int> learner_first;
    learner_first.add_state(0).add_action(1).add_action(2).add_action(3);
    learner_first.setup();
    learner_first.set_seed(1);

    utility::q_learning::Learner<int, int> learner_second;
    learner_second.add_state(0).add_action(1).add_action(2).add_action(3);
    learner_second.setup();
    learner_second.set_seed(static_cast<unsigned int>(1));

    for (int i = 0; i < 10; i++) {
        EXPECT_EQ(learner_first.epsilon_greedy_selected_action(0.0).body,
                  learner_second.epsilon_greedy_selected_action(0.0).body);
    }
}

/*****************************************************************************/
TEST_F(TestQLearningLearner, initialize) {
    utility::q_learning::Learner<int, int> learner;
    EXPECT_TRUE(learner.states().empty());

    learner.add_state(0).add_action(1);
    EXPECT_EQ(1u, learner.states().size());

    learner.initialize();
    EXPECT_TRUE(learner.states().empty());
}

/*****************************************************************************/
TEST_F(TestQLearningLearner, add_states) {
    utility::q_learning::State<int, int> state_first(1);
    state_first.add_action(10);
    utility::q_learning::State<int, int> state_second(2);
    state_second.add_action(20);

    utility::q_learning::Learner<int, int> learner;
    learner.add_states({state_first, state_second});
    EXPECT_EQ(2u, learner.states().size());
    EXPECT_EQ(&learner, learner.states()[0].learner_ptr);
    EXPECT_EQ(&learner, learner.states()[1].learner_ptr);
}

/*****************************************************************************/
TEST_F(TestQLearningLearner, setup) {
    utility::q_learning::Learner<int, int> learner;
    learner.add_state(10).add_action(100).add_action(200);
    learner.setup();

    EXPECT_EQ(10, learner.current_state().body);
    EXPECT_EQ(100, learner.current_action().body);
    EXPECT_NE(nullptr, learner.states()[0].best_action_ptr);
}

/*****************************************************************************/
TEST_F(TestQLearningLearner, add_state) {
    utility::q_learning::Learner<int, int> learner;
    auto&                                  state = learner.add_state(42);
    EXPECT_EQ(1u, learner.states().size());
    EXPECT_EQ(42, state.body);
    EXPECT_EQ(&learner, state.learner_ptr);
}

/*****************************************************************************/
TEST_F(TestQLearningLearner, states) {
    /// This test is covered by add_state().
}

/*****************************************************************************/
TEST_F(TestQLearningLearner, current_state) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestQLearningLearner, current_action) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestQLearningLearner, epsilon_greedy_selected_action) {
    utility::q_learning::Learner<int, int> learner;
    learner.add_state(0).add_action(10).add_action(20);
    learner.states()[0].actions[1].q_value = 5.0;
    learner.setup();

    const auto& ACTION = learner.epsilon_greedy_selected_action(1.0);
    EXPECT_EQ(20, ACTION.body);
    EXPECT_EQ(20, learner.current_action().body);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

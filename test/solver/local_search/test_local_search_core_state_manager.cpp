/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::local_search::core;

/*****************************************************************************/
class TestLocalSearchCoreStateManager : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, constructor) {
    LocalSearchCoreStateManager<int, double> default_manager;
    EXPECT_EQ(0, default_manager.state().iteration);

    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.minimize(2 * x(0) + 3 * x(1));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);
    model.updater().update();

    solver::GlobalState<int, double> global_state;
    global_state.model_ptr = &model;
    global_state.memory.setup(&model);
    LocalSearchCoreStateManager<int, double> manager(&model, &global_state,
                                                     option);
    EXPECT_EQ(0, manager.state().iteration);
}

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, initialize) {
    LocalSearchCoreStateManager<int, double> manager;
    manager.next_iteration();
    manager.initialize();
    EXPECT_EQ(0, manager.state().iteration);
    EXPECT_DOUBLE_EQ(0.0, manager.state().elapsed_time);
}

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, setup) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    x(0)             = 1;
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.minimize(2 * x(0) + 3 * x(1));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);
    model.updater().update();

    solver::GlobalState<int, double> global_state;
    global_state.model_ptr = &model;
    global_state.memory.setup(&model);
    LocalSearchCoreStateManager<int, double> manager;
    manager.setup(&model, &global_state, option);

    EXPECT_TRUE(manager.state().current_solution_score.is_feasible);
    EXPECT_DOUBLE_EQ(2.0, manager.state().current_solution_score.objective);
}

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, update) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    x(0)             = 1;
    x(1)             = 1;
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.minimize(2 * x(0) + 3 * x(1));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);
    model.updater().update();

    solver::GlobalState<int, double> global_state;
    global_state.model_ptr = &model;
    global_state.memory.setup(&model);
    LocalSearchCoreStateManager<int, double> manager(&model, &global_state,
                                                     option);

    neighborhood::Move<int, double> move;
    solution::SolutionScore         score;
    score.is_feasible                = true;
    score.objective                  = 2.0;
    score.local_augmented_objective  = 2.0;
    score.global_augmented_objective = 2.0;

    manager.update(&move, 1, true, score);
    EXPECT_EQ(1, manager.state().number_of_performed_moves);
    EXPECT_TRUE(manager.state().is_found_improving_solution);
    EXPECT_DOUBLE_EQ(2.0, manager.state().current_solution_score.objective);
    EXPECT_DOUBLE_EQ(5.0, manager.state().previous_solution_score.objective);
}

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, update_move) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, update_solution_score) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, update_update_status) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, set_number_of_moves) {
    LocalSearchCoreStateManager<int, double> manager;
    manager.set_number_of_moves(12);
    EXPECT_EQ(12, manager.state().number_of_moves);
}

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, update_number_of_performed_moves) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, update_is_found_improving_solution) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, set_termination_status) {
    LocalSearchCoreStateManager<int, double> manager;
    manager.set_termination_status(
        LocalSearchCoreTerminationStatus::LOCAL_OPTIMAL);
    EXPECT_EQ(LocalSearchCoreTerminationStatus::LOCAL_OPTIMAL,
              manager.state().termination_status);
}

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, set_elapsed_time) {
    LocalSearchCoreStateManager<int, double> manager;
    manager.set_elapsed_time(0.75);
    EXPECT_DOUBLE_EQ(0.75, manager.state().elapsed_time);
}

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, reset_iteration) {
    LocalSearchCoreStateManager<int, double> manager;
    manager.next_iteration();
    manager.next_iteration();
    EXPECT_EQ(2, manager.state().iteration);

    manager.reset_iteration();
    EXPECT_EQ(0, manager.state().iteration);
}

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, next_iteration) {
    /// This test is covered by reset_iteration().
}

/*****************************************************************************/
TEST_F(TestLocalSearchCoreStateManager, state) {
    /// This test is covered by setup() and set_number_of_moves().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

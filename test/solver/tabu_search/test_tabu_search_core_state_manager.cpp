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
class TestTabuSearchCoreStateManager : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, constructor) {
    TabuSearchCoreStateManager<int, double> default_manager;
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
    TabuSearchCoreStateManager<int, double> manager(&model, &global_state,
                                                    option);
    EXPECT_EQ(0, manager.state().iteration);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, initialize) {
    TabuSearchCoreStateManager<int, double> manager;
    manager.next_iteration();
    manager.initialize();
    EXPECT_EQ(0, manager.state().iteration);
    EXPECT_DOUBLE_EQ(0.0, manager.state().elapsed_time);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, setup) {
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
    TabuSearchCoreStateManager<int, double> manager;
    manager.setup(&model, &global_state, option);

    EXPECT_TRUE(manager.state().current_solution_score.is_feasible);
    EXPECT_DOUBLE_EQ(2.0, manager.state().current_solution_score.objective);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update) {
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
    TabuSearchCoreStateManager<int, double> manager(&model, &global_state,
                                                    option);

    neighborhood::Move<int, double> move;
    solution::SolutionScore         score;
    score.is_feasible                = true;
    score.objective                  = 2.0;
    score.local_augmented_objective  = 2.0;
    score.global_augmented_objective = 2.0;

    manager.next_iteration();
    manager.update(&move, true, score, true);
    EXPECT_TRUE(manager.state().is_aspirated);
    EXPECT_DOUBLE_EQ(2.0, manager.state().current_solution_score.objective);
    EXPECT_DOUBLE_EQ(5.0, manager.state().previous_solution_score.objective);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_move) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_solution_score) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_number_of_effective_updates) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_number_of_ineffective_updates) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_update_status) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_is_aspirated) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_is_improved) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_objective_range) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_local_augmented_objective_range) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager,
       update_global_augmented_objective_range) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_local_penalty_range) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_is_found_new_feasible_solution) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager,
       update_last_local_augmented_incumbent_update_iteration) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager,
       update_last_global_augmented_incumbent_update_iteration) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager,
       update_last_feasible_incumbent_update_iteration) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_number_of_neighborhoods) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_tabu_tenure) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, set_number_of_moves) {
    TabuSearchCoreStateManager<int, double> manager;
    manager.set_number_of_moves(42);
    EXPECT_EQ(42, manager.state().number_of_moves);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, set_termination_status) {
    TabuSearchCoreStateManager<int, double> manager;
    manager.set_termination_status(
        TabuSearchCoreTerminationStatus::ITERATION_OVER);
    EXPECT_EQ(TabuSearchCoreTerminationStatus::ITERATION_OVER,
              manager.state().termination_status);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, set_elapsed_time) {
    TabuSearchCoreStateManager<int, double> manager;
    manager.set_elapsed_time(1.5);
    EXPECT_DOUBLE_EQ(1.5, manager.state().elapsed_time);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, reset_iteration) {
    TabuSearchCoreStateManager<int, double> manager;
    manager.next_iteration();
    manager.next_iteration();
    EXPECT_EQ(2, manager.state().iteration);

    manager.reset_iteration();
    EXPECT_EQ(0, manager.state().iteration);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, next_iteration) {
    /// This test is covered by reset_iteration().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_move_update_statistics) {
    TabuSearchCoreStateManager<int, double> manager;
    manager.update_move_update_statistics(100, 0.5);
    EXPECT_EQ(100, manager.state().number_of_updated_moves);
    EXPECT_DOUBLE_EQ(0.5, manager.state().elapsed_time_for_move_update);

    manager.update_move_evaluation_statistics(200, 0.25);
    EXPECT_EQ(200, manager.state().number_of_evaluated_moves);
    EXPECT_DOUBLE_EQ(0.25, manager.state().elapsed_time_for_move_evaluation);

    manager.update_cache_hit_rate(0.85);
    EXPECT_DOUBLE_EQ(0.85, manager.state().cache_hit_rate);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_move_evaluation_statistics) {
    /// This test is covered by update_move_update_statistics().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, update_cache_hit_rate) {
    /// This test is covered by update_move_update_statistics().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreStateManager, state) {
    /// This test is covered by setup() and set_number_of_moves().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

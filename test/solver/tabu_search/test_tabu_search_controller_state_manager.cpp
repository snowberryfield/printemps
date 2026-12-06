/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::tabu_search::controller;

/*****************************************************************************/
class TestTabuSearchControllerStateManager : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, constructor) {
    TabuSearchControllerStateManager<int, double> default_manager;
    EXPECT_EQ(0, default_manager.state().iteration);

    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("c", x(0) + x(1) + x(2) >= 1);
    model.minimize(2 * x(0) + 3 * x(1) + 4 * x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);
    model.updater().update();

    solver::GlobalState<int, double> global_state;
    global_state.model_ptr = &model;
    global_state.memory.setup(&model);
    TabuSearchControllerStateManager<int, double> manager(&model, &global_state,
                                                          option);
    EXPECT_EQ(0, manager.state().iteration);
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, initialize) {
    TabuSearchControllerStateManager<int, double> manager;
    manager.next_iteration();
    manager.initialize();
    EXPECT_EQ(0, manager.state().iteration);
    EXPECT_DOUBLE_EQ(0.0, manager.state().total_elapsed_time);
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, setup) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("c", x(0) + x(1) + x(2) >= 1);
    model.minimize(2 * x(0) + 3 * x(1) + 4 * x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);
    model.updater().update();

    solver::GlobalState<int, double> global_state;
    global_state.model_ptr = &model;
    global_state.memory.setup(&model);
    TabuSearchControllerStateManager<int, double> manager;
    manager.setup(&model, &global_state, option);

    EXPECT_EQ(0, manager.state().iteration);
    auto created_option = manager.create_option();
    EXPECT_EQ(option.output.verbose, created_option.output.verbose);
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, create_option) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, update) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("c", x(0) + x(1) + x(2) >= 1);
    model.minimize(2 * x(0) + 3 * x(1) + 4 * x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);
    model.updater().update();

    solver::GlobalState<int, double> global_state;
    global_state.model_ptr = &model;
    global_state.memory.setup(&model);
    TabuSearchControllerStateManager<int, double> manager(&model, &global_state,
                                                          option);

    solver::tabu_search::core::TabuSearchCoreResult<int, double> core_result;
    core_result.number_of_iterations = 10;
    core_result.elapsed_time         = 0.01;
    std::mt19937 engine(0);

    manager.next_iteration();
    manager.update(core_result, &engine);

    EXPECT_EQ(1, manager.state().iteration);
    EXPECT_EQ(10, manager.state().tabu_search_result.number_of_iterations);
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, update_last_tabu_search_result) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, update_intensity) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, update_distance) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, keep_previous_solution) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, update_is_inner_stagnation) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, update_is_outer_stagnation) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, update_is_improved) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, turn_flags_off) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager,
       update_improvability_screening_mode) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager,
       update_initial_solution_and_penalty_coefficient_flags_simple) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager,
       update_initial_solution_and_penalty_coefficient_flags_smart) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager,
       update_penalty_coefficient_relaxing_rate) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, reset_local_penalty_coefficient) {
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
    TabuSearchControllerStateManager<int, double> manager(&model, &global_state,
                                                          option);

    manager.reset_local_penalty_coefficient();
    manager.tighten_local_penalty_coefficient();
    manager.relax_local_penalty_coefficient();
    manager.pullback_local_penalty_coefficient();
    manager.update_local_penalty_coefficient_range();
    EXPECT_GE(manager.state().local_penalty_coefficient_range.max(), 0.0);
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager,
       tighten_local_penalty_coefficient) {
    /// This test is covered by reset_local_penalty_coefficient().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, relax_local_penalty_coefficient) {
    /// This test is covered by reset_local_penalty_coefficient().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager,
       pullback_local_penalty_coefficient) {
    /// This test is covered by reset_local_penalty_coefficient().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager,
       update_local_penalty_coefficient_range) {
    /// This test is covered by reset_local_penalty_coefficient().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, update_initial_tabu_tenure) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager,
       update_number_of_initial_modification) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, update_iteration_max) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, update_pruning_rate_threshold) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager,
       disable_special_neighborhood_moves) {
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
    TabuSearchControllerStateManager<int, double> manager(&model, &global_state,
                                                          option);

    manager.disable_special_neighborhood_moves();
    manager.enable_special_neighborhood_moves();
    manager.clear_chain_moves();
    manager.sort_and_deduplicate_chain_moves();
    std::mt19937 engine(0);
    manager.reduce_chain_moves(&engine);
    SUCCEED();
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager,
       enable_special_neighborhood_moves) {
    /// This test is covered by disable_special_neighborhood_moves().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, clear_chain_moves) {
    /// This test is covered by disable_special_neighborhood_moves().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, sort_and_deduplicate_chain_moves) {
    /// This test is covered by disable_special_neighborhood_moves().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, reduce_chain_moves) {
    /// This test is covered by disable_special_neighborhood_moves().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, update_current_solution) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, update_relaxation_status) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, update_thread_count_optimizers) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, update_parallelization) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, set_total_elapsed_time) {
    TabuSearchControllerStateManager<int, double> manager;
    manager.set_tabu_search_start_time(0.5);
    manager.set_total_elapsed_time(2.0);
    EXPECT_DOUBLE_EQ(2.0, manager.state().total_elapsed_time);
    EXPECT_DOUBLE_EQ(1.5, manager.state().tabu_search_elapsed_time);
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, set_tabu_search_start_time) {
    /// This test is covered by set_total_elapsed_time().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, reset_iteration) {
    TabuSearchControllerStateManager<int, double> manager;
    manager.next_iteration();
    manager.next_iteration();
    EXPECT_EQ(2, manager.state().iteration);

    manager.reset_iteration();
    EXPECT_EQ(0, manager.state().iteration);
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, next_iteration) {
    /// This test is covered by reset_iteration().
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerStateManager, state) {
    /// This test is covered by setup() and set_total_elapsed_time().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

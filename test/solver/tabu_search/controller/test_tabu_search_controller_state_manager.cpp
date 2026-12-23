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
TEST(TestTabuSearchControllerStateManager, constructor) {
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
TEST(TestTabuSearchControllerStateManager, initialize) {
    TabuSearchControllerStateManager<int, double> manager;
    manager.next_iteration();
    manager.initialize();
    EXPECT_EQ(0, manager.state().iteration);
    EXPECT_DOUBLE_EQ(0.0, manager.state().total_elapsed_time);
}

/*****************************************************************************/
TEST(TestTabuSearchControllerStateManager, setup) {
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
TEST(TestTabuSearchControllerStateManager, update) {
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

    solver::tabu_search::core::TabuSearchCoreResult core_result;
    core_result.number_of_iterations = 10;
    core_result.elapsed_time         = 0.01;
    std::mt19937 engine(0);

    manager.next_iteration();
    manager.update(core_result, &engine);

    EXPECT_EQ(1, manager.state().iteration);
    EXPECT_EQ(
        10,
        manager.state().observation.tabu_search_result.number_of_iterations);
}

/*****************************************************************************/
TEST(TestTabuSearchControllerStateManager, set_total_elapsed_time) {
    TabuSearchControllerStateManager<int, double> manager;
    manager.set_tabu_search_start_time(0.5);
    manager.set_total_elapsed_time(2.0);
    EXPECT_DOUBLE_EQ(2.0, manager.state().total_elapsed_time);
    EXPECT_DOUBLE_EQ(1.5, manager.state().tabu_search_elapsed_time);
}

/*****************************************************************************/
TEST(TestTabuSearchControllerStateManager, reset_iteration) {
    TabuSearchControllerStateManager<int, double> manager;
    manager.next_iteration();
    manager.next_iteration();
    EXPECT_EQ(2, manager.state().iteration);

    manager.reset_iteration();
    EXPECT_EQ(0, manager.state().iteration);
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

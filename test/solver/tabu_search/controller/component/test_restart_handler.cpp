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
TEST(TestTabuSearchControllerRestartHandler, update_current_solution) {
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

    component::RestartHandler<int, double> handler;
    component::RestartState<int, double>   state;
    handler.setup(&global_state, &state);

    component::Strategy strategy;
    strategy.initial_solution_mode = component::InitialSolutionMode::Local;
    strategy.penalty_coefficient_update_mode =
        component::PenaltyCoefficientUpdateMode::Tighten;
    strategy.is_restarted = true;

    handler.update_current_solution(strategy, &state);
    EXPECT_EQ(1, state.restart_count);
    EXPECT_EQ(1, state.employing_local_solution_count_after_relaxation);

    // Global mode increments global employing count
    strategy.initial_solution_mode = component::InitialSolutionMode::Global;
    strategy.is_restarted          = false;
    handler.update_current_solution(strategy, &state);
    EXPECT_EQ(1, state.employing_global_solution_count_after_relaxation);

    // Previous mode increments previous employing count
    strategy.initial_solution_mode = component::InitialSolutionMode::Previous;
    handler.update_current_solution(strategy, &state);
    EXPECT_EQ(1, state.employing_previous_solution_count_after_relaxation);

    // Pending mode does not increment employing counts
    strategy.initial_solution_mode = component::InitialSolutionMode::Pending;
    handler.update_current_solution(strategy, &state);
    EXPECT_EQ(1, state.employing_previous_solution_count_after_relaxation);

    // Relax should reset employing counts after relaxation
    strategy.initial_solution_mode = component::InitialSolutionMode::Local;
    strategy.penalty_coefficient_update_mode =
        component::PenaltyCoefficientUpdateMode::Relax;
    handler.update_current_solution(strategy, &state);
    EXPECT_EQ(1, state.restart_count);
    EXPECT_EQ(0, state.employing_local_solution_count_after_relaxation);
    EXPECT_EQ(0, state.employing_global_solution_count_after_relaxation);
    EXPECT_EQ(0, state.employing_previous_solution_count_after_relaxation);

    // Invalid mode throws std::logic_error
    strategy.initial_solution_mode =
        static_cast<component::InitialSolutionMode>(999);
    EXPECT_THROW(handler.update_current_solution(strategy, &state),
                 std::logic_error);
}

/*****************************************************************************/
TEST(TestTabuSearchControllerRestartHandler, update_reference_solutions) {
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
    global_state.incumbent_holder.setup(&model);

    x(0) = 1;
    x(1) = 0;
    model.updater().update();
    global_state.incumbent_holder.try_update_incumbent(
        &model, model.evaluator().evaluate({}));

    component::RestartHandler<int, double> handler;
    component::RestartState<int, double>   state;
    handler.setup(&global_state, &state);

    state.current_solution.objective = 7.0;
    component::Observation observation;
    observation.is_global_augmented_incumbent_updated = false;

    // Diversify mode updates pending_solution to local augmented incumbent
    handler.update_reference_solutions(
        observation, component::SearchMode::Diversify, &state);
    EXPECT_DOUBLE_EQ(2.0, state.pending_solution.objective);
    EXPECT_DOUBLE_EQ(7.0, state.previous_solution.objective);

    // Global augmented incumbent update syncs global and pending solutions
    observation.is_global_augmented_incumbent_updated = true;
    handler.update_reference_solutions(
        observation, component::SearchMode::Intensify, &state);
    EXPECT_DOUBLE_EQ(2.0, state.global_augmented_incumbent_solution.objective);
    EXPECT_DOUBLE_EQ(2.0, state.pending_solution.objective);
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

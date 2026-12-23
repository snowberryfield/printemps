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
TEST(TestTabuSearchControllerStrategySelector, select) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("c", x(0) + x(1) + x(2) >= 1);
    model.minimize(2 * x(0) + 3 * x(1) + 4 * x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.tabu_search.restart_mode = option::tabu_search_restart_mode::Smart;
    model.builder().build(option, false);
    model.updater().update();

    solver::GlobalState<int, double> global_state;
    global_state.model_ptr = &model;
    global_state.memory.setup(&model);

    component::StrategySelector<int, double> selector;
    component::Strategy                      strategy;
    selector.setup(&global_state, option, &strategy);

    // Case 1: Global augmented incumbent updated -> Global + Relax
    {
        component::Observation observation;
        observation.is_global_augmented_incumbent_updated = true;
        const auto SELECTED =
            selector.select(observation, 0, component::SearchMode::Intensify);
        EXPECT_EQ(component::InitialSolutionMode::Global,
                  SELECTED.initial_solution_mode);
        EXPECT_EQ(component::PenaltyCoefficientUpdateMode::Relax,
                  SELECTED.penalty_coefficient_update_mode);
        EXPECT_FALSE(SELECTED.is_restarted);
        EXPECT_FALSE(SELECTED.is_enabled_forcibly_initial_modification);
    }

    // Case 2: Stagnation (is_not_updated) with restart_count % 4 == 0 ->
    // Pending + Diversify + Relax + is_restarted
    {
        component::Observation observation;
        observation.is_not_updated = true;
        const auto SELECTED =
            selector.select(observation, 0, component::SearchMode::Intensify);
        EXPECT_EQ(component::InitialSolutionMode::Pending,
                  SELECTED.initial_solution_mode);
        EXPECT_EQ(component::SearchMode::Diversify, SELECTED.search_mode);
        EXPECT_EQ(component::PenaltyCoefficientUpdateMode::Relax,
                  SELECTED.penalty_coefficient_update_mode);
        EXPECT_TRUE(SELECTED.is_restarted);
        EXPECT_FALSE(SELECTED.is_enabled_forcibly_initial_modification);
    }

    // Case 3: Stagnation (is_not_updated) with restart_count % 4 != 0 ->
    // Global + Intensify + Relax + forcibly_initial_modification + is_restarted
    {
        component::Observation observation;
        observation.is_not_updated = true;
        const auto SELECTED =
            selector.select(observation, 1, component::SearchMode::Diversify);
        EXPECT_EQ(component::InitialSolutionMode::Global,
                  SELECTED.initial_solution_mode);
        EXPECT_EQ(component::SearchMode::Intensify, SELECTED.search_mode);
        EXPECT_EQ(component::PenaltyCoefficientUpdateMode::Relax,
                  SELECTED.penalty_coefficient_update_mode);
        EXPECT_TRUE(SELECTED.is_restarted);
        EXPECT_TRUE(SELECTED.is_enabled_forcibly_initial_modification);
    }

    // Case 4: Infeasible local incumbent with positive gap & range -> Tighten,
    // and inner+outer stagnation -> Reset
    {
        global_state.incumbent_holder.setup(&model);
        x(0) = 1;
        x(1) = 0;
        x(2) = 0;
        model.updater().update();
        global_state.incumbent_holder.try_update_incumbent(
            &model, model.evaluator().evaluate({}));

        global_state.incumbent_holder.reset_local_augmented_incumbent();
        model.reference()
            .constraint.enabled_constraint_ptrs.front()
            ->local_penalty_coefficient_greater() = 0.5;
        x(0)                                      = 0;
        model.updater().update();
        global_state.incumbent_holder.try_update_incumbent(
            &model, model.evaluator().evaluate({}));

        component::Observation observation;
        observation.tabu_search_result.global_augmented_objective_range = 10.0;
        observation.is_improved                                         = false;

        // Feasible already found, not improved -> Previous + forcibly modified
        // + Tighten
        const auto SELECTED_TIGHTEN =
            selector.select(observation, 1, component::SearchMode::Intensify);
        EXPECT_EQ(component::InitialSolutionMode::Previous,
                  SELECTED_TIGHTEN.initial_solution_mode);
        EXPECT_TRUE(SELECTED_TIGHTEN.is_enabled_forcibly_initial_modification);
        EXPECT_EQ(component::PenaltyCoefficientUpdateMode::Tighten,
                  SELECTED_TIGHTEN.penalty_coefficient_update_mode);

        // With inner & outer stagnation -> Reset
        observation.is_inner_stagnation = true;
        observation.is_outer_stagnation = true;
        const auto SELECTED_RESET =
            selector.select(observation, 1, component::SearchMode::Intensify);
        EXPECT_EQ(component::PenaltyCoefficientUpdateMode::Reset,
                  SELECTED_RESET.penalty_coefficient_update_mode);
    }

    // Case 5: Simple restart mode (select_simple)
    {
        option.tabu_search.restart_mode =
            option::tabu_search_restart_mode::Simple;
        selector.setup(&global_state, option, &strategy);

        component::Observation observation;
        observation.tabu_search_result.global_augmented_objective_range = 10.0;
        const auto SELECTED_TIGHTEN =
            selector.select(observation, 0, component::SearchMode::Intensify);
        EXPECT_EQ(component::InitialSolutionMode::Local,
                  SELECTED_TIGHTEN.initial_solution_mode);
        EXPECT_EQ(component::PenaltyCoefficientUpdateMode::Tighten,
                  SELECTED_TIGHTEN.penalty_coefficient_update_mode);

        observation.tabu_search_result.global_augmented_objective_range = 0.0;
        const auto SELECTED_RELAX =
            selector.select(observation, 0, component::SearchMode::Intensify);
        EXPECT_EQ(component::PenaltyCoefficientUpdateMode::Relax,
                  SELECTED_RELAX.penalty_coefficient_update_mode);
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

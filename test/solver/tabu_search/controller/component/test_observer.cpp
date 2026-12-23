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
class TestTabuSearchControllerObserver : public ::testing::Test {
   protected:
    model::IPModel                   m_model;
    solver::GlobalState<int, double> m_global_state;
    option::Option                   m_option;

    void SetUp(void) override {
        m_model.initialize();
        auto& x = m_model.create_variables("x", 3, 0, 1);
        m_model.create_constraint("c", x(0) + x(1) + x(2) >= 1);
        m_model.minimize(2 * x(0) + 3 * x(1) + 4 * x(2));

        m_option.initialize();
        m_option.output.verbose                 = option::verbose::Off;
        m_option.preprocess.is_enabled_presolve = false;
        m_model.builder().build(m_option, false);
        m_model.updater().update();

        m_global_state.initialize();
        m_global_state.model_ptr = &m_model;
        m_global_state.memory.setup(&m_model);
    }
};

/*****************************************************************************/
/// Covers: constructor, initialize(), setup()
TEST_F(TestTabuSearchControllerObserver, setup) {
    component::Observer<int, double> observer;
    component::Observation           observation;
    observer.setup(&m_global_state, m_option, &observation);

    EXPECT_DOUBLE_EQ(0.0, observation.previous_primal_intensity);
    EXPECT_DOUBLE_EQ(0.0, observation.previous_dual_intensity);
    EXPECT_EQ(0, observation.total_number_of_inner_iterations);
    EXPECT_EQ(0, observation.total_number_of_evaluated_moves);
    EXPECT_FALSE(observation.is_global_augmented_incumbent_updated);
}

/*****************************************************************************/
/// Covers: update(), update_distance(), update_last_tabu_search_result(),
/// update_intensity(), update_is_improved(), update_is_inner_stagnation(),
/// update_is_outer_stagnation()
TEST_F(TestTabuSearchControllerObserver, update) {
    component::Observer<int, double> observer;
    component::Observation           observation;
    m_option.penalty.inner_stagnation_threshold = 2;
    m_option.penalty.outer_stagnation_threshold = 1;
    observer.setup(&m_global_state, m_option, &observation);

    const auto CURRENT_SOLUTION =
        m_global_state.incumbent_holder
            .global_augmented_incumbent_sparse_solution(false);
    const auto GLOBAL_SOLUTION = CURRENT_SOLUTION;

    // Case 1: No update with stagnation thresholds exceeded
    {
        solver::tabu_search::core::TabuSearchCoreResult core_result;
        core_result.number_of_iterations      = 10;
        core_result.number_of_evaluated_moves = 50;
        core_result.total_update_status =
            solution::IncumbentHolderConstant::STATUS_NOT_UPDATED;

        observer.update(core_result, 2.0, CURRENT_SOLUTION, GLOBAL_SOLUTION, 3,
                        &observation);

        EXPECT_TRUE(observation.is_not_updated);
        EXPECT_FALSE(observation.is_global_augmented_incumbent_updated);
        EXPECT_EQ(10, observation.total_number_of_inner_iterations);
        EXPECT_EQ(50, observation.total_number_of_evaluated_moves);
        EXPECT_DOUBLE_EQ(5.0, observation.averaged_inner_iteration_speed);
        EXPECT_DOUBLE_EQ(25.0, observation.averaged_move_evaluation_speed);
        EXPECT_EQ(
            1, observation.iteration_after_global_augmented_incumbent_update);
        EXPECT_TRUE(observation.is_inner_stagnation);
        EXPECT_TRUE(observation.is_outer_stagnation);
        EXPECT_EQ(0, observation.distance_from_current_solution);
        EXPECT_EQ(0, observation.distance_from_global_solution);
    }

    // Case 2: Global augmented and feasible incumbent updated + improvement
    // detection and non-zero distance
    {
        auto reference_solution            = CURRENT_SOLUTION;
        reference_solution.objective       = 100.0;
        reference_solution.total_violation = 5.0;

        solver::tabu_search::core::TabuSearchCoreResult core_result;
        core_result.number_of_iterations      = 20;
        core_result.number_of_evaluated_moves = 100;
        core_result.total_update_status =
            solution::IncumbentHolderConstant::
                STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE |
            solution::IncumbentHolderConstant::STATUS_FEASIBLE_INCUMBENT_UPDATE;

        observer.update(core_result, 3.0, reference_solution, GLOBAL_SOLUTION,
                        0, &observation);

        EXPECT_FALSE(observation.is_not_updated);
        EXPECT_TRUE(observation.is_global_augmented_incumbent_updated);
        EXPECT_TRUE(observation.current_is_feasible_incumbent_updated);
        EXPECT_FALSE(observation.previous_is_feasible_incumbent_updated);
        EXPECT_TRUE(observation.is_objective_improved);
        EXPECT_TRUE(observation.is_feasibility_improved);
        EXPECT_TRUE(observation.is_improved);
        EXPECT_EQ(
            0, observation.iteration_after_global_augmented_incumbent_update);
        EXPECT_FALSE(observation.is_outer_stagnation);
        EXPECT_FALSE(observation.is_inner_stagnation);
        EXPECT_EQ(30, observation.total_number_of_inner_iterations);
        EXPECT_EQ(150, observation.total_number_of_evaluated_moves);
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

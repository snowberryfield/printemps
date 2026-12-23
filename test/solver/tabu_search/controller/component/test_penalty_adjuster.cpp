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
class TestTabuSearchControllerPenaltyAdjuster : public ::testing::Test {
   protected:
    model::IPModel                   m_model;
    solver::GlobalState<int, double> m_global_state;
    option::Option                   m_option;

    void SetUp(void) override {
        m_model.initialize();
        auto& x = m_model.create_variables("x", 2, 0, 1);
        m_model.create_constraint("c", x(0) + x(1) >= 1);
        m_model.minimize(2 * x(0) + 3 * x(1));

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
TEST_F(TestTabuSearchControllerPenaltyAdjuster, setup) {
    component::PenaltyAdjuster<int, double> adjuster;
    component::PenaltyState                 state;
    adjuster.setup(&m_model, &m_global_state, m_option, &state);

    EXPECT_DOUBLE_EQ(m_option.penalty.penalty_coefficient_relaxing_rate,
                     state.penalty_coefficient_relaxing_rate);
    EXPECT_DOUBLE_EQ(m_option.penalty.penalty_coefficient_tightening_rate,
                     state.penalty_coefficient_tightening_rate);
    EXPECT_EQ(0, state.relaxation_count);
    EXPECT_EQ(0, state.iteration_after_relaxation);
}

/*****************************************************************************/
/// Covers: update(), relax_local_penalty_coefficient(),
/// tighten_local_penalty_coefficient(), reset_local_penalty_coefficient(),
/// pullback_local_penalty_coefficient(),
/// update_local_penalty_coefficient_range()
TEST_F(TestTabuSearchControllerPenaltyAdjuster, update) {
    m_option.penalty.penalty_coefficient_pullback_rate = 0.0;
    m_global_state.incumbent_holder.setup(&m_model);

    component::PenaltyAdjuster<int, double> adjuster;
    component::PenaltyState                 state;
    adjuster.setup(&m_model, &m_global_state, m_option, &state);

    auto* constraint_ptr =
        m_model.reference().constraint.enabled_constraint_ptrs.front();
    const double INITIAL_PENALTY = m_model.global_penalty_coefficient();
    auto&        variables       = m_model.variable_proxies().front();

    component::Observation observation;
    component::Strategy    strategy;

    // Keep: penalty coefficient remains unchanged
    {
        constraint_ptr->local_penalty_coefficient_greater() = 10.0;
        strategy.penalty_coefficient_update_mode =
            component::PenaltyCoefficientUpdateMode::Keep;
        adjuster.update(strategy, observation, 0, 0, 0, &state);
        EXPECT_DOUBLE_EQ(10.0,
                         constraint_ptr->local_penalty_coefficient_greater());
        EXPECT_DOUBLE_EQ(10.0, state.local_penalty_coefficient_range.max());
    }

    // Relax: satisfied constraint has its penalty coefficient reduced
    {
        variables(0) = 1;
        variables(1) = 0;
        m_model.updater().update();
        const auto FEASIBLE_SCORE = m_model.evaluator().evaluate({});
        m_global_state.incumbent_holder.try_update_incumbent(&m_model,
                                                             FEASIBLE_SCORE);

        constraint_ptr->local_penalty_coefficient_greater() = 10.0;
        strategy.penalty_coefficient_update_mode =
            component::PenaltyCoefficientUpdateMode::Relax;
        adjuster.update(strategy, observation, 0, 0, 0, &state);
        EXPECT_LT(constraint_ptr->local_penalty_coefficient_greater(), 10.0);
        EXPECT_GT(constraint_ptr->local_penalty_coefficient_greater(), 0.0);
        EXPECT_DOUBLE_EQ(constraint_ptr->local_penalty_coefficient_greater(),
                         state.local_penalty_coefficient_range.max());
    }

    // Tighten with zero violation: early return avoids NaN
    {
        const double BEFORE_PENALTY =
            constraint_ptr->local_penalty_coefficient_greater();
        strategy.penalty_coefficient_update_mode =
            component::PenaltyCoefficientUpdateMode::Tighten;
        adjuster.update(strategy, observation, 0, 0, 0, &state);
        EXPECT_TRUE(
            std::isfinite(constraint_ptr->local_penalty_coefficient_greater()));
        EXPECT_DOUBLE_EQ(BEFORE_PENALTY,
                         constraint_ptr->local_penalty_coefficient_greater());
    }

    // Tighten with positive violation and positive gap: penalty increases
    {
        constraint_ptr->local_penalty_coefficient_greater() = 1.0;
        m_global_state.incumbent_holder.reset_local_augmented_incumbent();
        variables(0) = 0;
        variables(1) = 0;
        m_model.updater().update();
        const auto INFEASIBLE_SCORE = m_model.evaluator().evaluate({});
        m_global_state.incumbent_holder.try_update_incumbent(&m_model,
                                                             INFEASIBLE_SCORE);

        strategy.penalty_coefficient_update_mode =
            component::PenaltyCoefficientUpdateMode::Tighten;
        adjuster.update(strategy, observation, 0, 0, 0, &state);
        EXPECT_TRUE(
            std::isfinite(constraint_ptr->local_penalty_coefficient_greater()));
        EXPECT_GT(constraint_ptr->local_penalty_coefficient_greater(), 1.0);
        EXPECT_LE(constraint_ptr->local_penalty_coefficient_greater(),
                  INITIAL_PENALTY);
    }

    // Reset: restores local penalty coefficient to global penalty coefficient
    {
        constraint_ptr->local_penalty_coefficient_greater() = 1.0;
        strategy.penalty_coefficient_update_mode =
            component::PenaltyCoefficientUpdateMode::Reset;
        adjuster.update(strategy, observation, 0, 0, 0, &state);
        EXPECT_DOUBLE_EQ(INITIAL_PENALTY,
                         constraint_ptr->local_penalty_coefficient_greater());
        EXPECT_DOUBLE_EQ(INITIAL_PENALTY,
                         state.local_penalty_coefficient_range.max());
    }
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerPenaltyAdjuster,
       update_penalty_coefficient_relaxing_rate) {
    component::PenaltyAdjuster<int, double> adjuster;
    component::PenaltyState                 state;
    adjuster.setup(&m_model, &m_global_state, m_option, &state);

    const double INITIAL_RATE = state.penalty_coefficient_relaxing_rate;

    // Case 1: Feasible incumbent updated -> revert to option rate
    {
        state.penalty_coefficient_relaxing_rate = 0.5;
        component::Observation observation;
        observation.current_is_feasible_incumbent_updated = true;
        adjuster.update_penalty_coefficient_relaxing_rate(observation, 0, 0, 0,
                                                          &state);
        EXPECT_DOUBLE_EQ(INITIAL_RATE, state.penalty_coefficient_relaxing_rate);
    }

    // Case 2: Previous solution employed frequently -> increase relaxing rate
    {
        state.penalty_coefficient_relaxing_rate = 0.5;
        component::Observation observation;
        adjuster.update_penalty_coefficient_relaxing_rate(observation, 1, 1, 5,
                                                          &state);
        EXPECT_GT(state.penalty_coefficient_relaxing_rate, 0.5);
    }
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerPenaltyAdjuster, update_relaxation_status) {
    component::PenaltyAdjuster<int, double> adjuster;
    component::PenaltyState                 state;
    adjuster.setup(&m_model, &m_global_state, m_option, &state);

    component::Observation observation;
    observation.current_primal_intensity = 0.25;
    observation.current_dual_intensity   = 0.75;

    component::Strategy strategy;
    strategy.penalty_coefficient_update_mode =
        component::PenaltyCoefficientUpdateMode::Tighten;
    adjuster.update_relaxation_status(strategy, observation, &state);
    EXPECT_EQ(1, state.iteration_after_relaxation);
    EXPECT_EQ(0, state.relaxation_count);

    strategy.penalty_coefficient_update_mode =
        component::PenaltyCoefficientUpdateMode::Relax;
    adjuster.update_relaxation_status(strategy, observation, &state);
    EXPECT_EQ(0, state.iteration_after_relaxation);
    EXPECT_EQ(1, state.relaxation_count);
    EXPECT_DOUBLE_EQ(0.25, state.current_primal_intensity_before_relaxation);
    EXPECT_DOUBLE_EQ(0.75, state.current_dual_intensity_before_relaxation);
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

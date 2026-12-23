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
class TestTabuSearchControllerOptionAdjuster : public ::testing::Test {
   protected:
    model::IPModel                   m_model;
    solver::GlobalState<int, double> m_global_state;
    option::Option                   m_option;

    void SetUp(void) override {
        m_model.initialize();
        auto& x = m_model.create_variables("x", 5, 0, 1);
        m_model.create_constraint("c", x(0) + x(1) + x(2) + x(3) + x(4) >= 1);
        m_model.minimize(x(0) + 2 * x(1) + 3 * x(2) + 4 * x(3) + 5 * x(4));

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
/// Covers: constructor, initialize(), setup(), apply_to_option()
TEST_F(TestTabuSearchControllerOptionAdjuster, apply_to_option) {
    m_option.neighborhood.improvability_screening_mode =
        option::improvability_screening_mode::Automatic;
    m_option.general.seed = 10;

    component::OptionAdjuster<int, double> adjuster;
    component::OptionState                 state;
    adjuster.setup(&m_model, &m_global_state, m_option, &state);

    EXPECT_EQ(option::improvability_screening_mode::Intensive,
              state.improvability_screening_mode);

    option::Option applied_option = m_option;
    adjuster.apply_to_option(state, 3, &applied_option);
    EXPECT_EQ(13, applied_option.general.seed);
    EXPECT_EQ(state.improvability_screening_mode,
              applied_option.neighborhood.improvability_screening_mode);
    EXPECT_EQ(state.iteration_max,
              applied_option.tabu_search.inner_iteration_max);
    EXPECT_EQ(state.initial_tabu_tenure,
              applied_option.tabu_search.initial_tabu_tenure);
}

/*****************************************************************************/
TEST_F(TestTabuSearchControllerOptionAdjuster,
       update_improvability_screening_mode) {
    m_option.neighborhood.improvability_screening_mode =
        option::improvability_screening_mode::Automatic;

    component::OptionAdjuster<int, double> adjuster;
    component::OptionState                 state;
    adjuster.setup(&m_model, &m_global_state, m_option, &state);

    // Case 1: NO_MOVE -> Soft
    {
        component::Observation observation;
        observation.tabu_search_result.termination_status =
            solver::tabu_search::core::TabuSearchCoreTerminationStatus::NO_MOVE;
        adjuster.update_improvability_screening_mode(observation, 0, &state);
        EXPECT_EQ(option::improvability_screening_mode::Soft,
                  state.improvability_screening_mode);
    }

    // Case 2: Global augmented incumbent updated -> Intensive
    {
        component::Observation observation;
        observation.tabu_search_result.number_of_iterations      = 10;
        observation.tabu_search_result.number_of_evaluated_moves = 100;
        observation.is_global_augmented_incumbent_updated        = true;
        adjuster.update_improvability_screening_mode(observation, 0, &state);
        EXPECT_EQ(option::improvability_screening_mode::Intensive,
                  state.improvability_screening_mode);
    }

    // Case 3: No new feasible solution without outer stagnation -> Aggressive
    {
        component::Observation observation;
        observation.tabu_search_result.number_of_iterations           = 10;
        observation.tabu_search_result.number_of_evaluated_moves      = 100;
        observation.tabu_search_result.is_found_new_feasible_solution = false;
        adjuster.update_improvability_screening_mode(observation, 0, &state);
        EXPECT_EQ(option::improvability_screening_mode::Aggressive,
                  state.improvability_screening_mode);
    }

    // Case 4: Few permissible neighborhood -> Soft
    {
        component::Observation observation;
        observation.tabu_search_result.number_of_iterations            = 10;
        observation.tabu_search_result.number_of_evaluated_moves       = 100;
        observation.tabu_search_result.is_few_permissible_neighborhood = true;
        adjuster.update_improvability_screening_mode(observation, 0, &state);
        EXPECT_EQ(option::improvability_screening_mode::Soft,
                  state.improvability_screening_mode);
    }

    // Case 5: Outer stagnation without feasible solution alternates Intensive /
    // Aggressive by relaxation_count parity
    {
        component::Observation observation;
        observation.tabu_search_result.number_of_iterations           = 10;
        observation.tabu_search_result.number_of_evaluated_moves      = 100;
        observation.tabu_search_result.is_found_new_feasible_solution = false;
        observation.is_outer_stagnation                               = true;

        adjuster.update_improvability_screening_mode(observation, 0, &state);
        EXPECT_EQ(option::improvability_screening_mode::Intensive,
                  state.improvability_screening_mode);

        adjuster.update_improvability_screening_mode(observation, 1, &state);
        EXPECT_EQ(option::improvability_screening_mode::Aggressive,
                  state.improvability_screening_mode);
    }

    // Case 6: New feasible solution found without global update -> Soft
    {
        component::Observation observation;
        observation.tabu_search_result.number_of_iterations           = 10;
        observation.tabu_search_result.number_of_evaluated_moves      = 100;
        observation.tabu_search_result.is_found_new_feasible_solution = true;
        adjuster.update_improvability_screening_mode(observation, 0, &state);
        EXPECT_EQ(option::improvability_screening_mode::Soft,
                  state.improvability_screening_mode);
    }
}

/*****************************************************************************/
/// Covers: update(), update_initial_tabu_tenure(),
/// update_number_of_initial_modification(), update_iteration_max(),
/// update_pruning_rate_threshold()
TEST_F(TestTabuSearchControllerOptionAdjuster, update) {
    m_option.tabu_search.initial_tabu_tenure                         = 2;
    m_option.tabu_search.is_enabled_automatic_tabu_tenure_adjustment = true;
    m_option.tabu_search.is_enabled_initial_modification             = true;
    m_option.tabu_search.is_enabled_automatic_iteration_adjustment   = true;

    component::OptionAdjuster<int, double> adjuster;
    component::OptionState                 state;
    adjuster.setup(&m_model, &m_global_state, m_option, &state);

    component::Observation observation;
    observation.tabu_search_result.tabu_tenure          = 4;
    observation.tabu_search_result.number_of_iterations = state.iteration_max;
    observation.tabu_search_result.number_of_evaluated_moves = 100;

    component::Strategy strategy;
    strategy.is_enabled_forcibly_initial_modification = true;

    std::mt19937 engine(0);
    adjuster.update(observation, strategy, 0, &engine, &state);

    EXPECT_EQ(3, state.initial_tabu_tenure);
    EXPECT_GE(state.number_of_initial_modification, 1);
    EXPECT_LE(state.iteration_max,
              m_option.tabu_search.inner_iteration_max.value());
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

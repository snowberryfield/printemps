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
class TestTabuSearchControllerNeighborhoodHandler : public ::testing::Test {
   protected:
    model::IPModel m_model;
    option::Option m_option;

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
    }
};

/*****************************************************************************/
/// Covers: constructor, initialize(), setup(),
/// enable_special_neighborhood_moves(), disable_special_neighborhood_moves()
TEST_F(TestTabuSearchControllerNeighborhoodHandler,
       enable_special_neighborhood_moves) {
    component::NeighborhoodHandler<int, double> handler;
    component::NeighborhoodState                state;
    handler.setup(&m_model, m_option, &state);

    EXPECT_FALSE(state.is_enabled_special_neighborhood_move);

    handler.enable_special_neighborhood_moves(&state);
    EXPECT_TRUE(state.is_enabled_special_neighborhood_move);

    handler.disable_special_neighborhood_moves(&state);
    EXPECT_FALSE(state.is_enabled_special_neighborhood_move);
}

/*****************************************************************************/
/// Covers: update(), clear_chain_moves(), sort_and_deduplicate_chain_moves(),
/// reduce_chain_moves()
TEST_F(TestTabuSearchControllerNeighborhoodHandler, update) {
    component::NeighborhoodHandler<int, double> handler;
    component::NeighborhoodState                state;
    handler.setup(&m_model, m_option, &state);

    std::mt19937 engine(0);

    // Case 1: Reached inner_iteration_max without incumbent update -> enable
    {
        component::Observation observation;
        observation.is_global_augmented_incumbent_updated = false;
        observation.tabu_search_result.number_of_iterations =
            m_option.tabu_search.inner_iteration_max;

        handler.update(observation, &engine, &state);
        EXPECT_TRUE(state.is_enabled_special_neighborhood_move);
    }

    // Case 2: Global augmented incumbent updated -> disable
    {
        component::Observation observation;
        observation.is_global_augmented_incumbent_updated = true;

        handler.update(observation, &engine, &state);
        EXPECT_FALSE(state.is_enabled_special_neighborhood_move);
    }

    // Case 3: Chain moves deduplication, reduction, and clear
    {
        m_option.neighborhood.is_enabled_chain_move = true;
        m_option.neighborhood.chain_move_capacity   = 2;
        m_option.neighborhood.chain_move_reduce_mode =
            option::chain_move_reduce_mode::Shuffle;
        m_model.neighborhood().chain().enable();
        handler.setup(&m_model, m_option, &state);

        auto& x = m_model.variable_proxies().front();
        for (int i = 0; i < 3; i++) {
            neighborhood::Move<int, double> move;
            move.as_general();
            move.general.alterations.emplace_back(&x(i), 1);
            move.hash = static_cast<std::uint64_t>(i + 1);
            m_model.neighborhood().chain().register_move(move);
        }
        // Register duplicate of move 0
        {
            neighborhood::Move<int, double> duplicate_move;
            duplicate_move.as_general();
            duplicate_move.general.alterations.emplace_back(&x(0), 1);
            duplicate_move.hash = 1;
            m_model.neighborhood().chain().register_move(duplicate_move);
        }

        EXPECT_EQ(4U, m_model.neighborhood().chain().moves().size());

        component::Observation observation;
        observation.is_global_augmented_incumbent_updated = false;
        handler.update(observation, &engine, &state);
        EXPECT_EQ(2U, m_model.neighborhood().chain().moves().size());

        handler.clear_chain_moves();
        EXPECT_TRUE(m_model.neighborhood().chain().moves().empty());
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

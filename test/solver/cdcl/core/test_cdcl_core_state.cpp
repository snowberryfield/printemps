/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::cdcl::core;

/*****************************************************************************/
TEST(TestCDCLCoreState, initialize) {
    CDCLCoreState state;
    state.number_of_conflicts    = 10;
    state.current_decision_level = 3;
    state.trail.push_back(1);
    state.initialize();

    EXPECT_EQ(state.number_of_conflicts, 0);
    EXPECT_EQ(state.current_decision_level, 0);
    EXPECT_EQ(state.iteration, 0);
    EXPECT_DOUBLE_EQ(state.elapsed_time, 0.0);
    EXPECT_EQ(state.termination_status, CDCLCoreTerminationStatus::NOT_SOLVED);

    EXPECT_TRUE(state.trail.empty());
    EXPECT_TRUE(state.trail_level_offsets.empty());
    EXPECT_TRUE(state.trail_indices.empty());
    EXPECT_EQ(state.propagation_queue_head, 0);
    EXPECT_EQ(state.conflict_constraint.index, CDCLCoreConstant::NO_CONFLICT);
    EXPECT_EQ(state.last_conflict_constraint.index,
              CDCLCoreConstant::NO_CONFLICT);
    EXPECT_EQ(state.repeated_conflict_constraints_count, 0);
    EXPECT_EQ(state.unique_conflict_constraints_count, 0);

    EXPECT_TRUE(state.decision_counts.empty());
    EXPECT_TRUE(state.cardinality_conflict_counts.empty());
    EXPECT_TRUE(state.pseudo_boolean_conflict_counts.empty());
    EXPECT_TRUE(state.clause_conflict_counts.empty());

    EXPECT_EQ(state.conflict_limit, 100);

    EXPECT_EQ(state.last_literal_block_distance, 0);
    EXPECT_EQ(state.last_learned_length, 0);
    EXPECT_EQ(state.number_of_assigned_zeros, 0);
    EXPECT_EQ(state.number_of_assigned_ones, 0);
    EXPECT_EQ(state.total_learned_literal_block_distance, 0);
    EXPECT_EQ(state.total_learned_length, 0);
    EXPECT_EQ(state.total_learned_count, 0);
    EXPECT_EQ(state.number_of_restarts, 0);
    EXPECT_EQ(state.number_of_decisions, 0);
    EXPECT_EQ(state.number_of_propagations, 0);

    EXPECT_EQ(state.restart_luby_count, 0);
    EXPECT_EQ(state.conflicts_since_last_restart, 0);
    EXPECT_DOUBLE_EQ(state.fast_literal_block_distance_average, 0.0);
    EXPECT_DOUBLE_EQ(state.slow_literal_block_distance_average, 0.0);

    EXPECT_TRUE(state.solution.empty());
    EXPECT_TRUE(state.best_solution.empty());
    EXPECT_DOUBLE_EQ(state.best_total_violation,
                     std::numeric_limits<double>::infinity());
    EXPECT_EQ(state.max_trail_size, 0);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

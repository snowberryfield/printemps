/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::lagrange_dual::core;

/*****************************************************************************/
class TestLagrangeDualCoreState : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreState, constructor) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreState, initialize) {
    LagrangeDualCoreState state;

    EXPECT_EQ(state.update_status, 0);
    EXPECT_EQ(state.total_update_status, 0);
    EXPECT_EQ(state.iteration, 0);
    EXPECT_DOUBLE_EQ(state.elapsed_time, 0.0);
    EXPECT_EQ(state.termination_status,
              LagrangeDualCoreTerminationStatus::ITERATION_OVER);
    EXPECT_DOUBLE_EQ(state.lagrangian, 0.0);
    EXPECT_DOUBLE_EQ(state.lagrangian_incumbent, 0.0);
    EXPECT_DOUBLE_EQ(state.step_size, 0.0);
    EXPECT_DOUBLE_EQ(state.current_primal_objective, 0.0);
    EXPECT_DOUBLE_EQ(state.current_total_violation, 0.0);
    EXPECT_DOUBLE_EQ(state.local_augmented_incumbent_objective,
                     solution::IncumbentHolderConstant::DEFAULT_OBJECTIVE);
    EXPECT_DOUBLE_EQ(state.global_augmented_incumbent_objective,
                     solution::IncumbentHolderConstant::DEFAULT_OBJECTIVE);
    EXPECT_DOUBLE_EQ(state.feasible_incumbent_objective,
                     solution::IncumbentHolderConstant::DEFAULT_OBJECTIVE);
    EXPECT_EQ(state.primal.size(), 0u);
    EXPECT_EQ(state.primal_incumbent.size(), 0u);
    EXPECT_EQ(state.reduced_costs.size(), 0u);
    EXPECT_EQ(state.reduced_costs_incumbent.size(), 0u);
    EXPECT_FALSE(state.has_lagrangian_incumbent);
    EXPECT_EQ(state.dual.size(), 0u);
    EXPECT_EQ(state.dual_product.size(), 0u);
    EXPECT_EQ(state.dual_incumbent.size(), 0u);
    EXPECT_FALSE(state.has_updated_local_augmented_incumbent);
    EXPECT_FALSE(state.has_updated_global_augmented_incumbent);
    EXPECT_FALSE(state.has_updated_feasible_incumbent);
    EXPECT_TRUE(state.best_local_augmented_primal.empty());
    EXPECT_TRUE(state.best_global_augmented_primal.empty());
    EXPECT_TRUE(state.best_feasible_primal.empty());
    EXPECT_EQ(state.queue.size(), 0);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

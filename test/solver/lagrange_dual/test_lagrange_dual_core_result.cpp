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
class TestLagrangeDualCoreResult : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreResult, constructor) {
    LagrangeDualCoreState state;
    state.total_update_status  = 1;
    state.iteration            = 25;
    state.elapsed_time         = 0.8;
    state.termination_status   = LagrangeDualCoreTerminationStatus::CONVERGE;
    state.lagrangian           = -12.0;
    state.lagrangian_incumbent = -10.5;
    state.primal_incumbent     = {1, 0, 1};
    state.dual_incumbent.setup(2, 1.5);
    state.reduced_costs_incumbent.setup(3, -0.5);
    state.has_updated_local_augmented_incumbent  = true;
    state.has_updated_global_augmented_incumbent = true;
    state.has_updated_feasible_incumbent         = true;
    state.best_local_augmented_primal            = {1, 0, 0};
    state.best_global_augmented_primal           = {0, 1, 0};
    state.best_feasible_primal                   = {0, 0, 1};

    option::Option         option;
    LagrangeDualCoreResult result(state, option);

    EXPECT_EQ(result.total_update_status, 1);
    EXPECT_EQ(result.number_of_iterations, 25);
    EXPECT_DOUBLE_EQ(result.elapsed_time, 0.8);
    EXPECT_EQ(result.termination_status,
              LagrangeDualCoreTerminationStatus::CONVERGE);
    EXPECT_DOUBLE_EQ(result.lagrangian, -10.5);
    EXPECT_EQ(result.primal, (std::vector<int>{1, 0, 1}));
    EXPECT_EQ(result.dual.size(), 2u);
    EXPECT_DOUBLE_EQ(result.dual[0], 1.5);
    EXPECT_EQ(result.reduced_costs.size(), 3u);
    EXPECT_DOUBLE_EQ(result.reduced_costs[0], -0.5);
    EXPECT_TRUE(result.has_updated_local_augmented_incumbent);
    EXPECT_TRUE(result.has_updated_global_augmented_incumbent);
    EXPECT_TRUE(result.has_updated_feasible_incumbent);
    EXPECT_EQ(result.best_local_augmented_primal, (std::vector<int>{1, 0, 0}));
    EXPECT_EQ(result.best_global_augmented_primal, (std::vector<int>{0, 1, 0}));
    EXPECT_EQ(result.best_feasible_primal, (std::vector<int>{0, 0, 1}));
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreResult, initialize) {
    LagrangeDualCoreResult result;

    EXPECT_EQ(result.total_update_status, 0);
    EXPECT_EQ(result.number_of_iterations, 0);
    EXPECT_DOUBLE_EQ(result.elapsed_time, 0.0);
    EXPECT_EQ(result.termination_status,
              LagrangeDualCoreTerminationStatus::ITERATION_OVER);
    EXPECT_TRUE(result.primal.empty());
    EXPECT_EQ(result.dual.size(), 0u);
    EXPECT_EQ(result.reduced_costs.size(), 0u);
    EXPECT_FALSE(result.has_updated_local_augmented_incumbent);
    EXPECT_FALSE(result.has_updated_global_augmented_incumbent);
    EXPECT_FALSE(result.has_updated_feasible_incumbent);
    EXPECT_TRUE(result.best_local_augmented_primal.empty());
    EXPECT_TRUE(result.best_global_augmented_primal.empty());
    EXPECT_TRUE(result.best_feasible_primal.empty());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

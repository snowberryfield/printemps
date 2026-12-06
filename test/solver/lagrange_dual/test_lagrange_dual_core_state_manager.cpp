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
class TestLagrangeDualCoreStateManager : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }

    matrix_model::MatrixModel create_sample_instance(void) {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 1);
        auto&          c = model.create_constraints("c", 2);
        c(0)             = (x(0) + x(1) >= 1);
        c(1)             = (x(1) + x(2) >= 1);
        model.minimize(4 * x(0) + 5 * x(1) + 6 * x(2));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        model.builder().build(option, false);
        model.updater().update();
        return model.matrix_model_handler().export_matrix_model(false, true,
                                                                false);
    }
};

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreStateManager, constructor) {
    LagrangeDualCoreStateManager default_manager;
    EXPECT_EQ(0, default_manager.state().iteration);

    auto                         instance = this->create_sample_instance();
    option::Option               option;
    LagrangeDualCoreStateManager manager(&instance, option);
    EXPECT_EQ(3u, manager.state().primal.size());
    EXPECT_EQ(2u, manager.state().dual.size());
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreStateManager, initialize) {
    auto                         instance = this->create_sample_instance();
    option::Option               option;
    LagrangeDualCoreStateManager manager(&instance, option);
    manager.initialize();

    EXPECT_EQ(0, manager.state().iteration);
    EXPECT_TRUE(manager.state().primal.empty());
    EXPECT_EQ(0u, manager.state().dual.size());
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreStateManager, setup) {
    auto                         instance = this->create_sample_instance();
    option::Option               option;
    LagrangeDualCoreStateManager manager;
    manager.setup(&instance, option);

    EXPECT_EQ(3u, manager.state().primal.size());
    EXPECT_EQ(2u, manager.state().dual.size());
    EXPECT_DOUBLE_EQ(1.0 / 3.0, manager.state().step_size);
    EXPECT_EQ(LagrangeDualCoreTerminationStatus::ITERATION_OVER,
              manager.state().termination_status);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreStateManager, set_initial_step_size) {
    auto                         instance = this->create_sample_instance();
    option::Option               option;
    LagrangeDualCoreStateManager manager(&instance, option);

    manager.set_initial_step_size(0.75);
    EXPECT_DOUBLE_EQ(0.75, manager.state().step_size);

    /// Non-positive values should be ignored
    manager.set_initial_step_size(0.0);
    EXPECT_DOUBLE_EQ(0.75, manager.state().step_size);
    manager.set_initial_step_size(-1.0);
    EXPECT_DOUBLE_EQ(0.75, manager.state().step_size);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreStateManager, set_global_penalty_coefficient) {
    auto                         instance = this->create_sample_instance();
    option::Option               option;
    LagrangeDualCoreStateManager manager(&instance, option);
    manager.set_global_penalty_coefficient(25.0);
    manager.update();
    EXPECT_GE(manager.state().current_solution_score.global_augmented_objective,
              manager.state().current_solution_score.objective);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreStateManager, set_initial_incumbent_state) {
    auto                         instance = this->create_sample_instance();
    option::Option               option;
    LagrangeDualCoreStateManager manager(&instance, option);

    solution::SolutionScore initial_score;
    initial_score.objective                  = 12.0;
    initial_score.local_augmented_objective  = 15.0;
    initial_score.global_augmented_objective = 18.0;

    manager.set_initial_incumbent_state(initial_score, initial_score, 15.0,
                                        18.0, 20.0);

    EXPECT_DOUBLE_EQ(12.0, manager.state().current_solution_score.objective);
    EXPECT_DOUBLE_EQ(15.0, manager.state().local_augmented_incumbent_objective);
    EXPECT_DOUBLE_EQ(18.0,
                     manager.state().global_augmented_incumbent_objective);
    EXPECT_DOUBLE_EQ(20.0, manager.state().feasible_incumbent_objective);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreStateManager, export_current_primal_solution) {
    auto                         instance = this->create_sample_instance();
    option::Option               option;
    LagrangeDualCoreStateManager manager(&instance, option);

    const auto& PRIMAL = manager.export_current_primal_solution();
    EXPECT_EQ(3u, PRIMAL.size());
    EXPECT_EQ(manager.state().primal, PRIMAL);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreStateManager, materialize_lagrangian_incumbent) {
    auto                         instance = this->create_sample_instance();
    option::Option               option;
    LagrangeDualCoreStateManager manager(&instance, option);

    manager.update();
    EXPECT_TRUE(manager.state().has_lagrangian_incumbent);
    manager.materialize_lagrangian_incumbent();
    EXPECT_EQ(3u, manager.state().primal_incumbent.size());
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreStateManager, update) {
    auto                         instance = this->create_sample_instance();
    option::Option               option;
    LagrangeDualCoreStateManager manager(&instance, option);

    for (int i = 0; i < 5; i++) {
        manager.next_iteration();
        manager.update();
    }
    EXPECT_TRUE(manager.state().has_lagrangian_incumbent);
    EXPECT_GT(manager.state().queue.size(), 0);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreStateManager, set_termination_status) {
    LagrangeDualCoreStateManager manager;
    manager.set_termination_status(LagrangeDualCoreTerminationStatus::CONVERGE);
    EXPECT_EQ(LagrangeDualCoreTerminationStatus::CONVERGE,
              manager.state().termination_status);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreStateManager, set_elapsed_time) {
    LagrangeDualCoreStateManager manager;
    manager.set_elapsed_time(1.25);
    EXPECT_DOUBLE_EQ(1.25, manager.state().elapsed_time);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreStateManager, reset_iteration) {
    LagrangeDualCoreStateManager manager;
    manager.next_iteration();
    manager.next_iteration();
    EXPECT_EQ(2, manager.state().iteration);

    manager.reset_iteration();
    EXPECT_EQ(0, manager.state().iteration);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreStateManager, next_iteration) {
    /// This test is covered by reset_iteration().
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreStateManager, state) {
    /// This test is covered by setup() and set_termination_status().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

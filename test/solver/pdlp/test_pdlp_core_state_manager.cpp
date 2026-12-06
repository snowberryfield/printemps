/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::pdlp::core;

/*****************************************************************************/
class TestPDLPCoreStateManager : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }

    matrix_model::MatrixModel create_sample_instance(void) {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 10);
        auto&          c = model.create_constraints("c", 3);
        c(0)             = (x(0) + x(1) >= 4);
        c(1)             = (x(1) + x(2) >= 5);
        c(2)             = (x(0) + x(2) <= 6);
        model.minimize(3 * x(0) + 2 * x(1) + x(2));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        model.builder().build(option, false);
        model.updater().update();
        return model.matrix_model_handler().export_matrix_model(false, true);
    }
};

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, constructor) {
    PDLPCoreStateManager default_manager;
    EXPECT_EQ(0, default_manager.state().total_iteration);

    auto                 instance = this->create_sample_instance();
    option::Option       option;
    PDLPCoreStateManager manager(&instance, option);
    EXPECT_EQ(3u, manager.state().primal.solution.size());
    EXPECT_EQ(3u, manager.state().dual.solution.size());
    EXPECT_GT(manager.state().step_size_current, 0.0);
    EXPECT_GT(manager.state().primal_weight, 0.0);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, initialize) {
    auto                 instance = this->create_sample_instance();
    option::Option       option;
    PDLPCoreStateManager manager(&instance, option);
    manager.initialize();
    EXPECT_EQ(0u, manager.state().primal.solution.size());
    EXPECT_EQ(0u, manager.state().dual.solution.size());
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, setup) {
    auto                 instance = this->create_sample_instance();
    option::Option       option;
    PDLPCoreStateManager manager;
    manager.setup(&instance, option);

    EXPECT_EQ(3u, manager.state().primal.solution.size());
    EXPECT_EQ(3u, manager.state().dual.solution.size());
    EXPECT_DOUBLE_EQ(0.0, manager.state().primal.objective_lower_bound);
    EXPECT_DOUBLE_EQ(60.0, manager.state().primal.objective_upper_bound);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, setup_initial_step_size) {
    auto                 instance = this->create_sample_instance();
    option::Option       option;
    PDLPCoreStateManager manager(&instance, option);
    manager.setup_initial_step_size();
    EXPECT_DOUBLE_EQ(1.0 / instance.constraint_coefficients.norm_infty,
                     manager.state().step_size_current);
    EXPECT_DOUBLE_EQ(manager.state().step_size_current,
                     manager.state().step_size_previous);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, setup_initial_primal_weight) {
    auto                 instance = this->create_sample_instance();
    option::Option       option;
    PDLPCoreStateManager manager(&instance, option);
    manager.setup_initial_primal_weight();

    const double EXPECTED_WEIGHT =
        instance.objective_coefficients.norm() /
        instance.dual_objective_coefficients.norm();
    EXPECT_DOUBLE_EQ(EXPECTED_WEIGHT, manager.state().primal_weight);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, setup_new_inner_loop) {
    auto                 instance = this->create_sample_instance();
    option::Option       option;
    PDLPCoreStateManager manager(&instance, option);

    manager.setup_new_inner_loop();
    EXPECT_EQ(1, manager.state().outer_iteration);
    EXPECT_EQ(0, manager.state().inner_iteration);
    EXPECT_DOUBLE_EQ(0.0, manager.state().step_size_cumulative_sum);

    manager.setup_new_inner_loop();
    EXPECT_EQ(2, manager.state().outer_iteration);
    EXPECT_DOUBLE_EQ(1.0, manager.state().step_size_cumulative_sum);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, compute_weighted_norm) {
    auto                 instance = this->create_sample_instance();
    option::Option       option;
    PDLPCoreStateManager manager(&instance, option);
    manager.state().primal_weight = 4.0;

    utility::sparse::Vector primal(3, 1.0);
    utility::sparse::Vector dual(3, 2.0);
    /// sqrt(4.0 * 3 + 0.25 * 12) = sqrt(12 + 3) = sqrt(15)
    EXPECT_DOUBLE_EQ(std::sqrt(15.0),
                     manager.compute_weighted_norm(primal, dual));

    utility::sparse::Vector zero_primal(3, 0.0);
    utility::sparse::Vector zero_dual(3, 0.0);
    EXPECT_DOUBLE_EQ(
        std::sqrt(15.0),
        manager.compute_weighted_norm(primal, zero_primal, dual, zero_dual));
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, compute_normalized_gap) {
    auto                 instance = this->create_sample_instance();
    option::Option       option;
    PDLPCoreStateManager manager(&instance, option);

    const double GAP = manager.compute_normalized_gap(
        manager.state().primal.solution, manager.state().dual.solution,
        manager.state().primal.product, manager.state().dual.product, 1.0);
    EXPECT_GE(GAP, 0.0);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, update_solution) {
    auto                 instance = this->create_sample_instance();
    option::Option       option;
    PDLPCoreStateManager manager(&instance, option);

    manager.setup_new_inner_loop();
    manager.next_inner_iteration();
    manager.next_total_iteration();
    manager.update_solution();
    EXPECT_GT(manager.state().number_of_solution_update_attempt, 0);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, update_averaged_solution) {
    auto                 instance = this->create_sample_instance();
    option::Option       option;
    PDLPCoreStateManager manager(&instance, option);

    manager.setup_new_inner_loop();
    manager.update_solution();
    manager.update_averaged_solution();
    EXPECT_GT(manager.state().step_size_cumulative_sum, 0.0);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, update_restart_information) {
    auto           instance = this->create_sample_instance();
    option::Option option;
    option.pdlp.restart_check_interval = 1;
    PDLPCoreStateManager manager(&instance, option);

    manager.setup_new_inner_loop();
    for (int i = 0; i < 3; i++) {
        manager.next_inner_iteration();
        manager.next_total_iteration();
        manager.update_solution();
        manager.update_averaged_solution();
    }
    manager.update_restart_information();
    EXPECT_NE(nullptr, manager.state().primal.solution_restart_candidate_ptr);
    EXPECT_NE(nullptr, manager.state().dual.solution_restart_candidate_ptr);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, skip_restart) {
    PDLPCoreStateManager manager;
    manager.state().is_enabled_restart = true;
    manager.skip_restart();
    EXPECT_FALSE(manager.state().is_enabled_restart);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, update_restart_solution) {
    auto           instance = this->create_sample_instance();
    option::Option option;
    option.pdlp.restart_check_interval = 1;
    PDLPCoreStateManager manager(&instance, option);

    manager.setup_new_inner_loop();
    for (int i = 0; i < 2; i++) {
        manager.next_inner_iteration();
        manager.next_total_iteration();
        manager.update_solution();
        manager.update_averaged_solution();
    }
    manager.update_restart_information();
    manager.update_restart_solution();
    EXPECT_EQ(3u, manager.state().primal.solution.size());
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, update_primal_weight) {
    auto                 instance = this->create_sample_instance();
    option::Option       option;
    PDLPCoreStateManager manager(&instance, option);

    manager.setup_new_inner_loop();
    manager.update_solution();
    manager.update_averaged_solution();
    const double BEFORE = manager.state().primal_weight;
    manager.update_primal_weight();
    EXPECT_GT(manager.state().primal_weight, 0.0);
    EXPECT_TRUE(std::isfinite(manager.state().primal_weight));
    (void)BEFORE;
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, update_convergence_information) {
    auto                 instance = this->create_sample_instance();
    option::Option       option;
    PDLPCoreStateManager manager(&instance, option);

    manager.setup_new_inner_loop();
    manager.update_solution();
    manager.update_averaged_solution();
    manager.update_convergence_information();

    EXPECT_GE(manager.state().primal.absolute_violation_norm, 0.0);
    EXPECT_GE(manager.state().dual.absolute_violation_norm, 0.0);
    EXPECT_GE(manager.state().absolute_gap, 0.0);
    EXPECT_GE(manager.state().relative_gap, 0.0);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, update_objective) {
    /// This test is covered by update_convergence_information().
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, update_violation) {
    /// This test is covered by update_convergence_information().
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, update_gap) {
    /// This test is covered by update_convergence_information().
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, set_termination_status) {
    PDLPCoreStateManager manager;
    manager.set_termination_status(PDLPCoreTerminationStatus::OPTIMAL);
    EXPECT_EQ(PDLPCoreTerminationStatus::OPTIMAL,
              manager.state().termination_status);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, set_elapsed_time) {
    PDLPCoreStateManager manager;
    manager.set_elapsed_time(2.5);
    EXPECT_DOUBLE_EQ(2.5, manager.state().elapsed_time);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, reset_inner_iteration) {
    PDLPCoreStateManager manager;
    manager.next_inner_iteration();
    manager.next_outer_iteration();
    manager.next_total_iteration();
    EXPECT_EQ(1, manager.state().inner_iteration);
    EXPECT_EQ(1, manager.state().outer_iteration);
    EXPECT_EQ(1, manager.state().total_iteration);

    manager.reset_inner_iteration();
    EXPECT_EQ(0, manager.state().inner_iteration);
    EXPECT_EQ(1, manager.state().outer_iteration);
    EXPECT_EQ(1, manager.state().total_iteration);

    manager.reset_iteration();
    EXPECT_EQ(0, manager.state().inner_iteration);
    EXPECT_EQ(0, manager.state().outer_iteration);
    EXPECT_EQ(0, manager.state().total_iteration);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, reset_iteration) {
    /// This test is covered by reset_inner_iteration().
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, next_inner_iteration) {
    /// This test is covered by reset_inner_iteration().
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, next_outer_iteration) {
    /// This test is covered by reset_inner_iteration().
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, next_total_iteration) {
    /// This test is covered by reset_inner_iteration().
}

/*****************************************************************************/
TEST_F(TestPDLPCoreStateManager, state) {
    /// This test is covered by setup() and set_termination_status().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

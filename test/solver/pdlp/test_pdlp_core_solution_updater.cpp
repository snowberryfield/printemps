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
class TestPDLPCoreSolutionUpdater : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }

    matrix_model::MatrixModel create_sample_instance(void) {
        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 10);
        auto&          c = model.create_constraints("c", 2);
        c(0)             = (x(0) + x(1) >= 4);
        c(1)             = (x(0) + 2 * x(1) <= 10);
        model.minimize(3 * x(0) + 2 * x(1));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        model.builder().build(option, false);
        model.updater().update();
        auto instance =
            model.matrix_model_handler().export_matrix_model(false, true);
        return instance;
    }

    PDLPCoreState create_initialized_state(
        const matrix_model::MatrixModel& a_INSTANCE) {
        PDLPCoreState state;
        state.primal = PrimalDualState(a_INSTANCE.number_of_variables);
        state.dual   = PrimalDualState(a_INSTANCE.number_of_constraints);
        state.primal.solution   = a_INSTANCE.variable_initial_solution;
        state.dual.solution     = a_INSTANCE.dual_initial_solution;
        state.step_size_current = 0.25;
        state.step_size_previous = 0.25;
        state.primal_weight      = 1.0;
        return state;
    }
};

/*****************************************************************************/
TEST_F(TestPDLPCoreSolutionUpdater, constructor) {
    PDLPCoreSolutionUpdater default_updater;
    auto                    instance = this->create_sample_instance();
    option::Option          option;
    PDLPCoreSolutionUpdater updater(&instance, option);
    SUCCEED();
}

/*****************************************************************************/
TEST_F(TestPDLPCoreSolutionUpdater, initialize) {
    auto                    instance = this->create_sample_instance();
    option::Option          option;
    PDLPCoreSolutionUpdater updater(&instance, option);
    updater.initialize();
    SUCCEED();
}

/*****************************************************************************/
TEST_F(TestPDLPCoreSolutionUpdater, setup) {
    auto                    instance = this->create_sample_instance();
    option::Option          option;
    PDLPCoreSolutionUpdater updater;
    updater.setup(&instance, option);

    auto state = this->create_initialized_state(instance);
    updater.update_products(&state);
    EXPECT_EQ(static_cast<std::size_t>(instance.number_of_variables),
              state.primal.product.size());
    EXPECT_EQ(static_cast<std::size_t>(instance.number_of_constraints),
              state.dual.product.size());
}

/*****************************************************************************/
TEST_F(TestPDLPCoreSolutionUpdater, update_products) {
    auto                    instance = this->create_sample_instance();
    option::Option          option;
    PDLPCoreSolutionUpdater updater(&instance, option);

    auto state              = this->create_initialized_state(instance);
    state.primal.solution[0] = 2.0;
    state.primal.solution[1] = 3.0;
    state.dual.solution[0]   = 1.0;
    state.dual.solution[1]   = 0.5;

    updater.update_products(&state);

    utility::sparse::Vector expected_primal_product(
        instance.number_of_variables);
    utility::sparse::Vector expected_dual_product(
        instance.number_of_constraints);
    instance.dual_constraint_coefficients.dot(&expected_primal_product,
                                              state.dual.solution);
    instance.constraint_coefficients.dot(&expected_dual_product,
                                         state.primal.solution);

    for (int i = 0; i < instance.number_of_variables; i++) {
        EXPECT_DOUBLE_EQ(expected_primal_product[i], state.primal.product[i]);
    }
    for (int i = 0; i < instance.number_of_constraints; i++) {
        EXPECT_DOUBLE_EQ(expected_dual_product[i], state.dual.product[i]);
    }
}

/*****************************************************************************/
TEST_F(TestPDLPCoreSolutionUpdater, update_solution) {
    auto                    instance = this->create_sample_instance();
    option::Option          option;
    PDLPCoreSolutionUpdater updater(&instance, option);

    auto state = this->create_initialized_state(instance);
    updater.update_products(&state);
    updater.update_solution(&state);

    EXPECT_GT(state.number_of_solution_update_attempt, 0);
    EXPECT_GT(state.step_size_previous, 0.0);
    EXPECT_GT(state.step_size_current, 0.0);

    /// Products must stay consistent with updated primal/dual solutions
    utility::sparse::Vector expected_dual_product(
        instance.number_of_constraints);
    instance.constraint_coefficients.dot(&expected_dual_product,
                                         state.primal.solution);
    for (int i = 0; i < instance.number_of_constraints; i++) {
        EXPECT_NEAR(expected_dual_product[i], state.dual.product[i], 1e-10);
    }
}

/*****************************************************************************/
TEST_F(TestPDLPCoreSolutionUpdater, update_averaged_solution) {
    auto                    instance = this->create_sample_instance();
    option::Option          option;
    PDLPCoreSolutionUpdater updater(&instance, option);

    auto state                    = this->create_initialized_state(instance);
    state.primal.solution[0]      = 2.0;
    state.primal.solution[1]      = 4.0;
    state.dual.solution[0]        = 1.0;
    state.dual.solution[1]        = 3.0;
    state.step_size_previous      = 1.0;
    state.step_size_cumulative_sum = 0.0;
    updater.update_products(&state);

    updater.update_averaged_solution(&state);
    EXPECT_DOUBLE_EQ(1.0, state.step_size_cumulative_sum);
    EXPECT_DOUBLE_EQ(2.0, state.primal.solution_average[0]);
    EXPECT_DOUBLE_EQ(4.0, state.primal.solution_average[1]);

    state.primal.solution[0] = 6.0;
    state.primal.solution[1] = 8.0;
    state.step_size_previous = 1.0;
    updater.update_products(&state);
    updater.update_averaged_solution(&state);

    EXPECT_DOUBLE_EQ(2.0, state.step_size_cumulative_sum);
    EXPECT_DOUBLE_EQ(4.0, state.primal.solution_average[0]);
    EXPECT_DOUBLE_EQ(6.0, state.primal.solution_average[1]);
}

/*****************************************************************************/
TEST_F(TestPDLPCoreSolutionUpdater, update_restart_solution) {
    auto                    instance = this->create_sample_instance();
    option::Option          option;
    PDLPCoreSolutionUpdater updater(&instance, option);

    auto state                      = this->create_initialized_state(instance);
    state.primal.solution_average[0] = 1.5;
    state.primal.solution_average[1] = 2.5;
    state.dual.solution_average[0]   = 0.5;
    state.dual.solution_average[1]   = 1.0;
    state.primal.solution_restart_candidate_ptr =
        &state.primal.solution_average;
    state.dual.solution_restart_candidate_ptr = &state.dual.solution_average;

    updater.update_restart_solution(&state);
    EXPECT_DOUBLE_EQ(1.5, state.primal.solution[0]);
    EXPECT_DOUBLE_EQ(2.5, state.primal.solution[1]);
    EXPECT_DOUBLE_EQ(0.5, state.dual.solution[0]);
    EXPECT_DOUBLE_EQ(1.0, state.dual.solution[1]);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

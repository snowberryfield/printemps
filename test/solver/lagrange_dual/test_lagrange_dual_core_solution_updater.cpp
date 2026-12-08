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
class TestLagrangeDualCoreSolutionUpdater : public ::testing::Test {
   protected:
    matrix_model::MatrixModel create_sample_instance(void) {
        model::IPModel model;
        auto&          b = model.create_variables("b", 2, 0, 1);
        auto&          s = model.create_variables("s", 3, 0, 1);
        auto&          c = model.create_constraints("c", 2);
        c(0)             = (s(0) + s(1) + s(2) == 1);
        c(1)             = (b(0) + b(1) + s(0) >= 1);
        model.minimize(4 * b(0) + 5 * b(1) + 2 * s(0) + 6 * s(1) + 8 * s(2) +
                       3);

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        option.neighborhood.selection_mode    = option::selection_mode::Defined;
        model.builder().build(option, false);
        model.updater().update();
        return model.matrix_model_handler().export_matrix_model(false, true,
                                                                false);
    }
};

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreSolutionUpdater, constructor) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreSolutionUpdater, initialize) {
    LagrangeDualCoreSolutionUpdater updater;
    updater.initialize();
    SUCCEED();
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreSolutionUpdater, setup) {
    auto                            instance = this->create_sample_instance();
    LagrangeDualCoreState           state;
    LagrangeDualCoreSolutionUpdater updater;
    updater.setup(&instance, &state);

    EXPECT_EQ(static_cast<int>(state.primal.size()),
              instance.number_of_variables);
    EXPECT_EQ(static_cast<int>(state.primal_incumbent.size()),
              instance.number_of_variables);
    EXPECT_EQ(state.reduced_costs.size(),
              static_cast<std::size_t>(instance.number_of_variables));
    EXPECT_EQ(state.dual.size(),
              static_cast<std::size_t>(instance.number_of_constraints));
    EXPECT_EQ(state.dual_product.size(),
              static_cast<std::size_t>(instance.number_of_constraints));
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreSolutionUpdater, update) {
    {
        auto                  instance = this->create_sample_instance();
        LagrangeDualCoreState state;
        LagrangeDualCoreSolutionUpdater updater;
        updater.setup(&instance, &state);
        state.step_size = 1.0;

        double dual_term = 0.0;
        updater.update(&state, &dual_term);

        EXPECT_GE(state.current_total_violation, 0.0);
        /// Exactly one selection variable in [2, 5) must be 1.
        const int SELECTION_SUM =
            state.primal[2] + state.primal[3] + state.primal[4];
        EXPECT_EQ(1, SELECTION_SUM);
    }

    auto verify_against_naive = [](matrix_model::MatrixModel& a_instance) {
        LagrangeDualCoreState           state;
        LagrangeDualCoreSolutionUpdater updater;
        updater.setup(&a_instance, &state);
        state.step_size = 0.25;

        const int   NUMBER_OF_VARIABLES   = a_instance.number_of_variables;
        const int   NUMBER_OF_CONSTRAINTS = a_instance.number_of_constraints;
        const auto& CONSTRAINT_MATRIX     = a_instance.constraint_coefficients;
        const auto& TRANSPOSE_MATRIX = a_instance.dual_constraint_coefficients;

        for (int iteration = 0; iteration < 20; iteration++) {
            double dual_term = 0.0;
            updater.update(&state, &dual_term);

            for (int j = 0; j < NUMBER_OF_VARIABLES; j++) {
                double expected = a_instance.objective_coefficients[j];
                for (int k = TRANSPOSE_MATRIX.row_ptrs[j];
                     k < TRANSPOSE_MATRIX.row_ptrs[j + 1]; k++) {
                    expected -= TRANSPOSE_MATRIX.values[k] *
                                state.dual[TRANSPOSE_MATRIX.column_indices[k]];
                }
                EXPECT_NEAR(expected, state.reduced_costs[j], 1e-9);
            }

            double expected_violation = 0.0;
            double expected_dual_term = 0.0;
            for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                double expected_product = 0.0;
                for (int k = CONSTRAINT_MATRIX.row_ptrs[i];
                     k < CONSTRAINT_MATRIX.row_ptrs[i + 1]; k++) {
                    expected_product +=
                        CONSTRAINT_MATRIX.values[k] *
                        state.primal[CONSTRAINT_MATRIX.column_indices[k]];
                }
                EXPECT_NEAR(expected_product, state.dual_product[i], 1e-9);

                const double RESIDUAL =
                    a_instance.dual_objective_coefficients[i] -
                    expected_product;
                const bool IS_EQUAL =
                    (i >= a_instance.equal_constraint_index_range.first &&
                     i < a_instance.equal_constraint_index_range.second);
                expected_violation +=
                    IS_EQUAL ? std::fabs(RESIDUAL) : std::max(RESIDUAL, 0.0);
                expected_dual_term += state.dual[i] * RESIDUAL;
            }

            EXPECT_NEAR(expected_violation, state.current_total_violation,
                        1e-9);
            EXPECT_NEAR(expected_dual_term, dual_term, 1e-9);

            double expected_objective = a_instance.objective_offset;
            for (int j = 0; j < NUMBER_OF_VARIABLES; j++) {
                expected_objective +=
                    a_instance.objective_coefficients[j] * state.primal[j];
            }
            EXPECT_NEAR(expected_objective, state.current_primal_objective,
                        1e-9);
        }
    };

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.neighborhood.selection_mode    = option::selection_mode::Defined;

    /// ROW_UNIFORM_UNIT with Selection + Binary
    {
        model::IPModel model;
        auto&          b = model.create_variables("b", 6, 0, 1);
        auto&          s = model.create_variables("s", 6, 0, 1);
        auto&          g = model.create_constraints("g", 2);
        auto&          c = model.create_constraints("c", 3);
        g(0)             = (s(0) + s(1) + s(2) == 1);
        g(1)             = (s(3) + s(4) + s(5) == 1);
        c(0)             = (b(0) + b(1) + s(0) >= 1);
        c(1)             = (b(2) + b(3) + s(3) <= 1);
        c(2)             = (b(4) + b(5) + s(1) == 1);
        auto objective =
            model_component::Expression<int, double>::create_instance();
        for (int j = 0; j < 6; j++) {
            objective += ((j % 4) - 1) * b(j) + (j + 1) * s(j);
        }
        model.minimize(objective + 5);
        model.builder().build(option, false);
        model.updater().update();
        auto instance = model.matrix_model_handler().export_matrix_model(
            false, true, false);
        verify_against_naive(instance);
    }

    /// MIXED_UNIT
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 6, 0, 1);
        auto&          c = model.create_constraints("c", 2);
        c(0)             = (x(0) - x(1) + x(2) >= 1);
        c(1)             = (x(3) - x(4) + x(5) <= 1);
        auto objective =
            model_component::Expression<int, double>::create_instance();
        for (int j = 0; j < 6; j++) {
            objective += (j + 1) * x(j);
        }
        model.minimize(objective);
        model.builder().build(option, false);
        model.updater().update();
        auto instance = model.matrix_model_handler().export_matrix_model(
            false, true, false);
        verify_against_naive(instance);
    }

    /// GENERAL
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 6, 0, 1);
        auto&          c = model.create_constraints("c", 2);
        c(0)             = (3 * x(0) + 2 * x(1) - x(2) >= 2);
        c(1)             = (2 * x(3) - 4 * x(4) + 3 * x(5) <= 2);
        auto objective =
            model_component::Expression<int, double>::create_instance();
        for (int j = 0; j < 6; j++) {
            objective += (j + 1) * x(j);
        }
        model.minimize(objective);
        model.builder().build(option, false);
        model.updater().update();
        auto instance = model.matrix_model_handler().export_matrix_model(
            false, true, false);
        verify_against_naive(instance);
    }
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreSolutionUpdater, materialize_lagrangian_incumbent) {
    auto                            instance = this->create_sample_instance();
    LagrangeDualCoreState           state;
    LagrangeDualCoreSolutionUpdater updater;
    updater.setup(&instance, &state);

    /// No-op when has_lagrangian_incumbent is false
    state.has_lagrangian_incumbent = false;
    state.primal_incumbent.assign(instance.number_of_variables, -1);
    updater.materialize_lagrangian_incumbent(&state);
    EXPECT_EQ(-1, state.primal_incumbent[0]);

    /// Materializes primal and reduced costs from dual_incumbent when true
    state.has_lagrangian_incumbent = true;
    state.dual_incumbent.values.assign(instance.number_of_constraints, 0.0);
    updater.materialize_lagrangian_incumbent(&state);
    EXPECT_EQ(0, state.primal_incumbent[0]);
    EXPECT_EQ(0, state.primal_incumbent[1]);
    EXPECT_EQ(1, state.primal_incumbent[2]);
    EXPECT_EQ(0, state.primal_incumbent[3]);
    EXPECT_EQ(0, state.primal_incumbent[4]);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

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
class TestLagrangeDualCoreMatrixKernel : public ::testing::Test {
   protected:
    matrix_model::MatrixModel create_row_uniform_unit_instance(void) {
        model::IPModel model;
        auto&          x = model.create_variables("x", 6, 0, 1);
        auto&          c = model.create_constraints("c", 2);
        c(0)             = (x(0) + x(1) + x(2) + x(3) + x(4) + x(5) >= 2);
        c(1)             = (x(0) + x(2) + x(4) <= 2);
        model.minimize(x(0) + 2 * x(1) + 3 * x(2) + 4 * x(3) + 5 * x(4) +
                       6 * x(5));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        model.builder().build(option, false);
        model.updater().update();
        return model.matrix_model_handler().export_matrix_model(false, true,
                                                                false);
    }

    matrix_model::MatrixModel create_mixed_unit_instance(void) {
        model::IPModel model;
        auto&          x = model.create_variables("x", 6, 0, 1);
        auto&          c = model.create_constraints("c", 2);
        c(0)             = (x(0) - x(1) + x(2) - x(3) + x(4) - x(5) >= 1);
        c(1)             = (x(0) + x(1) - x(2) - x(3) + x(4) + x(5) <= 2);
        model.minimize(x(0) + 2 * x(1) + 3 * x(2) + 4 * x(3) + 5 * x(4) +
                       6 * x(5));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        model.builder().build(option, false);
        model.updater().update();
        return model.matrix_model_handler().export_matrix_model(false, true,
                                                                false);
    }

    matrix_model::MatrixModel create_general_instance(void) {
        model::IPModel model;
        auto&          x = model.create_variables("x", 6, 0, 1);
        auto&          c = model.create_constraints("c", 2);
        c(0) = (2 * x(0) + 3 * x(1) - x(2) + 4 * x(3) + x(4) - 2 * x(5) >= 3);
        c(1) = (x(0) + 5 * x(1) + 2 * x(2) + x(3) - 3 * x(4) + x(5) <= 4);
        model.minimize(x(0) + 2 * x(1) + 3 * x(2) + 4 * x(3) + 5 * x(4) +
                       6 * x(5));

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
TEST_F(TestLagrangeDualCoreMatrixKernel, constructor) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreMatrixKernel, initialize) {
    LagrangeDualCoreMatrixKernel kernel;
    kernel.initialize();
    EXPECT_EQ(LagrangeDualCoreCoefficientMode::GENERAL,
              kernel.coefficient_mode());
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreMatrixKernel, setup) {
    LagrangeDualCoreMatrixKernel kernel;

    auto row_uniform_instance = this->create_row_uniform_unit_instance();
    kernel.setup(&row_uniform_instance);
    EXPECT_EQ(LagrangeDualCoreCoefficientMode::ROW_UNIFORM_UNIT,
              kernel.coefficient_mode());

    auto mixed_unit_instance = this->create_mixed_unit_instance();
    kernel.setup(&mixed_unit_instance);
    EXPECT_EQ(LagrangeDualCoreCoefficientMode::MIXED_UNIT,
              kernel.coefficient_mode());

    auto general_instance = this->create_general_instance();
    kernel.setup(&general_instance);
    EXPECT_EQ(LagrangeDualCoreCoefficientMode::GENERAL,
              kernel.coefficient_mode());
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreMatrixKernel, compute_reduced_costs) {
    auto verify_reduced_costs =
        [](const matrix_model::MatrixModel& a_INSTANCE) {
            LagrangeDualCoreMatrixKernel kernel;
            kernel.setup(&a_INSTANCE);

            const int NUMBER_OF_VARIABLES   = a_INSTANCE.number_of_variables;
            const int NUMBER_OF_CONSTRAINTS = a_INSTANCE.number_of_constraints;

            utility::sparse::Vector dual;
            dual.setup(NUMBER_OF_CONSTRAINTS, 0.0);
            for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                dual[i] = 0.5 * (i + 1) - 0.25 * (i % 2);
            }

            utility::sparse::Vector reduced_costs;
            reduced_costs.setup(NUMBER_OF_VARIABLES, 0.0);
            kernel.compute_reduced_costs(dual, &reduced_costs);

            const auto& TRANSPOSE_MATRIX =
                a_INSTANCE.dual_constraint_coefficients;
            for (int j = 0; j < NUMBER_OF_VARIABLES; j++) {
                double expected = a_INSTANCE.objective_coefficients[j];
                for (int k = TRANSPOSE_MATRIX.row_ptrs[j];
                     k < TRANSPOSE_MATRIX.row_ptrs[j + 1]; k++) {
                    expected -= TRANSPOSE_MATRIX.values[k] *
                                dual[TRANSPOSE_MATRIX.column_indices[k]];
                }
                EXPECT_NEAR(expected, reduced_costs[j], 1e-12);
            }
        };

    verify_reduced_costs(this->create_row_uniform_unit_instance());
    verify_reduced_costs(this->create_mixed_unit_instance());
    verify_reduced_costs(this->create_general_instance());
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreMatrixKernel, compute_constraint_product) {
    auto verify_constraint_product =
        [](const matrix_model::MatrixModel& a_INSTANCE) {
            LagrangeDualCoreMatrixKernel kernel;
            kernel.setup(&a_INSTANCE);

            const int NUMBER_OF_VARIABLES   = a_INSTANCE.number_of_variables;
            const int NUMBER_OF_CONSTRAINTS = a_INSTANCE.number_of_constraints;

            std::vector<int> primal(NUMBER_OF_VARIABLES, 0);
            for (int j = 0; j < NUMBER_OF_VARIABLES; j++) {
                primal[j] = (j % 3 == 0) ? 1 : 0;
            }

            utility::sparse::Vector dual_product;
            dual_product.setup(NUMBER_OF_CONSTRAINTS, 0.0);
            kernel.compute_constraint_product(primal, &dual_product);

            const auto& CONSTRAINT_MATRIX = a_INSTANCE.constraint_coefficients;
            for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                double expected = 0.0;
                for (int k = CONSTRAINT_MATRIX.row_ptrs[i];
                     k < CONSTRAINT_MATRIX.row_ptrs[i + 1]; k++) {
                    expected += CONSTRAINT_MATRIX.values[k] *
                                primal[CONSTRAINT_MATRIX.column_indices[k]];
                }
                EXPECT_NEAR(expected, dual_product[i], 1e-12);
            }
        };

    verify_constraint_product(this->create_row_uniform_unit_instance());
    verify_constraint_product(this->create_mixed_unit_instance());
    verify_constraint_product(this->create_general_instance());
}

/*****************************************************************************/
TEST_F(TestLagrangeDualCoreMatrixKernel, coefficient_mode) {
    /// This test is covered by setup().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

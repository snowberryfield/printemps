/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;

/*****************************************************************************/
class TestMatrixModel : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestMatrixModel, initialize) {
    matrix_model::MatrixModel matrix_model;
    EXPECT_EQ(0, matrix_model.number_of_variables);
    EXPECT_EQ(0, matrix_model.number_of_constraints);
    EXPECT_DOUBLE_EQ(0.0, matrix_model.objective_offset);
    EXPECT_TRUE(matrix_model.is_variable_lower_unbounded.empty());
    EXPECT_TRUE(matrix_model.is_variable_upper_unbounded.empty());
    EXPECT_EQ(std::make_pair(0, 0), matrix_model.binary_variable_index_range);
    EXPECT_EQ(std::make_pair(0, 0), matrix_model.integer_variable_index_range);
    EXPECT_EQ(std::make_pair(0, 0),
              matrix_model.selection_variable_index_range);
    EXPECT_TRUE(matrix_model.selection_group_offsets.empty());
    EXPECT_EQ(std::make_pair(0, 0), matrix_model.less_constraint_index_range);
    EXPECT_EQ(std::make_pair(0, 0), matrix_model.equal_constraint_index_range);
    EXPECT_EQ(std::make_pair(0, 0),
              matrix_model.greater_constraint_index_range);
    EXPECT_TRUE(matrix_model.is_minimization);
    EXPECT_EQ(nullptr, matrix_model.reference_ptr);
    EXPECT_TRUE(matrix_model.variable_index_map.empty());
    EXPECT_TRUE(matrix_model.constraint_index_map.empty());

    /// Mutate and reset via initialize()
    matrix_model.number_of_variables   = 5;
    matrix_model.number_of_constraints = 3;
    matrix_model.objective_offset      = 42.0;
    matrix_model.is_minimization       = false;
    matrix_model.selection_group_offsets.push_back(2);
    matrix_model.initialize();

    EXPECT_EQ(0, matrix_model.number_of_variables);
    EXPECT_EQ(0, matrix_model.number_of_constraints);
    EXPECT_DOUBLE_EQ(0.0, matrix_model.objective_offset);
    EXPECT_TRUE(matrix_model.is_minimization);
    EXPECT_TRUE(matrix_model.selection_group_offsets.empty());
}

/*****************************************************************************/
TEST_F(TestMatrixModel, scaling) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 10);
    model.create_constraint("c0", 10 * x(0) + 20 * x(1) <= 100);
    model.create_constraint("c1", x(0) + 2 * x(1) >= 4);
    model.minimize(3 * x(0) + 5 * x(1));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;

    model.builder().build(option, false);
    model.updater().update();

    /// Zero scaling (identity): builds dual transpose without altering values
    {
        auto instance =
            model.matrix_model_handler().export_matrix_model(false, false);
        const auto ORIGINAL_OBJECTIVE = instance.objective_coefficients.values;
        const auto ORIGINAL_LOWER     = instance.variable_lower_bounds.values;
        const auto ORIGINAL_UPPER     = instance.variable_upper_bounds.values;

        instance.scaling(0, false);

        EXPECT_EQ(instance.number_of_variables,
                  instance.dual_constraint_coefficients.number_of_rows);
        EXPECT_EQ(instance.number_of_constraints,
                  instance.dual_constraint_coefficients.number_of_columns);
        for (size_t i = 0; i < ORIGINAL_OBJECTIVE.size(); i++) {
            EXPECT_DOUBLE_EQ(ORIGINAL_OBJECTIVE[i],
                             instance.objective_coefficients.values[i]);
            EXPECT_DOUBLE_EQ(ORIGINAL_LOWER[i],
                             instance.variable_lower_bounds.values[i]);
            EXPECT_DOUBLE_EQ(ORIGINAL_UPPER[i],
                             instance.variable_upper_bounds.values[i]);
        }
    }

    /// Ruiz + Pock-Chambolle scaling preserves scaled primal/dual consistency
    {
        auto instance =
            model.matrix_model_handler().export_matrix_model(false, false);
        const auto ORIGINAL_OBJECTIVE = instance.objective_coefficients.values;
        const auto ORIGINAL_UPPER     = instance.variable_upper_bounds.values;

        instance.scaling(10, true);

        const auto& ROW_SCALER    = instance.constraint_coefficients.row_scaler;
        const auto& COLUMN_SCALER =
            instance.constraint_coefficients.column_scaler;

        EXPECT_EQ(instance.number_of_constraints,
                  static_cast<int>(ROW_SCALER.diagonal_vector.values.size()));
        EXPECT_EQ(instance.number_of_variables,
                  static_cast<int>(COLUMN_SCALER.diagonal_vector.values.size()));
        EXPECT_EQ(instance.number_of_variables,
                  instance.dual_constraint_coefficients.number_of_rows);
        EXPECT_EQ(instance.number_of_constraints,
                  instance.dual_constraint_coefficients.number_of_columns);

        for (int i = 0; i < instance.number_of_variables; i++) {
            EXPECT_GT(COLUMN_SCALER.diagonal_vector.values[i], 0.0);
            EXPECT_NEAR(
                ORIGINAL_OBJECTIVE[i] / COLUMN_SCALER.diagonal_vector.values[i],
                instance.objective_coefficients.values[i], 1e-9);
            EXPECT_NEAR(
                ORIGINAL_UPPER[i] * COLUMN_SCALER.diagonal_vector.values[i],
                instance.variable_upper_bounds.values[i], 1e-9);
        }
        for (int i = 0; i < instance.number_of_constraints; i++) {
            EXPECT_GT(ROW_SCALER.diagonal_vector.values[i], 0.0);
        }
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

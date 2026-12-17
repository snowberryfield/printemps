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
TEST(TestMatrixModelHandler, export_matrix_model) {
    /// Basic export with and without transpose construction
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 4, -10, 10);
        auto& f = model.create_constraints("f", 3);

        f(0) = 2 * x[0] + 3 * x[1] == 10;  // 1
        f(1) = 4 * x[1] + 5 * x[2] <= 20;  // 0
        f(2) = 6 * x[2] + 7 * x[3] >= 30;  // 2

        x[0].reset_bound();
        x[0] = 10;

        model.minimize(x.sum());
        option::Option option;
        option.preprocess.is_enabled_presolve = false;
        model.builder().build(option, false);

        auto mm_instance = model.matrix_model_handler().export_matrix_model();

        EXPECT_EQ(3, mm_instance.number_of_constraints);
        EXPECT_EQ(4, mm_instance.number_of_variables);
        EXPECT_DOUBLE_EQ(0.0, mm_instance.objective_offset);
        EXPECT_DOUBLE_EQ(1.0, mm_instance.objective_coefficients[0]);
        EXPECT_DOUBLE_EQ(1.0, mm_instance.objective_coefficients[1]);
        EXPECT_DOUBLE_EQ(1.0, mm_instance.objective_coefficients[2]);
        EXPECT_DOUBLE_EQ(1.0, mm_instance.objective_coefficients[3]);

        EXPECT_DOUBLE_EQ(printemps::constant::INT_HALF_MIN,
                         mm_instance.variable_lower_bounds[0]);
        EXPECT_DOUBLE_EQ(-10, mm_instance.variable_lower_bounds[1]);
        EXPECT_DOUBLE_EQ(-10, mm_instance.variable_lower_bounds[2]);
        EXPECT_DOUBLE_EQ(-10, mm_instance.variable_lower_bounds[3]);

        EXPECT_DOUBLE_EQ(printemps::constant::INT_HALF_MAX,
                         mm_instance.variable_upper_bounds[0]);
        EXPECT_DOUBLE_EQ(10, mm_instance.variable_upper_bounds[1]);
        EXPECT_DOUBLE_EQ(10, mm_instance.variable_upper_bounds[2]);
        EXPECT_DOUBLE_EQ(10, mm_instance.variable_upper_bounds[3]);

        EXPECT_DOUBLE_EQ(10, mm_instance.variable_initial_solution[0]);
        EXPECT_DOUBLE_EQ(0, mm_instance.variable_initial_solution[1]);
        EXPECT_DOUBLE_EQ(0, mm_instance.variable_initial_solution[2]);
        EXPECT_DOUBLE_EQ(0, mm_instance.variable_initial_solution[3]);

        EXPECT_DOUBLE_EQ(-4, mm_instance.constraint_coefficients.values[0]);
        EXPECT_DOUBLE_EQ(-5, mm_instance.constraint_coefficients.values[1]);
        EXPECT_DOUBLE_EQ(2, mm_instance.constraint_coefficients.values[2]);
        EXPECT_DOUBLE_EQ(3, mm_instance.constraint_coefficients.values[3]);
        EXPECT_DOUBLE_EQ(6, mm_instance.constraint_coefficients.values[4]);
        EXPECT_DOUBLE_EQ(7, mm_instance.constraint_coefficients.values[5]);

        EXPECT_EQ(1, mm_instance.is_variable_lower_unbounded[0]);
        EXPECT_EQ(0, mm_instance.is_variable_lower_unbounded[3]);
        EXPECT_EQ(1, mm_instance.is_variable_upper_unbounded[0]);
        EXPECT_EQ(0, mm_instance.is_variable_upper_unbounded[3]);

        EXPECT_DOUBLE_EQ(-20.0, mm_instance.dual_objective_coefficients[0]);
        EXPECT_DOUBLE_EQ(10.0, mm_instance.dual_objective_coefficients[1]);
        EXPECT_DOUBLE_EQ(30.0, mm_instance.dual_objective_coefficients[2]);

        EXPECT_DOUBLE_EQ(0, mm_instance.dual_lower_bounds[0]);
        EXPECT_DOUBLE_EQ(std::numeric_limits<double>::lowest(),
                         mm_instance.dual_lower_bounds[1]);
        EXPECT_DOUBLE_EQ(0, mm_instance.dual_lower_bounds[2]);

        EXPECT_DOUBLE_EQ(std::numeric_limits<double>::max(),
                         mm_instance.dual_upper_bounds[0]);
        EXPECT_DOUBLE_EQ(std::numeric_limits<double>::max(),
                         mm_instance.dual_upper_bounds[1]);
        EXPECT_DOUBLE_EQ(std::numeric_limits<double>::max(),
                         mm_instance.dual_upper_bounds[2]);

        EXPECT_DOUBLE_EQ(0, mm_instance.dual_initial_solution[0]);
        EXPECT_DOUBLE_EQ(0, mm_instance.dual_initial_solution[1]);
        EXPECT_DOUBLE_EQ(0, mm_instance.dual_initial_solution[2]);
        EXPECT_EQ(4, mm_instance.dual_constraint_coefficients.number_of_rows);
        EXPECT_EQ(3,
                  mm_instance.dual_constraint_coefficients.number_of_columns);

        // Export with a_BUILD_TRANSPOSE = false skips transpose construction
        auto matrix_model_without_transpose =
            model.matrix_model_handler().export_matrix_model(false, false);
        EXPECT_EQ(3, matrix_model_without_transpose.number_of_constraints);
        EXPECT_EQ(4, matrix_model_without_transpose.number_of_variables);
        EXPECT_EQ(0, matrix_model_without_transpose.dual_constraint_coefficients
                         .number_of_rows);
        EXPECT_EQ(6,
                  static_cast<int>(matrix_model_without_transpose
                                       .constraint_coefficients.values.size()));
    }

    /// Objective constant offset and selection constraint exclusion
    {
        model::Model<int, double> model;

        auto& b = model.create_variables("b", 2, 0, 1);
        auto& z = model.create_variables("z", 1, 0, 5);
        auto& s = model.create_variables("s", 3, 0, 1);
        auto& c = model.create_constraints("c", 2);

        c(0) = s[0] + s[1] + s[2] == 1;
        c(1) = b[0] + b[1] + z[0] + s[0] >= 1;
        model.minimize(2 * b[0] + 3 * b[1] + z[0] + 4 * s[0] + 5 * s[1] +
                       6 * s[2] + 7);

        option::Option option;
        option.preprocess.is_enabled_presolve = false;
        option.neighborhood.selection_mode    = option::selection_mode::Defined;
        model.builder().build(option, false);

        auto matrix_model_with_selection =
            model.matrix_model_handler().export_matrix_model(false, true, true);
        EXPECT_EQ(2, matrix_model_with_selection.number_of_constraints);
        EXPECT_EQ(6, matrix_model_with_selection.number_of_variables);
        EXPECT_DOUBLE_EQ(7.0, matrix_model_with_selection.objective_offset);

        auto matrix_model_without_selection =
            model.matrix_model_handler().export_matrix_model(false, true,
                                                             false);
        EXPECT_EQ(1, matrix_model_without_selection.number_of_constraints);
        EXPECT_EQ(6, matrix_model_without_selection.number_of_variables);
        EXPECT_DOUBLE_EQ(7.0, matrix_model_without_selection.objective_offset);
        EXPECT_EQ(std::make_pair(0, 2),
                  matrix_model_without_selection.binary_variable_index_range);
        EXPECT_EQ(std::make_pair(2, 3),
                  matrix_model_without_selection.integer_variable_index_range);
        EXPECT_EQ(
            std::make_pair(3, 6),
            matrix_model_without_selection.selection_variable_index_range);
        ASSERT_EQ(
            2u, matrix_model_without_selection.selection_group_offsets.size());
        EXPECT_EQ(3, matrix_model_without_selection.selection_group_offsets[0]);
        EXPECT_EQ(6, matrix_model_without_selection.selection_group_offsets[1]);
    }
}

/*****************************************************************************/
TEST(TestMatrixModelHandler, import_solution) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 4, -10, 10);
    auto& f = model.create_constraints("f", 3);

    f(0) = 2 * x[0] + 3 * x[1] == 10;
    f(1) = 4 * x[1] + 5 * x[2] <= 20;
    f(2) = 6 * x[2] + 7 * x[3] >= 30;

    option::Option option;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);

    auto mm_instance = model.matrix_model_handler().export_matrix_model();
    std::vector<int> correct_solution = {2, 3, 4, 5};
    EXPECT_NO_THROW(
        model.matrix_model_handler().import_solution(correct_solution));
    EXPECT_EQ(2, x[0].value());
    EXPECT_EQ(3, x[1].value());
    EXPECT_EQ(4, x[2].value());
    EXPECT_EQ(5, x[3].value());
}

/*****************************************************************************/
TEST(TestMatrixModelHandler, import_solution_throws) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 4, -10, 10);
    auto& f = model.create_constraints("f", 3);

    f(0) = 2 * x[0] + 3 * x[1] == 10;
    f(1) = 4 * x[1] + 5 * x[2] <= 20;
    f(2) = 6 * x[2] + 7 * x[3] >= 30;

    option::Option option;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);

    // Case 1: Calling import_solution before export_matrix_model should throw
    // std::runtime_error
    std::vector<int> solution = {1, 2, 3, 4};
    EXPECT_THROW(model.matrix_model_handler().import_solution(solution),
                 std::runtime_error);

    // Case 2: After export, calling with mismatched size should throw
    // std::runtime_error
    auto mm_instance = model.matrix_model_handler().export_matrix_model();
    std::vector<int> mismatched_solution = {1, 2, 3};
    EXPECT_THROW(
        model.matrix_model_handler().import_solution(mismatched_solution),
        std::runtime_error);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

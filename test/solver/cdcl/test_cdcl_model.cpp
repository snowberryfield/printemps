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
TEST(TestCDCLModel, constructor) {
    CDCLModel model;
    EXPECT_EQ(model.number_of_variables(), 0);
    EXPECT_EQ(model.number_of_constraints(), 0);
}

/*****************************************************************************/
TEST(TestCDCLModel, initialize) {
    CDCLModel model;

    EXPECT_EQ(model.number_of_variables(), 0);
    EXPECT_EQ(model.number_of_constraints(), 0);
    EXPECT_EQ(model.number_of_pseudo_boolean_constraints(), 0);
    EXPECT_EQ(model.number_of_cardinality_constraints(), 0);
    EXPECT_EQ(model.number_of_learned_constraints(), 0);
    EXPECT_TRUE(model.variables().empty());
    EXPECT_TRUE(model.initial_activities().empty());
    EXPECT_TRUE(model.selection_variable_indices().empty());
}

/*****************************************************************************/
TEST(TestCDCLModel, setup) {
    // 2 variables: x0 + x1 >= 1
    matrix_model::MatrixModel matrix_model;
    matrix_model.number_of_variables   = 2;
    matrix_model.number_of_constraints = 1;

    matrix_model.constraint_coefficients.row_ptrs       = {0, 2};
    matrix_model.constraint_coefficients.column_indices = {0, 1};
    matrix_model.constraint_coefficients.values         = {1.0, 1.0};
    matrix_model.constraint_lower_bounds.values.push_back(1.0);
    matrix_model.constraint_upper_bounds.values.push_back(2.0);

    for (int i = 0; i < 2; i++) {
        matrix_model.variable_lower_bounds.values.push_back(0.0);
        matrix_model.variable_upper_bounds.values.push_back(1.0);
    }

    CDCLStaticModel static_model(&matrix_model);
    CDCLModel       model;
    model.setup(&static_model);

    EXPECT_EQ(model.number_of_variables(), 2);
    EXPECT_GE(model.number_of_constraints(), 1);
    EXPECT_EQ(static_cast<int>(model.variables().size()), 2);
    EXPECT_EQ(model.variable(0).index, 0);
    EXPECT_EQ(model.variable(1).index, 1);
}

/*****************************************************************************/
TEST(TestCDCLModel, setup_initial_propagation_queue) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLModel, assign) {
    matrix_model::MatrixModel matrix_model;
    matrix_model.number_of_variables   = 2;
    matrix_model.number_of_constraints = 1;

    matrix_model.constraint_coefficients.row_ptrs       = {0, 2};
    matrix_model.constraint_coefficients.column_indices = {0, 1};
    matrix_model.constraint_coefficients.values         = {1.0, 1.0};
    matrix_model.constraint_lower_bounds.values.push_back(1.0);
    matrix_model.constraint_upper_bounds.values.push_back(2.0);

    for (int i = 0; i < 2; i++) {
        matrix_model.variable_lower_bounds.values.push_back(0.0);
        matrix_model.variable_upper_bounds.values.push_back(1.0);
    }

    CDCLStaticModel static_model(&matrix_model);
    CDCLModel       model;
    model.setup(&static_model);

    CDCLConstraintReference reason;
    model.assign(0, 1, 1, reason);

    EXPECT_TRUE(model.variable(0).is_assigned());
    EXPECT_EQ(model.variable(0).value, 1);

    model.rollback(0);
    EXPECT_FALSE(model.variable(0).is_assigned());
}

/*****************************************************************************/
TEST(TestCDCLModel, rollback) {
    /// This test is covered by assign().
}

/*****************************************************************************/
TEST(TestCDCLModel, propagate) {
    /// This test is covered by test_cdcl_behavior.cpp.
}

/*****************************************************************************/
TEST(TestCDCLModel, add_learned_constraint) {
    /// This test is covered by test_cdcl_behavior.cpp.
}

/*****************************************************************************/
TEST(TestCDCLModel, reduce_learned_constraints) {
    /// This test is covered by test_cdcl_behavior.cpp.
}

/*****************************************************************************/
TEST(TestCDCLModel, clear_propagation_queue) {
    CDCLModel model;
    EXPECT_NO_THROW(model.clear_propagation_queue());
}

/*****************************************************************************/
TEST(TestCDCLModel, positive_variable_indices) {
    matrix_model::MatrixModel matrix_model;
    matrix_model.number_of_variables   = 2;
    matrix_model.number_of_constraints = 1;

    matrix_model.constraint_coefficients.row_ptrs       = {0, 2};
    matrix_model.constraint_coefficients.column_indices = {0, 1};
    matrix_model.constraint_coefficients.values         = {1.0, 1.0};
    matrix_model.constraint_lower_bounds.values.push_back(1.0);
    matrix_model.constraint_upper_bounds.values.push_back(2.0);

    for (int i = 0; i < 2; i++) {
        matrix_model.variable_lower_bounds.values.push_back(0.0);
        matrix_model.variable_upper_bounds.values.push_back(1.0);
    }

    CDCLStaticModel static_model(&matrix_model);
    CDCLModel       model;
    model.setup(&static_model);

    CDCLConstraintReference reference(CDCLConstraintType::CARDINALITY, 0);
    EXPECT_EQ(
        static_cast<int>(model.positive_variable_indices(reference).size()), 2);
    EXPECT_TRUE(model.negative_variable_indices(reference).empty());
}

/*****************************************************************************/
TEST(TestCDCLModel, negative_variable_indices) {
    /// This test is covered by positive_variable_indices().
}

/*****************************************************************************/
TEST(TestCDCLModel, clause) {
    /// This test is covered by test_cdcl_behavior.cpp.
}

/*****************************************************************************/
TEST(TestCDCLModel, variables) {
    matrix_model::MatrixModel matrix_model;
    matrix_model.number_of_variables   = 2;
    matrix_model.number_of_constraints = 1;

    matrix_model.constraint_coefficients.row_ptrs       = {0, 2};
    matrix_model.constraint_coefficients.column_indices = {0, 1};
    matrix_model.constraint_coefficients.values         = {1.0, 1.0};
    matrix_model.constraint_lower_bounds.values.push_back(1.0);
    matrix_model.constraint_upper_bounds.values.push_back(2.0);

    for (int i = 0; i < 2; i++) {
        matrix_model.variable_lower_bounds.values.push_back(0.0);
        matrix_model.variable_upper_bounds.values.push_back(1.0);
    }

    CDCLStaticModel static_model(&matrix_model);
    CDCLModel       model;
    model.setup(&static_model);

    EXPECT_EQ(static_cast<int>(model.variables().size()), 2);
    EXPECT_EQ(model.variable(0).index, 0);
    model.mutable_variable(0).value = 1;
    EXPECT_EQ(model.variable(0).value, 1);
}

/*****************************************************************************/
TEST(TestCDCLModel, variable) {
    /// This test is covered by variables().
}

/*****************************************************************************/
TEST(TestCDCLModel, mutable_variable) {
    /// This test is covered by variables().
}

/*****************************************************************************/
TEST(TestCDCLModel, initial_activities) {
    matrix_model::MatrixModel matrix_model;
    matrix_model.number_of_variables   = 2;
    matrix_model.number_of_constraints = 1;

    matrix_model.constraint_coefficients.row_ptrs       = {0, 2};
    matrix_model.constraint_coefficients.column_indices = {0, 1};
    matrix_model.constraint_coefficients.values         = {1.0, 1.0};
    matrix_model.constraint_lower_bounds.values.push_back(1.0);
    matrix_model.constraint_upper_bounds.values.push_back(2.0);

    for (int i = 0; i < 2; i++) {
        matrix_model.variable_lower_bounds.values.push_back(0.0);
        matrix_model.variable_upper_bounds.values.push_back(1.0);
    }

    CDCLStaticModel static_model(&matrix_model);
    CDCLModel       model;
    model.setup(&static_model);

    EXPECT_EQ(static_cast<int>(model.initial_activities().size()), 2);
}

/*****************************************************************************/
TEST(TestCDCLModel, number_of_variables) {
    /// This test is covered by initialize() and setup().
}

/*****************************************************************************/
TEST(TestCDCLModel, number_of_pseudo_boolean_constraints) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestCDCLModel, number_of_cardinality_constraints) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestCDCLModel, number_of_learned_constraints) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestCDCLModel, number_of_constraints) {
    /// This test is covered by initialize() and setup().
}

/*****************************************************************************/
TEST(TestCDCLModel, is_selection_variable) {
    CDCLModel model;
    EXPECT_FALSE(model.is_selection_variable(0));
}

/*****************************************************************************/
TEST(TestCDCLModel, selection_variable_indices) {
    CDCLModel model;
    EXPECT_TRUE(model.selection_variable_indices().empty());
}

/*****************************************************************************/
TEST(TestCDCLModel, static_model) {
    CDCLModel model;
    EXPECT_EQ(nullptr, model.static_model());
    EXPECT_TRUE(model.cardinality_states().empty());
    EXPECT_TRUE(model.pseudo_boolean_states().empty());
}

/*****************************************************************************/
TEST(TestCDCLModel, cardinality_states) {
    /// This test is covered by static_model().
}

/*****************************************************************************/
TEST(TestCDCLModel, pseudo_boolean_states) {
    /// This test is covered by static_model().
}

/*****************************************************************************/
TEST(TestCDCLModel, extract_current_solution) {
    matrix_model::MatrixModel matrix_model;
    matrix_model.number_of_variables   = 2;
    matrix_model.number_of_constraints = 1;

    matrix_model.constraint_coefficients.row_ptrs       = {0, 2};
    matrix_model.constraint_coefficients.column_indices = {0, 1};
    matrix_model.constraint_coefficients.values         = {1.0, 1.0};
    matrix_model.constraint_lower_bounds.values.push_back(1.0);
    matrix_model.constraint_upper_bounds.values.push_back(2.0);

    for (int i = 0; i < 2; i++) {
        matrix_model.variable_lower_bounds.values.push_back(0.0);
        matrix_model.variable_upper_bounds.values.push_back(1.0);
    }

    CDCLStaticModel static_model(&matrix_model);
    CDCLModel       model;
    model.setup(&static_model);

    CDCLConstraintReference reason;
    model.assign(0, 1, 1, reason);
    model.assign(1, 0, 1, reason);

    const auto solution = model.extract_current_solution();
    EXPECT_EQ(static_cast<int>(solution.size()), 2);
    EXPECT_EQ(solution[0], 1);
    EXPECT_EQ(solution[1], 0);

    EXPECT_DOUBLE_EQ(model.compute_total_violation(solution), 0.0);

    const std::vector<int> infeasible_solution = {0, 0};
    EXPECT_DOUBLE_EQ(model.compute_total_violation(infeasible_solution), 1.0);
}

/*****************************************************************************/
TEST(TestCDCLModel, compute_total_violation) {
    /// This test is covered by extract_current_solution().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
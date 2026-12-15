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
    EXPECT_EQ(model.number_of_learned_clauses(), 0);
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

    auto      static_model = CDCLStaticModelBuilder::build(&matrix_model);
    CDCLModel model;
    model.setup(&static_model);

    EXPECT_EQ(model.number_of_variables(), 2);
    EXPECT_GE(model.number_of_clauses(), 1);
    EXPECT_EQ(static_cast<int>(model.variables().size()), 2);
    EXPECT_EQ(model.variable(0).index, 0);
    EXPECT_EQ(model.variable(1).index, 1);

    /// Verify initial binary clauses are registered with LBD = 2 and propagate
    {
        model::IPModel ip_model;
        auto&          x = ip_model.create_variables("x", 3, 0, 1);
        auto& c = ip_model.create_constraint("c", x(0) + x(1) + x(2) <= 2);
        (void)c;
        ip_model.minimize(x(0) + x(1) + x(2));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        option.neighborhood.selection_mode    = option::selection_mode::Off;
        ip_model.builder().build(option, false);
        ip_model.updater().update();

        auto instance =
            ip_model.matrix_model_handler().export_matrix_model(false, false);

        auto static_model_with_clauses =
            CDCLStaticModelBuilder::build(&instance);
        model_component::ConstraintGroup<int, double> group;
        // ~x(0) v x(1)  (x(0) = 1 implies x(1) = 1)
        group.implied_binary_clauses.push_back({&x(0), true, &x(1), false});
        CDCLStaticModelBuilder::add_initial_binary_clauses(
            &static_model_with_clauses, {group});
        ASSERT_EQ(1u,
                  static_model_with_clauses.initial_binary_clauses().size());

        CDCLModel cdcl_model(&static_model_with_clauses);
        EXPECT_EQ(2, cdcl_model.number_of_clauses());
        EXPECT_EQ(0, cdcl_model.number_of_learned_clauses());
        EXPECT_EQ(0, cdcl_model.clause_header(0).is_learned);

        const int FIRST_INDEX  = instance.variable_index_map.forward_at(&x(0));
        const int SECOND_INDEX = instance.variable_index_map.forward_at(&x(1));
        const int THIRD_INDEX  = instance.variable_index_map.forward_at(&x(2));
        cdcl_model.assign(FIRST_INDEX, 1, 1, CDCLConstraintReference());

        std::vector<int> trail                  = {FIRST_INDEX};
        int              propagation_queue_head = 0;
        const auto       CONFLICT               = cdcl_model.propagate(
            trail, propagation_queue_head,
            [&](const int a_VARIABLE_INDEX, const int a_VALUE,
                const CDCLConstraintReference& a_REASON) {
                cdcl_model.assign(a_VARIABLE_INDEX, a_VALUE, 1, a_REASON);
                trail.push_back(a_VARIABLE_INDEX);
            });
        EXPECT_EQ(CDCLConstraintType::NONE, CONFLICT.type);
        EXPECT_TRUE(cdcl_model.variable(SECOND_INDEX).is_assigned());
        EXPECT_EQ(1, cdcl_model.variable(SECOND_INDEX).value);
        EXPECT_TRUE(cdcl_model.variable(THIRD_INDEX).is_assigned());
        EXPECT_EQ(0, cdcl_model.variable(THIRD_INDEX).value);
    }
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

    auto      static_model = CDCLStaticModelBuilder::build(&matrix_model);
    CDCLModel model;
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
    matrix_model.number_of_variables   = 3;
    matrix_model.number_of_constraints = 1;

    matrix_model.constraint_coefficients.row_ptrs       = {0, 3};
    matrix_model.constraint_coefficients.column_indices = {0, 1, 2};
    matrix_model.constraint_coefficients.values         = {1.0, 1.0, 1.0};
    matrix_model.constraint_lower_bounds.values.push_back(2.0);
    matrix_model.constraint_upper_bounds.values.push_back(3.0);

    for (int i = 0; i < 3; i++) {
        matrix_model.variable_lower_bounds.values.push_back(0.0);
        matrix_model.variable_upper_bounds.values.push_back(1.0);
    }

    auto      static_model = CDCLStaticModelBuilder::build(&matrix_model);
    CDCLModel model;
    model.setup(&static_model);

    CDCLConstraintReference reference(CDCLConstraintType::CARDINALITY, 0);
    EXPECT_EQ(
        static_cast<int>(model.positive_variable_indices(reference).size()), 3);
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

    auto      static_model = CDCLStaticModelBuilder::build(&matrix_model);
    CDCLModel model;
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

    auto      static_model = CDCLStaticModelBuilder::build(&matrix_model);
    CDCLModel model;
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

    auto      static_model = CDCLStaticModelBuilder::build(&matrix_model);
    CDCLModel model;
    model.setup(&static_model);

    CDCLConstraintReference reason;
    model.assign(0, 1, 1, reason);
    model.assign(1, 0, 1, reason);

    const auto solution =
        CDCLCoreSolutionExtractor::extract_current_solution(model);
    EXPECT_EQ(static_cast<int>(solution.size()), 2);
    EXPECT_EQ(solution[0], 1);
    EXPECT_EQ(solution[1], 0);

    EXPECT_DOUBLE_EQ(CDCLCoreSolutionExtractor::compute_total_violation(
                         model.static_model(), solution),
                     0.0);

    const std::vector<int> infeasible_solution = {0, 0};
    EXPECT_DOUBLE_EQ(CDCLCoreSolutionExtractor::compute_total_violation(
                         model.static_model(), infeasible_solution),
                     1.0);
}

/*****************************************************************************/
TEST(TestCDCLModel, compute_total_violation) {
    /// This test is covered by extract_current_solution().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
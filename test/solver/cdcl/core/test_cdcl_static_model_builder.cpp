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
TEST(TestCDCLStaticModelBuilder, build) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 4, 0, 1);
    auto&          c = model.create_constraints("c", 3);
    // Binary clause: x0 + x1 >= 1
    c(0) = (x(0) + x(1) >= 1);
    // Cardinality constraint: x0 + x1 + x2 + x3 >= 2
    c(1) = (x(0) + x(1) + x(2) + x(3) >= 2);
    // Pseudo-Boolean constraint: 2*x0 + 3*x1 + x2 >= 3
    c(2) = (2 * x(0) + 3 * x(1) + x(2) >= 3);
    model.minimize(x(0) + 2 * x(1) + 3 * x(2) + 4 * x(3));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);
    model.updater().update();

    auto instance =
        model.matrix_model_handler().export_matrix_model(false, false);
    const auto STATIC_MODEL = CDCLStaticModelBuilder::build(&instance);

    EXPECT_EQ(4, STATIC_MODEL.number_of_variables());
    EXPECT_GE(STATIC_MODEL.initial_binary_clauses().size(), 1U);
    EXPECT_GE(STATIC_MODEL.cardinality_constraints().size(), 1U);
    EXPECT_GE(STATIC_MODEL.pseudo_boolean_constraints().size(), 1U);
    EXPECT_EQ(4U, STATIC_MODEL.initial_activities().size());

    // Null instance returns empty static model
    {
        const auto EMPTY = CDCLStaticModelBuilder::build(nullptr);
        EXPECT_EQ(0, EMPTY.number_of_variables());
        EXPECT_EQ(0, EMPTY.number_of_constraints());
    }

    // 3-literal clause, fractional GCD normalization, and trivial empty
    // infeasible constraint
    {
        matrix_model::MatrixModel matrix_model;
        matrix_model.number_of_variables                    = 3;
        matrix_model.number_of_constraints                  = 3;
        matrix_model.constraint_coefficients.row_ptrs       = {0, 3, 5, 5};
        matrix_model.constraint_coefficients.column_indices = {0, 1, 2, 0, 1};
        matrix_model.constraint_coefficients.values = {1.0, 1.0, 1.0, 0.5, 0.5};
        matrix_model.constraint_lower_bounds.values = {1.0, 0.5, 1.0};
        matrix_model.constraint_upper_bounds.values = {
            std::numeric_limits<double>::max(),
            std::numeric_limits<double>::max(),
            std::numeric_limits<double>::max()};
        for (int i = 0; i < 3; i++) {
            matrix_model.variable_lower_bounds.values.push_back(0.0);
            matrix_model.variable_upper_bounds.values.push_back(1.0);
        }
        const auto BUILT = CDCLStaticModelBuilder::build(&matrix_model);
        EXPECT_EQ(1U, BUILT.initial_clauses().size());
        EXPECT_EQ(1U, BUILT.initial_binary_clauses().size());
        EXPECT_EQ(1U, BUILT.cardinality_constraints().size());
        EXPECT_EQ(1, BUILT.cardinality_constraints()[0].rhs);
    }
}

/*****************************************************************************/
TEST(TestCDCLStaticModelBuilder, add_dual_bound_constraint) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("c", x(0) + x(1) + x(2) >= 1);
    model.minimize(2 * x(0) + 3 * x(1) + 4 * x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);
    model.updater().update();

    auto instance =
        model.matrix_model_handler().export_matrix_model(false, false);
    auto static_model = CDCLStaticModelBuilder::build(&instance);

    const size_t BEFORE_PSEUDO_BOOLEAN =
        static_model.pseudo_boolean_constraints().size();

    // Non-finite or non-integer dual bound returns false
    EXPECT_FALSE(CDCLStaticModelBuilder::add_dual_bound_constraint(
        &static_model, std::numeric_limits<double>::infinity()));
    EXPECT_FALSE(
        CDCLStaticModelBuilder::add_dual_bound_constraint(&static_model, 2.5));

    // Valid integer dual bound adds a Pseudo-Boolean constraint
    EXPECT_TRUE(
        CDCLStaticModelBuilder::add_dual_bound_constraint(&static_model, 3.0));
    EXPECT_GT(static_model.pseudo_boolean_constraints().size(),
              BEFORE_PSEUDO_BOOLEAN);

    // Trivially satisfied dual bound (rhs <= 0) returns false
    EXPECT_FALSE(
        CDCLStaticModelBuilder::add_dual_bound_constraint(&static_model, -5.0));

    // Maximization problem: dual bound sign is flipped to minimization form
    {
        model::IPModel max_model;
        auto&          y = max_model.create_variables("y", 3, 0, 1);
        max_model.create_constraint("c", y(0) + y(1) + y(2) >= 1);
        max_model.maximize(2 * y(0) + 3 * y(1) + 4 * y(2));
        max_model.builder().build(option, false);
        max_model.updater().update();

        auto max_instance =
            max_model.matrix_model_handler().export_matrix_model(false, false);
        auto max_static = CDCLStaticModelBuilder::build(&max_instance);
        EXPECT_TRUE(CDCLStaticModelBuilder::add_dual_bound_constraint(
            &max_static, 5.0));
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

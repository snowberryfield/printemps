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
TEST(TestCDCLStaticModel, constructor) {
    CDCLStaticModel default_static_model;
    EXPECT_EQ(default_static_model.number_of_variables(), 0);
    EXPECT_EQ(default_static_model.number_of_constraints(), 0);
    EXPECT_EQ(default_static_model.instance_ptr(), nullptr);
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, initialize) {
    CDCLStaticModel static_model;
    static_model.initialize();
    EXPECT_EQ(static_model.number_of_variables(), 0);
    EXPECT_EQ(static_model.number_of_constraints(), 0);
    EXPECT_EQ(static_model.number_of_cardinality_constraints(), 0);
    EXPECT_EQ(static_model.number_of_pseudo_boolean_constraints(), 0);
    EXPECT_TRUE(static_model.cardinality_constraints().empty());
    EXPECT_TRUE(static_model.pseudo_boolean_constraints().empty());
    EXPECT_TRUE(static_model.selection_variable_indices().empty());
    EXPECT_TRUE(static_model.initial_activities().empty());
    EXPECT_TRUE(static_model.initial_phases().empty());
    EXPECT_TRUE(static_model.initial_binary_clauses().empty());
    EXPECT_EQ(static_model.instance_ptr(), nullptr);
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, setup) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    auto&          c = model.create_constraints("c", 2);
    c(0)             = (x(0) + x(1) + x(2) == 1);
    c(1)             = (2 * x(0) + 3 * x(1) + x(2) <= 3);
    model.minimize(x(0) + 2 * x(1) + 3 * x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.neighborhood.selection_mode    = option::selection_mode::Defined;
    model.builder().build(option, false);
    model.updater().update();

    auto instance =
        model.matrix_model_handler().export_matrix_model(false, false);

    auto static_model = CDCLStaticModelBuilder::build(&instance);
    EXPECT_EQ(static_model.number_of_variables(), 3);
    EXPECT_GT(static_model.number_of_constraints(), 0);
    EXPECT_EQ(
        static_model.number_of_constraints(),
        static_model.number_of_cardinality_constraints() +
            static_model.number_of_pseudo_boolean_constraints() +
            static_cast<int>(static_model.initial_binary_clauses().size() +
                             static_model.initial_clauses().size()));
    EXPECT_EQ(static_model.initial_activities().size(), 3u);
    EXPECT_EQ(static_model.initial_phases().size(), 3u);
    EXPECT_EQ(static_model.instance_ptr(), &instance);
    EXPECT_EQ(static_model.pseudo_boolean_positive_offsets().size(), 4u);
    EXPECT_EQ(static_model.pseudo_boolean_negative_offsets().size(), 4u);
    EXPECT_EQ(static_model.cardinality_positive_offsets().size(), 4u);
    EXPECT_EQ(static_model.cardinality_negative_offsets().size(), 4u);

    /// Verify sharing a single CDCLStaticModel across multiple CDCLModels
    CDCLModel first_model(&static_model);
    CDCLModel second_model(&static_model);
    first_model.assign(0, 1, 1, CDCLConstraintReference());
    EXPECT_EQ(first_model.variable(0).value, 1);
    EXPECT_EQ(second_model.variable(0).value, -1);
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, setup_variables) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, setup_selections) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, setup_constraints) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, setup_initial_activities) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, setup_initial_phases) {
    // 1. Neutral variables (zero constraint polarity score):
    // negative minimization objective coefficient -> phase 1, otherwise 0.
    {
        matrix_model::MatrixModel matrix_model;
        matrix_model.number_of_variables              = 3;
        matrix_model.number_of_constraints            = 0;
        matrix_model.constraint_coefficients.row_ptrs = {0};
        matrix_model.objective_coefficients.values    = {-5.0, 0.0, 3.0};
        for (int i = 0; i < 3; i++) {
            matrix_model.variable_lower_bounds.values.push_back(0.0);
            matrix_model.variable_upper_bounds.values.push_back(1.0);
        }

        auto static_model = CDCLStaticModelBuilder::build(&matrix_model);
        ASSERT_EQ(static_model.initial_phases().size(), 3u);
        EXPECT_EQ(static_model.initial_phases()[0], 1);
        EXPECT_EQ(static_model.initial_phases()[1], 0);
        EXPECT_EQ(static_model.initial_phases()[2], 0);
    }

    // 2. General PB lower-bound constraint (positive literals only -> phase 1)
    {
        matrix_model::MatrixModel matrix_model;
        matrix_model.number_of_variables                    = 3;
        matrix_model.number_of_constraints                  = 1;
        matrix_model.constraint_coefficients.row_ptrs       = {0, 3};
        matrix_model.constraint_coefficients.column_indices = {0, 1, 2};
        matrix_model.constraint_coefficients.values         = {2.0, 3.0, 4.0};
        matrix_model.constraint_lower_bounds.values.push_back(2.0);
        matrix_model.constraint_upper_bounds.values.push_back(10.0);
        for (int i = 0; i < 3; i++) {
            matrix_model.variable_lower_bounds.values.push_back(0.0);
            matrix_model.variable_upper_bounds.values.push_back(1.0);
        }

        auto static_model = CDCLStaticModelBuilder::build(&matrix_model);
        ASSERT_EQ(static_model.initial_phases().size(), 3u);
        EXPECT_EQ(static_model.initial_phases()[0], 1);
        EXPECT_EQ(static_model.initial_phases()[1], 1);
        EXPECT_EQ(static_model.initial_phases()[2], 1);
    }

    // 3. General PB upper-bound constraint (negative literals only -> phase 0)
    {
        matrix_model::MatrixModel matrix_model;
        matrix_model.number_of_variables                    = 3;
        matrix_model.number_of_constraints                  = 1;
        matrix_model.constraint_coefficients.row_ptrs       = {0, 3};
        matrix_model.constraint_coefficients.column_indices = {0, 1, 2};
        matrix_model.constraint_coefficients.values         = {2.0, 3.0, 4.0};
        matrix_model.constraint_lower_bounds.values.push_back(0.0);
        matrix_model.constraint_upper_bounds.values.push_back(2.0);
        for (int i = 0; i < 3; i++) {
            matrix_model.variable_lower_bounds.values.push_back(0.0);
            matrix_model.variable_upper_bounds.values.push_back(1.0);
        }

        auto static_model = CDCLStaticModelBuilder::build(&matrix_model);
        ASSERT_EQ(static_model.initial_phases().size(), 3u);
        EXPECT_EQ(static_model.initial_phases()[0], 0);
        EXPECT_EQ(static_model.initial_phases()[1], 0);
        EXPECT_EQ(static_model.initial_phases()[2], 0);
    }
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, number_of_variables) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, number_of_constraints) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, number_of_cardinality_constraints) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, number_of_pseudo_boolean_constraints) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, cardinality_constraints) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, selection_variable_indices) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, initial_activities) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, initial_phases) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, instance_ptr) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, pseudo_boolean_constraints) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, variable_to_pseudo_boolean_positive_constraints) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, variable_to_pseudo_boolean_negative_constraints) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, variable_to_cardinality_positive_constraints) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, variable_to_cardinality_negative_constraints) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, original_constraint_ptr) {
    CDCLStaticModel static_model;
    EXPECT_EQ(nullptr,
              static_model.original_constraint_ptr(
                  CDCLConstraintReference(CDCLConstraintType::CARDINALITY, 0)));
    EXPECT_EQ(nullptr,
              static_model.original_constraint_ptr(CDCLConstraintReference(
                  CDCLConstraintType::PSEUDO_BOOLEAN, 0)));
    EXPECT_EQ(nullptr,
              static_model.original_constraint_ptr(
                  CDCLConstraintReference(CDCLConstraintType::CLAUSE, 0)));
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, initial_binary_clauses) {
    /// This test is covered by initialize() and add_initial_binary_clauses().
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, add_initial_binary_clauses) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 4, 0, 1);
    auto&          c = model.create_constraints("c", 2);
    // Existing 2-literal clause: x(0) + x(1) >= 1  (x0 v x1)
    c(0) = (x(0) + x(1) >= 1);
    c(1) = (x(0) + x(1) + x(2) + x(3) <= 3);
    model.minimize(x(0) + x(1) + x(2) + x(3));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.neighborhood.selection_mode    = option::selection_mode::Off;
    model.builder().build(option, false);
    model.updater().update();

    auto instance =
        model.matrix_model_handler().export_matrix_model(false, false);

    auto static_model = CDCLStaticModelBuilder::build(&instance);
    // c(0): x(0) + x(1) >= 1 is registered directly as an initial binary clause
    EXPECT_EQ(1u, static_model.initial_binary_clauses().size());

    model_component::ConstraintGroup<int, double> group;
    // Duplicate of existing c(0): x(0) v x(1) -> must be skipped
    group.implied_binary_clauses.push_back({&x(0), false, &x(1), false});
    // New implied binary clause: ~x(0) v x(2) -> added
    group.implied_binary_clauses.push_back({&x(0), true, &x(2), false});
    // Reversed duplicate of ~x(0) v x(2) -> must be skipped
    group.implied_binary_clauses.push_back({&x(2), false, &x(0), true});
    // Self-pair and nullptr -> must be skipped
    group.implied_binary_clauses.push_back({&x(0), false, &x(0), true});
    group.implied_binary_clauses.push_back({nullptr, false, &x(1), false});
    // Equal pair: x(1) == x(2) -> adds (~x1 v x2) and (x1 v ~x2) (2 clauses)
    group.equal_variable_pairs.emplace_back(&x(1), &x(2));
    // Not-equal pair: x(2) != x(3) -> adds (x2 v x3) and (~x2 v ~x3) (2
    // clauses)
    group.not_equal_variable_pairs.emplace_back(&x(2), &x(3));

    EXPECT_EQ(5, CDCLStaticModelBuilder::add_initial_binary_clauses(
                     &static_model, {group}));
    EXPECT_EQ(6u, static_model.initial_binary_clauses().size());

    // Calling again with identical groups must not add duplicates.
    EXPECT_EQ(0, CDCLStaticModelBuilder::add_initial_binary_clauses(
                     &static_model, {group}));
    EXPECT_EQ(6u, static_model.initial_binary_clauses().size());
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, add_dual_bound_constraint_minimization) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c0", x(0) + x(1) >= 1);
    model.minimize(2 * x(0) - 3 * x(1) + 5);

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.neighborhood.selection_mode    = option::selection_mode::Off;
    model.builder().build(option, false);
    model.updater().update();

    auto instance =
        model.matrix_model_handler().export_matrix_model(false, false);

    auto      static_model        = CDCLStaticModelBuilder::build(&instance);
    const int INITIAL_CONSTRAINTS = static_model.number_of_constraints();
    const int INITIAL_PB = static_model.number_of_pseudo_boolean_constraints();

    // Non-integer dual bound must be skipped.
    EXPECT_FALSE(
        CDCLStaticModelBuilder::add_dual_bound_constraint(&static_model, 3.5));
    EXPECT_EQ(INITIAL_CONSTRAINTS, static_model.number_of_constraints());

    // Redundant dual bound (<= naive lower bound 5 - 3 = 2) must be skipped.
    EXPECT_FALSE(
        CDCLStaticModelBuilder::add_dual_bound_constraint(&static_model, 2.0));
    EXPECT_EQ(INITIAL_CONSTRAINTS, static_model.number_of_constraints());

    // Non-trivial integer dual bound (4) must add 1 PB constraint:
    // 2 * x0 - 3 * x1 + 5 >= 4  <=>  2 * x0 + 3 * (1 - x1) >= 2
    EXPECT_TRUE(
        CDCLStaticModelBuilder::add_dual_bound_constraint(&static_model, 4.0));
    EXPECT_EQ(INITIAL_PB + 1,
              static_model.number_of_pseudo_boolean_constraints());
    const auto& PB = static_model.pseudo_boolean_constraints().back();
    EXPECT_EQ(2, PB.rhs);
    EXPECT_EQ(nullptr, PB.original_constraint_ptr);
    EXPECT_EQ(1, static_model.pseudo_boolean_positive_offsets()[1] -
                     static_model.pseudo_boolean_positive_offsets()[0]);
    EXPECT_EQ(1, static_model.pseudo_boolean_negative_offsets()[2] -
                     static_model.pseudo_boolean_negative_offsets()[1]);
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, add_dual_bound_constraint_maximization) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c0", x(0) + x(1) >= 1);
    model.maximize(-2 * x(0) + 3 * x(1) - 5);

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.neighborhood.selection_mode    = option::selection_mode::Off;
    model.builder().build(option, false);
    model.updater().update();

    auto instance =
        model.matrix_model_handler().export_matrix_model(false, false);

    auto      static_model = CDCLStaticModelBuilder::build(&instance);
    const int INITIAL_PB = static_model.number_of_pseudo_boolean_constraints();

    // Dual bound -4 in maximization means -2 * x0 + 3 * x1 - 5 <= -4
    // <=> 2 * x0 - 3 * x1 >= -1 <=> 2 * x0 + 3 * (1 - x1) >= 2.
    EXPECT_TRUE(
        CDCLStaticModelBuilder::add_dual_bound_constraint(&static_model, -4.0));
    EXPECT_EQ(INITIAL_PB + 1,
              static_model.number_of_pseudo_boolean_constraints());
    EXPECT_EQ(2, static_model.pseudo_boolean_constraints().back().rhs);
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, add_dual_bound_constraint_cardinality) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("c0", x(0) + x(1) + x(2) <= 2);
    model.minimize(x(0) + x(1) + x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.neighborhood.selection_mode    = option::selection_mode::Off;
    model.builder().build(option, false);
    model.updater().update();

    auto instance =
        model.matrix_model_handler().export_matrix_model(false, false);

    auto      static_model = CDCLStaticModelBuilder::build(&instance);
    const int INITIAL_CARD = static_model.number_of_cardinality_constraints();

    EXPECT_TRUE(
        CDCLStaticModelBuilder::add_dual_bound_constraint(&static_model, 2.0));
    EXPECT_EQ(INITIAL_CARD + 1,
              static_model.number_of_cardinality_constraints());
    const auto& CARD = static_model.cardinality_constraints().back();
    EXPECT_EQ(2, CARD.rhs);
    EXPECT_EQ(3u, CARD.positive_variable_indices.size());
    for (int i = 0; i < 3; i++) {
        EXPECT_GT(static_model.cardinality_positive_offsets()[i + 1] -
                      static_model.cardinality_positive_offsets()[i],
                  0);
    }
}

/*****************************************************************************/
TEST(TestCDCLStaticModel, add_dual_bound_constraint_skips_non_integer) {
    // Non-integer objective coefficient
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 1);
        model.create_constraint("c0", x(0) + x(1) >= 1);
        model.minimize(1.5 * x(0) + x(1));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        option.neighborhood.selection_mode    = option::selection_mode::Off;
        model.builder().build(option, false);
        model.updater().update();

        auto instance =
            model.matrix_model_handler().export_matrix_model(false, false);

        auto static_model = CDCLStaticModelBuilder::build(&instance);
        EXPECT_FALSE(CDCLStaticModelBuilder::add_dual_bound_constraint(
            &static_model, 2.0));
    }

    // Non-integer objective constant
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 1);
        model.create_constraint("c0", x(0) + x(1) >= 1);
        model.minimize(x(0) + x(1) + 0.5);

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        option.neighborhood.selection_mode    = option::selection_mode::Off;
        model.builder().build(option, false);
        model.updater().update();

        auto instance =
            model.matrix_model_handler().export_matrix_model(false, false);

        auto static_model = CDCLStaticModelBuilder::build(&instance);
        EXPECT_FALSE(CDCLStaticModelBuilder::add_dual_bound_constraint(
            &static_model, 2.0));
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

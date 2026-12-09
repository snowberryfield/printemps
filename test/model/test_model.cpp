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
TEST(TestModel, initialize) {
    model::Model<int, double> model;

    /// These declarations are for googletest constraint.
    /// http://opencv.jp/googletestdocs/FAQ.html#faq-the-compiler-complains-about-undefined-reference
    auto max_number_of_variable_proxies =
        model_handler::ComponentCreatorConstant::MAX_NUMBER_OF_VARIABLE_PROXIES;
    auto max_number_of_expression_proxies = model_handler::
        ComponentCreatorConstant::MAX_NUMBER_OF_EXPRESSION_PROXIES;
    auto max_number_of_constraint_proxies = model_handler::
        ComponentCreatorConstant::MAX_NUMBER_OF_CONSTRAINT_PROXIES;

    EXPECT_EQ("", model.name());

    EXPECT_EQ(max_number_of_variable_proxies,
              static_cast<int>(model.variable_proxies().capacity()));
    EXPECT_EQ(max_number_of_expression_proxies,
              static_cast<int>(model.expression_proxies().capacity()));
    EXPECT_EQ(max_number_of_constraint_proxies,
              static_cast<int>(model.constraint_proxies().capacity()));

    EXPECT_TRUE(model.variable_names().empty());
    EXPECT_TRUE(model.expression_names().empty());
    EXPECT_TRUE(model.constraint_names().empty());

    EXPECT_FALSE(model.is_defined_objective());
    EXPECT_TRUE(model.is_minimization());
    EXPECT_FALSE(model.is_solved());
    EXPECT_FALSE(model.is_all_integer_coefficients());
    EXPECT_FALSE(model.is_all_integer_objective_coefficients());
    EXPECT_FALSE(model.is_all_binary_variables());
    EXPECT_FALSE(model.is_monotone());
    EXPECT_FALSE(model.is_feasible());
    EXPECT_FALSE(model.current_is_feasible());
    EXPECT_FALSE(model.previous_is_feasible());
    EXPECT_DOUBLE_EQ(0.0, model.global_penalty_coefficient());
    EXPECT_DOUBLE_EQ(1.0, model.sign());

    EXPECT_TRUE(model.selections().empty());
    EXPECT_TRUE(model.current_violative_constraint_ptrs().empty());

    EXPECT_TRUE(model.flippable_variable_ptr_pairs().empty());
}

/*****************************************************************************/
TEST(TestModel, build) {
    /// This test is covered by test_builder.cpp.
}

/*****************************************************************************/
TEST(TestModel, set_name) {
    model::Model<int, double> model;
    EXPECT_EQ("", model.name());
    model.set_name("name");
    EXPECT_EQ("name", model.name());
}

/*****************************************************************************/
TEST(TestModel, minimize) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, maximize) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, is_defined_objective) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, set_is_minimization) {
    model::Model<int, double> model;
    EXPECT_TRUE(model.is_minimization());
    model.set_is_minimization(false);
    EXPECT_FALSE(model.is_minimization());
    model.set_is_minimization(true);
    EXPECT_TRUE(model.is_minimization());
}

/*****************************************************************************/
TEST(TestModel, is_minimization) {
    /// This test is covered by set_is_minimization().
}

/*****************************************************************************/
TEST(TestModel, set_is_solved) {
    model::Model<int, double> model;
    EXPECT_FALSE(model.is_solved());
    model.set_is_solved(true);
    EXPECT_TRUE(model.is_solved());
    model.set_is_solved(false);
    EXPECT_FALSE(model.is_solved());
}

/*****************************************************************************/
TEST(TestModel, is_solved) {
    /// This test is covered by set_is_solved().
}

/*****************************************************************************/
TEST(TestModel, is_all_integer_coefficients) {
    /// This test is covered by test_builder.cpp.
}

/*****************************************************************************/
TEST(TestModel, is_all_integer_objective_coefficients) {
    /// This test is covered by test_builder.cpp.
}

/*****************************************************************************/
TEST(TestModel, is_all_binary_variables) {
    /// This test is covered by test_builder.cpp.
}

/*****************************************************************************/
TEST(TestModel, is_monotone) {
    /// This test is covered by test_builder.cpp.
}

/*****************************************************************************/
TEST(TestModel, is_feasible) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, current_is_feasible) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, previous_is_feasible) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, set_global_penalty_coefficient) {
    model::Model<int, double> model;
    model.set_global_penalty_coefficient(1E7);
    EXPECT_DOUBLE_EQ(1E7, model.global_penalty_coefficient());
}

/*****************************************************************************/
TEST(TestModel, global_penalty_coefficient) {
    /// This test is covered by set_global_penalty_coefficient().
}

/*****************************************************************************/
TEST(TestModel, sign) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, constructor_arg_name) {
    model::Model<int, double> model("name");
    EXPECT_EQ("name", model.name());
}

/*****************************************************************************/
TEST(TestModel, name) {
    /// This test is covered by set_name().
}

/*****************************************************************************/
TEST(TestModel, create_variable) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, create_variables) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, create_expression) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, create_expressions) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, create_constraint) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, create_constraints) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, variable_proxies) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, expression_proxies) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, constraint_proxies) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, objective) {
    /// This test is covered by test_component_creator.cpp.
}

/*****************************************************************************/
TEST(TestModel, variable_names) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, expression_names) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, constraint_names) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, selections) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, current_violative_constraint_ptrs) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, flippable_variable_ptr_pairs) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestModel, neighborhood) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, problem_size_reducer) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, verifier) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, reference) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, reference_original) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, builder) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, component_creator) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, evaluator) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, updater) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, printer) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, mip_handler) {
    /// This test is covered by test_mip_handler.cpp.
}

/*****************************************************************************/
TEST(TestModel, opb_handler) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, wcnf_handler) {
    /// This test is covered by test_wcnf_handler.cpp.
}

/*****************************************************************************/
TEST(TestModel, json_handler) {
    /// This test is covered by test_json_handler.cpp.
}

/*****************************************************************************/
TEST(TestModel, matrix_model_handler) {
    /// This test is covered by test_matrix_model_handler.cpp.
}

/*****************************************************************************/
TEST(TestModel, initial_solution_handler) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, state_exporter) {
    /// This test is skipped because it is just a getter.
}

/*****************************************************************************/
TEST(TestModel, inspector) {
    /// This test is skipped because it is just a getter.
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
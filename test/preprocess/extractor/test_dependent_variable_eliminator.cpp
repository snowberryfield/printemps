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
class TestDependentVariableEliminator : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestDependentVariableEliminator, flatten_dependent_expressions) {
    /// Multi-hop dependency chain: z == y, y == x
    model::Model<int, double> model;
    auto                     &x = model.create_variable("x", 0, 1);
    auto                     &y = model.create_variable("y", 0, 1);
    auto                     &z = model.create_variable("z", 0, 1);
    x(0).set_name("x");
    y(0).set_name("y");
    z(0).set_name("z");

    auto &c0 = model.create_constraint("c0", y(0) == x(0));
    auto &c1 = model.create_constraint("c1", z(0) == y(0));
    c0(0).set_name("c0");
    c1(0).set_name("c1");
    model.minimize(z(0));

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    option::Option option;
    model.dependent_binary_variable_extractor().run(option, false);
    model.builder().update_derived_components(true, false, 1);

    preprocess::DependentVariableEliminator<int, double> eliminator(&model);
    const auto RESULT = eliminator.run(false);
    EXPECT_GT(static_cast<int>(RESULT.actions.size()), 0);
}

/*****************************************************************************/
TEST_F(TestDependentVariableEliminator, format_message) {
    model::Model<int, double> model;
    auto                     &x = model.create_variable("x", 0, 1);
    x(0).set_name("x");

    preprocess::DependentVariableEliminator<int, double> eliminator(&model);

    {
        preprocess::DependentVariableEliminationAction<int, double> action(
            &x(0),
            preprocess::DependentVariableEliminationTargetType::Objective);
        EXPECT_EQ("Eliminate dependent variable: x (objective)",
                  eliminator.format_message(action));
    }
    {
        preprocess::DependentVariableEliminationAction<int, double> action(
            &x(0),
            preprocess::DependentVariableEliminationTargetType::Constraint,
            "c0");
        EXPECT_EQ("Eliminate dependent variable: x (constraint: c0)",
                  eliminator.format_message(action));
    }
    {
        preprocess::DependentVariableEliminationAction<int, double> action(
            &x(0),
            preprocess::DependentVariableEliminationTargetType::Expression,
            "e0");
        EXPECT_EQ("Eliminate dependent variable: x (expression: e0)",
                  eliminator.format_message(action));
    }
    {
        preprocess::DependentVariableEliminationAction<int, double> action(
            &x(0),
            preprocess::DependentVariableEliminationTargetType::
                DependentExpression,
            "y");
        EXPECT_EQ("Eliminate dependent variable: x (dependent_expression: y)",
                  eliminator.format_message(action));
    }
}

/*****************************************************************************/
TEST_F(TestDependentVariableEliminator, run) {
    model::Model<int, double> model;
    auto                     &x = model.create_variable("x", 0, 1);
    auto                     &y = model.create_variable("y", 0, 1);
    x(0).set_name("x");
    y(0).set_name("y");

    auto &c = model.create_constraint("c", y(0) == x(0));
    c(0).set_name("c");
    model.minimize(y(0));

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    option::Option option;
    model.dependent_binary_variable_extractor().run(option, false);
    model.builder().update_derived_components(true, false, 1);

    preprocess::DependentVariableEliminator<int, double> eliminator(&model);
    const auto RESULT = eliminator.run(false);

    // Eliminated from objective and constraint c
    EXPECT_EQ(2, static_cast<int>(RESULT.actions.size()));
}

/*****************************************************************************/
TEST_F(TestDependentVariableEliminator, LABEL) {
    EXPECT_EQ("Dependent Variable Eliminator",
              (preprocess::DependentVariableEliminator<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestDependentVariableEliminator, collect_dependent_variable_ptrs) {
    model::Model<int, double> model;
    auto                     &x = model.create_variable("x", 0, 1);
    auto                     &y = model.create_variable("y", 0, 1);
    x(0).set_name("x");
    y(0).set_name("y");

    auto &c = model.create_constraint("c", y(0) == x(0));
    c(0).set_name("c");
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    option::Option option;
    model.dependent_binary_variable_extractor().run(option, false);
    model.builder().update_derived_components(true, false, 1);

    preprocess::DependentVariableEliminator<int, double> eliminator(&model);
    const auto VARIABLES = eliminator.collect_dependent_variable_ptrs();

    EXPECT_EQ(1, static_cast<int>(VARIABLES.size()));
    EXPECT_EQ(&y(0), VARIABLES[0]);
}

/*****************************************************************************/
TEST_F(TestDependentVariableEliminator, eliminate) {
    model::Model<int, double> model;
    auto                     &x = model.create_variable("x", 0, 1);
    auto                     &y = model.create_variable("y", 0, 1);
    x(0).set_name("x");
    y(0).set_name("y");

    auto &c = model.create_constraint("c", y(0) == x(0));
    c(0).set_name("c");
    auto &c2 = model.create_constraint("c2", y(0) <= 1);
    c2(0).set_name("c2");
    model.minimize(y(0));

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    option::Option option;
    model.dependent_binary_variable_extractor().run(option, false);
    model.builder().update_derived_components(true, false, 1);

    preprocess::DependentVariableEliminator<int, double> eliminator(&model);
    const auto ACTIONS = eliminator.eliminate();

    // Eliminated from objective, constraint c, and constraint c2
    EXPECT_EQ(3, static_cast<int>(ACTIONS.size()));
    EXPECT_EQ(&y(0), ACTIONS[0].variable_ptr);
    EXPECT_EQ(preprocess::DependentVariableEliminationTargetType::Objective,
              ACTIONS[0].target_type);
    EXPECT_EQ(&y(0), ACTIONS[1].variable_ptr);
    EXPECT_EQ(preprocess::DependentVariableEliminationTargetType::Constraint,
              ACTIONS[1].target_type);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

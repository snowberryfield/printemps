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
class TestObjective : public ::testing::Test {
   protected:
    utility::UniformRandom<std::uniform_int_distribution<>, int>
        m_random_integer;
    utility::UniformRandom<std::uniform_int_distribution<>, int>
        m_random_positive_integer;

    virtual void SetUp(void) {
        m_random_integer.setup(-1000, 1000, 0);
        m_random_positive_integer.setup(1, 1000, 0);
    }
    int random_integer(void) {
        return m_random_integer.generate_random();
    }

    int random_positive_integer(void) {
        return m_random_positive_integer.generate_random();
    }
};

/*****************************************************************************/
TEST_F(TestObjective, create_instance_arg_expression) {
    auto expression =
        model_component::Expression<int, double>::create_instance();
    auto variable = model_component::Variable<int, double>::create_instance();

    auto sensitivity = random_integer();
    auto constant    = random_integer();

    expression = sensitivity * variable + constant;
    auto objective =
        model_component::Objective<int, double>::create_instance(expression);

    auto value = random_integer();
    variable   = value;

    EXPECT_EQ(sensitivity,
              objective.expression().sensitivities().at(&variable));
    EXPECT_EQ(constant, objective.expression().constant_value());
    EXPECT_EQ(0, objective.value());
}

/*****************************************************************************/
TEST_F(TestObjective, initialize) {
    auto objective = model_component::Objective<int, double>::create_instance();

    EXPECT_EQ(0, objective.evaluate());
    EXPECT_EQ(0, objective.evaluate({}));
    EXPECT_TRUE(objective.expression().sensitivities().empty());
    EXPECT_EQ(0, objective.expression().constant_value());
    EXPECT_EQ(0, objective.value());
}

/*****************************************************************************/
TEST_F(TestObjective, setup_arg_expression) {
    auto expression =
        model_component::Expression<int, double>::create_instance();
    auto variable = model_component::Variable<int, double>::create_instance();

    auto sensitivity = random_integer();
    auto constant    = random_integer();

    expression = sensitivity * variable + constant;

    auto objective = model_component::Objective<int, double>::create_instance();
    objective.setup(expression);

    EXPECT_EQ(sensitivity,
              objective.expression().sensitivities().at(&variable));
    EXPECT_EQ(constant, objective.expression().constant_value());
    EXPECT_EQ(0, objective.value());
}

/*****************************************************************************/
TEST_F(TestObjective, evaluate_expression_arg_void) {
    auto expression =
        model_component::Expression<int, double>::create_instance();
    auto variable = model_component::Variable<int, double>::create_instance();

    auto sensitivity = random_integer();
    auto constant    = random_integer();

    expression = sensitivity * variable + constant;

    auto objective =
        model_component::Objective<int, double>::create_instance(expression);

    auto value = random_integer();
    variable   = value;

    auto expected_value = sensitivity * value + constant;
    EXPECT_EQ(expected_value, objective.evaluate());
    objective.update();
    EXPECT_EQ(expected_value, objective.value());
}

/*****************************************************************************/
TEST_F(TestObjective, evaluate_expression_arg_move) {
    auto expression =
        model_component::Expression<int, double>::create_instance();
    auto variable = model_component::Variable<int, double>::create_instance();

    auto sensitivity = random_integer();
    auto constant    = random_integer();

    expression = sensitivity * variable + constant;

    auto objective =
        model_component::Objective<int, double>::create_instance(expression);

    {
        auto value = random_integer();
        variable   = value;
        objective.update();

        auto expected_value = sensitivity * value + constant;
        EXPECT_EQ(expected_value, objective.evaluate());
        objective.update();
        EXPECT_EQ(expected_value, objective.value());
    }
    {
        auto                            value = random_integer();
        neighborhood::Move<int, double> move;
        move.as_general();
        move.as_general();
        move.general.alterations.emplace_back(&variable, value);

        auto expected_value = sensitivity * value + constant;
        EXPECT_EQ(expected_value, objective.evaluate(move));
        objective.update(move);
        EXPECT_EQ(expected_value, objective.value());
    }
}

/*****************************************************************************/
TEST_F(TestObjective, update_arg_void) {
    /// This test is covered by evaluate_expression_arg_void().
}

/*****************************************************************************/
TEST_F(TestObjective, update_arg_move) {
    /// This test is covered by evaluate_expression_arg_move().
}

/*****************************************************************************/
TEST_F(TestObjective, value) {
    /// This test is covered by following tests:
    /// - evaluate_expression_arg_void,
    /// - evaluate_expression_arg_move.
}

/*****************************************************************************/
TEST_F(TestObjective, expression) {
    /// This test is covered by create_instance_arg_expression().
}

/*****************************************************************************/
TEST_F(TestObjective, constant_offset) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    x(0).fix_by(1);
    model.minimize(1.5 * x(0) + 2 * x(1) + 0.25);

    EXPECT_DOUBLE_EQ(1.75, model.objective().constant_offset());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
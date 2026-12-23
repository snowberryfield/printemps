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
class TestConstraintTypeClassifier : public ::testing::Test {
   protected:
    model::Model<int, double> m_model;

    template <class T_Expression>
    void expect_constraint_type(
        const T_Expression&                           a_EXPRESSION,
        const model_component::ConstraintSense        a_SENSE,
        const model_component::ConstraintType         a_EXPECTED_TYPE,
        const std::string&                            a_EXPECTED_LABEL,
        const model_component::Variable<int, double>* a_EXPECTED_KEY_VAR_PTR =
            nullptr) {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(a_EXPRESSION, a_SENSE);
        constraint.update_structure();
        constraint.update_constraint_type();

        EXPECT_TRUE(constraint.is_type(a_EXPECTED_TYPE));
        EXPECT_EQ(a_EXPECTED_TYPE, constraint.type());
        EXPECT_EQ(a_EXPECTED_LABEL, constraint.type_label());
        EXPECT_EQ(a_EXPECTED_KEY_VAR_PTR, constraint.key_variable_ptr());
    }
};

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_empty) {
    auto& f = m_model.create_expression("f");
    f       = 0;

    expect_constraint_type(f(0), model_component::ConstraintSense::Less,
                           model_component::ConstraintType::Empty, "Empty");
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_singleton) {
    auto& x = m_model.create_variable("x", -10, 10);
    expect_constraint_type(2 * x - 10, model_component::ConstraintSense::Less,
                           model_component::ConstraintType::Singleton,
                           "Singleton");
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_exclusive_or) {
    auto& x = m_model.create_variables("x", 2, 0, 1);

    {
        expect_constraint_type(
            x.sum() - 1, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::ExclusiveOR, "Exclusive OR");
    }

    {
        expect_constraint_type(
            -x.sum() + 1, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::ExclusiveOR, "Exclusive OR");
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_exclusive_nor) {
    auto& x = m_model.create_variables("x", 2, 0, 1);
    {
        expect_constraint_type(
            x(0) - x(1), model_component::ConstraintSense::Equal,
            model_component::ConstraintType::ExclusiveNOR, "Exclusive NOR");
    }

    {
        expect_constraint_type(
            -x(0) + x(1), model_component::ConstraintSense::Equal,
            model_component::ConstraintType::ExclusiveNOR, "Exclusive NOR");
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_inverted_integers) {
    auto& x = m_model.create_variables("x", 2, 0, 10);
    x(0).set_name("x_0");
    x(1).set_name("x_1");

    {
        expect_constraint_type(
            x(0) + x(1), model_component::ConstraintSense::Equal,
            model_component::ConstraintType::InvertedIntegers,
            "Inverted Integers", &x(0));
    }

    {
        expect_constraint_type(
            -x(0) - x(1), model_component::ConstraintSense::Equal,
            model_component::ConstraintType::InvertedIntegers,
            "Inverted Integers", &x(0));
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_balanced_integers) {
    auto& x = m_model.create_variables("x", 2, 0, 10);
    x(0).set_name("x_0");
    x(1).set_name("x_1");

    {
        expect_constraint_type(
            x(0) - x(1), model_component::ConstraintSense::Equal,
            model_component::ConstraintType::BalancedIntegers,
            "Balanced Integers", &x(0));
    }

    {
        expect_constraint_type(
            -x(0) + x(1), model_component::ConstraintSense::Equal,
            model_component::ConstraintType::BalancedIntegers,
            "Balanced Integers", &x(0));
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_constant_sum_integers) {
    auto& x = m_model.create_variables("x", 2, 0, 10);
    x(0).set_name("x_0");
    x(1).set_name("x_1");
    {
        expect_constraint_type(
            x(0) + x(1) - 1, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::ConstantSumIntegers,
            "Constant Sum Integers", &x(0));
    }

    {
        expect_constraint_type(
            -x(0) - x(1) + 1, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::ConstantSumIntegers,
            "Constant Sum Integers", &x(0));
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_constant_difference_integers) {
    auto& x = m_model.create_variables("x", 2, 0, 10);
    x(0).set_name("x_0");
    x(1).set_name("x_1");
    {
        expect_constraint_type(
            x(0) - x(1) - 1, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::ConstantDifferenceIntegers,
            "Constant Difference Integers", &x(0));
    }

    {
        expect_constraint_type(
            -x(0) + x(1) + 1, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::ConstantDifferenceIntegers,
            "Constant Difference Integers", &x(0));
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_constant_ratio_integers) {
    auto& x = m_model.create_variables("x", 2, 0, 10);
    x(0).set_name("x_0");
    x(1).set_name("x_1");
    {
        expect_constraint_type(
            2 * x(0) - x(1), model_component::ConstraintSense::Equal,
            model_component::ConstraintType::ConstantRatioIntegers,
            "Constant Ratio Integers", &x(1));
    }

    {
        expect_constraint_type(
            x(0) + 2 * x(1), model_component::ConstraintSense::Equal,
            model_component::ConstraintType::ConstantRatioIntegers,
            "Constant Ratio Integers", &x(0));
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_aggregation) {
    auto& x = m_model.create_variable("x", -10, 10);
    auto& y = m_model.create_variable("y", -10, 10);
    expect_constraint_type(
        2 * x + 3 * y - 10, model_component::ConstraintSense::Equal,
        model_component::ConstraintType::Aggregation, "Aggregation");
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_precedence) {
    auto& x = m_model.create_variable("x", -10, 10);
    auto& y = m_model.create_variable("y", -10, 10);
    {
        expect_constraint_type(
            2 * x - 2 * y - 5, model_component::ConstraintSense::Less,
            model_component::ConstraintType::Precedence, "Precedence");
    }
    {
        expect_constraint_type(
            -2 * x + 2 * y - 5, model_component::ConstraintSense::Less,
            model_component::ConstraintType::Precedence, "Precedence");
    }
    {
        expect_constraint_type(
            2 * x - 2 * y - 5, model_component::ConstraintSense::Greater,
            model_component::ConstraintType::Precedence, "Precedence");
    }
    {
        expect_constraint_type(
            -2 * x + 2 * y - 5, model_component::ConstraintSense::Greater,
            model_component::ConstraintType::Precedence, "Precedence");
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_variable_bound) {
    auto& x = m_model.create_variable("x", 0, 1);
    auto& y = m_model.create_variable("y", 0, 1);

    {
        expect_constraint_type(
            2 * x + 3 * y - 5, model_component::ConstraintSense::Less,
            model_component::ConstraintType::VariableBound, "Variable Bound");
    }
    {
        expect_constraint_type(
            2 * x + 3 * y - 5, model_component::ConstraintSense::Greater,
            model_component::ConstraintType::VariableBound, "Variable Bound");
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_trinomial_exclusive_nor) {
    auto& x = m_model.create_variable("x", 0, 1);
    auto& y = m_model.create_variable("y", 0, 1);
    auto& z = m_model.create_variable("z", 0, 1);

    {
        expect_constraint_type(
            x + y - 2 * z, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::TrinomialExclusiveNOR,
            "Trinomial Exclusive NOR");
    }
    {
        expect_constraint_type(
            -x - y + 2 * z, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::TrinomialExclusiveNOR,
            "Trinomial Exclusive NOR");
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_all_or_nothing) {
    auto& x = m_model.create_variables("x", 5, 0, 1);
    auto& y = m_model.create_variable("y", 0, 1);

    {
        expect_constraint_type(
            x.sum() - 5 * y, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::AllOrNothing, "All Or Nothing");
    }
    {
        expect_constraint_type(
            -x.sum() + 5 * y, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::AllOrNothing, "All Or Nothing");
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_set_partitioning) {
    auto& x = m_model.create_variables("x", 10, 0, 1);
    expect_constraint_type(x.sum() - 1, model_component::ConstraintSense::Equal,
                           model_component::ConstraintType::SetPartitioning,
                           "Set Partitioning");
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_set_packing) {
    auto& x = m_model.create_variables("x", 10, 0, 1);
    expect_constraint_type(x.sum() - 1, model_component::ConstraintSense::Less,
                           model_component::ConstraintType::SetPacking,
                           "Set Packing");
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_set_covering) {
    auto& x = m_model.create_variables("x", 10, 0, 1);
    expect_constraint_type(
        x.sum() - 1, model_component::ConstraintSense::Greater,
        model_component::ConstraintType::SetCovering, "Set Covering");
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_cardinality) {
    auto& x = m_model.create_variables("x", 10, 0, 1);
    expect_constraint_type(x.sum() - 5, model_component::ConstraintSense::Equal,
                           model_component::ConstraintType::Cardinality,
                           "Cardinality");
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_invariant_knapsack) {
    auto& x = m_model.create_variables("x", 10, 0, 1);
    expect_constraint_type(x.sum() - 5, model_component::ConstraintSense::Less,
                           model_component::ConstraintType::InvariantKnapsack,
                           "Invariant Knapsack");
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_multiple_covering) {
    auto& x = m_model.create_variables("x", 10, 0, 1);
    expect_constraint_type(
        x.sum() - 5, model_component::ConstraintSense::Greater,
        model_component::ConstraintType::MultipleCovering, "Multiple Covering");
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_binary_flow) {
    auto& x = m_model.create_variables("x", 10, 0, 1);
    expect_constraint_type(x(0) + x(1) + x(2) - x(3) - x(4) - x(5),
                           model_component::ConstraintSense::Equal,
                           model_component::ConstraintType::BinaryFlow,
                           "Binary Flow");
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_integer_flow) {
    auto& x = m_model.create_variables("x", 10, 0, 10);
    expect_constraint_type(x(0) + x(1) + x(2) - x(3) - x(4) - x(5),
                           model_component::ConstraintSense::Equal,
                           model_component::ConstraintType::IntegerFlow,
                           "Integer Flow");
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_soft_selection) {
    auto& x = m_model.create_variables("x", 10, 0, 1);
    expect_constraint_type(x(0) + x(1) + x(2) + x(3) + x(4) - x(5),
                           model_component::ConstraintSense::Equal,
                           model_component::ConstraintType::SoftSelection,
                           "Soft Selection", &x(5));
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_min_max) {
    auto& x = m_model.create_variable("x", -10, 10);
    auto& y = m_model.create_variable("y", 0, 1);
    auto& z = m_model.create_variable("z", 0, 2);
    {
        expect_constraint_type(
            -x + y + 2 * z + 5, model_component::ConstraintSense::Less,
            model_component::ConstraintType::MinMax, "Min-Max", &x(0));
    }

    {
        expect_constraint_type(
            x - y - 2 * z - 5, model_component::ConstraintSense::Greater,
            model_component::ConstraintType::MinMax, "Min-Max", &x(0));
    }

    {
        expect_constraint_type(
            -x + 20 * y + 20 * z, model_component::ConstraintSense::Less,
            model_component::ConstraintType::MinMax, "Min-Max", &x(0));
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(-x - 20 * y - 20 * z,
                         model_component::ConstraintSense::Less);
        constraint.update_structure();
        constraint.update_constraint_type();
        EXPECT_TRUE(
            constraint.is_type(model_component::ConstraintType::MinMax));
        EXPECT_EQ("Min-Max", constraint.type_label());
    }

    {
        expect_constraint_type(
            -x - 20 * y + 20 * z, model_component::ConstraintSense::Less,
            model_component::ConstraintType::MinMax, "Min-Max", &x(0));
    }

    {
        expect_constraint_type(
            x + 20 * y - 20 * z, model_component::ConstraintSense::Greater,
            model_component::ConstraintType::MinMax, "Min-Max", &x(0));
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(-x + y + z + 5,
                         model_component::ConstraintSense::Less);
        constraint.update_structure();
        constraint.update_constraint_type();

        EXPECT_FALSE(
            constraint.is_type(model_component::ConstraintType::MinMax));
        EXPECT_EQ(nullptr, constraint.key_variable_ptr());
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(-x + 1.5 * y + 2 * z + 5,
                         model_component::ConstraintSense::Less);
        constraint.update_structure();
        constraint.update_constraint_type();

        EXPECT_FALSE(
            constraint.is_type(model_component::ConstraintType::MinMax));
        EXPECT_EQ(nullptr, constraint.key_variable_ptr());
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(-x + y + 2 * z + 5.5,
                         model_component::ConstraintSense::Less);
        constraint.update_structure();
        constraint.update_constraint_type();

        EXPECT_FALSE(
            constraint.is_type(model_component::ConstraintType::MinMax));
        EXPECT_EQ(nullptr, constraint.key_variable_ptr());
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_max_min) {
    auto& x = m_model.create_variable("x", -10, 10);
    auto& y = m_model.create_variable("y", 0, 1);
    auto& z = m_model.create_variable("z", 0, 2);
    {
        expect_constraint_type(
            -x + y + 2 * z - 5, model_component::ConstraintSense::Greater,
            model_component::ConstraintType::MaxMin, "Max-Min", &x(0));
    }

    {
        expect_constraint_type(
            x - y - 2 * z + 5, model_component::ConstraintSense::Less,
            model_component::ConstraintType::MaxMin, "Max-Min", &x(0));
    }

    {
        expect_constraint_type(
            -x + 20 * y + 20 * z, model_component::ConstraintSense::Greater,
            model_component::ConstraintType::MaxMin, "Max-Min", &x(0));
    }

    {
        expect_constraint_type(
            -x - 20 * y - 20 * z, model_component::ConstraintSense::Greater,
            model_component::ConstraintType::MaxMin, "Max-Min", &x(0));
    }

    {
        expect_constraint_type(
            -x - 20 * y + 20 * z, model_component::ConstraintSense::Greater,
            model_component::ConstraintType::MaxMin, "Max-Min", &x(0));
    }

    {
        expect_constraint_type(
            x + 20 * y - 20 * z, model_component::ConstraintSense::Less,
            model_component::ConstraintType::MaxMin, "Max-Min", &x(0));
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(-x + y + z - 5,
                         model_component::ConstraintSense::Greater);
        constraint.update_structure();
        constraint.update_constraint_type();

        EXPECT_FALSE(
            constraint.is_type(model_component::ConstraintType::MaxMin));
        EXPECT_EQ(nullptr, constraint.key_variable_ptr());
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(-x + 1.5 * y + 2 * z - 5,
                         model_component::ConstraintSense::Greater);
        constraint.update_structure();
        constraint.update_constraint_type();

        EXPECT_FALSE(
            constraint.is_type(model_component::ConstraintType::MaxMin));
        EXPECT_EQ(nullptr, constraint.key_variable_ptr());
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(-x + y + 2 * z - 5.5,
                         model_component::ConstraintSense::Greater);
        constraint.update_structure();
        constraint.update_constraint_type();

        EXPECT_FALSE(
            constraint.is_type(model_component::ConstraintType::MaxMin));
        EXPECT_EQ(nullptr, constraint.key_variable_ptr());
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_intermediate) {
    auto& x = m_model.create_variable("x", -10, 10);
    auto& y = m_model.create_variable("y", 0, 1);
    auto& z = m_model.create_variable("z", 0, 2);

    {
        expect_constraint_type(-x + y + 2 * z + 5,
                               model_component::ConstraintSense::Equal,
                               model_component::ConstraintType::Intermediate,
                               "Intermediate", &x(0));
    }

    {
        expect_constraint_type(x + y + 2 * z + 5,
                               model_component::ConstraintSense::Equal,
                               model_component::ConstraintType::Intermediate,
                               "Intermediate", &x(0));
    }

    {
        expect_constraint_type(x + 20 * y + 20 * z,
                               model_component::ConstraintSense::Equal,
                               model_component::ConstraintType::Intermediate,
                               "Intermediate", &x(0));
    }

    {
        expect_constraint_type(x + 20 * y - 20 * z,
                               model_component::ConstraintSense::Equal,
                               model_component::ConstraintType::Intermediate,
                               "Intermediate", &x(0));
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(-x + y + z + 5,
                         model_component::ConstraintSense::Equal);
        constraint.update_structure();
        constraint.update_constraint_type();
        EXPECT_FALSE(
            constraint.is_type(model_component::ConstraintType::Intermediate));
        EXPECT_EQ(nullptr, constraint.key_variable_ptr());
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(-x + 1.5 * y + 2 * z + 5,
                         model_component::ConstraintSense::Equal);
        constraint.update_structure();
        constraint.update_constraint_type();
        EXPECT_FALSE(
            constraint.is_type(model_component::ConstraintType::Intermediate));
        EXPECT_EQ(nullptr, constraint.key_variable_ptr());
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(-x + y + 2 * z + 5.5,
                         model_component::ConstraintSense::Equal);
        constraint.update_structure();
        constraint.update_constraint_type();
        EXPECT_FALSE(
            constraint.is_type(model_component::ConstraintType::Intermediate));
        EXPECT_EQ(nullptr, constraint.key_variable_ptr());
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(-2 * x + y + 2 * z + 5,
                         model_component::ConstraintSense::Equal);
        constraint.update_structure();
        constraint.update_constraint_type();
        EXPECT_FALSE(
            constraint.is_type(model_component::ConstraintType::Intermediate));
        EXPECT_EQ(nullptr, constraint.key_variable_ptr());
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_equation_knapsack) {
    auto coefficients = utility::sequence(10);

    auto& x = m_model.create_variables("x", 10, 0, 1);
    expect_constraint_type(
        x.dot(coefficients) - 30, model_component::ConstraintSense::Equal,
        model_component::ConstraintType::EquationKnapsack, "Equation Knapsack");
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_bin_packing) {
    auto coefficients = utility::sequence(10);

    auto& x = m_model.create_variables("x", 10, 0, 1);
    auto& y = m_model.create_variable("y", 0, 1);
    {
        expect_constraint_type(x.dot(coefficients) + 5 * y - 5,
                               model_component::ConstraintSense::Less,
                               model_component::ConstraintType::BinPacking,
                               "Bin Packing");
    }

    {
        expect_constraint_type(-x.dot(coefficients) - 5 * y + 5,
                               model_component::ConstraintSense::Greater,
                               model_component::ConstraintType::BinPacking,
                               "Bin Packing");
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_knapsack) {
    auto coefficients = utility::sequence(10);

    auto& x = m_model.create_variables("x", 10, 0, 1);
    {
        expect_constraint_type(
            x.dot(coefficients) - 50, model_component::ConstraintSense::Less,
            model_component::ConstraintType::Knapsack, "Knapsack");
    }

    {
        expect_constraint_type(-x.dot(coefficients) + 50,
                               model_component::ConstraintSense::Greater,
                               model_component::ConstraintType::Knapsack,
                               "Knapsack");
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_integer_knapsack) {
    auto coefficients = utility::sequence(10, 20);

    auto& x = m_model.create_variables("x", 10, 0, 10);
    {
        expect_constraint_type(x.dot(coefficients) - 50,
                               model_component::ConstraintSense::Less,
                               model_component::ConstraintType::IntegerKnapsack,
                               "Integer Knapsack");
    }

    {
        expect_constraint_type(-x.dot(coefficients) + 50,
                               model_component::ConstraintSense::Greater,
                               model_component::ConstraintType::IntegerKnapsack,
                               "Integer Knapsack");
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_gf2) {
    auto& x = m_model.create_variables("x", 10, 0, 1);
    auto& y = m_model.create_variable("y", 0, 5);

    {
        expect_constraint_type(
            x.sum() - 2 * y, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::GF2, "GF(2)", &y(0));
    }

    {
        expect_constraint_type(
            -x.sum() + 2 * y, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::GF2, "GF(2)", &y(0));
    }

    {
        expect_constraint_type(
            x.sum() + 1 - 2 * y, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::GF2, "GF(2)", &y(0));
    }

    {
        expect_constraint_type(
            -x.sum() - 1 + 2 * y, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::GF2, "GF(2)", &y(0));
    }

    {
        expect_constraint_type(
            x.sum() - 1 - 2 * y, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::GF2, "GF(2)", &y(0));
    }

    {
        expect_constraint_type(
            -x.sum() + 1 + 2 * y, model_component::ConstraintSense::Equal,
            model_component::ConstraintType::GF2, "GF(2)", &y(0));
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(x.sum() + 2 - 2 * y,
                         model_component::ConstraintSense::Equal);
        constraint.update_structure();
        constraint.update_constraint_type();

        EXPECT_FALSE(constraint.is_type(model_component::ConstraintType::GF2));
        EXPECT_EQ(nullptr, constraint.key_variable_ptr());
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(-x.sum() - 2 + 2 * y,
                         model_component::ConstraintSense::Equal);
        constraint.update_structure();
        constraint.update_constraint_type();

        EXPECT_FALSE(constraint.is_type(model_component::ConstraintType::GF2));
        EXPECT_EQ(nullptr, constraint.key_variable_ptr());
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(x.sum() - 2 - 2 * y,
                         model_component::ConstraintSense::Equal);
        constraint.update_structure();
        constraint.update_constraint_type();

        EXPECT_FALSE(constraint.is_type(model_component::ConstraintType::GF2));
        EXPECT_EQ(nullptr, constraint.key_variable_ptr());
    }

    {
        auto constraint =
            model_component::Constraint<int, double>::create_instance();
        constraint.setup(-x.sum() + 2 + 2 * y,
                         model_component::ConstraintSense::Equal);
        constraint.update_structure();
        constraint.update_constraint_type();

        EXPECT_FALSE(constraint.is_type(model_component::ConstraintType::GF2));
        EXPECT_EQ(nullptr, constraint.key_variable_ptr());
    }
}

/*****************************************************************************/
TEST_F(TestConstraintTypeClassifier, check_general_linear) {
    auto coefficients = utility::sequence(10);

    auto& x = m_model.create_variable("x", 0, 1);
    auto& y = m_model.create_variables("y", 10, -10, 10);

    expect_constraint_type(
        2 * x + 2 * y.sum() - 50, model_component::ConstraintSense::Equal,
        model_component::ConstraintType::GeneralLinear, "General Linear");
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

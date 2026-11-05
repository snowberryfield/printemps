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
class TestDependentIntegerVariableExtractor : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestDependentIntegerVariableExtractor, LABEL) {
    EXPECT_EQ(
        "Dependent Integer Variable Extractor",
        (preprocess::DependentIntegerVariableExtractor<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestDependentIntegerVariableExtractor, create_enable_map) {
    using namespace model_component;
    {
        option::Option option;
        auto&          preprocess = option.preprocess;
        preprocess.is_enabled_extract_dependent_exclusive_or          = false;
        preprocess.is_enabled_extract_dependent_exclusive_nor         = false;
        preprocess.is_enabled_extract_dependent_inverted_integers     = false;
        preprocess.is_enabled_extract_dependent_balanced_integers     = false;
        preprocess.is_enabled_extract_dependent_constant_sum_integers = false;
        preprocess.is_enabled_extract_dependent_constant_difference_integers =
            false;
        preprocess.is_enabled_extract_dependent_constant_ratio_integers = false;
        preprocess.is_enabled_extract_dependent_trinomial_exclusive_nor = false;
        preprocess.is_enabled_extract_dependent_all_or_nothing          = false;
        preprocess.is_enabled_extract_dependent_intermediate            = false;

        auto enable_map = preprocess::DependentIntegerVariableExtractor<
            int, double>::create_enable_map(option);

        EXPECT_FALSE(enable_map[ConstraintType::ExclusiveOR]);
        EXPECT_FALSE(enable_map[ConstraintType::ExclusiveNOR]);
        EXPECT_FALSE(enable_map[ConstraintType::InvertedIntegers]);
        EXPECT_FALSE(enable_map[ConstraintType::BalancedIntegers]);
        EXPECT_FALSE(enable_map[ConstraintType::ConstantSumIntegers]);
        EXPECT_FALSE(enable_map[ConstraintType::ConstantDifferenceIntegers]);
        EXPECT_FALSE(enable_map[ConstraintType::ConstantRatioIntegers]);
        EXPECT_FALSE(enable_map[ConstraintType::TrinomialExclusiveNOR]);
        EXPECT_FALSE(enable_map[ConstraintType::AllOrNothing]);
        EXPECT_FALSE(enable_map[ConstraintType::Intermediate]);
    }

    {
        option::Option option;
        auto&          preprocess = option.preprocess;
        preprocess.is_enabled_extract_dependent_inverted_integers     = true;
        preprocess.is_enabled_extract_dependent_balanced_integers     = true;
        preprocess.is_enabled_extract_dependent_constant_sum_integers = true;
        preprocess.is_enabled_extract_dependent_constant_difference_integers =
            true;
        preprocess.is_enabled_extract_dependent_constant_ratio_integers = true;
        preprocess.is_enabled_extract_dependent_intermediate            = true;

        auto enable_map = preprocess::DependentIntegerVariableExtractor<
            int, double>::create_enable_map(option);

        EXPECT_TRUE(enable_map[ConstraintType::InvertedIntegers]);
        EXPECT_TRUE(enable_map[ConstraintType::BalancedIntegers]);
        EXPECT_TRUE(enable_map[ConstraintType::ConstantSumIntegers]);
        EXPECT_TRUE(enable_map[ConstraintType::ConstantDifferenceIntegers]);
        EXPECT_TRUE(enable_map[ConstraintType::ConstantRatioIntegers]);
        EXPECT_TRUE(enable_map[ConstraintType::Intermediate]);
    }
}

/*****************************************************************************/
TEST_F(TestDependentIntegerVariableExtractor, run) {
    /// case 01
    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x", 0, 1);
        auto& y = model.create_variable("y", 0, 1);
        auto& z = model.create_variable("z", -10, 10);
        auto& w = model.create_variable("w", -100, 100);
        auto& v = model.create_variable("v", -1000, 1000);

        auto& f = model.create_constraint("f", z == 2 * x + y);
        auto& g = model.create_constraint("g", w == 3 * x + 4 * y + 5 * z);
        auto& h = model.create_constraint("h", v == 6 * z + 7 * w);
        model.minimize(w);
        model.builder().setup_unique_names();
        model.builder().update_derived_components();

        EXPECT_TRUE(
            f(0).is_type(model_component::ConstraintType::Intermediate));
        EXPECT_TRUE(
            g(0).is_type(model_component::ConstraintType::Intermediate));
        EXPECT_TRUE(
            h(0).is_type(model_component::ConstraintType::Intermediate));

        preprocess::DependentIntegerVariableExtractor<int, double>
            dependent_integer_variable_extractor(&model);
        preprocess::DependentVariableEliminator<int, double>
            dependent_variable_eliminator(&model);

        /// Extracting (Round 1)
        {
            option::Option option;
            dependent_integer_variable_extractor.run(option, false);

            model.builder().update_derived_components();

            EXPECT_EQ(model_component::VariableType::DependentInteger,
                      z(0).type());
            EXPECT_FALSE(f.is_enabled());

            EXPECT_EQ(model_component::VariableType::DependentInteger,
                      w(0).type());
            EXPECT_FALSE(g.is_enabled());

            EXPECT_EQ(model_component::VariableType::DependentInteger,
                      v(0).type());
            EXPECT_FALSE(h.is_enabled());
        }

        /// Eliminating
        {
            dependent_variable_eliminator.run(false);

            model.builder().update_derived_components();

            auto& sensitivities_objective =
                model.objective().expression().sensitivities();

            EXPECT_EQ(13, sensitivities_objective.at(&x(0)));
            EXPECT_EQ(9, sensitivities_objective.at(&y(0)));

            auto& sensitivities_w =
                w(0).dependent_expression_ptr()->sensitivities();

            EXPECT_EQ(13, sensitivities_w.at(&x(0)));
            EXPECT_EQ(9, sensitivities_w.at(&y(0)));

            auto& sensitivities_v =
                v(0).dependent_expression_ptr()->sensitivities();

            EXPECT_EQ(103, sensitivities_v.at(&x(0)));
            EXPECT_EQ(69, sensitivities_v.at(&y(0)));
        }
    }

    /// case 02
    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x", 0, 1);
        auto& y = model.create_variable("y", 0, 1);
        auto& z = model.create_variable("z", -100, 100);
        auto& w = model.create_variable("w", -90, 90);

        auto& f = model.create_constraint("f", z == 2 * x + y);
        auto& g = model.create_constraint("g", w == 3 * x + 4 * y + 5 * z);
        model.minimize(w);
        model.builder().setup_unique_names();
        model.builder().update_derived_components();

        EXPECT_TRUE(
            f(0).is_type(model_component::ConstraintType::Intermediate));
        EXPECT_TRUE(
            g(0).is_type(model_component::ConstraintType::Intermediate));

        preprocess::DependentIntegerVariableExtractor<int, double>
            dependent_integer_variable_extractor(&model);
        preprocess::DependentVariableEliminator<int, double>
            dependent_variable_eliminator(&model);

        /// Extracting (Round 1)
        {
            option::Option option;
            dependent_integer_variable_extractor.run(option, false);

            model.builder().update_derived_components();

            EXPECT_EQ(model_component::VariableType::DependentInteger,
                      z(0).type());
            EXPECT_FALSE(f.is_enabled());

            EXPECT_EQ(model_component::VariableType::DependentInteger,
                      w(0).type());
            EXPECT_FALSE(g.is_enabled());

            auto& constraint_proxies = model.constraint_proxies();
            EXPECT_EQ(3, static_cast<int>(constraint_proxies.size()));
            EXPECT_EQ(2, static_cast<int>(constraint_proxies.back()
                                              .flat_indexed_constraints()
                                              .size()));
            {
                auto& additional_sensitivities =
                    constraint_proxies.back()
                        .flat_indexed_constraints(0)
                        .expression()
                        .sensitivities();
                EXPECT_EQ(3, additional_sensitivities.at(&x(0)));
                EXPECT_EQ(4, additional_sensitivities.at(&y(0)));
                EXPECT_EQ(5, additional_sensitivities.at(&z(0)));
            }
            {
                auto& additional_sensitivities =
                    constraint_proxies.back()
                        .flat_indexed_constraints(1)
                        .expression()
                        .sensitivities();
                EXPECT_EQ(3, additional_sensitivities.at(&x(0)));
                EXPECT_EQ(4, additional_sensitivities.at(&y(0)));
                EXPECT_EQ(5, additional_sensitivities.at(&z(0)));
            }
        }

        /// Eliminating
        {
            dependent_variable_eliminator.run(false);

            model.builder().update_derived_components();

            auto& sensitivities_objective =
                model.objective().expression().sensitivities();

            EXPECT_EQ(13, sensitivities_objective.at(&x(0)));
            EXPECT_EQ(9, sensitivities_objective.at(&y(0)));

            auto& sensitivities_w =
                w(0).dependent_expression_ptr()->sensitivities();

            EXPECT_EQ(13, sensitivities_w.at(&x(0)));
            EXPECT_EQ(9, sensitivities_w.at(&y(0)));

            auto& constraint_proxies = model.constraint_proxies();
            {
                auto& additional_sensitivities =
                    constraint_proxies.back()
                        .flat_indexed_constraints(0)
                        .expression()
                        .sensitivities();
                EXPECT_EQ(13, additional_sensitivities.at(&x(0)));
                EXPECT_EQ(9, additional_sensitivities.at(&y(0)));
            }
            {
                auto& additional_sensitivities =
                    constraint_proxies.back()
                        .flat_indexed_constraints(1)
                        .expression()
                        .sensitivities();
                EXPECT_EQ(13, additional_sensitivities.at(&x(0)));
                EXPECT_EQ(9, additional_sensitivities.at(&y(0)));
            }
        }
    }
}

/*****************************************************************************/
TEST_F(TestDependentIntegerVariableExtractor, extract) {
    model::Model<int, double> model;
    auto                     &x = model.create_variable("x", 0, 1);
    auto                     &y = model.create_variable("y", 0, 1);
    auto                     &z = model.create_variable("z", -10, 10);
    x(0).set_name("x");
    y(0).set_name("y");
    z(0).set_name("z");

    auto &f = model.create_constraint("f", z == 2 * x + y);
    f(0).set_name("f");
    model.builder().setup_unique_names();
    model.builder().update_derived_components();

    option::Option option;
    preprocess::DependentIntegerVariableExtractor<int, double> extractor(&model);
    const auto RESULT = extractor.extract(option);

    EXPECT_EQ(1, static_cast<int>(RESULT.actions.size()));
    EXPECT_EQ(&z(0), RESULT.actions[0].variable_ptr);
    EXPECT_EQ(&f(0), RESULT.actions[0].constraint_ptr);
}

/*****************************************************************************/
TEST_F(TestDependentIntegerVariableExtractor, apply) {
    model::Model<int, double> model;
    auto                     &x = model.create_variable("x", 0, 1);
    auto                     &y = model.create_variable("y", 0, 1);
    auto                     &z = model.create_variable("z", -10, 10);
    x(0).set_name("x");
    y(0).set_name("y");
    z(0).set_name("z");

    auto &f = model.create_constraint("f", z == 2 * x + y);
    f(0).set_name("f");
    model.builder().setup_unique_names();
    model.builder().update_derived_components();

    option::Option option;
    preprocess::DependentIntegerVariableExtractor<int, double> extractor(&model);
    auto result = extractor.extract(option);
    extractor.apply(result);
    model.builder().update_derived_components();

    EXPECT_EQ(model_component::VariableType::DependentInteger, z(0).type());
    EXPECT_FALSE(f(0).is_enabled());
}

/*****************************************************************************/
TEST_F(TestDependentIntegerVariableExtractor, format_message) {
    model::Model<int, double> model;
    auto                     &x = model.create_variable("x", 0, 1);
    x(0).set_name("x");
    auto &c = model.create_constraint("c", x == 1);
    c(0).set_name("c");

    preprocess::DependentIntegerVariableAction<int, double> action;
    action.variable_ptr   = &x(0);
    action.constraint_ptr = &c(0);

    preprocess::DependentIntegerVariableExtractor<int, double> extractor(&model);
    EXPECT_EQ("Extract dependent variable: x (constraint: c)",
              extractor.format_message(action));
}

/*****************************************************************************/
TEST_F(TestDependentIntegerVariableExtractor, format_constraint_message) {
    model::Model<int, double> model;
    auto                     &x = model.create_variable("x", 0, 1);
    x(0).set_name("x");
    auto &c = model.create_constraint("c", x == 1);
    c(0).set_name("c");

    preprocess::DependentIntegerVariableExtractor<int, double> extractor(&model);
    EXPECT_EQ("Add constraint: c",
              extractor.format_constraint_message(&c(0)));
}

/*****************************************************************************/
TEST_F(TestDependentIntegerVariableExtractor, print) {
    model::Model<int, double> model;
    auto                     &x = model.create_variable("x", 0, 1);
    auto                     &y = model.create_variable("y", 0, 1);
    auto                     &z = model.create_variable("z", -10, 10);
    x(0).set_name("x");
    y(0).set_name("y");
    z(0).set_name("z");

    auto &f = model.create_constraint("f", z == 2 * x + y);
    f(0).set_name("f");
    model.builder().setup_unique_names();
    model.builder().update_derived_components();

    option::Option option;
    preprocess::DependentIntegerVariableExtractor<int, double> extractor(&model);
    auto result = extractor.extract(option);
    extractor.print(result);
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

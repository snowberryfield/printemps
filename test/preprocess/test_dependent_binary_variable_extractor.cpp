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
class TestDependentBinaryVariableExtractor : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestDependentBinaryVariableExtractor, LABEL) {
    EXPECT_EQ(
        "Dependent Binary Variable Extractor",
        (preprocess::DependentBinaryVariableExtractor<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestDependentBinaryVariableExtractor, run) {
    /// case 01
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 5, 0, 1);
        auto& y = model.create_variable("y", 0, 1);

        auto& f = model.create_constraint("f", 5 * y == x.sum());
        model.minimize(x.sum());
        model.builder().setup_unique_names();
        model.builder().update_derived_components();

        EXPECT_TRUE(
            f(0).is_type(model_component::ConstraintType::AllOrNothing));

        /// Extracting
        {
            option::Option option;
            option.preprocess.is_enabled_extract_dependent_all_or_nothing =
                true;
            model.dependent_binary_variable_extractor().run(option, false);
            model.builder().update_derived_components();

            EXPECT_EQ(model_component::VariableType::Binary, x(0).type());
            EXPECT_EQ(model_component::VariableType::DependentBinary,
                      x(1).type());
            EXPECT_EQ(model_component::VariableType::DependentBinary,
                      x(2).type());
            EXPECT_EQ(model_component::VariableType::DependentBinary,
                      x(3).type());
            EXPECT_EQ(model_component::VariableType::DependentBinary,
                      x(4).type());
            EXPECT_EQ(model_component::VariableType::DependentBinary,
                      y(0).type());
            EXPECT_FALSE(f.is_enabled());
        }

        /// Eliminating
        {
            model.dependent_variable_eliminator().run(false);
            model.builder().update_derived_components();

            auto& sensitivities_objective =
                model.objective().expression().sensitivities();

            EXPECT_EQ(5, sensitivities_objective.at(&x(0)));
        }
    }

    // case 02 (with partial feasible enumeration)
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 3, 0, 1);

        auto& f = model.create_constraint("f", x(0) + x(1) + x(2) <= 1);
        auto& g =
            model.create_constraint("g", 2 * x(0) + 3 * x(1) + 4 * x(2) >= 3);

        model.minimize(x.sum());
        model.builder().setup_unique_names();
        model.builder().update_derived_components();
        model.partial_feasible_enumerator().run(false, false, 1);

        /// Extracting
        {
            option::Option option;
            model.dependent_binary_variable_extractor().run(option, false);
            model.builder().update_derived_components();

            EXPECT_EQ(model_component::VariableType::Binary, x(0).type());
            EXPECT_EQ(model_component::VariableType::Binary, x(1).type());
            EXPECT_EQ(model_component::VariableType::DependentBinary,
                      x(2).type());
            EXPECT_TRUE(f.is_enabled());
            EXPECT_TRUE(g.is_enabled());
        }

        /// Eliminating
        {
            model.dependent_variable_eliminator().run(false);
            model.builder().update_derived_components();

            auto& sensitivities_objective =
                model.objective().expression().sensitivities();

            EXPECT_EQ(1, sensitivities_objective.at(&x(0)));
            EXPECT_TRUE(sensitivities_objective.find(&x(1)) ==
                        sensitivities_objective.end());
            EXPECT_TRUE(sensitivities_objective.find(&x(2)) ==
                        sensitivities_objective.end());
        }
    }

    // case 03 (Infeasible)
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 5, 0, 1);
        auto& f = model.create_constraints("f", 5);

        f(0) = x(0) == x(1);
        f(1) = x(1) == x(2);
        f(2) = x(2) == x(3);
        f(3) = x(3) == x(4);
        f(4) = x(4) == 1 - x(0);

        model.builder().setup_unique_names();
        model.builder().update_derived_components();

        /// Extracting
        {
            option::Option option;
            option.preprocess.is_enabled_extract_dependent_all_or_nothing =
                true;
            EXPECT_THROW(
                model.dependent_binary_variable_extractor().run(option, false),
                error_handler::InfeasibleError);
        }
    }
}

/*****************************************************************************/
TEST_F(TestDependentBinaryVariableExtractor, extract) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 2, 0, 1);
    x(0).set_name("x_0");
    x(1).set_name("x_1");
    auto &c = model.create_constraint("c", x(0) == x(1));
    c(0).set_name("c");
    model.builder().setup_unique_names();
    model.builder().update_derived_components();

    option::Option option;
    option.preprocess.is_enabled_extract_dependent_exclusive_nor = true;

    preprocess::DependentBinaryVariableExtractor<int, double> extractor(&model);
    const auto RESULT = extractor.extract(option);

    EXPECT_EQ(1, static_cast<int>(RESULT.actions.size()));
    EXPECT_EQ(&x(1), RESULT.actions[0].variable_ptr);
    EXPECT_EQ(&x(0), RESULT.actions[0].representative_variable_ptr);
    EXPECT_EQ(0, RESULT.actions[0].parity);
}

/*****************************************************************************/
TEST_F(TestDependentBinaryVariableExtractor, apply) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 2, 0, 1);
    x(0).set_name("x_0");
    x(1).set_name("x_1");
    auto &c = model.create_constraint("c", x(0) == x(1));
    c(0).set_name("c");
    model.builder().setup_unique_names();
    model.builder().update_derived_components();

    option::Option option;
    option.preprocess.is_enabled_extract_dependent_exclusive_nor = true;

    preprocess::DependentBinaryVariableExtractor<int, double> extractor(&model);
    const auto RESULT = extractor.extract(option);
    extractor.apply(RESULT);
    model.builder().update_derived_components();

    EXPECT_EQ(model_component::VariableType::Binary, x(0).type());
    EXPECT_EQ(model_component::VariableType::DependentBinary, x(1).type());
    EXPECT_FALSE(c(0).is_enabled());
}

/*****************************************************************************/
TEST_F(TestDependentBinaryVariableExtractor, format_message) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 2, 0, 1);
    x(0).set_name("x_0");
    x(1).set_name("x_1");

    preprocess::DependentBinaryVariableAction<int, double> action_same;
    action_same.variable_ptr                = &x(1);
    action_same.representative_variable_ptr = &x(0);
    action_same.parity                      = 0;

    preprocess::DependentBinaryVariableAction<int, double> action_inverse;
    action_inverse.variable_ptr                = &x(1);
    action_inverse.representative_variable_ptr = &x(0);
    action_inverse.parity                      = 1;

    preprocess::DependentBinaryVariableExtractor<int, double> extractor(&model);
    EXPECT_EQ("Extract dependent variable: x_1 = x_0",
              extractor.format_message(action_same));
    EXPECT_EQ("Extract dependent variable: x_1 = 1 - x_0",
              extractor.format_message(action_inverse));
}

/*****************************************************************************/
TEST_F(TestDependentBinaryVariableExtractor, print) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 2, 0, 1);
    x(0).set_name("x_0");
    x(1).set_name("x_1");

    preprocess::DependentBinaryVariableAction<int, double> action;
    action.variable_ptr                = &x(1);
    action.representative_variable_ptr = &x(0);
    action.parity                      = 0;

    preprocess::DependentBinaryVariableExtractorResult<int, double> result;
    result.actions.push_back(action);

    preprocess::DependentBinaryVariableExtractor<int, double> extractor(&model);
    extractor.print(result);
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

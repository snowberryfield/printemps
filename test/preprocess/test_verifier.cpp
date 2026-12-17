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
class TestVerifier : public ::testing::Test {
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
TEST_F(TestVerifier, verify_problem) {
    /// No decision variables.
    {
        model::Model<int, double>         model;
        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(verifier.verify_problem(false), std::runtime_error);
    }

    /// No constraint functions.
    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x");
        model.minimize(x);
        preprocess::Verifier<int, double> verifier(&model);
        verifier.verify_problem(false);
    }

    /// No objective function.
    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x");
        model.create_constraint("g", x == 1);
        preprocess::Verifier<int, double> verifier(&model);
        verifier.verify_problem(false);
    }

    /// No constraint functions and no objective function
    {
        model::Model<int, double> model;

        [[maybe_unused]] auto&            x = model.create_variable("x");
        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(verifier.verify_problem(false), std::runtime_error);
    }
}

/*****************************************************************************/
TEST_F(TestVerifier, format_correction_message) {
    model::Model<int, double>         model;
    preprocess::Verifier<int, double> verifier(&model);

    preprocess::CorrectionAction<int> action("x", 2, 0);
    EXPECT_EQ("Correct initial value: x from 2 to 0",
              verifier.format_correction_message(action));
}

/*****************************************************************************/
TEST_F(TestVerifier, verify_and_correct_selection_variables_initial_values) {
    /// There is one fixed selected variable.
    /// correction: true
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        x(0).fix_by(1);

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        verifier.verify_and_correct_selection_variables_initial_values(true,
                                                                       false);
        EXPECT_EQ(1, x(0).value());
    }

    /// There is one fixed selected variable.
    /// correction: false
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        x(0).fix_by(1);

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        verifier.verify_and_correct_selection_variables_initial_values(false,
                                                                       false);
        EXPECT_EQ(1, x(0).value());
    }

    /// There are two variables with invalid initial values.
    /// correction: true
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        x(0) = 2;
        x(1) = 3;

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        verifier.verify_and_correct_selection_variables_initial_values(true,
                                                                       false);

        /// The invalid values of x(0) and x(1) must be corrected to be in
        /// [0, 1], and exactly one variable in the selection must be 1.
        /// Which variable is chosen as the selected one depends on the
        /// iteration order of std::unordered_map, which is implementation
        /// defined; do not assert on a specific index.
        int sum = 0;
        for (int i = 0; i < 10; i++) {
            EXPECT_TRUE(x(i).value() == 0 || x(i).value() == 1);
            sum += x(i).value();
        }
        EXPECT_EQ(1, sum);
    }

    /// There is no selected variable.
    /// correction: true
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        verifier.verify_and_correct_selection_variables_initial_values(true,
                                                                       false);

        /// selected_variable_ptr is not always &x(0).
        auto selected_variable_ptr =
            model.selections().front().variable_ptrs.front();
        EXPECT_EQ(1, selected_variable_ptr->value());
    }

    /// There is one selected variable.
    /// correction: true
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        x(0) = 1;

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        verifier.verify_and_correct_selection_variables_initial_values(true,
                                                                       false);

        EXPECT_EQ(1, x(0).value());
    }

    /// There is one selected variable.
    /// correction: false
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        x(0) = 1;

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        verifier.verify_and_correct_selection_variables_initial_values(false,
                                                                       false);

        EXPECT_EQ(1, x(0).value());
    }

    /// There are two unfixed selected variable.
    /// correction: true
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        x(0) = 1;
        x(1) = 1;

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        verifier.verify_and_correct_selection_variables_initial_values(true,
                                                                       false);

        /// selected_variable is not always x(0).
        EXPECT_EQ(1, x(0).value() + x(1).value());
    }

    /// There are 1 fixed and 1 unfixed selected variable.
    /// correction: true
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        x(0) = 1;
        x(1).fix_by(1);

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        verifier.verify_and_correct_selection_variables_initial_values(true,
                                                                       false);

        EXPECT_EQ(0, x(0).value());
        EXPECT_EQ(1, x(1).value());
    }
}

/*****************************************************************************/
TEST_F(TestVerifier,
       verify_and_correct_selection_variables_initial_values_throws) {
    /// There is a fixed variable with an invalid initial value.
    /// correction: true
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        x(0).fix_by(2);

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(
            verifier.verify_and_correct_selection_variables_initial_values(
                true, false),
            std::runtime_error);
    }

    /// There is a fixed variable with an invalid initial value.
    /// correction: false
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        x(0).fix_by(2);

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(
            verifier.verify_and_correct_selection_variables_initial_values(
                false, false),
            std::runtime_error);
    }

    /// There are two fixed selected variables.
    /// correction: true
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        x(0).fix_by(1);
        x(1).fix_by(1);

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(
            verifier.verify_and_correct_selection_variables_initial_values(
                true, false),
            std::runtime_error);
    }

    /// There are two fixed selected variables.
    /// correction: false
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        x(0).fix_by(1);
        x(1).fix_by(1);

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(
            verifier.verify_and_correct_selection_variables_initial_values(
                false, false),
            std::runtime_error);
    }

    /// There are two variables with invalid initial values.
    /// correction: false
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        x(0) = 2;
        x(1) = 3;

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(
            verifier.verify_and_correct_selection_variables_initial_values(
                false, false),
            std::runtime_error);
    }

    /// There is no selected variable.
    /// correction: false
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);

        ASSERT_THROW(
            verifier.verify_and_correct_selection_variables_initial_values(
                false, false),
            std::runtime_error);
    }

    /// There are two unfixed selected variable.
    /// correction: false
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        x(0) = 1;
        x(1) = 1;

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(
            verifier.verify_and_correct_selection_variables_initial_values(
                false, false),
            std::runtime_error);
    }

    /// There are 1 fixed and 1 unfixed selected variable.
    /// correction: false
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.create_constraint("g", x.selection());
        model.builder().update_derived_components(true, false, 1);

        x(0) = 1;
        x(1).fix_by(1);

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);

        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(
            verifier.verify_and_correct_selection_variables_initial_values(
                false, false),
            std::runtime_error);
    }
}

/*****************************************************************************/
TEST_F(TestVerifier, verify_and_correct_binary_variables_initial_values) {
    /// There is a fixed variable with an invalid initial value.
    /// correction: true
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.builder().update_derived_components(true, false, 1);

        x(0).fix_by(2);

        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(
            verifier.verify_and_correct_binary_variables_initial_values(true,
                                                                        false),
            std::runtime_error);
    }

    /// There is a fixed variable with an invalid initial value.
    /// correction: false
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.builder().update_derived_components(true, false, 1);

        x(0).fix_by(-1);

        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(
            verifier.verify_and_correct_binary_variables_initial_values(false,
                                                                        false),
            std::runtime_error);
    }

    /// There is a variable with an invalid initial value.
    /// correction: true
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.builder().update_derived_components(true, false, 1);

        x(0) = 2;
        x(1) = -1;

        preprocess::Verifier<int, double> verifier(&model);
        verifier.verify_and_correct_binary_variables_initial_values(true,
                                                                    false);
        EXPECT_EQ(1, x(0).value());
        EXPECT_EQ(0, x(1).value());
    }

    /// There is a variable with an invalid initial value.
    /// correction: false
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, 0, 1);
        model.builder().update_derived_components(true, false, 1);

        x(0) = 2;
        x(1) = -1;

        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(
            verifier.verify_and_correct_binary_variables_initial_values(false,
                                                                        false),
            std::runtime_error);
    }
}

/*****************************************************************************/
TEST_F(TestVerifier, verify_and_correct_integer_variables_initial_values) {
    /// There is a fixed variable with an invalid initial value.
    /// correction: true
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, -10, 10);
        model.builder().update_derived_components(true, false, 1);

        x(0).fix_by(11);

        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(
            verifier.verify_and_correct_integer_variables_initial_values(true,
                                                                         false),
            std::runtime_error);
    }

    /// There is a fixed variable with an invalid initial value.
    /// correction: false
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, -10, 10);
        model.builder().update_derived_components(true, false, 1);

        x(0).fix_by(-11);

        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(
            verifier.verify_and_correct_integer_variables_initial_values(false,
                                                                         false),
            std::runtime_error);
    }

    /// There is a variable with an invalid initial value.
    /// correction: true
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, -10, 10);
        model.builder().update_derived_components(true, false, 1);

        x(0) = 11;
        x(1) = -11;

        preprocess::Verifier<int, double> verifier(&model);
        verifier.verify_and_correct_integer_variables_initial_values(true,
                                                                     false);

        EXPECT_EQ(10, x(0).value());
        EXPECT_EQ(-10, x(1).value());
    }

    /// There is a variable with an invalid initial value.
    /// correction: false
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variables("x", 10, -10, 10);
        model.builder().update_derived_components(true, false, 1);

        x(0) = 11;
        x(1) = -11;

        preprocess::Verifier<int, double> verifier(&model);
        ASSERT_THROW(
            verifier.verify_and_correct_integer_variables_initial_values(false,
                                                                         false),
            std::runtime_error);
    }
}

/*****************************************************************************/
TEST_F(TestVerifier, verify_and_correct_with_actions) {
    model::Model<int, double> model;
    auto&                     x = model.create_variable("x", 0, 1);
    x(0).set_name("x");
    x(0) = 2;  // Invalid binary initial value

    model.minimize(x(0));
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::Verifier<int, double> verifier(&model);
    const auto RESULT = verifier.verify_and_correct(true, false);

    EXPECT_EQ(1, static_cast<int>(RESULT.corrections.size()));
    EXPECT_EQ("x", RESULT.corrections[0].variable_name);
    EXPECT_EQ(2, RESULT.corrections[0].old_value);
    EXPECT_EQ(1, RESULT.corrections[0].new_value);
    EXPECT_EQ(1, x(0).value());
}

/*****************************************************************************/
TEST_F(TestVerifier, LABEL) {
    EXPECT_EQ("Verifier", (preprocess::Verifier<int, double>::LABEL));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

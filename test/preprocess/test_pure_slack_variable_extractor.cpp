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
class TestPureSlackVariableExtractor : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestPureSlackVariableExtractor, LABEL) {
    EXPECT_EQ("Pure Slack Variable Extractor",
              (preprocess::PureSlackVariableExtractor<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestPureSlackVariableExtractor, pure_slack_variable_struct) {
    model_component::PureSlackVariable<int, double> pure_slack_variable;
    EXPECT_EQ(pure_slack_variable.variable_ptr, nullptr);
    EXPECT_EQ(pure_slack_variable.slack_type,
              model_component::PureSlackType::None);
    EXPECT_EQ(pure_slack_variable.safe_value, 0);

    model::Model<int, double> model;
    auto&                     s = model.create_variable("s", 0, 10);
    pure_slack_variable.setup(
        &s(0), model_component::PureSlackType::UpperRelaxation, 5);
    EXPECT_EQ(pure_slack_variable.variable_ptr, &s(0));
    EXPECT_EQ(pure_slack_variable.slack_type,
              model_component::PureSlackType::UpperRelaxation);
    EXPECT_EQ(pure_slack_variable.safe_value, 5);
}

/*****************************************************************************/
TEST_F(TestPureSlackVariableExtractor, classify_and_extract) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    auto& s_up                  = model.create_variable("s_up", 0, 1000000000);
    auto& s_low                 = model.create_variable("s_low", -100, 0);
    auto& s_both                = model.create_variable("s_both", 0, 10);
    auto& s_eq                  = model.create_variable("s_eq", 0, 10);

    // s_up only relaxes upward (coeff -1 in Less)
    model.create_constraint("c1", x(0) + x(1) - s_up <= 0);
    // s_low only relaxes downward (coeff +1 in Less)
    model.create_constraint("c2", x(0) + s_low <= 0);
    // s_both appears in opposing directions -> not a pure slack
    model.create_constraint("c3", x(0) - s_both <= 0);
    model.create_constraint("c4", x(1) + s_both <= 5);
    // s_eq appears in an equality -> not a pure slack
    model.create_constraint("c5", x(0) + s_eq == 1);

    model.minimize(10 * s_up - 10 * s_low + s_both);

    option::Option option;
    option.preprocess.is_enabled_presolve = false;
    option.output.verbose                 = option::verbose::Off;
    model.build(option, false);

    EXPECT_TRUE(s_up(0).is_pure_slack());
    EXPECT_EQ(s_up(0).pure_slack_type(),
              model_component::PureSlackType::UpperRelaxation);
    // Max possible value of x(0) + x(1) is 2, so safe_value is clamped to 2
    // instead of 1000000000.
    EXPECT_EQ(s_up(0).pure_slack_safe_value(), 2);

    EXPECT_TRUE(s_low(0).is_pure_slack());
    EXPECT_EQ(s_low(0).pure_slack_type(),
              model_component::PureSlackType::LowerRelaxation);
    EXPECT_EQ(s_low(0).pure_slack_safe_value(), -1);

    EXPECT_FALSE(s_both(0).is_pure_slack());
    EXPECT_FALSE(s_eq(0).is_pure_slack());
}

/*****************************************************************************/
TEST_F(TestPureSlackVariableExtractor, classify_and_extract_lower_relaxation_nonnegative) {
    model::Model<int, double> model;
    auto&                     x  = model.create_variables("x", 2, 0, 1);
    auto&                     s1 = model.create_variable("s1", 0, constant::INT_HALF_MAX);
    auto&                     s2 = model.create_variable("s2", 0, 1000);

    // C1: x(0) + x(1) + 10 * s1 + 5 * s2 <= 1000000
    model.create_constraint("c1", x(0) + x(1) + 10 * s1 + 5 * s2 <= 1000000);
    // Minimizing 100 * s1 + 10 * s2: smaller values improve both feasibility and objective
    model.minimize(100 * s1 + 10 * s2);

    option::Option option;
    option.preprocess.is_enabled_presolve = false;
    option.output.verbose                 = option::verbose::Off;
    model.build(option, false);

    EXPECT_TRUE(s1(0).is_pure_slack());
    EXPECT_EQ(s1(0).pure_slack_type(),
              model_component::PureSlackType::LowerRelaxation);
    // Since lower bound is 0 and smaller values improve objective, safe_value must be 0
    EXPECT_EQ(s1(0).pure_slack_safe_value(), 0);

    EXPECT_TRUE(s2(0).is_pure_slack());
    EXPECT_EQ(s2(0).pure_slack_type(),
              model_component::PureSlackType::LowerRelaxation);
    EXPECT_EQ(s2(0).pure_slack_safe_value(), 0);
}

/*****************************************************************************/
TEST_F(TestPureSlackVariableExtractor, tighten) {
    /// Case 1: multiple slacks in same constraint
    {
        model::Model<int, double> model;
        auto&                     x  = model.create_variable("x", 0, 1);
        auto&                     s1 = model.create_variable("s1", 0, 2);
        auto&                     s2 = model.create_variable("s2", 0, 2);

        // C1: x - s1 - s2 <= 0 (i.e. s1 + s2 >= x)
        // C2: x - s2 <= 0      (i.e. s2 >= x)
        model.create_constraint("c1", x - s1 - s2 <= 0);
        model.create_constraint("c2", x - s2 <= 0);
        model.minimize(s1 + s2);

        option::Option option;
        option.preprocess.is_enabled_presolve = false;
        option.output.verbose                 = option::verbose::Off;
        model.build(option, false);

        ASSERT_EQ(model.pure_slack_variables().size(), 2u);

        // Suppose x = 1; C2 forces s2 >= 1, so C1 is already satisfied with s1
        // = 0.
        x(0)  = 1;
        s1(0) = 0;
        s2(0) = 0;

        model.pure_slack_variable_extractor().tighten(false);

        EXPECT_EQ(s1(0).value(), 0);
        EXPECT_EQ(s2(0).value(), 1);
    }

    /// Case 2: respects beneficial objective
    {
        model::Model<int, double> model;
        auto&                     x = model.create_variable("x", 0, 1);
        auto&                     s = model.create_variable("s", 0, 5);

        model.create_constraint("c1", x - s <= 0);
        // Minimizing -s: larger s both relaxes c1 and improves the objective!
        model.minimize(-s);

        option::Option option;
        option.preprocess.is_enabled_presolve = false;
        option.output.verbose                 = option::verbose::Off;
        model.build(option, false);

        ASSERT_TRUE(s(0).is_pure_slack());
        x(0) = 0;
        model.pure_slack_variable_extractor().tighten(false);

        // Should keep safe_value rather than shrinking to 0
        EXPECT_EQ(s(0).value(), s(0).pure_slack_safe_value());
    }
}

/*****************************************************************************/
TEST_F(TestPureSlackVariableExtractor, extract) {
    model::Model<int, double> model;
    auto&                     x = model.create_variable("x", 0, 1);
    auto&                     s = model.create_variable("s", 0, 100);
    x(0).set_name("x");
    s(0).set_name("s");

    model.create_constraint("c", x(0) - s(0) <= 0);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::PureSlackVariableExtractor<int, double> extractor(&model);
    const auto ACTIONS = extractor.extract();

    EXPECT_EQ(1, static_cast<int>(ACTIONS.size()));
    EXPECT_EQ(&s(0), ACTIONS[0].variable_ptr);
    EXPECT_EQ(model_component::PureSlackType::UpperRelaxation,
              ACTIONS[0].slack_type);
    EXPECT_EQ(1, ACTIONS[0].safe_value);

    // Ensure extract has no side effects on variable
    EXPECT_FALSE(s(0).is_pure_slack());
}

/*****************************************************************************/
TEST_F(TestPureSlackVariableExtractor, apply) {
    model::Model<int, double> model;
    auto&                     x = model.create_variable("x", 0, 1);
    auto&                     s = model.create_variable("s", 0, 100);
    x(0).set_name("x");
    s(0).set_name("s");

    model.create_constraint("c", x(0) - s(0) <= 0);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::PureSlackVariableExtractor<int, double> extractor(&model);
    const auto ACTIONS = extractor.extract();
    extractor.apply(ACTIONS);

    EXPECT_TRUE(s(0).is_pure_slack());
    EXPECT_EQ(model_component::PureSlackType::UpperRelaxation,
              s(0).pure_slack_type());
    EXPECT_EQ(1, s(0).pure_slack_safe_value());
    EXPECT_EQ(1, static_cast<int>(model.pure_slack_variables().size()));
}

/*****************************************************************************/
TEST_F(TestPureSlackVariableExtractor, format_message) {
    model::Model<int, double> model;
    auto&                     s = model.create_variable("s", 0, 10);
    s(0).set_name("s");

    model_component::PureSlackVariable<int, double> action(
        &s(0), model_component::PureSlackType::UpperRelaxation, 5);

    preprocess::PureSlackVariableExtractor<int, double> extractor(&model);
    EXPECT_EQ("Identify pure slack: s (safe_value: 5, type: upper)",
              extractor.format_message(action));

    action.slack_type = model_component::PureSlackType::LowerRelaxation;
    EXPECT_EQ("Identify pure slack: s (safe_value: 5, type: lower)",
              extractor.format_message(action));
}

/*****************************************************************************/
TEST_F(TestPureSlackVariableExtractor, run) {
    model::Model<int, double> model;
    auto&                     x = model.create_variable("x", 0, 1);
    auto&                     s = model.create_variable("s", 0, 100);
    x(0).set_name("x");
    s(0).set_name("s");

    model.create_constraint("c", x(0) - s(0) <= 0);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::PureSlackVariableExtractor<int, double> extractor(&model);
    const auto RESULT = extractor.run(false);

    EXPECT_EQ(1, static_cast<int>(RESULT.pure_slack_variables.size()));
    EXPECT_TRUE(s(0).is_pure_slack());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

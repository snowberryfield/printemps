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
class TestPureSlackVariable : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestPureSlackVariable, initialize) {
    model_component::PureSlackVariable<int, double> pure_slack;
    EXPECT_EQ(nullptr, pure_slack.variable_ptr);
    EXPECT_EQ(model_component::PureSlackType::None, pure_slack.slack_type);
    EXPECT_EQ(0, pure_slack.safe_value);
}

/*****************************************************************************/
TEST_F(TestPureSlackVariable, setup) {
    auto variable = model_component::Variable<int, double>::create_instance();

    model_component::PureSlackVariable<int, double> pure_slack(
        &variable, model_component::PureSlackType::UpperRelaxation, 10);
    EXPECT_EQ(&variable, pure_slack.variable_ptr);
    EXPECT_EQ(model_component::PureSlackType::UpperRelaxation,
              pure_slack.slack_type);
    EXPECT_EQ(10, pure_slack.safe_value);

    pure_slack.setup(&variable, model_component::PureSlackType::LowerRelaxation,
                     -5);
    EXPECT_EQ(&variable, pure_slack.variable_ptr);
    EXPECT_EQ(model_component::PureSlackType::LowerRelaxation,
              pure_slack.slack_type);
    EXPECT_EQ(-5, pure_slack.safe_value);

    pure_slack.initialize();
    EXPECT_EQ(nullptr, pure_slack.variable_ptr);
    EXPECT_EQ(model_component::PureSlackType::None, pure_slack.slack_type);
    EXPECT_EQ(0, pure_slack.safe_value);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

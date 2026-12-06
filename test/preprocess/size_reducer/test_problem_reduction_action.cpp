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
class TestProblemReductionAction : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestProblemReductionAction, default_constructor) {
    preprocess::ProblemReductionAction<int, double> action;
    EXPECT_EQ(preprocess::ProblemReductionActionType::DisableConstraint,
              action.type);
    EXPECT_EQ(preprocess::ProblemReductionReason::None, action.reason);
    EXPECT_EQ(nullptr, action.variable_ptr);
    EXPECT_EQ(nullptr, action.constraint_ptr);
    EXPECT_EQ(0, action.value);
    EXPECT_EQ(0, action.previous_bound_value);
}

/*****************************************************************************/
TEST_F(TestProblemReductionAction, fix_variable) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 1, 0, 10);

    const auto ACTION =
        preprocess::ProblemReductionAction<int, double>::fix_variable(
            &x(0), 3, preprocess::ProblemReductionReason::InactiveBinaryZero);

    EXPECT_EQ(preprocess::ProblemReductionActionType::FixVariable, ACTION.type);
    EXPECT_EQ(preprocess::ProblemReductionReason::InactiveBinaryZero,
              ACTION.reason);
    EXPECT_EQ(&x(0), ACTION.variable_ptr);
    EXPECT_EQ(3, ACTION.value);
}

/*****************************************************************************/
TEST_F(TestProblemReductionAction, tighten_lower_bound) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 1, 0, 10);

    const auto ACTION =
        preprocess::ProblemReductionAction<int, double>::tighten_lower_bound(
            &x(0), 2, 0, preprocess::ProblemReductionReason::TightenLowerBound);

    EXPECT_EQ(preprocess::ProblemReductionActionType::TightenLowerBound,
              ACTION.type);
    EXPECT_EQ(preprocess::ProblemReductionReason::TightenLowerBound,
              ACTION.reason);
    EXPECT_EQ(&x(0), ACTION.variable_ptr);
    EXPECT_EQ(2, ACTION.value);
    EXPECT_EQ(0, ACTION.previous_bound_value);
}

/*****************************************************************************/
TEST_F(TestProblemReductionAction, tighten_upper_bound) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 1, 0, 10);

    const auto ACTION =
        preprocess::ProblemReductionAction<int, double>::tighten_upper_bound(
            &x(0), 8, 10,
            preprocess::ProblemReductionReason::TightenUpperBound);

    EXPECT_EQ(preprocess::ProblemReductionActionType::TightenUpperBound,
              ACTION.type);
    EXPECT_EQ(preprocess::ProblemReductionReason::TightenUpperBound,
              ACTION.reason);
    EXPECT_EQ(&x(0), ACTION.variable_ptr);
    EXPECT_EQ(8, ACTION.value);
    EXPECT_EQ(10, ACTION.previous_bound_value);
}

/*****************************************************************************/
TEST_F(TestProblemReductionAction, infeasible) {
    const auto ACTION =
        preprocess::ProblemReductionAction<int, double>::infeasible();
    EXPECT_EQ(preprocess::ProblemReductionActionType::Infeasible, ACTION.type);
}

/*****************************************************************************/
TEST_F(TestProblemReductionAction, disable_constraint) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 1, 0, 10);
    auto                     &c = model.create_constraints("c", 1);
    c(0)                        = x(0) <= 5;

    const auto ACTION =
        preprocess::ProblemReductionAction<int, double>::disable_constraint(
            &c(0), preprocess::ProblemReductionReason::RedundantConstraint);

    EXPECT_EQ(preprocess::ProblemReductionActionType::DisableConstraint,
              ACTION.type);
    EXPECT_EQ(preprocess::ProblemReductionReason::RedundantConstraint,
              ACTION.reason);
    EXPECT_EQ(&c(0), ACTION.constraint_ptr);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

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
class TestReductionAction : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestReductionAction, default_constructor) {
    preprocess::ReductionAction<int, double> action;
    EXPECT_EQ(preprocess::ReductionActionType::DisableConstraint, action.type);
    EXPECT_EQ(preprocess::ReductionReason::None, action.reason);
    EXPECT_EQ(nullptr, action.variable_ptr);
    EXPECT_EQ(nullptr, action.constraint_ptr);
    EXPECT_EQ(0, action.value);
    EXPECT_EQ(0, action.previous_bound_value);
}

/*****************************************************************************/
TEST_F(TestReductionAction, disable_constraint) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 1, 0, 10);
    auto                     &c = model.create_constraints("c", 1);
    c(0)                        = x(0) <= 5;

    auto action = preprocess::ReductionAction<int, double>::disable_constraint(
        &c(0), preprocess::ReductionReason::RedundantConstraint);

    EXPECT_EQ(preprocess::ReductionActionType::DisableConstraint, action.type);
    EXPECT_EQ(preprocess::ReductionReason::RedundantConstraint, action.reason);
    EXPECT_EQ(&c(0), action.constraint_ptr);
}

/*****************************************************************************/
TEST_F(TestReductionAction, fix_variable) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 1, 0, 10);

    auto action = preprocess::ReductionAction<int, double>::fix_variable(
        &x(0), 3, preprocess::ReductionReason::InactiveBinaryZero);

    EXPECT_EQ(preprocess::ReductionActionType::FixVariable, action.type);
    EXPECT_EQ(preprocess::ReductionReason::InactiveBinaryZero, action.reason);
    EXPECT_EQ(&x(0), action.variable_ptr);
    EXPECT_EQ(3, action.value);
}

/*****************************************************************************/
TEST_F(TestReductionAction, tighten_lower_bound) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 1, 0, 10);

    auto action = preprocess::ReductionAction<int, double>::tighten_lower_bound(
        &x(0), 2, 0, preprocess::ReductionReason::TightenLowerBound);

    EXPECT_EQ(preprocess::ReductionActionType::TightenLowerBound, action.type);
    EXPECT_EQ(preprocess::ReductionReason::TightenLowerBound, action.reason);
    EXPECT_EQ(&x(0), action.variable_ptr);
    EXPECT_EQ(2, action.value);
    EXPECT_EQ(0, action.previous_bound_value);
}

/*****************************************************************************/
TEST_F(TestReductionAction, tighten_upper_bound) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 1, 0, 10);

    auto action = preprocess::ReductionAction<int, double>::tighten_upper_bound(
        &x(0), 8, 10, preprocess::ReductionReason::TightenUpperBound);

    EXPECT_EQ(preprocess::ReductionActionType::TightenUpperBound, action.type);
    EXPECT_EQ(preprocess::ReductionReason::TightenUpperBound, action.reason);
    EXPECT_EQ(&x(0), action.variable_ptr);
    EXPECT_EQ(8, action.value);
    EXPECT_EQ(10, action.previous_bound_value);
}

/*****************************************************************************/
TEST_F(TestReductionAction, infeasible) {
    auto action = preprocess::ReductionAction<int, double>::infeasible();
    EXPECT_EQ(preprocess::ReductionActionType::Infeasible, action.type);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;

struct ConcreteProblemSizeReducerResult
    : public preprocess::AbstractProblemSizeReducerResult {
    ConcreteProblemSizeReducerResult(void)
        : preprocess::AbstractProblemSizeReducerResult() {
        /// nothing to do
    }

    ConcreteProblemSizeReducerResult(
        const int a_NUMBER_OF_FIXED_VARIABLES,
        const int a_NUMBER_OF_DISABLED_CONSTRAINTS,
        const int a_NUMBER_OF_UPDATED_VARIABLE_BOUNDS)
        : preprocess::AbstractProblemSizeReducerResult(
              a_NUMBER_OF_FIXED_VARIABLES, a_NUMBER_OF_DISABLED_CONSTRAINTS,
              a_NUMBER_OF_UPDATED_VARIABLE_BOUNDS) {
        /// nothing to do
    }
};

/*****************************************************************************/
class TestAbstractProblemSizeReducerResult : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestAbstractProblemSizeReducerResult, is_abstract) {
    EXPECT_TRUE(
        std::is_abstract_v<preprocess::AbstractProblemSizeReducerResult>);
}

/*****************************************************************************/
TEST_F(TestAbstractProblemSizeReducerResult, initialize) {
    ConcreteProblemSizeReducerResult result(1, 1, 1);
    result.initialize();

    EXPECT_EQ(0, result.number_of_fixed_variables);
    EXPECT_EQ(0, result.number_of_disabled_constraints);
    EXPECT_EQ(0, result.number_of_updated_variable_bounds);
}

/*****************************************************************************/
TEST_F(TestAbstractProblemSizeReducerResult, reset) {
    ConcreteProblemSizeReducerResult result(1, 1, 1);
    result.reset();
    EXPECT_EQ(0, result.number_of_fixed_variables);
    EXPECT_EQ(0, result.number_of_disabled_constraints);
    EXPECT_EQ(0, result.number_of_updated_variable_bounds);
}

/*****************************************************************************/
TEST_F(TestAbstractProblemSizeReducerResult, operator_plus_equal) {
    ConcreteProblemSizeReducerResult result_0(1, 2, 3);
    ConcreteProblemSizeReducerResult result_1(4, 5, 6);
    result_0 += result_1;
    EXPECT_EQ(5, result_0.number_of_fixed_variables);
    EXPECT_EQ(7, result_0.number_of_disabled_constraints);
    EXPECT_EQ(9, result_0.number_of_updated_variable_bounds);
}

/*****************************************************************************/
TEST_F(TestAbstractProblemSizeReducerResult, is_reduced) {
    ConcreteProblemSizeReducerResult result;
    EXPECT_FALSE(result.is_reduced());
    result.number_of_fixed_variables = 1;
    EXPECT_TRUE(result.is_reduced());
    result.number_of_fixed_variables      = 0;
    result.number_of_disabled_constraints = 1;
    EXPECT_TRUE(result.is_reduced());
    result.number_of_disabled_constraints    = 0;
    result.number_of_updated_variable_bounds = 1;
    EXPECT_TRUE(result.is_reduced());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

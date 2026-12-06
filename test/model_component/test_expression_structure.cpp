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
class TestExpressionStructure : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestExpressionStructure, initialize) {
    model_component::ExpressionStructure<int, double> structure;
    EXPECT_EQ(0, structure.number_of_mutable_variables);
    EXPECT_DOUBLE_EQ(0.0, structure.constant_value);
    EXPECT_FALSE(structure.is_integer);
    EXPECT_FALSE(structure.has_only_binary_coefficient);
    EXPECT_FALSE(structure.has_only_binary_or_selection_variable);
    EXPECT_FALSE(structure.has_only_integer_variable);
    EXPECT_FALSE(structure.has_only_plus_or_minus_one_coefficient);
    EXPECT_FALSE(structure.has_bin_packing_variable);
    EXPECT_DOUBLE_EQ(0.0, structure.max_abs_coefficient);
    EXPECT_TRUE(structure.plus_one_coefficient_variable_ptrs.empty());
    EXPECT_TRUE(structure.minus_one_coefficient_variable_ptrs.empty());
    EXPECT_TRUE(structure.plus_one_coefficient_integer_variable_ptrs.empty());
    EXPECT_TRUE(structure.minus_one_coefficient_integer_variable_ptrs.empty());
    EXPECT_TRUE(
        structure.plus_n_minus_one_coefficient_integer_variable_ptrs.empty());
    EXPECT_TRUE(
        structure.minus_n_minus_one_coefficient_integer_variable_ptrs.empty());
    EXPECT_TRUE(structure.positive_coefficient_variable_ptrs.empty());
    EXPECT_TRUE(structure.negative_coefficient_variable_ptrs.empty());
    EXPECT_TRUE(structure.variable_ptrs.empty());
    EXPECT_TRUE(structure.coefficients.empty());

    structure.number_of_mutable_variables = 3;
    structure.constant_value              = 4.0;
    structure.is_integer                  = true;
    structure.max_abs_coefficient         = 10.0;
    structure.coefficients.push_back(1.0);
    structure.initialize();

    EXPECT_EQ(0, structure.number_of_mutable_variables);
    EXPECT_DOUBLE_EQ(0.0, structure.constant_value);
    EXPECT_FALSE(structure.is_integer);
    EXPECT_DOUBLE_EQ(0.0, structure.max_abs_coefficient);
    EXPECT_TRUE(structure.coefficients.empty());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

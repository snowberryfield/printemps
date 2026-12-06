/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::cdcl::core;

/*****************************************************************************/
TEST(TestCardinalityConstraint, constructor) {
    // x0 + x1 + (~x2) >= 2
    model_component::Constraint<int, double> original_constraint;
    CardinalityConstraint constraint(1, 2, {0, 1}, {2}, &original_constraint);
    EXPECT_EQ(constraint.index, 1);
    EXPECT_EQ(constraint.original_constraint_ptr, &original_constraint);
    EXPECT_EQ(constraint.rhs, 2);
    EXPECT_EQ(constraint.positive_variable_indices.size(), 2u);
    EXPECT_EQ(constraint.negative_variable_indices.size(), 1u);
}

/*****************************************************************************/
TEST(TestCardinalityConstraint, initialize) {
    CardinalityConstraint constraint;
    EXPECT_EQ(constraint.index, CDCLCoreConstant::NO_CONSTRAINT);
    EXPECT_EQ(constraint.original_constraint_ptr, nullptr);
    EXPECT_EQ(constraint.rhs, 0);
    EXPECT_EQ(constraint.literal_block_distance, 0);
    EXPECT_TRUE(constraint.positive_variable_indices.empty());
    EXPECT_TRUE(constraint.negative_variable_indices.empty());
}

/*****************************************************************************/
TEST(TestCardinalityConstraint, setup) {
    /// This test is covered by constructor.
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
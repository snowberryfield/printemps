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
TEST(TestPseudoBooleanConstraint, constructor) {
    // 2*x0 + 3*x1 + (~x2) >= 4
    // Positive terms: (0, 2), (1, 3)
    // Negative terms: (2, 1)
    // unassigned_max_contribution = 2 + 3 + 1 = 6
    std::vector<std::pair<int, int64_t>>     positive_terms = {{0, 2}, {1, 3}};
    std::vector<std::pair<int, int64_t>>     negative_terms = {{2, 1}};
    model_component::Constraint<int, double> original_constraint;

    PseudoBooleanConstraint constraint(10, 4, 6, positive_terms, negative_terms,
                                       &original_constraint);

    EXPECT_EQ(constraint.index, 10);
    EXPECT_EQ(constraint.original_constraint_ptr, &original_constraint);
    EXPECT_EQ(constraint.rhs, 4);
    EXPECT_EQ(constraint.unassigned_max_contribution, 6);
    EXPECT_EQ(constraint.max_coefficient, 3);
    EXPECT_EQ(constraint.positive_variable_indices.size(), 2u);
    EXPECT_EQ(constraint.negative_variable_indices.size(), 1u);
    ASSERT_EQ(constraint.terms.size(), 3u);
    EXPECT_EQ(constraint.terms[0].literal, make_literal(1, 0));
    EXPECT_EQ(constraint.terms[0].coefficient, 3);
    EXPECT_EQ(constraint.terms[1].literal, make_literal(0, 0));
    EXPECT_EQ(constraint.terms[1].coefficient, 2);
    EXPECT_EQ(constraint.terms[2].literal, make_literal(2, 1));
    EXPECT_EQ(constraint.terms[2].coefficient, 1);
}

/*****************************************************************************/
TEST(TestPseudoBooleanConstraint, initialize) {
    PseudoBooleanConstraint constraint;
    EXPECT_EQ(constraint.index, CDCLCoreConstant::NO_CONSTRAINT);
    EXPECT_EQ(constraint.original_constraint_ptr, nullptr);
    EXPECT_EQ(constraint.rhs, 0);
    EXPECT_EQ(constraint.unassigned_max_contribution, 0);
    EXPECT_EQ(constraint.max_coefficient, 0);
    EXPECT_TRUE(constraint.positive_terms.empty());
    EXPECT_TRUE(constraint.negative_terms.empty());
    EXPECT_TRUE(constraint.positive_variable_indices.empty());
    EXPECT_TRUE(constraint.negative_variable_indices.empty());
    EXPECT_TRUE(constraint.terms.empty());
}

/*****************************************************************************/
TEST(TestPseudoBooleanConstraint, setup) {
    /// This test is covered by constructor.
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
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
class TestConstraintGroup : public ::testing::Test {
   protected:
    void SetUp(void) override {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestConstraintGroup, default_construction_and_members) {
    model_component::ConstraintGroup<int, double> constraint_group;
    EXPECT_TRUE(constraint_group.variable_ptrs.empty());
    EXPECT_TRUE(constraint_group.constraint_ptrs.empty());
    EXPECT_TRUE(constraint_group.solutions.empty());
    EXPECT_EQ(0, constraint_group.number_of_solutions);
    EXPECT_TRUE(constraint_group.fixed_variables.empty());
    EXPECT_TRUE(constraint_group.equal_variable_pairs.empty());
    EXPECT_TRUE(constraint_group.not_equal_variable_pairs.empty());
    EXPECT_TRUE(constraint_group.implied_binary_clauses.empty());

    model::IPModel model;
    auto&          x  = model.create_variables("x", 2, 0, 1);
    auto&          c0 = model.create_constraint("c0", x(0) + x(1) == 1);

    auto* variable_ptr_0   = &x(0);
    auto* variable_ptr_1   = &x(1);
    auto* constraint_ptr_0 = &c0(0);

    constraint_group.variable_ptrs.push_back(variable_ptr_0);
    constraint_group.variable_ptrs.push_back(variable_ptr_1);
    constraint_group.constraint_ptrs.push_back(constraint_ptr_0);
    constraint_group.solutions.push_back(
        {{variable_ptr_0, 1}, {variable_ptr_1, 0}});
    constraint_group.solutions.push_back(
        {{variable_ptr_0, 0}, {variable_ptr_1, 1}});
    constraint_group.number_of_solutions = 2;
    constraint_group.fixed_variables.emplace_back(variable_ptr_0, 1);
    constraint_group.equal_variable_pairs.emplace_back(variable_ptr_0,
                                                       variable_ptr_0);
    constraint_group.not_equal_variable_pairs.emplace_back(variable_ptr_0,
                                                           variable_ptr_1);
    constraint_group.implied_binary_clauses.push_back(
        model_component::ImpliedBinaryClause<int, double>{
            variable_ptr_0, true, variable_ptr_1, false});

    EXPECT_EQ(2U, constraint_group.variable_ptrs.size());
    EXPECT_EQ(1U, constraint_group.constraint_ptrs.size());
    EXPECT_EQ(2U, constraint_group.solutions.size());
    EXPECT_EQ(2, constraint_group.number_of_solutions);
    EXPECT_EQ(1U, constraint_group.fixed_variables.size());
    EXPECT_EQ(1U, constraint_group.equal_variable_pairs.size());
    EXPECT_EQ(1U, constraint_group.not_equal_variable_pairs.size());
    EXPECT_EQ(1U, constraint_group.implied_binary_clauses.size());
    EXPECT_EQ(variable_ptr_0, constraint_group.variable_ptrs[0]);
    EXPECT_EQ(constraint_ptr_0, constraint_group.constraint_ptrs[0]);
    EXPECT_EQ(1, constraint_group.solutions[0][0].second);
    EXPECT_EQ(0, constraint_group.solutions[0][1].second);
    EXPECT_EQ(variable_ptr_0, constraint_group.fixed_variables[0].first);
    EXPECT_EQ(1, constraint_group.fixed_variables[0].second);
    EXPECT_EQ(variable_ptr_0,
              constraint_group.implied_binary_clauses[0].first_variable_ptr);
    EXPECT_TRUE(constraint_group.implied_binary_clauses[0].first_is_negated);
    EXPECT_EQ(variable_ptr_1,
              constraint_group.implied_binary_clauses[0].second_variable_ptr);
    EXPECT_FALSE(constraint_group.implied_binary_clauses[0].second_is_negated);
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

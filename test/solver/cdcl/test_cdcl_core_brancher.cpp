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
TEST(TestCDCLCoreBrancher, activity_and_selection) {
    matrix_model::MatrixModel matrix_model;
    matrix_model.number_of_variables   = 3;
    matrix_model.number_of_constraints = 1;

    matrix_model.constraint_coefficients.row_ptrs       = {0, 3};
    matrix_model.constraint_coefficients.column_indices = {0, 1, 2};
    matrix_model.constraint_coefficients.values         = {1.0, 1.0, 1.0};
    matrix_model.constraint_lower_bounds.values.push_back(1.0);
    matrix_model.constraint_upper_bounds.values.push_back(3.0);
    for (int i = 0; i < 3; i++) {
        matrix_model.variable_lower_bounds.values.push_back(0.0);
        matrix_model.variable_upper_bounds.values.push_back(1.0);
    }

    const auto STATIC_MODEL = CDCLStaticModelBuilder::build(&matrix_model);
    CDCLModel  model(&STATIC_MODEL);

    CDCLCoreBrancher brancher;
    brancher.setup(model.initial_activities());

    const double INITIAL_ACTIVITY = brancher.activity_of(0);
    brancher.bump_activity(0, 5.0);
    EXPECT_DOUBLE_EQ(INITIAL_ACTIVITY + 5.0, brancher.activity_of(0));

    brancher.bump_activity(0);
    EXPECT_GT(brancher.activity_of(0), INITIAL_ACTIVITY + 5.0);

    const double BEFORE_RESCALE = brancher.activity_of(0);
    brancher.rescale_activities();
    EXPECT_LT(brancher.activity_of(0), BEFORE_RESCALE);

    const double BEFORE_DECAY = brancher.activity_increment();
    brancher.decay_activity_increment(0.95);
    EXPECT_GT(brancher.activity_increment(), BEFORE_DECAY);

    EXPECT_FALSE(brancher.heap().empty());
    EXPECT_TRUE(brancher.is_higher_priority(0, 1));
    EXPECT_EQ(0, brancher.peek_max_unassigned_variable(model));
    EXPECT_EQ(0, brancher.pop_max_unassigned_variable(model));

    std::mt19937 engine(0);
    const int    RANDOM_INDEX =
        brancher.pop_random_unassigned_variable(model, engine);
    EXPECT_GE(RANDOM_INDEX, 0);
    EXPECT_LT(RANDOM_INDEX, 3);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

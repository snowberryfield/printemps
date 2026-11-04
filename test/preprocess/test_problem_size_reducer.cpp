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
class TestProblemSizeReducer : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, NAME_INSENSITIVE_VARIABLE) {
    EXPECT_EQ(
        "insensitive variable",
        std::string(preprocess::ProblemSizeReducer<
                    int, double>::NAME_INSENSITIVE_VARIABLE));
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, NAME_INACTIVE_BINARY_VARIABLE) {
    EXPECT_EQ("inactive binary variable",
              std::string(preprocess::ProblemSizeReducer<
                          int, double>::NAME_INACTIVE_BINARY_VARIABLE));
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, NAME_BOUND_TIGHTENING) {
    EXPECT_EQ(
        "bound tightening",
        std::string(
            preprocess::ProblemSizeReducer<int, double>::NAME_BOUND_TIGHTENING));
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, NAME_IMPLICIT_FIXED_VARIABLE) {
    EXPECT_EQ("implicit fixed variable",
              std::string(preprocess::ProblemSizeReducer<
                          int, double>::NAME_IMPLICIT_FIXED_VARIABLE));
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, setup) {
    model::Model<int, double>                  model;
    preprocess::ProblemSizeReducer<int, double> problem_size_reducer;
    problem_size_reducer.setup(&model);
    EXPECT_TRUE(problem_size_reducer.is_preprocess());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, initialize) {
    model::Model<int, double>                  model;
    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    problem_size_reducer.initialize();
    EXPECT_TRUE(problem_size_reducer.is_preprocess());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, set_is_preprocess) {
    model::Model<int, double>                  model;
    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    problem_size_reducer.set_is_preprocess(false);
    EXPECT_FALSE(problem_size_reducer.is_preprocess());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, is_preprocess) {
    /// This test is covered by set_is_preprocess().
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, variable_bound_update_count_in_preprocess) {
    model::Model<int, double>                  model;
    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    EXPECT_EQ(0,
              problem_size_reducer.variable_bound_update_count_in_preprocess());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, variable_bound_update_count_in_optimization) {
    model::Model<int, double>                  model;
    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    EXPECT_EQ(
        0, problem_size_reducer.variable_bound_update_count_in_optimization());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, run) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 10, -10, 10);
    model.minimize(x.sum());
    model.create_constraint("g_0", 2 * x(0) == 4);
    model.create_constraint("g_1", 3 * x(1) <= 10);
    model.create_constraint("g_2", 8 * x(1) >= 20);
    model.create_constraint("g_3", x(1) + x(2) + 1 == 8);

    model.builder().update_derived_components();

    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    problem_size_reducer.run(false, true, 4);
    model.builder().update_derived_components();

    EXPECT_EQ(10, model.reference().number_of_fixed_variables());
    EXPECT_EQ(4, model.reference().number_of_disabled_constraints());
    EXPECT_TRUE(x(0).is_fixed());
    EXPECT_EQ(2, x(0).value());
    EXPECT_TRUE(x(1).is_fixed());
    EXPECT_EQ(3, x(1).value());
    EXPECT_TRUE(x(2).is_fixed());
    EXPECT_EQ(4, x(2).value());

    for (int i = 3; i < 10; i++) {
        EXPECT_TRUE(x(i).is_fixed());
        EXPECT_EQ(-10, x(i).value());
    }
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, apply_actions) {
    model::Model<int, double> model;

    auto &x  = model.create_variables("x", 2, 0, 10);
    auto &c0 = model.create_constraint("c0", x(0) <= 5);

    model.builder().update_derived_components();

    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    std::vector<preprocess::ReductionAction<int, double>> actions;
    actions.push_back(
        preprocess::ReductionAction<int, double>::tighten_upper_bound(
            &x(0), 4, 10, preprocess::ReductionReason::TightenUpperBound,
            &c0(0)));
    actions.push_back(
        preprocess::ReductionAction<int, double>::disable_constraint(
            &c0(0), preprocess::ReductionReason::RedundantConstraint));

    const auto RESULT = problem_size_reducer.apply_actions(actions);
    EXPECT_EQ(1, RESULT.number_of_disabled_constraints);
    EXPECT_EQ(1, RESULT.number_of_updated_variable_bounds);
    EXPECT_EQ(4, x(0).upper_bound());
    EXPECT_FALSE(c0(0).is_enabled());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, format_message) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 1, 0, 10);
    x(0).set_name("x");

    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    auto action = preprocess::ReductionAction<int, double>::fix_variable(
        &x(0), 0, preprocess::ReductionReason::InsensitiveZeroSensitivity);

    const auto MESSAGE = problem_size_reducer.format_message(action);
    EXPECT_EQ("Fix variable: x = 0 (insensitive variable)", MESSAGE);
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, print) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 1, 0, 10);

    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    std::vector<preprocess::ReductionAction<int, double>> actions;
    actions.push_back(preprocess::ReductionAction<int, double>::fix_variable(
        &x(0), 0, preprocess::ReductionReason::InsensitiveZeroSensitivity));

    problem_size_reducer.print(actions);
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, print_actions) {
    /// This test is covered by print().
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, extract_insensitive_variable) {
    /// This test is covered by remove_insensitive_variables().
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, remove_insensitive_variable) {
    /// This test is covered by remove_insensitive_variables().
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, extract_insensitive_variables) {
    /// This test is covered by remove_insensitive_variables().
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, remove_insensitive_variables) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 10, 0, 1);
    model.minimize(x.sum());
    model.builder().update_derived_components();

    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    problem_size_reducer.remove_insensitive_variables(false, true, 2);

    for (int i = 0; i < 10; i++) {
        EXPECT_TRUE(x(i).is_fixed());
        EXPECT_EQ(0, x(i).value());
    }
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, extract_inactive_binary_variable) {
    /// This test is covered by remove_inactive_binary_variables().
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, remove_inactive_binary_variable) {
    /// This test is covered by remove_inactive_binary_variables().
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, extract_inactive_binary_variables) {
    /// This test is covered by remove_inactive_binary_variables().
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, remove_inactive_binary_variables) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 2, 0, 1);
    model.minimize(x(0) + x(1));
    model.create_constraint("c0", x(0) + x(1) <= 0);

    model.builder().update_derived_components();

    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    problem_size_reducer.remove_inactive_binary_variables(false, true, 2);

    EXPECT_TRUE(x(0).is_fixed());
    EXPECT_EQ(0, x(0).value());
    EXPECT_TRUE(x(1).is_fixed());
    EXPECT_EQ(0, x(1).value());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer,
       extract_redundant_constraint_with_tightening_variable_bound) {
    /// This test is covered by
    /// remove_redundant_constraints_with_tightening_variable_bounds().
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer,
       remove_redundant_constraint_with_tightening_variable_bound) {
    /// This test is covered by
    /// remove_redundant_constraints_with_tightening_variable_bounds().
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer,
       extract_redundant_constraints_with_tightening_variable_bounds) {
    /// This test is covered by
    /// remove_redundant_constraints_with_tightening_variable_bounds().
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer,
       remove_redundant_constraints_with_tightening_variable_bounds) {
    model::Model<int, double> model;

    auto &x  = model.create_variables("x", 4, 0, 10);
    model.create_constraint("c0", x(0) <= 5);
    model.create_constraint("c1", x(0) <= 3);

    model.builder().update_derived_components();

    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    problem_size_reducer
        .remove_redundant_constraints_with_tightening_variable_bounds(false,
                                                                      true, 2);

    EXPECT_EQ(3, x(0).upper_bound());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, extract_implicit_fixed_variable) {
    /// This test is covered by remove_implicit_fixed_variables().
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, remove_implicit_fixed_variable) {
    /// This test is covered by remove_implicit_fixed_variables().
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, extract_implicit_fixed_variables) {
    /// This test is covered by remove_implicit_fixed_variables().
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, remove_implicit_fixed_variables) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 2, 5, 5);
    model.builder().update_derived_components();

    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    problem_size_reducer.remove_implicit_fixed_variables(false, true, 2);

    EXPECT_TRUE(x(0).is_fixed());
    EXPECT_EQ(5, x(0).value());
    EXPECT_TRUE(x(1).is_fixed());
    EXPECT_EQ(5, x(1).value());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

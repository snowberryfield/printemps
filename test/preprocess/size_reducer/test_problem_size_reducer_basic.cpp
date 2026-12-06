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
class TestProblemSizeReducerBasic : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic, initialize) {
    model::Model<int, double>                        model;
    preprocess::ProblemSizeReducerBasic<int, double> problem_size_reducer_basic(
        &model);
    problem_size_reducer_basic.initialize();
    EXPECT_TRUE(problem_size_reducer_basic.is_preprocess());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic, setup) {
    model::Model<int, double>                        model;
    preprocess::ProblemSizeReducerBasic<int, double> problem_size_reducer_basic;
    problem_size_reducer_basic.setup(&model);
    EXPECT_TRUE(problem_size_reducer_basic.is_preprocess());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic, apply) {
    model::Model<int, double> model;

    auto &x  = model.create_variables("x", 2, 0, 10);
    auto &c0 = model.create_constraint("c0", x(0) <= 5);

    model.builder().update_derived_components(true, false, 1);

    preprocess::ProblemSizeReducerBasic<int, double> problem_size_reducer_basic(
        &model);
    std::vector<preprocess::ProblemReductionAction<int, double>> actions;
    actions.push_back(
        preprocess::ProblemReductionAction<int, double>::tighten_upper_bound(
            &x(0), 4, 10, preprocess::ProblemReductionReason::TightenUpperBound,
            &c0(0)));
    actions.push_back(
        preprocess::ProblemReductionAction<int, double>::disable_constraint(
            &c0(0), preprocess::ProblemReductionReason::RedundantConstraint));

    const auto RESULT = problem_size_reducer_basic.apply(actions);
    EXPECT_EQ(1, RESULT.number_of_disabled_constraints);
    EXPECT_EQ(1, RESULT.number_of_updated_variable_bounds);
    EXPECT_EQ(4, x(0).upper_bound());
    EXPECT_FALSE(c0(0).is_enabled());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic, format_message) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 1, 0, 10);
    x(0).set_name("x");

    auto action = preprocess::ProblemReductionAction<int, double>::fix_variable(
        &x(0), 0,
        preprocess::ProblemReductionReason::InsensitiveZeroSensitivity);

    preprocess::ProblemSizeReducerBasic<int, double> problem_size_reducer_basic(
        &model);
    const auto MESSAGE = problem_size_reducer_basic.format_message(action);
    EXPECT_EQ(
        "Fix variable: x = 0 (Problem Size Reducer (Insensitive Variable))",
        MESSAGE);
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic, variable_bound_update_count_in_preprocess) {
    model::Model<int, double>                        model;
    preprocess::ProblemSizeReducerBasic<int, double> problem_size_reducer_basic(
        &model);
    EXPECT_EQ(
        0,
        problem_size_reducer_basic.variable_bound_update_count_in_preprocess());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic,
       variable_bound_update_count_in_optimization) {
    model::Model<int, double>                        model;
    preprocess::ProblemSizeReducerBasic<int, double> problem_size_reducer_basic(
        &model);
    EXPECT_EQ(0, problem_size_reducer_basic
                     .variable_bound_update_count_in_optimization());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic, set_is_preprocess) {
    model::Model<int, double>                        model;
    preprocess::ProblemSizeReducerBasic<int, double> problem_size_reducer_basic(
        &model);
    problem_size_reducer_basic.set_is_preprocess(false);
    EXPECT_FALSE(problem_size_reducer_basic.is_preprocess());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic, is_preprocess) {
    model::Model<int, double>                        model;
    preprocess::ProblemSizeReducerBasic<int, double> problem_size_reducer_basic(
        &model);
    EXPECT_TRUE(problem_size_reducer_basic.is_preprocess());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic, run) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 10, -10, 10);
    model.minimize(x.sum());
    model.create_constraint("g_0", 2 * x(0) == 4);
    model.create_constraint("g_1", 3 * x(1) <= 10);
    model.create_constraint("g_2", 8 * x(1) >= 20);
    model.create_constraint("g_3", x(1) + x(2) + 1 == 8);

    model.builder().update_derived_components(true, false, 1);

    preprocess::ProblemSizeReducerBasic<int, double> problem_size_reducer_basic(
        &model);
    problem_size_reducer_basic.run(false, true, 4);
    model.builder().update_derived_components(true, false, 1);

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
TEST_F(TestProblemSizeReducerBasic, LABEL_INSENSITIVE_VARIABLE) {
    EXPECT_EQ("Problem Size Reducer (Insensitive Variable)",
              (preprocess::ProblemSizeReducerBasic<
                  int, double>::LABEL_INSENSITIVE_VARIABLE));
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic, LABEL_INACTIVE_BINARY_VARIABLE) {
    EXPECT_EQ("Problem Size Reducer (Inactive Binary Variable)",
              (preprocess::ProblemSizeReducerBasic<
                  int, double>::LABEL_INACTIVE_BINARY_VARIABLE));
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic, LABEL_BOUND_TIGHTENING) {
    EXPECT_EQ(
        "Problem Size Reducer (Bound Tightening)",
        (preprocess::ProblemSizeReducerBasic<int,
                                             double>::LABEL_BOUND_TIGHTENING));
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic, LABEL_IMPLICIT_FIXED_VARIABLE) {
    EXPECT_EQ("Problem Size Reducer (Implicit Fixed Variable)",
              (preprocess::ProblemSizeReducerBasic<
                  int, double>::LABEL_IMPLICIT_FIXED_VARIABLE));
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic, remove_insensitive_variables) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 10, 0, 1);
    model.minimize(x.sum());
    model.builder().update_derived_components(true, false, 1);

    preprocess::ProblemSizeReducerBasic<int, double> problem_size_reducer_basic(
        &model);
    problem_size_reducer_basic.remove_insensitive_variables(false, true, 2);

    for (int i = 0; i < 10; i++) {
        EXPECT_TRUE(x(i).is_fixed());
        EXPECT_EQ(0, x(i).value());
    }
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic, remove_inactive_binary_variables) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 2, 0, 1);
    model.minimize(x(0) + x(1));
    model.create_constraint("c0", x(0) + x(1) <= 0);

    model.builder().update_derived_components(true, false, 1);

    preprocess::ProblemSizeReducerBasic<int, double> problem_size_reducer_basic(
        &model);
    problem_size_reducer_basic.remove_inactive_binary_variables(false, true, 2);

    EXPECT_TRUE(x(0).is_fixed());
    EXPECT_EQ(0, x(0).value());
    EXPECT_TRUE(x(1).is_fixed());
    EXPECT_EQ(0, x(1).value());

    /// InactiveBinaryOne: minimize -y(0) - y(1) s.t. y(0) + y(1) >= 1
    {
        model::Model<int, double> model_one;
        auto &y = model_one.create_variables("y", 2, 0, 1);
        model_one.minimize(-y(0) - y(1));
        model_one.create_constraint("c0", y(0) + y(1) >= 1);
        model_one.builder().update_derived_components(true, false, 1);

        preprocess::ProblemSizeReducerBasic<int, double> reducer_one(
            &model_one);
        reducer_one.remove_inactive_binary_variables(false, true, 2);

        EXPECT_TRUE(y(0).is_fixed());
        EXPECT_EQ(1, y(0).value());
        EXPECT_TRUE(y(1).is_fixed());
        EXPECT_EQ(1, y(1).value());
    }
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic,
       remove_redundant_constraints_with_tightening_variable_bounds) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 4, 0, 10);
    model.create_constraint("c0", x(0) <= 5);
    model.create_constraint("c1", x(0) <= 3);

    model.builder().update_derived_components(true, false, 1);

    preprocess::ProblemSizeReducerBasic<int, double> problem_size_reducer_basic(
        &model);
    problem_size_reducer_basic
        .remove_redundant_constraints_with_tightening_variable_bounds(false,
                                                                      true, 2);

    EXPECT_EQ(3, x(0).upper_bound());

    /// Infeasible constraint throws error_handler::InfeasibleError
    {
        model::Model<int, double> model_infeasible;
        auto &y = model_infeasible.create_variables("y", 2, 0, 1);
        model_infeasible.create_constraint("c_bad", y(0) + y(1) >= 5);
        model_infeasible.builder().update_derived_components(true, false, 1);

        preprocess::ProblemSizeReducerBasic<int, double> reducer_infeasible(
            &model_infeasible);
        EXPECT_THROW(
            reducer_infeasible
                .remove_redundant_constraints_with_tightening_variable_bounds(
                    false, true, 2),
            error_handler::InfeasibleError);
    }
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducerBasic, remove_implicit_fixed_variables) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 2, 5, 5);
    model.builder().update_derived_components(true, false, 1);

    preprocess::ProblemSizeReducerBasic<int, double> problem_size_reducer_basic(
        &model);
    problem_size_reducer_basic.remove_implicit_fixed_variables(false, true, 2);

    EXPECT_TRUE(x(0).is_fixed());
    EXPECT_EQ(5, x(0).value());
    EXPECT_TRUE(x(1).is_fixed());
    EXPECT_EQ(5, x(1).value());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

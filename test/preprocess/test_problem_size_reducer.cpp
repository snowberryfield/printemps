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
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, initialize) {
    model::Model<int, double>                   model;
    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    problem_size_reducer.initialize();
    EXPECT_TRUE(problem_size_reducer.basic().is_preprocess());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, setup) {
    model::Model<int, double>                   model;
    preprocess::ProblemSizeReducer<int, double> problem_size_reducer;
    problem_size_reducer.setup(&model);
    EXPECT_TRUE(problem_size_reducer.basic().is_preprocess());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, basic_accessor) {
    model::Model<int, double>                   model;
    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    EXPECT_TRUE(problem_size_reducer.basic().is_preprocess());
}

/*****************************************************************************/
TEST_F(TestProblemSizeReducer, accessors) {
    model::Model<int, double>                   model;
    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    EXPECT_EQ("Duplicated Constraint Remover",
              problem_size_reducer.duplicated_constraint_remover().LABEL);
    EXPECT_EQ(
        "Implicit Equality Constraint Extractor",
        problem_size_reducer.implicit_equality_constraint_extractor().LABEL);
    EXPECT_EQ("Redundant Set Constraint Remover",
              problem_size_reducer.redundant_set_constraint_remover().LABEL);
    EXPECT_EQ("Redundant Set Variable Remover",
              problem_size_reducer.redundant_set_variable_remover().LABEL);
    EXPECT_EQ("Precedence Fixed Variable Remover",
              problem_size_reducer.precedence_fixed_variable_remover().LABEL);
    EXPECT_EQ("Small Group Fixed Variable Remover",
              problem_size_reducer.small_group_fixed_variable_remover().LABEL);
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

    // Add redundant constraint to trigger special reducer
    model.create_constraint("g_4", 2 * x(0) == 4);

    model.builder().update_derived_components(true, false, 1);

    option::Option option;
    option.preprocess.is_enabled_remove_duplicated_constraints = true;

    preprocess::ProblemSizeReducer<int, double> problem_size_reducer(&model);
    const auto RESULT = problem_size_reducer.run(option, false, true, 4);

    EXPECT_TRUE(RESULT.is_reduced());
    EXPECT_EQ(10, model.reference().number_of_fixed_variables());
    EXPECT_EQ(5, model.reference().number_of_disabled_constraints());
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

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

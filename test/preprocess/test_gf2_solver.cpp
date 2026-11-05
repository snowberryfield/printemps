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
class TestGF2Solver : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestGF2Solver, LABEL) {
    EXPECT_EQ("GF2 Solver", (preprocess::GF2Solver<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestGF2Solver, setup) {
    model::Model<int, double>         model;
    preprocess::GF2Solver<int, double> solver;
    solver.setup(&model);
}

/*****************************************************************************/
TEST_F(TestGF2Solver, initialize) {
    model::Model<int, double>         model;
    preprocess::GF2Solver<int, double> solver(&model);
    solver.initialize();
}

/*****************************************************************************/
TEST_F(TestGF2Solver, solve) {
    /// Case 01: Solvable GF(2) equations
    {
        model::Model<int, double> model;

        auto &x = model.create_variables("x", 3, 0, 1);
        auto &y = model.create_variables("y", 3, -10, 10);

        model.create_constraint("c0", x(0) + x(1) - 2 * y(0) == 1);
        model.create_constraint("c1", x(1) + x(2) - 2 * y(1) == 1);
        model.create_constraint("c2", x(0) + x(1) + x(2) - 2 * y(2) == 0);

        model.builder().setup_unique_names();
        model.builder().update_derived_components();

        preprocess::GF2Solver<int, double> solver(&model);
        const auto RESULT = solver.solve();

        EXPECT_TRUE(RESULT.is_solved);
        EXPECT_EQ(6, static_cast<int>(RESULT.fixed_variables.size()));
        // Note: solve() does not mutate model state
        EXPECT_FALSE(x(0).is_fixed());
    }

    /// Case 02: Unsolvable GF(2) equations (not full rank)
    {
        model::Model<int, double> model;

        auto &x = model.create_variables("x", 3, 0, 1);
        auto &y = model.create_variables("y", 3, -10, 10);

        model.create_constraint("c0", x(0) + x(1) - 2 * y(0) == 1);
        model.create_constraint("c1", x(1) + x(2) - 2 * y(1) == 1);
        model.create_constraint("c2", x(0) + x(2) - 2 * y(2) == 0);

        model.builder().setup_unique_names();
        model.builder().update_derived_components();

        preprocess::GF2Solver<int, double> solver(&model);
        const auto RESULT = solver.solve();

        EXPECT_FALSE(RESULT.is_solved);
        EXPECT_TRUE(RESULT.fixed_variables.empty());
    }
}

/*****************************************************************************/
TEST_F(TestGF2Solver, apply) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 3, 0, 1);
    auto &y = model.create_variables("y", 3, -10, 10);

    model.create_constraint("c0", x(0) + x(1) - 2 * y(0) == 1);
    model.create_constraint("c1", x(1) + x(2) - 2 * y(1) == 1);
    model.create_constraint("c2", x(0) + x(1) + x(2) - 2 * y(2) == 0);

    model.builder().setup_unique_names();
    model.builder().update_derived_components();

    preprocess::GF2Solver<int, double> solver(&model);
    const auto                         RESULT = solver.solve();
    solver.apply(RESULT);

    EXPECT_TRUE(x(0).is_fixed());
    EXPECT_EQ(1, x(0).value());
    EXPECT_TRUE(x(1).is_fixed());
    EXPECT_EQ(0, x(1).value());
    EXPECT_TRUE(x(2).is_fixed());
    EXPECT_EQ(1, x(2).value());
    EXPECT_TRUE(y(0).is_fixed());
    EXPECT_EQ(0, y(0).value());
    EXPECT_TRUE(y(1).is_fixed());
    EXPECT_EQ(0, y(1).value());
    EXPECT_TRUE(y(2).is_fixed());
    EXPECT_EQ(1, y(2).value());
}

/*****************************************************************************/
TEST_F(TestGF2Solver, format_message) {
    model::Model<int, double> model;
    auto                     &x = model.create_variable("x", 0, 1);
    x(0).set_name("x");

    preprocess::GF2Solver<int, double> solver(&model);
    EXPECT_EQ("The value of variable x was fixed at 1.",
              solver.format_message({&x(0), 1}));
}

/*****************************************************************************/
TEST_F(TestGF2Solver, print) {
    model::Model<int, double> model;
    auto                     &x = model.create_variable("x", 0, 1);
    x(0).set_name("x");

    preprocess::GF2Solver<int, double> solver(&model);
    preprocess::GF2SolverResult<int, double> solved_result{true, {{&x(0), 1}}};
    solver.print(solved_result);

    preprocess::GF2SolverResult<int, double> failed_result{false, {}};
    solver.print(failed_result);
}

/*****************************************************************************/
TEST_F(TestGF2Solver, run) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 3, 0, 1);
    auto &y = model.create_variables("y", 3, -10, 10);

    model.create_constraint("c0", x(0) + x(1) - 2 * y(0) == 1);
    model.create_constraint("c1", x(1) + x(2) - 2 * y(1) == 1);
    model.create_constraint("c2", x(0) + x(1) + x(2) - 2 * y(2) == 0);

    model.builder().setup_unique_names();
    model.builder().update_derived_components();

    preprocess::GF2Solver<int, double> solver(&model);
    const auto RESULT = solver.run(false);

    EXPECT_TRUE(RESULT.is_solved);
    EXPECT_TRUE(x(0).is_fixed());
    EXPECT_EQ(1, x(0).value());
    EXPECT_TRUE(x(1).is_fixed());
    EXPECT_EQ(0, x(1).value());
    EXPECT_TRUE(x(2).is_fixed());
    EXPECT_EQ(1, x(2).value());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

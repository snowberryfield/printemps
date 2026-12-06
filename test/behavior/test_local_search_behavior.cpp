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
class TestLocalSearchBehavior : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestLocalSearchBehavior, improve_binary_minimization) {
    /**
     * Minimize 3 x0 + 5 x1 + 2 x2
     * s.t.
     *   x0 + x1 + x2 >= 1
     *   x0, x1, x2 in {0, 1}
     *
     * Initial solution: x = (1, 1, 1) (obj = 10) -> local search should reach
     * x = (0, 0, 1) (obj = 2).
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    x(0)             = 1;
    x(1)             = 1;
    x(2)             = 1;
    model.create_constraint("c", x(0) + x(1) + x(2) >= 1);
    model.minimize(3 * x(0) + 5 * x(1) + 2 * x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.pdlp.is_enabled                = false;
    option.cdcl.is_enabled                = false;
    option.lagrange_dual.is_enabled       = false;
    option.local_search.is_enabled        = true;
    option.local_search.iteration_max     = 100;
    option.tabu_search.iteration_max      = 0;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_GT(result.status.number_of_local_search_iterations, 0);
    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_DOUBLE_EQ(2.0, result.solution.objective());
}

/*****************************************************************************/
TEST_F(TestLocalSearchBehavior, improve_selection_minimization) {
    /**
     * Minimize 8 x0 + 2 x1 + 5 x2
     * s.t.
     *   x0 + x1 + x2 == 1
     *   x0, x1, x2 in {0, 1}
     *
     * Initial selection is x0 = 1 (obj = 8) -> local search should select
     * x1 = 1 (obj = 2).
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("sel", x(0) + x(1) + x(2) == 1);
    model.minimize(8 * x(0) + 2 * x(1) + 5 * x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.neighborhood.selection_mode    = option::selection_mode::Defined;
    option.pdlp.is_enabled                = false;
    option.cdcl.is_enabled                = false;
    option.lagrange_dual.is_enabled       = false;
    option.local_search.is_enabled        = true;
    option.local_search.iteration_max     = 100;
    option.tabu_search.iteration_max      = 0;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_GT(result.status.number_of_local_search_iterations, 0);
    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_DOUBLE_EQ(2.0, result.solution.objective());
}

/*****************************************************************************/
TEST_F(TestLocalSearchBehavior, disabled_when_option_off) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    x(0)             = 1;
    x(1)             = 1;
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.minimize(2 * x(0) + 3 * x(1));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.pdlp.is_enabled                = false;
    option.cdcl.is_enabled                = false;
    option.lagrange_dual.is_enabled       = false;
    option.local_search.is_enabled        = false;
    option.tabu_search.iteration_max      = 0;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_EQ(0, result.status.number_of_local_search_iterations);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

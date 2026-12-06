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

/*****************************************************************************/
TEST_F(TestLocalSearchBehavior, improve_maximization_and_integer_variables) {
    /**
     * Maximize 3 x0 + 5 x1
     * s.t.
     *   x0 + x1 <= 6
     *   0 <= x0 <= 4, 0 <= x1 <= 4
     * Initial: x = (0, 0) -> optimal x = (2, 4) -> obj = 26.
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 4);
    model.create_constraint("c", x(0) + x(1) <= 6);
    model.maximize(3 * x(0) + 5 * x(1));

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
    EXPECT_DOUBLE_EQ(26.0, result.solution.objective());
    EXPECT_EQ(solver::local_search::core::LocalSearchCoreTerminationStatus::
                  LOCAL_OPTIMAL,
              solver.local_search_controller().result().core.termination_status);
}

/*****************************************************************************/
TEST_F(TestLocalSearchBehavior,
       recover_feasibility_from_infeasible_initial_solution) {
    /**
     * Infeasible initial solution x = (0, 0) for x0 + x1 >= 2.
     * Local search reduces violation and reaches feasible x = (1, 1).
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    x(0)             = 0;
    x(1)             = 0;
    model.create_constraint("c", x(0) + x(1) >= 2);
    model.minimize(x(0) + x(1));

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
TEST_F(TestLocalSearchBehavior, iteration_limit_and_reach_target) {
    /// REACH_TARGET
    {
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
        option.general.target_objective_value = 2.0;

        solver::Solver<int, double> solver(&model, option);
        auto                        result = solver.solve();

        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_DOUBLE_EQ(2.0, result.solution.objective());
        EXPECT_EQ(solver::TerminationStatus::REACH_TARGET,
                  result.status.termination_status);
    }

    /// ITERATION_OVER (1 step cannot reach optimum 0 from x = 5)
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 4, 0, 1);
        x(0)             = 1;
        x(1)             = 1;
        x(2)             = 1;
        x(3)             = 1;
        model.create_constraint("c", x(0) + x(1) + x(2) + x(3) >= 0);
        model.minimize(x(0) + x(1) + x(2) + x(3));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        option.pdlp.is_enabled                = false;
        option.cdcl.is_enabled                = false;
        option.lagrange_dual.is_enabled       = false;
        option.local_search.is_enabled        = true;
        option.local_search.iteration_max     = 1;
        option.tabu_search.iteration_max      = 0;

        solver::Solver<int, double> solver(&model, option);
        auto                        result = solver.solve();

        EXPECT_EQ(1, result.status.number_of_local_search_iterations);
        EXPECT_EQ(solver::local_search::core::LocalSearchCoreTerminationStatus::
                      ITERATION_OVER,
                  solver.local_search_controller()
                      .result()
                      .core.termination_status);
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

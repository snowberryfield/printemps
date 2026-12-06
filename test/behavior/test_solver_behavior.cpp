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
class TestSolverBehavior : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestSolverBehavior, solve_empty_model_throws) {
    model::IPModel model;

    option::Option option;
    option.output.verbose            = option::verbose::Off;
    option.tabu_search.iteration_max = 100;
    option.general.seed              = 0;

    solver::Solver<int, double> solver(&model, option);
    EXPECT_THROW(solver.solve(), std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestSolverBehavior, solve_variables_without_constraints) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, -2, 5);
    model.minimize(2 * x(0) - 3 * x(1) + 4 * x(2) + 10);

    option::Option option;
    option.output.verbose            = option::verbose::Off;
    option.tabu_search.iteration_max = 200;
    option.general.seed              = 0;

    auto result = solver::solve(&model, option);

    /// Optimal: x0 = -2, x1 = 5, x2 = -2 -> -4 - 15 - 8 + 10 = -17.0
    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_DOUBLE_EQ(-17.0, result.solution.objective());
}

/*****************************************************************************/
TEST_F(TestSolverBehavior, solve_all_variables_fixed) {
    /// Feasible fixed model
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 5);
        x(0).fix_by(2);
        x(1).fix_by(3);
        model.create_constraint("c", x(0) + x(1) <= 10);
        model.minimize(4 * x(0) + 5 * x(1));

        option::Option option;
        option.output.verbose            = option::verbose::Off;
        option.tabu_search.iteration_max = 100;
        option.general.seed              = 0;

        auto result = solver::solve(&model, option);

        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_DOUBLE_EQ(23.0, result.solution.objective());
    }

    /// Infeasible fixed model
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 5);
        x(0).fix_by(4);
        x(1).fix_by(4);
        model.create_constraint("c", x(0) + x(1) <= 5);
        model.minimize(x(0) + x(1));

        option::Option option;
        option.output.verbose            = option::verbose::Off;
        option.tabu_search.iteration_max = 100;
        option.general.seed              = 0;

        auto result = solver::solve(&model, option);

        EXPECT_FALSE(result.solution.is_feasible());
    }
}

/*****************************************************************************/
TEST_F(TestSolverBehavior, solve_undefined_and_constant_objective) {
    /// Undefined objective (feasibility problem)
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 1);
        model.create_constraint("c", x(0) + x(1) + x(2) >= 2);

        option::Option option;
        option.output.verbose            = option::verbose::Off;
        option.tabu_search.iteration_max = 200;
        option.general.seed              = 0;

        auto result = solver::solve(&model, option);

        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_DOUBLE_EQ(0.0, result.solution.objective());
    }

    /// Constant objective
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 1);
        model.create_constraint("c", x(0) + x(1) == 1);
        model.minimize(0 * x(0) + 7);

        option::Option option;
        option.output.verbose            = option::verbose::Off;
        option.tabu_search.iteration_max = 200;
        option.general.seed              = 0;

        auto result = solver::solve(&model, option);

        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_DOUBLE_EQ(7.0, result.solution.objective());
    }
}

/*****************************************************************************/
TEST_F(TestSolverBehavior, solve_twice_throws_runtime_error) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.minimize(x(0) + x(1));

    option::Option option;
    option.output.verbose            = option::verbose::Off;
    option.tabu_search.iteration_max = 50;
    option.general.seed              = 0;

    solver::Solver<int, double> solver_first(&model, option);
    EXPECT_NO_THROW(solver_first.solve());

    solver::Solver<int, double> solver_second(&model, option);
    EXPECT_THROW(solver_second.solve(), std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestSolverBehavior, solve_minimization_and_maximization_with_offset) {
    /// Minimization with negative coefficients and constant offset
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 1);
        model.create_constraint("c", x(0) + x(1) + x(2) <= 2);
        model.minimize(-5 * x(0) - 3 * x(1) + 2 * x(2) + 10);

        option::Option option;
        option.output.verbose            = option::verbose::Off;
        option.tabu_search.iteration_max = 200;
        option.general.seed              = 0;

        solver::Solver<int, double> solver(&model, option);
        auto                        result = solver.solve();

        /// Optimal: x0 = 1, x1 = 1, x2 = 0 -> -5 - 3 + 10 = 2.0
        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_DOUBLE_EQ(2.0, result.solution.objective());
        EXPECT_FALSE(solver.start_date_time().empty());
        EXPECT_FALSE(solver.finish_date_time().empty());
        const auto& CURRENT_SOLUTION = solver.current_solution();
        /// SparseSolution stores non-zero variables: x0 = 1, x1 = 1
        EXPECT_EQ(2, static_cast<int>(CURRENT_SOLUTION.variables.size()));
    }

    /// Maximization with constant offset
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 1);
        model.create_constraint("c", x(0) + x(1) + x(2) <= 2);
        model.maximize(5 * x(0) + 3 * x(1) - 2 * x(2) + 4);

        option::Option option;
        option.output.verbose            = option::verbose::Off;
        option.tabu_search.iteration_max = 200;
        option.general.seed              = 0;

        auto result = solver::solve(&model, option);

        /// Optimal: x0 = 1, x1 = 1, x2 = 0 -> 5 + 3 + 4 = 12.0
        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_DOUBLE_EQ(12.0, result.solution.objective());
    }
}

/*****************************************************************************/
TEST_F(TestSolverBehavior, check_interrupt_terminates_solver) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 10, 0, 1);
    model.create_constraint("c", x.sum() >= 5);
    model.minimize(x.sum());

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.pdlp.is_enabled                = false;
    option.cdcl.is_enabled                = false;
    option.lagrange_dual.is_enabled       = false;
    option.local_search.is_enabled        = false;
    option.tabu_search.iteration_max      = 100000;
    option.general.seed                   = 0;

    solver::Solver<int, double> solver(&model, option);
    solver.set_check_interrupt([](void) { return true; });
    auto result = solver.solve();

    EXPECT_EQ(solver::TerminationStatus::INTERRUPTION,
              result.status.termination_status);
}

/*****************************************************************************/
TEST_F(TestSolverBehavior, callback_and_warm_start) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 4, 0, 1);
    /// Provide a feasible initial solution: x = (1, 1, 1, 1), objective = 10
    x(0) = 1;
    x(1) = 1;
    x(2) = 1;
    x(3) = 1;
    model.create_constraint("c", x(0) + x(1) + x(2) + x(3) >= 2);
    model.minimize(4 * x(0) + 3 * x(1) + 2 * x(2) + 1 * x(3));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.pdlp.is_enabled                = false;
    option.cdcl.is_enabled                = false;
    option.lagrange_dual.is_enabled       = false;
    option.local_search.is_enabled        = false;
    option.tabu_search.iteration_max      = 200;
    option.general.seed                   = 0;

    int                         callback_count = 0;
    solver::Solver<int, double> solver(&model, option);
    solver.set_callback([&callback_count](
                            solver::GlobalState<int, double>* a_state_ptr) {
        EXPECT_NE(nullptr, a_state_ptr);
        callback_count++;
    });
    auto result = solver.solve();

    EXPECT_GT(callback_count, 0);
    EXPECT_TRUE(result.solution.is_feasible());
    /// Optimal: x2 = 1, x3 = 1 -> objective = 3.0
    EXPECT_DOUBLE_EQ(3.0, result.solution.objective());

    solver.clear_callback();
}

/*****************************************************************************/
TEST_F(TestSolverBehavior, deterministic_seed_reproducibility) {
    auto run_once = [](const int a_SEED) {
        model::IPModel model;
        auto&          x = model.create_variables("x", 8, 0, 1);
        model.create_constraint("c0",
                                3 * x(0) + 4 * x(1) + 2 * x(2) + 5 * x(3) +
                                        3 * x(4) + 2 * x(5) + 4 * x(6) +
                                        3 * x(7) <=
                                    12);
        model.create_constraint("c1", x(0) + x(2) + x(4) + x(6) >= 2);
        model.maximize(6 * x(0) + 7 * x(1) + 5 * x(2) + 9 * x(3) + 4 * x(4) +
                       3 * x(5) + 8 * x(6) + 5 * x(7));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        option.pdlp.is_enabled                = false;
        option.cdcl.is_enabled                = false;
        option.lagrange_dual.is_enabled       = false;
        option.local_search.is_enabled        = false;
        option.parallel.is_enabled_move_evaluation_parallelization = false;
        option.general.iteration_max                               = 5;
        option.general.time_max                                    = 60.0;
        option.tabu_search.iteration_max                           = 50;
        option.general.seed                                        = a_SEED;

        return solver::solve(&model, option);
    };

    auto result_first  = run_once(1);
    auto result_second = run_once(1);

    EXPECT_TRUE(result_first.solution.is_feasible());
    EXPECT_TRUE(result_second.solution.is_feasible());
    EXPECT_DOUBLE_EQ(result_first.solution.objective(),
                     result_second.solution.objective());
    EXPECT_EQ(result_first.status.number_of_tabu_search_iterations,
              result_second.status.number_of_tabu_search_iterations);
    for (int i = 0; i < 8; i++) {
        EXPECT_EQ(result_first.solution.variables("x")[i],
                  result_second.solution.variables("x")[i]);
    }
}

/*****************************************************************************/
TEST_F(TestSolverBehavior, full_pipeline_with_presolve_dependent_and_archive) {
    /**
     * Exercises the full solver pipeline:
     *   Presolve + Dependent binary variable (y == 1 - x0)
     *   + Pure slack variable (s >= 0, x0 + x1 + s == 2)
     *   + Disabled constraint
     *   + PDLP -> CDCL -> LagrangeDual -> LocalSearch -> TabuSearch
     *   + Feasible solution archive
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 4, 0, 1);
    auto&          y = model.create_variable("y", 0, 1);
    auto&          s = model.create_variable("s", 0, 2);

    model.create_constraint("dep", x(0) + y == 1);
    model.create_constraint("slack_eq", x(0) + x(1) + s == 2);
    model.create_constraint("cap", 2 * x(0) + 3 * x(1) + 4 * x(2) + 2 * x(3) <=
                                       5);
    auto& disabled_constraint =
        model.create_constraint("disabled", x(0) + x(1) <= 0);
    disabled_constraint.disable();

    model.maximize(5 * x(0) + 4 * x(1) + 7 * x(2) + 3 * x(3) + 2 * y);

    option::Option option;
    option.output.verbose                              = option::verbose::Off;
    option.preprocess.is_enabled_presolve              = true;
    option.pdlp.is_enabled                             = true;
    option.pdlp.iteration_max                          = 5000;
    option.cdcl.is_enabled                             = true;
    option.lagrange_dual.is_enabled                    = true;
    option.local_search.is_enabled                     = true;
    option.tabu_search.iteration_max                   = 300;
    option.output.is_enabled_store_feasible_solutions = true;
    option.general.seed                                = 0;

    auto result = solver::solve(&model, option);

    EXPECT_TRUE(result.solution.is_feasible());
    /// Check reconstructed dependent variable y == 1 - x0 and slack s == 2 -
    /// (x0 + x1)
    const int X0 = result.solution.variables("x")[0];
    const int X1 = result.solution.variables("x")[1];
    const int X2 = result.solution.variables("x")[2];
    const int X3 = result.solution.variables("x")[3];
    const int Y  = result.solution.variables("y")[0];
    const int S  = result.solution.variables("s")[0];

    EXPECT_EQ(1, X0 + Y);
    EXPECT_EQ(2, X0 + X1 + S);
    EXPECT_LE(2 * X0 + 3 * X1 + 4 * X2 + 2 * X3, 5);
    /// Optimal: x0=0, x1=0, x2=1, x3=0, y=1, s=2 -> obj = 7 + 2 = 9,
    /// or x0=1, x1=1, x2=0, x3=0, y=0, s=0 -> obj = 9,
    /// or x0=1, x1=0, x2=0, x3=1, y=0, s=1 -> obj = 8,
    /// or x0=0, x1=1, x2=0, x3=1, y=1, s=1 -> obj = 4 + 3 + 2 = 9.
    EXPECT_DOUBLE_EQ(9.0, result.solution.objective());
    EXPECT_GT(result.feasible_solution_archive.size(), 0);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

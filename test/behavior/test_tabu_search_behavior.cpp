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
class TestTabuSearchBehavior : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestTabuSearchBehavior, solve_knapsack_maximization) {
    /**
     * Maximize 10 x0 + 7 x1 + 8 x2 + 4 x3
     * s.t.
     *   4 x0 + 3 x1 + 5 x2 + 2 x3 <= 7
     *   x0, x1, x2, x3 in {0, 1}
     *
     * Optimal: x0 = 1, x1 = 1 -> weight = 7, obj = 17.
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 4, 0, 1);
    model.create_constraint("cap",
                            4 * x(0) + 3 * x(1) + 5 * x(2) + 2 * x(3) <= 7);
    model.maximize(10 * x(0) + 7 * x(1) + 8 * x(2) + 4 * x(3));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.pdlp.is_enabled                = false;
    option.cdcl.is_enabled                = false;
    option.lagrange_dual.is_enabled       = false;
    option.local_search.is_enabled        = false;
    option.tabu_search.iteration_max      = 500;
    option.general.seed                   = 0;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_GT(result.status.number_of_tabu_search_iterations, 0);
    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_DOUBLE_EQ(17.0, result.solution.objective());
}

/*****************************************************************************/
TEST_F(TestTabuSearchBehavior, recover_feasibility_for_integer_minimization) {
    /**
     * Minimize 2 x0 + 3 x1 + 4 x2
     * s.t.
     *   x0 + x1 >= 4
     *   x1 + x2 >= 3
     *   0 <= x0, x1, x2 <= 5
     *
     * Starting at infeasible x = (0, 0, 0), optimal is x = (1, 3, 0) -> obj =
     * 11.
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 5);
    auto&          c = model.create_constraints("c", 2);
    c(0)             = (x(0) + x(1) >= 4);
    c(1)             = (x(1) + x(2) >= 3);
    model.minimize(2 * x(0) + 3 * x(1) + 4 * x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.pdlp.is_enabled                = false;
    option.cdcl.is_enabled                = false;
    option.lagrange_dual.is_enabled       = false;
    option.local_search.is_enabled        = false;
    option.tabu_search.iteration_max      = 1000;
    option.general.seed                   = 0;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_GT(result.status.number_of_tabu_search_iterations, 0);
    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_DOUBLE_EQ(11.0, result.solution.objective());
}

/*****************************************************************************/
TEST_F(TestTabuSearchBehavior, solve_selection_with_target_objective) {
    /**
     * Selection assignment:
     *   x0 + x1 + x2 == 1
     *   y0 + y1 + y2 == 1
     *   x0 + y0 <= 1
     * Minimize 2 x0 + 6 x1 + 9 x2 + 3 y0 + 5 y1 + 8 y2
     * Optimal = 7.0
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    auto&          y = model.create_variables("y", 3, 0, 1);
    auto&          c = model.create_constraints("c", 3);
    c(0)             = (x(0) + x(1) + x(2) == 1);
    c(1)             = (y(0) + y(1) + y(2) == 1);
    c(2)             = (x(0) + y(0) <= 1);
    model.minimize(2 * x(0) + 6 * x(1) + 9 * x(2) +  //
                   3 * y(0) + 5 * y(1) + 8 * y(2));

    option::Option option;
    option.output.verbose                   = option::verbose::Off;
    option.preprocess.is_enabled_presolve   = false;
    option.neighborhood.selection_mode      = option::selection_mode::Defined;
    option.pdlp.is_enabled                  = false;
    option.cdcl.is_enabled                  = false;
    option.lagrange_dual.is_enabled         = false;
    option.local_search.is_enabled          = false;
    option.tabu_search.iteration_max        = 1000;
    option.general.target_objective_value   = 7.0;
    option.general.seed                     = 0;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_DOUBLE_EQ(7.0, result.solution.objective());
    EXPECT_EQ(solver::TerminationStatus::REACH_TARGET,
              result.status.termination_status);
}

/*****************************************************************************/
TEST_F(TestTabuSearchBehavior, improvability_screening_modes) {
    const std::vector<option::improvability_screening_mode::
                          ImprovabilityScreeningMode>
        MODES = {
            option::improvability_screening_mode::Off,
            option::improvability_screening_mode::Soft,
            option::improvability_screening_mode::Aggressive,
            option::improvability_screening_mode::Intensive,
            option::improvability_screening_mode::Automatic,
        };

    for (const auto mode : MODES) {
        model::IPModel model;
        auto&          x = model.create_variables("x", 4, 0, 1);
        model.create_constraint("cap",
                                4 * x(0) + 3 * x(1) + 5 * x(2) + 2 * x(3) <= 7);
        model.maximize(10 * x(0) + 7 * x(1) + 8 * x(2) + 4 * x(3));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        option.pdlp.is_enabled                = false;
        option.cdcl.is_enabled                = false;
        option.lagrange_dual.is_enabled       = false;
        option.local_search.is_enabled        = false;
        option.neighborhood.improvability_screening_mode = mode;
        option.tabu_search.iteration_max                 = 500;
        option.general.seed                              = 0;

        auto result = solver::solve(&model, option);
        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_DOUBLE_EQ(17.0, result.solution.objective());
    }
}

/*****************************************************************************/
TEST_F(TestTabuSearchBehavior, tabu_modes_and_restart_modes) {
    const std::vector<option::tabu_mode::TabuMode> TABU_MODES = {
        option::tabu_mode::All,
        option::tabu_mode::Any,
    };
    const std::vector<option::tabu_search_restart_mode::TabuSearchRestartMode>
        RESTART_MODES = {
            option::tabu_search_restart_mode::Simple,
            option::tabu_search_restart_mode::Smart,
        };

    for (const auto tabu_mode : TABU_MODES) {
        for (const auto restart_mode : RESTART_MODES) {
            model::IPModel model;
            auto&          x = model.create_variables("x", 5, 0, 1);
            model.create_constraint(
                "c0", 3 * x(0) + 4 * x(1) + 2 * x(2) + 5 * x(3) + 3 * x(4) <=
                          8);
            model.create_constraint("c1", x(0) + x(1) + x(2) >= 1);
            model.maximize(6 * x(0) + 7 * x(1) + 5 * x(2) + 9 * x(3) +
                           4 * x(4));

            option::Option option;
            option.output.verbose                  = option::verbose::Off;
            option.preprocess.is_enabled_presolve  = false;
            option.pdlp.is_enabled                 = false;
            option.cdcl.is_enabled                 = false;
            option.lagrange_dual.is_enabled        = false;
            option.local_search.is_enabled         = false;
            option.tabu_search.tabu_mode           = tabu_mode;
            option.tabu_search.restart_mode        = restart_mode;
            option.tabu_search.iteration_max       = 300;
            option.tabu_search.number_of_initial_modification = 2;
            option.general.seed                               = 0;

            auto result = solver::solve(&model, option);
            EXPECT_TRUE(result.solution.is_feasible());
            EXPECT_GE(result.solution.objective(), 14.0);
        }
    }
}

/*****************************************************************************/
TEST_F(TestTabuSearchBehavior, special_neighborhood_moves_and_parallel) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 6, 0, 1);
    model.create_constraint("xor0", x(0) + x(1) == 1);
    model.create_constraint("cap",
                            2 * x(0) + 3 * x(1) + 4 * x(2) + 2 * x(3) +
                                    3 * x(4) + 2 * x(5) <=
                                7);
    model.create_constraint("cover", x(2) + x(3) + x(4) + x(5) >= 1);
    model.maximize(5 * x(0) + 6 * x(1) + 8 * x(2) + 4 * x(3) + 7 * x(4) +
                   5 * x(5));

    option::Option option;
    option.output.verbose                              = option::verbose::Off;
    option.preprocess.is_enabled_presolve              = false;
    option.pdlp.is_enabled                             = false;
    option.cdcl.is_enabled                             = false;
    option.lagrange_dual.is_enabled                    = false;
    option.local_search.is_enabled                     = false;
    option.neighborhood.is_enabled_exclusive_or_move   = true;
    option.neighborhood.is_enabled_two_flip_move       = true;
    option.neighborhood.is_enabled_chain_move          = true;
    option.parallel.is_enabled_move_evaluation_parallelization = true;
    option.parallel.number_of_threads_move_evaluation          = 2;
    option.tabu_search.iteration_max                           = 300;
    option.general.seed                                        = 0;

    auto result = solver::solve(&model, option);
    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_GT(result.status.number_of_tabu_search_iterations, 0);
    EXPECT_GE(result.solution.objective(), 14.0);
}

/*****************************************************************************/
TEST_F(TestTabuSearchBehavior, iteration_limit_termination) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 6, 0, 1);
    model.create_constraint("c", x.sum() >= 3);
    model.minimize(x.sum());

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.pdlp.is_enabled                = false;
    option.cdcl.is_enabled                = false;
    option.lagrange_dual.is_enabled       = false;
    option.local_search.is_enabled        = false;
    option.general.iteration_max          = 2;
    option.tabu_search.iteration_max      = 5;
    option.general.seed                   = 0;

    auto result = solver::solve(&model, option);
    EXPECT_EQ(solver::TerminationStatus::ITERATION_OVER,
              result.status.termination_status);
    EXPECT_LE(result.status.number_of_tabu_search_iterations, 15);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

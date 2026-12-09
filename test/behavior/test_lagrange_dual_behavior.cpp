/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::lagrange_dual::core;

/*****************************************************************************/
class TestLagrangeDualBehavior : public ::testing::Test {
   protected:
    option::Option m_option;

    void SetUp(void) override {
        m_option.output.verbose                  = option::verbose::Off;
        m_option.preprocess.is_enabled_presolve  = false;
        m_option.pdlp.is_enabled                 = false;
        m_option.cdcl.is_enabled                 = false;
        m_option.lagrange_dual.is_enabled        = true;
        m_option.lagrange_dual.iteration_max     = 3000;
        m_option.lagrange_dual.tolerance         = 1e-6;
        m_option.local_search.is_enabled         = false;
        m_option.tabu_search.inner_iteration_max = 0;
    }
};

/*****************************************************************************/
TEST_F(TestLagrangeDualBehavior, solve_binary_minimization) {
    /**
     * Minimize 4 x0 + 5 x1 + 6 x2 + 2
     * s.t.
     *   x0 + x1 >= 1
     *   x1 + x2 >= 1
     *   x0, x1, x2 in {0, 1}
     *
     * Optimal integer & LP value: x1 = 1, x0 = x2 = 0 -> obj = 5 + 2 = 7.0
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    auto&          c = model.create_constraints("c", 2);
    c(0)             = (x(0) + x(1) >= 1);
    c(1)             = (x(1) + x(2) >= 1);
    model.minimize(4 * x(0) + 5 * x(1) + 6 * x(2) + 2);

    auto option = m_option;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_GT(result.status.number_of_lagrange_dual_iterations, 0);
    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_DOUBLE_EQ(7.0, result.solution.objective());

    const double DUAL_BOUND =
        solver.global_state().incumbent_holder.dual_bound();
    EXPECT_LE(DUAL_BOUND, 7.0 + 1e-5);
    EXPECT_NEAR(7.0, DUAL_BOUND, 1e-2);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualBehavior, solve_binary_maximization) {
    /**
     * Maximize 4 x0 + 5 x1 + 6 x2 + 3
     * s.t.
     *   x0 + x1 <= 1
     *   x1 + x2 <= 1
     *   x0, x1, x2 in {0, 1}
     *
     * Optimal integer & LP value: x0 = 1, x1 = 0, x2 = 1 -> obj = 4 + 6 + 3
     * = 13.0
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    auto&          c = model.create_constraints("c", 2);
    c(0)             = (x(0) + x(1) <= 1);
    c(1)             = (x(1) + x(2) <= 1);
    model.maximize(4 * x(0) + 5 * x(1) + 6 * x(2) + 3);

    auto option = m_option;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_GT(result.status.number_of_lagrange_dual_iterations, 0);
    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_DOUBLE_EQ(13.0, result.solution.objective());

    const double DUAL_BOUND =
        solver.global_state().incumbent_holder.dual_bound();
    EXPECT_GE(DUAL_BOUND, 13.0 - 1e-5);
    EXPECT_NEAR(13.0, DUAL_BOUND, 1e-2);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualBehavior, solve_with_dependent_binary_variables) {
    /**
     * Dependent binary variables via XOR (x1 = 1 - x0) and XNOR (x2 = x0):
     * Minimize 10 x0 + 3 x1 + 4 x2 + 5 x3
     * s.t.
     *   x0 + x1 == 1   (XOR -> x1 = 1 - x0)
     *   x0 - x2 == 0   (XNOR -> x2 = x0)
     *   x1 + x3 >= 1
     *   x2 + x3 >= 1
     *
     * Feasibility under x1 = 1 - x0, x2 = x0:
     *   If x0 = 0 -> x1 = 1, x2 = 0 -> need x3 = 1 -> obj = 0 + 3 + 0 + 5 = 8
     *   If x0 = 1 -> x1 = 0, x2 = 1 -> need x3 = 1 -> obj = 10 + 0 + 4 + 5 = 19
     * Optimal value = 8.0
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 4, 0, 1);
    auto&          c = model.create_constraints("c", 4);
    c(0)             = (x(0) + x(1) == 1);
    c(1)             = (x(0) - x(2) == 0);
    c(2)             = (x(1) + x(3) >= 1);
    c(3)             = (x(2) + x(3) >= 1);
    model.minimize(10 * x(0) + 3 * x(1) + 4 * x(2) + 5 * x(3));

    option::Option option;
    option.output.verbose                  = option::verbose::Off;
    option.preprocess.is_enabled_presolve  = true;
    option.neighborhood.selection_mode     = option::selection_mode::Off;
    option.pdlp.is_enabled                 = false;
    option.cdcl.is_enabled                 = false;
    option.lagrange_dual.is_enabled        = true;
    option.lagrange_dual.iteration_max     = 3000;
    option.lagrange_dual.tolerance         = 1e-6;
    option.local_search.is_enabled         = false;
    option.tabu_search.inner_iteration_max = 0;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_GT(model.reference().number_of_dependent_binary_variables(), 0);
    EXPECT_GT(result.status.number_of_lagrange_dual_iterations, 0);
    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_DOUBLE_EQ(8.0, result.solution.objective());
    EXPECT_EQ(1, x(0).value() + x(1).value());
    EXPECT_EQ(x(0).value(), x(2).value());

    const double DUAL_BOUND =
        solver.global_state().incumbent_holder.dual_bound();
    EXPECT_LE(DUAL_BOUND, 8.0 + 1e-5);
    EXPECT_NEAR(8.0, DUAL_BOUND, 1e-2);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualBehavior, solve_with_selection_variables) {
    /**
     * Generalized assignment / selection with coupling constraint:
     * Group A: x0 + x1 + x2 == 1  (costs: 2, 6, 9)
     * Group B: y0 + y1 + y2 == 1  (costs: 3, 5, 8)
     * Coupling: x0 + y0 <= 1      (cannot pick both cheapest options)
     *
     * Choices:
     *   (x0, y1): 2 + 5 = 7
     *   (x1, y0): 6 + 3 = 9
     * Optimal value = 7.0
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
    option.output.verbose                  = option::verbose::Off;
    option.preprocess.is_enabled_presolve  = false;
    option.neighborhood.selection_mode     = option::selection_mode::Defined;
    option.pdlp.is_enabled                 = false;
    option.cdcl.is_enabled                 = false;
    option.lagrange_dual.is_enabled        = true;
    option.lagrange_dual.iteration_max     = 3000;
    option.lagrange_dual.tolerance         = 1e-6;
    option.local_search.is_enabled         = false;
    option.tabu_search.inner_iteration_max = 0;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_EQ(6, model.reference().number_of_selection_variables());
    EXPECT_GT(result.status.number_of_lagrange_dual_iterations, 0);
    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_DOUBLE_EQ(7.0, result.solution.objective());
    EXPECT_EQ(1, x(0).value() + x(1).value() + x(2).value());
    EXPECT_EQ(1, y(0).value() + y(1).value() + y(2).value());

    for (const auto& selection : model.selections()) {
        ASSERT_NE(nullptr, selection.selected_variable_ptr);
        EXPECT_EQ(1, selection.selected_variable_ptr->value());
    }

    const double DUAL_BOUND =
        solver.global_state().incumbent_holder.dual_bound();
    EXPECT_LE(DUAL_BOUND, 7.0 + 1e-5);
    EXPECT_NEAR(7.0, DUAL_BOUND, 1e-2);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualBehavior,
       solve_pure_selection_zero_relaxed_constraints) {
    /**
     * Pure selection problem where all constraints are absorbed into Selection
     * groups (number_of_constraints == 0 in the relaxed MatrixModel).
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("sel", x(0) + x(1) + x(2) == 1);
    model.minimize(8 * x(0) + 3 * x(1) + 5 * x(2));

    option::Option option;
    option.output.verbose                  = option::verbose::Off;
    option.preprocess.is_enabled_presolve  = false;
    option.neighborhood.selection_mode     = option::selection_mode::Defined;
    option.pdlp.is_enabled                 = false;
    option.cdcl.is_enabled                 = false;
    option.lagrange_dual.is_enabled        = true;
    option.local_search.is_enabled         = false;
    option.tabu_search.inner_iteration_max = 0;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_EQ(
        LagrangeDualCoreTerminationStatus::CONVERGE,
        solver.lagrange_dual_controller().result().core.termination_status);
    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_DOUBLE_EQ(3.0, result.solution.objective());
    EXPECT_DOUBLE_EQ(3.0, solver.global_state().incumbent_holder.dual_bound());
}

/*****************************************************************************/
TEST_F(TestLagrangeDualBehavior, skip_when_integer_variables_present) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 5);
    model.create_constraint("c", x(0) + x(1) >= 3);
    model.minimize(2 * x(0) + 3 * x(1));

    option::Option option;
    option.output.verbose                  = option::verbose::Off;
    option.preprocess.is_enabled_presolve  = false;
    option.lagrange_dual.is_enabled        = true;
    option.local_search.is_enabled         = false;
    option.tabu_search.inner_iteration_max = 0;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_EQ(0, result.status.number_of_lagrange_dual_iterations);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualBehavior,
       differential_updates_consistency_across_refreshes) {
    /**
     * Multi-group Selection + Binary instance with many slack inequality
     * constraints so active dual set, sparse dual-to-primal, and sparse
     * primal-to-dual paths are all exercised across 512-step refreshes.
     */
    model::IPModel model;
    auto&          b = model.create_variables("b", 20, 0, 1);
    auto&          s = model.create_variables("s", 15, 0, 1);
    auto&          g = model.create_constraints("g", 3);
    auto&          c = model.create_constraints("c", 15);

    for (int k = 0; k < 3; k++) {
        g(k) = (s(5 * k) + s(5 * k + 1) + s(5 * k + 2) + s(5 * k + 3) +
                    s(5 * k + 4) ==
                1);
    }

    /// Mix tight/violated constraints and strictly satisfied slack constraints
    c(0) = (b(0) + b(1) + s(0) <= 1);
    c(1) = (b(2) + b(3) + s(5) >= 2);
    c(2) = (b(4) + b(5) + s(10) == 1);
    for (int i = 3; i < 15; i++) {
        c(i) = (b(i % 20) + b((i + 7) % 20) + s(i % 15) <= 3);
    }

    auto objective =
        model_component::Expression<int, double>::create_instance();
    for (int j = 0; j < 20; j++) {
        objective += ((j % 5) - 2) * b(j);
    }
    for (int j = 0; j < 15; j++) {
        objective += (j + 1) * s(j);
    }
    model.minimize(objective + 10);

    option::Option option;
    option.output.verbose                  = option::verbose::Off;
    option.preprocess.is_enabled_presolve  = false;
    option.neighborhood.selection_mode     = option::selection_mode::Defined;
    option.pdlp.is_enabled                 = false;
    option.cdcl.is_enabled                 = false;
    option.lagrange_dual.is_enabled        = true;
    option.lagrange_dual.iteration_max     = 1500;
    option.lagrange_dual.tolerance         = 0.0;
    option.local_search.is_enabled         = false;
    option.tabu_search.inner_iteration_max = 0;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_EQ(1500, result.status.number_of_lagrange_dual_iterations);
    EXPECT_TRUE(result.solution.is_feasible());

    const double DUAL_BOUND =
        solver.global_state().incumbent_holder.dual_bound();
    EXPECT_LE(DUAL_BOUND, result.solution.objective() + 1e-5);
}

/*****************************************************************************/
TEST_F(TestLagrangeDualBehavior, solve_general_and_mixed_unit_coefficients) {
    /**
     * Exercises both T_CoefficientMode = 2 (mixed +1/-1 in the same row)
     * and T_CoefficientMode = 0 (general non-unit coefficients) directly via
     * LagrangeDualCore.
     */
    /// Case 1: Mixed +1 / -1 coefficients in the same row (T_CoefficientMode=2)
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 4, 0, 1);
        auto&          c = model.create_constraints("c", 2);
        c(0)             = (x(0) - x(1) + x(2) >= 1);
        c(1)             = (x(1) - x(2) + x(3) <= 1);
        model.minimize(3 * x(0) + 2 * x(1) + 4 * x(2) + x(3));

        option::Option option;
        option.output.verbose = option::verbose::Off;
        option.output.is_enabled_store_feasible_solutions = true;
        option.preprocess.is_enabled_presolve             = false;
        option.lagrange_dual.iteration_max                = 600;
        option.lagrange_dual.tolerance                    = 0.0;

        model.builder().build(option, false);
        model.updater().update();

        auto instance =
            model.matrix_model_handler().export_matrix_model(false, true, true);
        LagrangeDualCore lagrange_dual(&instance, std::nullopt, option);
        lagrange_dual.run();

        const auto& CORE_RESULT = lagrange_dual.result();
        EXPECT_EQ(600, CORE_RESULT.number_of_iterations);
        EXPECT_FALSE(lagrange_dual.feasible_primals().empty());
        /// Optimal integer solution is x = (1, 0, 0, 0) with objective 3
        EXPECT_LE(CORE_RESULT.lagrangian, 3.0 + 1e-5);
    }

    /// Case 2: General non-unit coefficients (T_CoefficientMode=0)
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 4, 0, 1);
        auto&          c = model.create_constraints("c", 2);
        c(0)             = (3 * x(0) + 2 * x(1) + 5 * x(2) + 4 * x(3) >= 7);
        c(1)             = (2 * x(0) + 4 * x(1) - 3 * x(2) + x(3) <= 5);
        model.minimize(4 * x(0) + 3 * x(1) + 6 * x(2) + 5 * x(3));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        option.lagrange_dual.iteration_max    = 600;
        option.lagrange_dual.tolerance        = 0.0;

        model.builder().build(option, false);
        model.updater().update();

        auto instance =
            model.matrix_model_handler().export_matrix_model(false, true, true);
        LagrangeDualCore lagrange_dual;
        lagrange_dual.setup(&instance, std::nullopt, option);
        lagrange_dual.run();

        const auto& CORE_RESULT = lagrange_dual.result();
        EXPECT_EQ(600, CORE_RESULT.number_of_iterations);
        EXPECT_TRUE(CORE_RESULT.has_updated_feasible_incumbent);
        /// Optimal integer solution is x = (1, 0, 0, 1) with objective 9
        EXPECT_LE(CORE_RESULT.lagrangian, 9.0 + 1e-5);
    }
}

/*****************************************************************************/
TEST_F(TestLagrangeDualBehavior, interruption_and_feasible_archive) {
    /// Interruption
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 4, 0, 1);
        model.create_constraint("c", x(0) + x(1) + x(2) + x(3) >= 2);
        model.minimize(2 * x(0) + 3 * x(1) + 4 * x(2) + 5 * x(3));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        option.lagrange_dual.iteration_max    = 10000;

        model.builder().build(option, false);
        model.updater().update();

        auto instance =
            model.matrix_model_handler().export_matrix_model(false, true, true);
        LagrangeDualCore lagrange_dual;
        lagrange_dual.setup(&instance, [](void) { return true; }, option);
        lagrange_dual.run();

        EXPECT_EQ(LagrangeDualCoreTerminationStatus::INTERRUPTION,
                  lagrange_dual.result().termination_status);
    }

    /// Store feasible solutions via Solver + LagrangeDualController
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 4, 0, 1);
        model.create_constraint("c0", x(0) + x(1) + x(2) + x(3) >= 2);
        model.create_constraint("c1", x(0) + x(1) <= 1);
        model.minimize(2 * x(0) + 3 * x(1) + 4 * x(2) + 5 * x(3));

        auto option                                       = m_option;
        option.lagrange_dual.iteration_max                = 200;
        option.output.is_enabled_store_feasible_solutions = true;
        option.general.seed                               = 0;

        auto result = solver::solve(&model, option);
        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_GT(result.feasible_solution_archive.size(), 0);
    }
}

/*****************************************************************************/
TEST_F(TestLagrangeDualBehavior, round_dual_bound_for_integer_objective) {
    /**
     * Triangle vertex cover (minimization):
     *   Minimize 3 x0 + 3 x1 + 3 x2
     *   s.t. x0 + x1 >= 1, x1 + x2 >= 1, x2 + x0 >= 1, x in {0, 1}^3
     * Lagrangian dual optimum = 4.5, integer optimum = 6.0 -> ceiled to 5.0.
     */
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 1);
        model.create_constraint("c0", x(0) + x(1) >= 1);
        model.create_constraint("c1", x(1) + x(2) >= 1);
        model.create_constraint("c2", x(2) + x(0) >= 1);
        model.minimize(3 * x(0) + 3 * x(1) + 3 * x(2));

        solver::Solver<int, double> solver(&model, m_option);
        solver.solve();

        const double RAW_LAGRANGIAN =
            solver.lagrange_dual_controller().result().core.lagrangian;
        EXPECT_GT(RAW_LAGRANGIAN, 4.0);
        EXPECT_LE(RAW_LAGRANGIAN, 4.5 + 1e-5);
        EXPECT_DOUBLE_EQ(5.0,
                         solver.global_state().incumbent_holder.dual_bound());
    }

    /**
     * Triangle independent set (maximization):
     *   Maximize 3 x0 + 3 x1 + 3 x2
     *   s.t. x0 + x1 <= 1, x1 + x2 <= 1, x2 + x0 <= 1, x in {0, 1}^3
     * Lagrangian dual optimum = 4.5, integer optimum = 3.0 -> floored to 4.0.
     */
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 1);
        model.create_constraint("c0", x(0) + x(1) <= 1);
        model.create_constraint("c1", x(1) + x(2) <= 1);
        model.create_constraint("c2", x(2) + x(0) <= 1);
        model.maximize(3 * x(0) + 3 * x(1) + 3 * x(2));

        solver::Solver<int, double> solver(&model, m_option);
        solver.solve();

        const double RAW_UPPER_BOUND =
            -solver.lagrange_dual_controller().result().core.lagrangian;
        EXPECT_LT(RAW_UPPER_BOUND, 5.0);
        EXPECT_GE(RAW_UPPER_BOUND, 4.5 - 1e-5);
        EXPECT_DOUBLE_EQ(4.0,
                         solver.global_state().incumbent_holder.dual_bound());
    }
}

/*****************************************************************************/
TEST_F(TestLagrangeDualBehavior,
       skip_local_and_tabu_search_when_optimal_proven) {
    /// Minimization: CDCL + LagrangeDual prove optimality -> skip LS & TS
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 1);
        model.create_constraint("c0", x(0) + x(1) >= 1);
        model.create_constraint("c1", x(1) + x(2) >= 1);
        model.minimize(4 * x(0) + 5 * x(1) + 6 * x(2) + 2);

        option::Option option;
        option.output.verbose                  = option::verbose::Off;
        option.preprocess.is_enabled_presolve  = false;
        option.pdlp.is_enabled                 = false;
        option.cdcl.is_enabled                 = true;
        option.lagrange_dual.is_enabled        = true;
        option.lagrange_dual.iteration_max     = 3000;
        option.lagrange_dual.tolerance         = 1e-6;
        option.local_search.is_enabled         = true;
        option.tabu_search.is_enabled          = true;
        option.tabu_search.inner_iteration_max = 100;

        solver::Solver<int, double> solver(&model, option);
        auto                        result = solver.solve();

        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_DOUBLE_EQ(7.0, result.solution.objective());
        EXPECT_EQ(solver::TerminationStatus::OPTIMAL,
                  result.status.termination_status);
        EXPECT_EQ(0, result.status.number_of_local_search_runs);
        EXPECT_EQ(0, result.status.number_of_tabu_search_runs);
    }

    /// Maximization: CDCL + LagrangeDual prove optimality -> skip LS & TS
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 1);
        model.create_constraint("c0", x(0) + x(1) <= 1);
        model.create_constraint("c1", x(1) + x(2) <= 1);
        model.maximize(4 * x(0) + 5 * x(1) + 6 * x(2) + 3);

        option::Option option;
        option.output.verbose                  = option::verbose::Off;
        option.preprocess.is_enabled_presolve  = false;
        option.pdlp.is_enabled                 = false;
        option.cdcl.is_enabled                 = true;
        option.lagrange_dual.is_enabled        = true;
        option.lagrange_dual.iteration_max     = 3000;
        option.lagrange_dual.tolerance         = 1e-6;
        option.local_search.is_enabled         = true;
        option.tabu_search.is_enabled          = true;
        option.tabu_search.inner_iteration_max = 100;

        solver::Solver<int, double> solver(&model, option);
        auto                        result = solver.solve();

        EXPECT_TRUE(result.solution.is_feasible());
        EXPECT_DOUBLE_EQ(13.0, result.solution.objective());
        EXPECT_EQ(solver::TerminationStatus::OPTIMAL,
                  result.status.termination_status);
        EXPECT_EQ(0, result.status.number_of_local_search_runs);
        EXPECT_EQ(0, result.status.number_of_tabu_search_runs);
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

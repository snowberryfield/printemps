/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::pdlp::core;

/*****************************************************************************/
TEST(TestPDLPBehavior, solve_optimal_lp_minimization) {
    /**
     * Minimize 3 x0 + 2 x1 + x2
     * s.t.
     *   x0 + x1 >= 4
     *   x1 + x2 >= 5
     *   x0 + x2 <= 6
     *   0 <= x0, x1, x2 <= 10
     *
     * LP optimum: x0 = 0, x1 = 4, x2 = 1 -> obj = 0 + 8 + 1 = 9.0
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 10);
    auto&          c = model.create_constraints("c", 3);
    c(0)             = (x(0) + x(1) >= 4);
    c(1)             = (x(1) + x(2) >= 5);
    c(2)             = (x(0) + x(2) <= 6);
    model.minimize(3 * x(0) + 2 * x(1) + x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.pdlp.tolerance                 = 1e-6;
    option.pdlp.iteration_max             = 10000;

    model.builder().build(option, false);
    model.updater().update();

    auto instance =
        model.matrix_model_handler().export_matrix_model(false, false);
    instance.scaling(option.pdlp.number_of_ruiz_scaling,
                     option.pdlp.is_enabled_pock_chambolle_scaling);

    PDLPCore pdlp_core(&instance, std::nullopt, option);
    pdlp_core.run();

    auto result = pdlp_core.result();
    result.scaling(instance.constraint_coefficients.row_scaler,
                   instance.constraint_coefficients.column_scaler);

    EXPECT_EQ(PDLPCoreTerminationStatus::OPTIMAL, result.termination_status);
    EXPECT_NEAR(9.0, result.primal.objective, 1e-3);
    EXPECT_NEAR(9.0, result.dual.objective, 1e-3);
    EXPECT_LT(result.primal.relative_violation_norm, 1e-5);
    EXPECT_LT(result.dual.relative_violation_norm, 1e-5);
}

/*****************************************************************************/
TEST(TestPDLPBehavior, solve_optimal_lp_with_equality_and_solver) {
    /**
     * Maximize 5 x0 + 4 x1 + 3 x2
     * s.t.
     *   x0 + x1 + x2 == 6
     *   x0 + 2 x1 <= 8
     *   0 <= x0, x1, x2 <= 5
     *
     * LP optimum: x0 = 5, x1 = 1, x2 = 0 -> obj = 25 + 4 = 29.0
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 5);
    auto&          c = model.create_constraints("c", 2);
    c(0)             = (x(0) + x(1) + x(2) == 6);
    c(1)             = (x(0) + 2 * x(1) <= 8);
    model.maximize(5 * x(0) + 4 * x(1) + 3 * x(2));

    option::Option option;
    option.output.verbose                  = option::verbose::Off;
    option.preprocess.is_enabled_presolve  = false;
    option.pdlp.is_enabled                 = true;
    option.pdlp.target                     = option::pdlp_target::All;
    option.pdlp.tolerance                  = 1e-6;
    option.pdlp.iteration_max              = 10000;
    option.cdcl.is_enabled                 = false;
    option.lagrange_dual.is_enabled        = false;
    option.local_search.is_enabled         = false;
    option.tabu_search.inner_iteration_max = 0;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_GT(solver.pdlp_controller().result().core.number_of_iterations, 0);
    EXPECT_EQ(PDLPCoreTerminationStatus::OPTIMAL,
              solver.pdlp_controller().result().core.termination_status);
    EXPECT_NEAR(29.0, solver.global_state().incumbent_holder.dual_bound(),
                1e-2);
}

/*****************************************************************************/
TEST(TestPDLPBehavior, detect_infeasible_lp) {
    /**
     * Infeasible LP relaxation:
     *   x0, x1 in [0, 5]
     *   x0 + x1 >= 8
     *   x0 + x1 <= 4
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 5);
    auto&          c = model.create_constraints("c", 2);
    c(0)             = (x(0) + x(1) >= 8);
    c(1)             = (x(0) + x(1) <= 4);
    model.minimize(x(0) + x(1));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.pdlp.tolerance                 = 1e-6;
    option.pdlp.iteration_max             = 20000;

    model.builder().build(option, false);
    model.updater().update();

    auto instance =
        model.matrix_model_handler().export_matrix_model(false, false);
    instance.scaling(option.pdlp.number_of_ruiz_scaling,
                     option.pdlp.is_enabled_pock_chambolle_scaling);

    PDLPCore pdlp_core(&instance, std::nullopt, option);
    pdlp_core.run();

    EXPECT_EQ(PDLPCoreTerminationStatus::INFEASIBLE,
              pdlp_core.result().termination_status);
}

/*****************************************************************************/
TEST(TestPDLPBehavior, scaling_enabled_vs_disabled_parity) {
    auto run_with_scaling = [](const bool a_ENABLE_SCALING) {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 10);
        auto&          c = model.create_constraints("c", 2);
        c(0)             = (10 * x(0) + 20 * x(1) + 5 * x(2) >= 40);
        c(1)             = (x(0) + x(1) + x(2) <= 8);
        model.minimize(3 * x(0) + 2 * x(1) + 4 * x(2));

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        option.pdlp.tolerance                 = 1e-6;
        option.pdlp.iteration_max             = 20000;
        if (!a_ENABLE_SCALING) {
            option.pdlp.number_of_ruiz_scaling            = 0;
            option.pdlp.is_enabled_pock_chambolle_scaling = false;
        }

        model.builder().build(option, false);
        model.updater().update();

        auto instance =
            model.matrix_model_handler().export_matrix_model(false, false);
        instance.scaling(option.pdlp.number_of_ruiz_scaling,
                         option.pdlp.is_enabled_pock_chambolle_scaling);

        PDLPCore pdlp_core(&instance, std::nullopt, option);
        pdlp_core.run();

        auto result = pdlp_core.result();
        result.scaling(instance.constraint_coefficients.row_scaler,
                       instance.constraint_coefficients.column_scaler);
        return result;
    };

    auto result_scaled   = run_with_scaling(true);
    auto result_unscaled = run_with_scaling(false);

    EXPECT_EQ(PDLPCoreTerminationStatus::OPTIMAL,
              result_scaled.termination_status);
    EXPECT_EQ(PDLPCoreTerminationStatus::OPTIMAL,
              result_unscaled.termination_status);
    EXPECT_NEAR(result_scaled.primal.objective,
                result_unscaled.primal.objective, 1e-2);
    EXPECT_NEAR(4.0, result_scaled.primal.objective, 1e-2);
}

/*****************************************************************************/
TEST(TestPDLPBehavior, iteration_limit_and_interruption) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 10);
    model.create_constraint("c0", x(0) + x(1) >= 4);
    model.create_constraint("c1", x(1) + x(2) >= 5);
    model.minimize(3 * x(0) + 2 * x(1) + x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.pdlp.tolerance                 = 1e-12;
    option.pdlp.iteration_max             = 1;

    model.builder().build(option, false);
    model.updater().update();
    auto instance =
        model.matrix_model_handler().export_matrix_model(false, false);
    instance.scaling(0, false);

    {
        PDLPCore pdlp_core(&instance, std::nullopt, option);
        pdlp_core.run();
        EXPECT_EQ(PDLPCoreTerminationStatus::ITERATION_OVER,
                  pdlp_core.result().termination_status);
    }

    {
        option.pdlp.iteration_max = 10000;
        PDLPCore pdlp_core(&instance, [](void) { return true; }, option);
        pdlp_core.run();
        EXPECT_EQ(PDLPCoreTerminationStatus::INTERRUPTION,
                  pdlp_core.result().termination_status);
    }
}

/*****************************************************************************/
TEST(TestPDLPBehavior, solver_pdlp_infeasible_skips_later_phases) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 5);
    model.create_constraint("c0", x(0) + x(1) >= 8);
    model.create_constraint("c1", x(0) + x(1) <= 4);
    model.minimize(x(0) + x(1));

    option::Option option;
    option.output.verbose                  = option::verbose::Off;
    option.preprocess.is_enabled_presolve  = false;
    option.pdlp.is_enabled                 = true;
    option.pdlp.target                     = option::pdlp_target::All;
    option.pdlp.tolerance                  = 1e-6;
    option.pdlp.iteration_max              = 20000;
    option.cdcl.is_enabled                 = true;
    option.lagrange_dual.is_enabled        = true;
    option.local_search.is_enabled         = true;
    option.tabu_search.inner_iteration_max = 100;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_EQ(PDLPCoreTerminationStatus::INFEASIBLE,
              solver.pdlp_controller().result().core.termination_status);
    EXPECT_EQ(solver::TerminationStatus::INFEASIBLE,
              result.status.termination_status);
    EXPECT_EQ(0, result.status.number_of_tabu_search_iterations);
}

/*****************************************************************************/
TEST(TestPDLPBehavior, round_dual_bound_for_integer_objective) {
    /**
     * Triangle vertex cover (minimization):
     *   Minimize x0 + x1 + x2
     *   s.t. x0 + x1 >= 1, x1 + x2 >= 1, x2 + x0 >= 1, x in {0, 1}^3
     * LP optimum = 1.5, integer optimum = 2.0 -> dual bound ceiled to 2.0.
     */
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 1);
        model.create_constraint("c0", x(0) + x(1) >= 1);
        model.create_constraint("c1", x(1) + x(2) >= 1);
        model.create_constraint("c2", x(2) + x(0) >= 1);
        model.minimize(x(0) + x(1) + x(2));

        option::Option option;
        option.output.verbose                  = option::verbose::Off;
        option.preprocess.is_enabled_presolve  = false;
        option.pdlp.is_enabled                 = true;
        option.pdlp.tolerance                  = 1e-6;
        option.pdlp.iteration_max              = 10000;
        option.cdcl.is_enabled                 = false;
        option.lagrange_dual.is_enabled        = false;
        option.local_search.is_enabled         = false;
        option.tabu_search.inner_iteration_max = 0;

        solver::Solver<int, double> solver(&model, option);
        solver.solve();

        EXPECT_EQ(PDLPCoreTerminationStatus::OPTIMAL,
                  solver.pdlp_controller().result().core.termination_status);
        EXPECT_DOUBLE_EQ(2.0,
                         solver.global_state().incumbent_holder.dual_bound());
    }

    /**
     * Triangle independent set (maximization):
     *   Maximize x0 + x1 + x2
     *   s.t. x0 + x1 <= 1, x1 + x2 <= 1, x2 + x0 <= 1, x in {0, 1}^3
     * LP optimum = 1.5, integer optimum = 1.0 -> dual bound floored to 1.0.
     */
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 1);
        model.create_constraint("c0", x(0) + x(1) <= 1);
        model.create_constraint("c1", x(1) + x(2) <= 1);
        model.create_constraint("c2", x(2) + x(0) <= 1);
        model.maximize(x(0) + x(1) + x(2));

        option::Option option;
        option.output.verbose                  = option::verbose::Off;
        option.preprocess.is_enabled_presolve  = false;
        option.pdlp.is_enabled                 = true;
        option.pdlp.tolerance                  = 1e-6;
        option.pdlp.iteration_max              = 10000;
        option.cdcl.is_enabled                 = false;
        option.lagrange_dual.is_enabled        = false;
        option.local_search.is_enabled         = false;
        option.tabu_search.inner_iteration_max = 0;

        solver::Solver<int, double> solver(&model, option);
        solver.solve();

        EXPECT_EQ(PDLPCoreTerminationStatus::OPTIMAL,
                  solver.pdlp_controller().result().core.termination_status);
        EXPECT_DOUBLE_EQ(1.0,
                         solver.global_state().incumbent_holder.dual_bound());
    }

    /**
     * Non-integer objective coefficients -> dual bound is NOT rounded.
     *   Minimize 1.5 x0 + 1.5 x1 + 1.5 x2
     *   LP optimum = 2.25.
     */
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 1);
        model.create_constraint("c0", x(0) + x(1) >= 1);
        model.create_constraint("c1", x(1) + x(2) >= 1);
        model.create_constraint("c2", x(2) + x(0) >= 1);
        model.minimize(1.5 * x(0) + 1.5 * x(1) + 1.5 * x(2));

        option::Option option;
        option.output.verbose                  = option::verbose::Off;
        option.preprocess.is_enabled_presolve  = false;
        option.pdlp.is_enabled                 = true;
        option.pdlp.tolerance                  = 1e-6;
        option.pdlp.iteration_max              = 10000;
        option.cdcl.is_enabled                 = false;
        option.lagrange_dual.is_enabled        = false;
        option.local_search.is_enabled         = false;
        option.tabu_search.inner_iteration_max = 0;

        solver::Solver<int, double> solver(&model, option);
        solver.solve();

        EXPECT_EQ(PDLPCoreTerminationStatus::OPTIMAL,
                  solver.pdlp_controller().result().core.termination_status);
        EXPECT_NEAR(2.25, solver.global_state().incumbent_holder.dual_bound(),
                    1e-2);
    }
}

/*****************************************************************************/
TEST(TestPDLPBehavior, skip_remaining_phases_when_ceiled_bound_matches_primal) {
    /**
     * Triangle vertex cover:
     *   Minimize x0 + x1 + x2
     *   s.t. x0 + x1 >= 1, x1 + x2 >= 1, x2 + x0 >= 1, x in {0, 1}^3
     * PDLP dual bound = 1.5 -> ceiled to 2.0.
     * LocalSearch / CDCL finds feasible solution with obj = 2.0 -> OPTIMAL,
     * skipping TabuSearch.
     */
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("c0", x(0) + x(1) >= 1);
    model.create_constraint("c1", x(1) + x(2) >= 1);
    model.create_constraint("c2", x(2) + x(0) >= 1);
    model.minimize(x(0) + x(1) + x(2));

    option::Option option;
    option.output.verbose                  = option::verbose::Off;
    option.preprocess.is_enabled_presolve  = false;
    option.pdlp.is_enabled                 = true;
    option.pdlp.tolerance                  = 1e-6;
    option.pdlp.iteration_max              = 10000;
    option.cdcl.is_enabled                 = true;
    option.lagrange_dual.is_enabled        = false;
    option.local_search.is_enabled         = true;
    option.tabu_search.is_enabled          = true;
    option.tabu_search.inner_iteration_max = 100;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_DOUBLE_EQ(2.0, result.solution.objective());
    EXPECT_DOUBLE_EQ(2.0, solver.global_state().incumbent_holder.dual_bound());
    EXPECT_EQ(solver::TerminationStatus::OPTIMAL,
              result.status.termination_status);
    EXPECT_EQ(0, result.status.number_of_tabu_search_runs);
}

/*****************************************************************************/
TEST(TestPDLPBehavior, target_binary_vs_all) {
    /// Non-binary integer model: skipped when target == Binary, runs when
    /// target == All.
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 5);
        auto&          c = model.create_constraints("c", 2);
        c(0)             = (x(0) + x(1) + x(2) == 6);
        c(1)             = (x(0) + 2 * x(1) <= 8);
        model.maximize(5 * x(0) + 4 * x(1) + 3 * x(2));

        option::Option option;
        option.output.verbose                  = option::verbose::Off;
        option.preprocess.is_enabled_presolve  = false;
        option.pdlp.is_enabled                 = true;
        option.pdlp.target                     = option::pdlp_target::Binary;
        option.pdlp.tolerance                  = 1e-6;
        option.pdlp.iteration_max              = 10000;
        option.cdcl.is_enabled                 = false;
        option.lagrange_dual.is_enabled        = false;
        option.local_search.is_enabled         = false;
        option.tabu_search.inner_iteration_max = 0;

        solver::Solver<int, double> solver(&model, option);
        solver.solve();

        EXPECT_EQ(0,
                  solver.pdlp_controller().result().core.number_of_iterations);
    }

    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 5);
        auto&          c = model.create_constraints("c", 2);
        c(0)             = (x(0) + x(1) + x(2) == 6);
        c(1)             = (x(0) + 2 * x(1) <= 8);
        model.maximize(5 * x(0) + 4 * x(1) + 3 * x(2));

        option::Option option;
        option.output.verbose                  = option::verbose::Off;
        option.preprocess.is_enabled_presolve  = false;
        option.pdlp.is_enabled                 = true;
        option.pdlp.target                     = option::pdlp_target::All;
        option.pdlp.tolerance                  = 1e-6;
        option.pdlp.iteration_max              = 10000;
        option.cdcl.is_enabled                 = false;
        option.lagrange_dual.is_enabled        = false;
        option.local_search.is_enabled         = false;
        option.tabu_search.inner_iteration_max = 0;

        solver::Solver<int, double> solver(&model, option);
        solver.solve();

        EXPECT_GT(solver.pdlp_controller().result().core.number_of_iterations,
                  0);
        EXPECT_EQ(PDLPCoreTerminationStatus::OPTIMAL,
                  solver.pdlp_controller().result().core.termination_status);
    }

    /// Binary model: runs when target == Binary (default).
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 3, 0, 1);
        model.create_constraint("c0", x(0) + x(1) >= 1);
        model.create_constraint("c1", x(1) + x(2) >= 1);
        model.create_constraint("c2", x(2) + x(0) >= 1);
        model.minimize(x(0) + x(1) + x(2));

        option::Option option;
        option.output.verbose                  = option::verbose::Off;
        option.preprocess.is_enabled_presolve  = false;
        option.pdlp.is_enabled                 = true;
        option.pdlp.tolerance                  = 1e-6;
        option.pdlp.iteration_max              = 10000;
        option.cdcl.is_enabled                 = false;
        option.lagrange_dual.is_enabled        = false;
        option.local_search.is_enabled         = false;
        option.tabu_search.inner_iteration_max = 0;

        EXPECT_EQ(option::pdlp_target::Binary, option.pdlp.target);
        solver::Solver<int, double> solver(&model, option);
        solver.solve();

        EXPECT_GT(solver.pdlp_controller().result().core.number_of_iterations,
                  0);
        EXPECT_EQ(PDLPCoreTerminationStatus::OPTIMAL,
                  solver.pdlp_controller().result().core.termination_status);
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::cdcl::core;

/*****************************************************************************/
class TestCDCLBehavior : public ::testing::Test {
   protected:
    /*****************************************************************************/
    // Helper: Run CDCL from a MatrixModel and return the termination status.
    CDCLCoreTerminationStatus solve_from_matrix_model(
        matrix_model::MatrixModel& a_matrix_model) {
        option::Option option;
        option.cdcl.time_max      = 10.0;
        option.cdcl.iteration_max = 10000;
        option.output.verbose     = option::verbose::Off;

        auto     static_model = CDCLStaticModelBuilder::build(&a_matrix_model);
        CDCLCore solver(&static_model, std::nullopt, option);
        solver.run();
        return solver.result().termination_status;
    }

    /*****************************************************************************/
    // Helper: Create a simple sum x_i >= rhs instance.
    matrix_model::MatrixModel make_greater_equal_instance(
        const int    a_NUMBER_OF_VARIABLES,  //
        const double a_RIGHT_HAND_SIDE,      //
        const bool   a_IS_EQUALITY = false) {
        matrix_model::MatrixModel matrix_model;
        matrix_model.number_of_variables   = a_NUMBER_OF_VARIABLES;
        matrix_model.number_of_constraints = 1;

        matrix_model.constraint_coefficients.row_ptrs.resize(2);
        matrix_model.constraint_coefficients.row_ptrs[0] = 0;
        matrix_model.constraint_coefficients.row_ptrs[1] =
            a_NUMBER_OF_VARIABLES;
        for (int i = 0; i < a_NUMBER_OF_VARIABLES; i++) {
            matrix_model.constraint_coefficients.column_indices.push_back(i);
            matrix_model.constraint_coefficients.values.push_back(1.0);
        }

        matrix_model.constraint_lower_bounds.values.push_back(
            a_RIGHT_HAND_SIDE);
        matrix_model.constraint_upper_bounds.values.push_back(
            static_cast<double>(a_NUMBER_OF_VARIABLES));

        if (a_IS_EQUALITY) {
            matrix_model.equal_constraint_index_range   = {0, 1};
            matrix_model.less_constraint_index_range    = {0, 0};
            matrix_model.greater_constraint_index_range = {1, 1};
        } else {
            matrix_model.less_constraint_index_range    = {0, 0};
            matrix_model.equal_constraint_index_range   = {0, 0};
            matrix_model.greater_constraint_index_range = {0, 1};
        }

        for (int i = 0; i < a_NUMBER_OF_VARIABLES; i++) {
            matrix_model.variable_lower_bounds.values.push_back(0.0);
            matrix_model.variable_upper_bounds.values.push_back(1.0);
        }
        matrix_model.is_minimization = true;
        return matrix_model;
    }
};

/*****************************************************************************/
TEST_F(TestCDCLBehavior, float_constraint_normalization) {
    // Tight feasible: 0.5 x0 + 0.25 x1 >= 0.75 -> forces (x0, x1) = (1, 1)
    {
        matrix_model::MatrixModel matrix_model;
        matrix_model.number_of_constraints                  = 1;
        matrix_model.number_of_variables                    = 2;
        matrix_model.constraint_coefficients.row_ptrs       = {0, 2};
        matrix_model.constraint_coefficients.column_indices = {0, 1};
        matrix_model.constraint_coefficients.values         = {0.5, 0.25};
        matrix_model.constraint_lower_bounds.values         = {0.75};
        matrix_model.constraint_upper_bounds.values         = {
            std::numeric_limits<double>::max()};
        matrix_model.less_constraint_index_range    = {0, 0};
        matrix_model.equal_constraint_index_range   = {0, 0};
        matrix_model.greater_constraint_index_range = {0, 1};
        for (int i = 0; i < 2; i++) {
            matrix_model.variable_lower_bounds.values.push_back(0.0);
            matrix_model.variable_upper_bounds.values.push_back(1.0);
        }
        matrix_model.is_minimization = true;

        option::Option option;
        option.output.verbose = option::verbose::Off;
        auto     static_model = CDCLStaticModelBuilder::build(&matrix_model);
        CDCLCore solver(&static_model, std::nullopt, option);
        solver.run();
        EXPECT_EQ(CDCLCoreTerminationStatus::FEASIBLE,
                  solver.result().termination_status);
        ASSERT_EQ(2U, solver.result().solution.size());
        EXPECT_EQ(1, solver.result().solution[0]);
        EXPECT_EQ(1, solver.result().solution[1]);
    }

    // Infeasible: 0.5 x0 + 0.25 x1 >= 0.8 -> max LHS is 0.75 < 0.8
    {
        matrix_model::MatrixModel matrix_model;
        matrix_model.number_of_constraints                  = 1;
        matrix_model.number_of_variables                    = 2;
        matrix_model.constraint_coefficients.row_ptrs       = {0, 2};
        matrix_model.constraint_coefficients.column_indices = {0, 1};
        matrix_model.constraint_coefficients.values         = {0.5, 0.25};
        matrix_model.constraint_lower_bounds.values         = {0.8};
        matrix_model.constraint_upper_bounds.values         = {
            std::numeric_limits<double>::max()};
        matrix_model.less_constraint_index_range    = {0, 0};
        matrix_model.equal_constraint_index_range   = {0, 0};
        matrix_model.greater_constraint_index_range = {0, 1};
        for (int i = 0; i < 2; i++) {
            matrix_model.variable_lower_bounds.values.push_back(0.0);
            matrix_model.variable_upper_bounds.values.push_back(1.0);
        }
        matrix_model.is_minimization = true;

        EXPECT_EQ(CDCLCoreTerminationStatus::INFEASIBLE,
                  solve_from_matrix_model(matrix_model));
    }
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, pseudo_boolean_constraint) {
    // 2*x0 + 3*x1 + x2 >= 4: feasible
    matrix_model::MatrixModel matrix_model;
    matrix_model.number_of_variables   = 3;
    matrix_model.number_of_constraints = 1;

    matrix_model.constraint_coefficients.row_ptrs       = {0, 3};
    matrix_model.constraint_coefficients.column_indices = {0, 1, 2};
    matrix_model.constraint_coefficients.values         = {2.0, 3.0, 1.0};
    matrix_model.constraint_lower_bounds.values.push_back(4.0);
    matrix_model.constraint_upper_bounds.values.push_back(6.0);

    matrix_model.less_constraint_index_range    = {0, 0};
    matrix_model.equal_constraint_index_range   = {0, 0};
    matrix_model.greater_constraint_index_range = {0, 1};

    for (int i = 0; i < 3; i++) {
        matrix_model.variable_lower_bounds.values.push_back(0.0);
        matrix_model.variable_upper_bounds.values.push_back(1.0);
    }
    matrix_model.is_minimization = true;

    option::Option option;
    option.cdcl.time_max      = 10.0;
    option.cdcl.iteration_max = 100000;
    option.output.verbose     = option::verbose::Off;

    auto     static_model = CDCLStaticModelBuilder::build(&matrix_model);
    CDCLCore solver(&static_model, std::nullopt, option);
    solver.run();

    ASSERT_EQ(solver.result().termination_status,
              CDCLCoreTerminationStatus::FEASIBLE);
    ASSERT_EQ(solver.result().solution.size(), 3u);

    // 2*x0 + 3*x1 + x2 >= 4 must hold
    const std::vector<int64_t> COEFFICIENTS   = {2, 3, 1};
    int64_t                    left_hand_side = 0;
    for (int i = 0; i < 3; i++) {
        left_hand_side += COEFFICIENTS[i] * solver.result().solution[i];
    }
    EXPECT_GE(left_hand_side, 4);
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, pseudo_boolean_infeasible) {
    // x0 + x1 >= 3: infeasible (only 2 variables)
    auto matrix_model = make_greater_equal_instance(2, 3.0);
    EXPECT_EQ(solve_from_matrix_model(matrix_model),
              CDCLCoreTerminationStatus::INFEASIBLE);
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, solve_feasible_problem) {
    // x0 + x1 + x2 >= 1: feasible
    auto matrix_model = make_greater_equal_instance(3, 1.0);
    EXPECT_EQ(solve_from_matrix_model(matrix_model),
              CDCLCoreTerminationStatus::FEASIBLE);
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, solve_statistics) {
    // Problem requiring decisions and propagations
    matrix_model::MatrixModel matrix_model =
        make_greater_equal_instance(5, 3.0);
    option::Option option;
    option.cdcl.time_max      = 10.0;
    option.cdcl.iteration_max = 10000;
    option.output.verbose     = option::verbose::Off;

    auto     static_model = CDCLStaticModelBuilder::build(&matrix_model);
    CDCLCore solver(&static_model, std::nullopt, option);
    solver.run();

    const auto& RESULT = solver.result();
    EXPECT_EQ(RESULT.termination_status, CDCLCoreTerminationStatus::FEASIBLE);
    EXPECT_GT(RESULT.number_of_decisions + RESULT.number_of_propagations, 0);
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, controller) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("c1", x(0) + x(1) - x(2) == 0);
    model.create_constraint("c2", x(0) + x(2) == 1);

    option::Option option;
    option.preprocess.is_enabled_presolve  = false;
    option.pdlp.is_enabled                 = false;
    option.lagrange_dual.is_enabled        = false;
    option.local_search.is_enabled         = false;
    option.tabu_search.inner_iteration_max = 0;
    option.cdcl.is_enabled                 = true;
    option.output.verbose                  = option::verbose::Off;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_EQ(solver.cdcl_controller().result().core.termination_status,
              CDCLCoreTerminationStatus::FEASIBLE);
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, controller_parallel_portfolio) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 4, 0, 1);
    model.create_constraint("c1", x(0) + x(1) + x(2) >= 2);
    model.create_constraint("c2", x(1) + x(2) + x(3) <= 1);
    model.create_constraint("c3", x(0) + x(3) == 1);

    option::Option option;
    option.preprocess.is_enabled_presolve           = false;
    option.pdlp.is_enabled                          = false;
    option.lagrange_dual.is_enabled                 = false;
    option.local_search.is_enabled                  = false;
    option.tabu_search.inner_iteration_max          = 0;
    option.cdcl.is_enabled                          = true;
    option.parallel.is_enabled_cdcl_parallelization = true;
    option.parallel.number_of_threads_cdcl          = 4;
    option.output.verbose                           = option::verbose::Off;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_EQ(solver.cdcl_controller().result().core.termination_status,
              CDCLCoreTerminationStatus::FEASIBLE);
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, best_intermediate_solution) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    // Incompatible fractional constraints:
    // c1: 0.2*x0 + 0.3*x1 <= 0.1
    // c2: 0.5*x0 + 0.5*x1 >= 0.8
    model.create_constraint("c1", 0.2 * x(0) + 0.3 * x(1) <= 0.1);
    model.create_constraint("c2", 0.5 * x(0) + 0.5 * x(1) >= 0.8);

    option::Option option;
    option.preprocess.is_enabled_presolve          = false;
    option.pdlp.is_enabled                         = false;
    option.lagrange_dual.is_enabled                = false;
    option.local_search.is_enabled                 = false;
    option.tabu_search.inner_iteration_max         = 0;
    option.cdcl.is_enabled                         = true;
    option.cdcl.is_enabled_evaluate_full_solutions = true;
    option.output.verbose                          = option::verbose::Off;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    const auto& CDCL_RESULT = solver.cdcl_controller().result().core;
    EXPECT_EQ(CDCL_RESULT.termination_status,
              CDCLCoreTerminationStatus::INFEASIBLE);

    // best_solution must be tracked
    EXPECT_EQ(2u, CDCL_RESULT.best_solution.size());
    EXPECT_TRUE(std::isfinite(CDCL_RESULT.best_total_violation));

    // Verify evaluation conforms to original Model's floating-point scale:
    // For x=(0,0): c1 viol = 0, c2 viol = 0.8 - 0 = 0.8 (total = 0.8).
    // For x=(1,1): c1 viol = 0.5 - 0.1 = 0.4, c2 viol = 0 (total = 0.4).
    // For x=(1,0): c1 viol = 0.2 - 0.1 = 0.1, c2 viol = 0.8 - 0.5 = 0.3 (total
    // = 0.4). For x=(0,1): c1 viol = 0.3 - 0.1 = 0.2, c2 viol = 0.8 - 0.5 = 0.3
    // (total = 0.5). Best violation is 0.4 (NOT integerized 4).
    EXPECT_NEAR(0.4, CDCL_RESULT.best_total_violation, 1e-6);

    // Incumbent holder must be updated with the best intermediate solution
    const auto& GLOBAL_STATE = solver.global_state();
    const auto& AUGMENTED_SCORE =
        GLOBAL_STATE.incumbent_holder.global_augmented_incumbent_score();
    EXPECT_NEAR(0.4, AUGMENTED_SCORE.total_violation, 1e-6);
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, full_solution_evaluation_disabled_by_default) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c1", 0.2 * x(0) + 0.3 * x(1) <= 0.1);
    model.create_constraint("c2", 0.5 * x(0) + 0.5 * x(1) >= 0.8);

    option::Option option;
    option.preprocess.is_enabled_presolve  = false;
    option.pdlp.is_enabled                 = false;
    option.lagrange_dual.is_enabled        = false;
    option.local_search.is_enabled         = false;
    option.tabu_search.inner_iteration_max = 0;
    option.cdcl.is_enabled                 = true;
    // cdcl.is_enabled_evaluate_full_solutions is false by default
    option.output.verbose = option::verbose::Off;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    const auto& CDCL_RESULT = solver.cdcl_controller().result().core;
    EXPECT_EQ(CDCL_RESULT.termination_status,
              CDCLCoreTerminationStatus::INFEASIBLE);

    // best_solution must NOT be tracked when disabled
    EXPECT_TRUE(CDCL_RESULT.best_solution.empty());
    EXPECT_TRUE(std::isinf(CDCL_RESULT.best_total_violation));

    // Incumbent holder violation should remain at the initial solution's
    // violation (x=(0,0) -> viol=0.8)
    const auto& GLOBAL_STATE = solver.global_state();
    const auto& AUGMENTED_SCORE =
        GLOBAL_STATE.incumbent_holder.global_augmented_incumbent_score();
    EXPECT_NEAR(0.8, AUGMENTED_SCORE.total_violation, 1e-6);
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, selection_constraint_satisfaction) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 4, 0, 1);
    auto&                     y = model.create_variables("y", 3, 0, 1);

    // Two selection constraints
    model.create_constraint("sel_x", x.selection());
    model.create_constraint("sel_y", y.selection());

    // Conflicting constraint to ensure intermediate solutions are tested
    // 3*x(0) + 3*y(0) <= 2 and 3*x(0) + 3*y(0) >= 4 (infeasible)
    model.create_constraint("c1", 3 * x(0) + 3 * y(0) <= 2);
    model.create_constraint("c2", 3 * x(0) + 3 * y(0) >= 4);

    option::Option option;
    option.preprocess.is_enabled_presolve          = false;
    option.pdlp.is_enabled                         = false;
    option.lagrange_dual.is_enabled                = false;
    option.local_search.is_enabled                 = false;
    option.tabu_search.inner_iteration_max         = 0;
    option.cdcl.is_enabled                         = true;
    option.cdcl.is_enabled_evaluate_full_solutions = true;
    option.output.verbose                          = option::verbose::Off;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    const auto& CDCL_RESULT = solver.cdcl_controller().result().core;
    EXPECT_EQ(CDCL_RESULT.termination_status,
              CDCLCoreTerminationStatus::INFEASIBLE);

    // Best intermediate solution must be tracked
    EXPECT_EQ(7u, CDCL_RESULT.best_solution.size());

    // Selection constraints must be strictly satisfied in best_solution:
    // sum(x_i) == 1
    int x_sum = CDCL_RESULT.best_solution[0] + CDCL_RESULT.best_solution[1] +
                CDCL_RESULT.best_solution[2] + CDCL_RESULT.best_solution[3];
    EXPECT_EQ(x_sum, 1);

    // sum(y_i) == 1
    int y_sum = CDCL_RESULT.best_solution[4] + CDCL_RESULT.best_solution[5] +
                CDCL_RESULT.best_solution[6];
    EXPECT_EQ(y_sum, 1);

    // Verification must succeed without throw (a_IS_ENABLED_CORRECTION = false)
    EXPECT_NO_THROW(model.verifier().verify_and_correct(false, false));

    // Verify selected_variable_ptr is properly set for each selection
    for (const auto& selection : model.selections()) {
        EXPECT_NE(selection.selected_variable_ptr, nullptr);
        EXPECT_EQ(selection.selected_variable_ptr->value(), 1);
    }
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, simple_feasible) {
    // Simple 2-variable problem: x0 + x1 >= 1
    matrix_model::MatrixModel matrix_model;
    matrix_model.number_of_variables   = 2;
    matrix_model.number_of_constraints = 1;

    matrix_model.constraint_coefficients.row_ptrs       = {0, 2};
    matrix_model.constraint_coefficients.column_indices = {0, 1};
    matrix_model.constraint_coefficients.values         = {1.0, 1.0};
    matrix_model.constraint_lower_bounds.values.push_back(1.0);
    matrix_model.constraint_upper_bounds.values.push_back(2.0);

    matrix_model.less_constraint_index_range    = {0, 0};
    matrix_model.equal_constraint_index_range   = {0, 0};
    matrix_model.greater_constraint_index_range = {0, 1};

    for (int i = 0; i < 2; i++) {
        matrix_model.variable_lower_bounds.values.push_back(0.0);
        matrix_model.variable_upper_bounds.values.push_back(1.0);
    }
    matrix_model.is_minimization = true;

    option::Option option;
    option.cdcl.time_max      = 10.0;
    option.cdcl.iteration_max = 10000;
    option.output.verbose     = option::verbose::Off;

    auto     static_model = CDCLStaticModelBuilder::build(&matrix_model);
    CDCLCore solver(&static_model, std::nullopt, option);
    solver.run();

    EXPECT_EQ(solver.result().termination_status,
              CDCLCoreTerminationStatus::FEASIBLE);
    EXPECT_EQ(solver.result().solution.size(), 2u);
    EXPECT_GE(solver.result().solution[0] + solver.result().solution[1], 1);
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, variable_activity_feedback) {
    /**
     * Problem with conflicts to trigger conflict analysis and variable activity
     * feedback: x0 + x1 + x2 + x3 >= 3 x0 + x1 <= 1 x2 + x3 <= 1
     *
     * Infeasible problem that requires branching and learning.
     */
    matrix_model::MatrixModel matrix_model;
    matrix_model.number_of_variables   = 4;
    matrix_model.number_of_constraints = 3;

    // Row 0: x0 + x1 + x2 + x3 >= 3
    // Row 1: x0 + x1 <= 1
    // Row 2: x2 + x3 <= 1
    matrix_model.constraint_coefficients.row_ptrs       = {0, 4, 6, 8};
    matrix_model.constraint_coefficients.column_indices = {0, 1, 2, 3,
                                                           0, 1, 2, 3};
    matrix_model.constraint_coefficients.values         = {1.0, 1.0, 1.0, 1.0,
                                                           1.0, 1.0, 1.0, 1.0};

    matrix_model.constraint_lower_bounds.values = {3.0, 0.0, 0.0};
    matrix_model.constraint_upper_bounds.values = {4.0, 1.0, 1.0};

    matrix_model.less_constraint_index_range    = {1, 3};
    matrix_model.equal_constraint_index_range   = {0, 0};
    matrix_model.greater_constraint_index_range = {0, 1};

    for (int i = 0; i < 4; i++) {
        matrix_model.variable_lower_bounds.values.push_back(0.0);
        matrix_model.variable_upper_bounds.values.push_back(1.0);
    }
    matrix_model.is_minimization = true;

    auto static_model = CDCLStaticModelBuilder::build(&matrix_model);

    // Test with variable activity feedback (rate = 0.8)
    {
        option::Option option;
        option.cdcl.time_max                        = 10.0;
        option.cdcl.iteration_max                   = 1000;
        option.cdcl.variable_activity_feedback_rate = 0.8;
        option.output.verbose                       = option::verbose::Off;

        CDCLCore solver(&static_model, std::nullopt, option);
        solver.run();

        EXPECT_EQ(solver.result().termination_status,
                  CDCLCoreTerminationStatus::INFEASIBLE);
        EXPECT_GT(solver.result().number_of_conflicts, 0);
    }

    // Test with no feedback (rate = 0.0)
    {
        option::Option option;
        option.cdcl.time_max                        = 10.0;
        option.cdcl.iteration_max                   = 1000;
        option.cdcl.variable_activity_feedback_rate = 0.0;
        option.output.verbose                       = option::verbose::Off;

        CDCLCore solver(&static_model, std::nullopt, option);
        solver.run();

        EXPECT_EQ(solver.result().termination_status,
                  CDCLCoreTerminationStatus::INFEASIBLE);
        EXPECT_GT(solver.result().number_of_conflicts, 0);
    }

    // Test with custom feedback rate (0.5)
    {
        option::Option option;
        option.cdcl.time_max                        = 10.0;
        option.cdcl.iteration_max                   = 1000;
        option.cdcl.variable_activity_feedback_rate = 0.5;
        option.output.verbose                       = option::verbose::Off;

        CDCLCore solver(&static_model, std::nullopt, option);
        solver.run();

        EXPECT_EQ(solver.result().termination_status,
                  CDCLCoreTerminationStatus::INFEASIBLE);
        EXPECT_GT(solver.result().number_of_conflicts, 0);
    }
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, uip_pseudo_boolean_reason_and_level_zero_restart) {
    /**
     * Regression test for:
     * 1. 1-UIP resolution when a Pseudo-Boolean reason constraint contains a
     *    literal falsified *after* the pivot variable on the trail.
     * 2. Preserving level-0 UIP propagation queues when BACKJUMP_LEVEL == 0
     *    coincides with a restart (initial_conflict_limit = 1).
     */
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 6, 0, 1);

    // If x(5) = 0 -> x(0) = 0 (c1)
    // x(0) = 0 in PB constraint 3*x(0) + 3*x(1) + x(2) + x(3) >= 4 (c2)
    // forces x(1) = 1 while x(2) and x(3) are still unassigned.
    // Then x(1) = 1 forces x(2) = 0 (c3) and x(0) = 0 forces x(4) = 0 (c4),
    // which falsifies x(2) in c2 *after* x(1) on the trail and causes a
    // conflict on c5. Resolving x(1) via c2 while x(0) is still on the active
    // path exercises the trail-index filter on x(2).
    model.create_constraint("c1", x(0) - x(5) <= 0);
    model.create_constraint("c2", 3 * x(0) + 3 * x(1) + x(2) + x(3) >= 4);
    model.create_constraint("c3", x(1) + x(2) <= 1);
    model.create_constraint("c4", x(0) - x(4) >= 0);
    model.create_constraint("c5", x(2) + x(4) >= 1);
    // Once x(0) = 1 is learned at level 0, c6 forces x(3) = 1 at level 0.
    model.create_constraint("c6", x(3) - x(0) >= 0);

    option::Option option;
    option.preprocess.is_enabled_presolve      = false;
    option.pdlp.is_enabled                     = false;
    option.lagrange_dual.is_enabled            = false;
    option.local_search.is_enabled             = false;
    option.tabu_search.inner_iteration_max     = 0;
    option.cdcl.is_enabled                     = true;
    option.cdcl.is_enabled_restart             = true;
    option.cdcl.initial_conflict_limit         = 1;
    option.cdcl.is_enabled_clause_minimization = true;
    option.output.verbose                      = option::verbose::Off;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_EQ(solver.cdcl_controller().result().core.termination_status,
              CDCLCoreTerminationStatus::FEASIBLE);
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, pure_slack_variable_relaxation_and_tightening) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    auto&                     s = model.create_variable("s", 0, 1000000000);

    // Requires x(0) + x(1) >= 1, and x(0) + x(1) <= 3 * s
    model.create_constraint("c1", x(0) + x(1) >= 1);
    model.create_constraint("c2", x(0) + x(1) - 3 * s <= 0);
    model.minimize(100 * s + x(0) + x(1));

    option::Option option;
    option.preprocess.is_enabled_presolve                 = false;
    option.pdlp.is_enabled                                = false;
    option.lagrange_dual.is_enabled                       = false;
    option.local_search.is_enabled                        = false;
    option.tabu_search.inner_iteration_max                = 0;
    option.cdcl.is_enabled                                = true;
    option.cdcl.is_enabled_pure_slack_variable_relaxation = true;
    option.output.verbose = option::verbose::Off;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_EQ(solver.cdcl_controller().result().core.termination_status,
              CDCLCoreTerminationStatus::FEASIBLE);
    // Since x(0) + x(1) >= 1, s must be tightened to 1 (not 0 and not 10^9).
    EXPECT_EQ(s(0).value(), 1);
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior,
       pure_slack_variable_lower_relaxation_and_multiple_slacks) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    auto& s1 = model.create_variable("s1", 0, constant::INT_HALF_MAX);
    auto& s2 = model.create_variable("s2", 0, constant::INT_HALF_MAX);

    // Requires x(0) + x(1) >= 1, and x(0) + x(1) + 100 * s1 + 100 * s2 <=
    // 1000000000
    model.create_constraint("c1", x(0) + x(1) >= 1);
    model.create_constraint("c2",
                            x(0) + x(1) + 100 * s1 + 100 * s2 <= 1000000000);
    model.minimize(100 * s1 + 100 * s2 + x(0) + x(1));

    option::Option option;
    option.preprocess.is_enabled_presolve                 = false;
    option.pdlp.is_enabled                                = false;
    option.lagrange_dual.is_enabled                       = false;
    option.local_search.is_enabled                        = false;
    option.tabu_search.inner_iteration_max                = 0;
    option.cdcl.is_enabled                                = true;
    option.cdcl.is_enabled_pure_slack_variable_relaxation = true;
    option.output.verbose = option::verbose::Off;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_EQ(solver.cdcl_controller().result().core.termination_status,
              CDCLCoreTerminationStatus::FEASIBLE);
    EXPECT_EQ(s1(0).value(), 0);
    EXPECT_EQ(s2(0).value(), 0);
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, restart_modes_and_interruption) {
    /// Pigeonhole-like infeasible problem (4 pigeons in 3 holes)
    auto build_pigeonhole_model = [](model::IPModel* a_model_ptr) {
        auto& x = a_model_ptr->create_variables("x", {4, 3}, 0, 1);
        for (int i = 0; i < 4; i++) {
            a_model_ptr->create_constraint("pigeon_" + std::to_string(i),
                                           x(i, 0) + x(i, 1) + x(i, 2) >= 1);
        }
        for (int j = 0; j < 3; j++) {
            a_model_ptr->create_constraint(
                "hole_" + std::to_string(j),
                x(0, j) + x(1, j) + x(2, j) + x(3, j) <= 1);
        }
        a_model_ptr->minimize(x.sum());
    };

    const std::vector<option::cdcl_restart_mode::CDCLRestartMode> MODES = {
        option::cdcl_restart_mode::Geometric,
        option::cdcl_restart_mode::Luby,
        option::cdcl_restart_mode::Adaptive,
    };

    for (const auto mode : MODES) {
        model::IPModel model;
        build_pigeonhole_model(&model);

        option::Option option;
        option.output.verbose                  = option::verbose::Off;
        option.preprocess.is_enabled_presolve  = false;
        option.pdlp.is_enabled                 = false;
        option.cdcl.is_enabled                 = true;
        option.cdcl.restart_mode               = mode;
        option.cdcl.iteration_max              = 10000;
        option.lagrange_dual.is_enabled        = false;
        option.local_search.is_enabled         = false;
        option.tabu_search.inner_iteration_max = 0;
        option.general.seed                    = 0;

        solver::Solver<int, double> solver(&model, option);
        auto                        result = solver.solve();
        EXPECT_EQ(CDCLCoreTerminationStatus::INFEASIBLE,
                  solver.cdcl_controller().result().core.termination_status);
        EXPECT_EQ(solver::TerminationStatus::INFEASIBLE,
                  result.status.termination_status);
    }

    /// Parallel portfolio infeasibility detection
    {
        model::IPModel model;
        build_pigeonhole_model(&model);

        option::Option option;
        option.output.verbose                           = option::verbose::Off;
        option.preprocess.is_enabled_presolve           = false;
        option.pdlp.is_enabled                          = false;
        option.cdcl.is_enabled                          = true;
        option.parallel.is_enabled_cdcl_parallelization = true;
        option.parallel.number_of_threads_cdcl          = 2;
        option.lagrange_dual.is_enabled                 = false;
        option.local_search.is_enabled                  = false;
        option.tabu_search.inner_iteration_max          = 0;
        option.general.seed                             = 0;

        solver::Solver<int, double> solver(&model, option);
        auto                        result = solver.solve();
        EXPECT_EQ(CDCLCoreTerminationStatus::INFEASIBLE,
                  solver.cdcl_controller().result().core.termination_status);
        EXPECT_EQ(solver::TerminationStatus::INFEASIBLE,
                  result.status.termination_status);
    }

    /// Interruption termination
    {
        auto           matrix_model = make_greater_equal_instance(5, 3.0);
        option::Option option;
        option.output.verbose     = option::verbose::Off;
        option.cdcl.iteration_max = 10000;

        auto     static_model = CDCLStaticModelBuilder::build(&matrix_model);
        CDCLCore core(&static_model, [](void) { return true; }, option);
        core.run();
        EXPECT_EQ(CDCLCoreTerminationStatus::INTERRUPTION,
                  core.result().termination_status);
    }
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, learned_constraint_reduction_without_restart) {
    model::IPModel model;
    constexpr int  NUMBER_OF_PIGEONS = 5;
    constexpr int  NUMBER_OF_HOLES   = 4;
    auto&          x =
        model.create_variables("x", {NUMBER_OF_PIGEONS, NUMBER_OF_HOLES}, 0, 1);

    for (int i = 0; i < NUMBER_OF_PIGEONS; i++) {
        model.create_constraint("pigeon_" + std::to_string(i),
                                x(i, 0) + x(i, 1) + x(i, 2) + x(i, 3) >= 1);
    }
    for (int j = 0; j < NUMBER_OF_HOLES; j++) {
        model.create_constraint(
            "hole_" + std::to_string(j),
            x(0, j) + x(1, j) + x(2, j) + x(3, j) + x(4, j) <= 1);
    }

    option::Option option;
    option.output.verbose                               = option::verbose::Off;
    option.preprocess.is_enabled_presolve               = false;
    option.pdlp.is_enabled                              = false;
    option.lagrange_dual.is_enabled                     = false;
    option.local_search.is_enabled                      = false;
    option.tabu_search.is_enabled                       = false;
    option.cdcl.is_enabled                              = true;
    option.cdcl.is_enabled_restart                      = false;
    option.cdcl.is_enabled_learned_constraint_reduction = true;
    option.cdcl.learned_constraint_capacity             = 4;
    option.cdcl.learned_constraint_reduction_rate       = 0.5;
    option.cdcl.literal_block_distance_protection_threshold = 1;
    option.parallel.is_enabled_cdcl_parallelization         = false;

    auto result = solver::solve(&model, option);
    EXPECT_EQ(solver::TerminationStatus::INFEASIBLE,
              result.status.termination_status);
    EXPECT_FALSE(result.status.is_found_feasible_solution);
    EXPECT_GT(result.status.number_of_cdcl_iterations, 0);
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, dual_bound_constraint_prunes_below_bound) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("c0", x(0) + x(1) + x(2) >= 1);
    model.create_constraint("c1", x(0) + x(1) + x(2) <= 2);
    model.minimize(x(0) + 2 * x(1) + 3 * x(2));

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.neighborhood.selection_mode    = option::selection_mode::Off;
    model.builder().build(option, false);
    model.updater().update();

    auto matrix_model =
        model.matrix_model_handler().export_matrix_model(false, false);

    // Adding dual bound 5 forces x(1) = 1, x(2) = 1 (objective = 5).
    {
        auto static_model = CDCLStaticModelBuilder::build(&matrix_model);
        ASSERT_TRUE(CDCLStaticModelBuilder::add_dual_bound_constraint(
            &static_model, 5.0));

        CDCLCore core(&static_model, std::nullopt, option);
        core.run();
        EXPECT_EQ(CDCLCoreTerminationStatus::FEASIBLE,
                  core.result().termination_status);
        const auto& SOL = core.result().solution;
        ASSERT_EQ(3u, SOL.size());
        EXPECT_GE(SOL[0] + 2 * SOL[1] + 3 * SOL[2], 5);
    }

    // Adding dual bound 6 makes the problem infeasible (max possible is 5).
    {
        auto static_model = CDCLStaticModelBuilder::build(&matrix_model);
        ASSERT_TRUE(CDCLStaticModelBuilder::add_dual_bound_constraint(
            &static_model, 6.0));

        CDCLCore core(&static_model, std::nullopt, option);
        core.run();
        EXPECT_EQ(CDCLCoreTerminationStatus::INFEASIBLE,
                  core.result().termination_status);
    }
}

/*****************************************************************************/
TEST_F(TestCDCLBehavior, minimal_clausal_explanation_pb_and_cardinality) {
    // PB constraint:
    // 10*x0 + 10*x1 + 10*x2 + x3 + x4 + ... + x12 >= 20  (W = 40, rhs = 20)
    // Combined with:
    // x0 + x1 + x2 <= 0  (i.e. x0 = x1 = x2 = 0 -> max LHS = 10 < 20, UNSAT)
    // and also a feasible variant with x0 + x1 + x2 <= 2.
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 13, 0, 1);
        model.create_constraint("pb", 10 * x(0) + 10 * x(1) + 10 * x(2) + x(3) +
                                              x(4) + x(5) + x(6) + x(7) + x(8) +
                                              x(9) + x(10) + x(11) + x(12) >=
                                          20);
        // Force conflict via multiple PB/cardinality interactions
        model.create_constraint("c0", x(0) + x(1) <= 1);
        model.create_constraint("c1", x(1) + x(2) <= 1);
        model.create_constraint("c2", x(0) + x(2) <= 1);
        model.create_constraint("c3", x(3) + x(4) + x(5) + x(6) + x(7) <= 2);
        model.create_constraint("c4", x(8) + x(9) + x(10) + x(11) + x(12) <= 2);

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        option.neighborhood.selection_mode    = option::selection_mode::Off;
        model.builder().build(option, false);
        model.updater().update();

        auto matrix_model =
            model.matrix_model_handler().export_matrix_model(false, false);
        auto     static_model = CDCLStaticModelBuilder::build(&matrix_model);
        CDCLCore core(&static_model, std::nullopt, option);
        core.run();

        // Max sum of x0,x1,x2 is 1 (contrib 10), max sum of x3..x12 is 4
        // (contrib 4), total max = 14 < 20 -> INFEASIBLE.
        EXPECT_EQ(CDCLCoreTerminationStatus::INFEASIBLE,
                  core.result().termination_status);
        EXPECT_GT(core.result().number_of_conflicts, 0);
    }

    // Feasible PB + Cardinality instance
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 13, 0, 1);
        model.create_constraint("pb", 10 * x(0) + 10 * x(1) + 10 * x(2) + x(3) +
                                              x(4) + x(5) + x(6) + x(7) + x(8) +
                                              x(9) + x(10) + x(11) + x(12) >=
                                          22);
        model.create_constraint("c0", x(0) + x(1) + x(2) <= 2);
        model.create_constraint("c1", x(3) + x(4) + x(5) + x(6) + x(7) <= 2);
        model.create_constraint("c2", x(8) + x(9) + x(10) + x(11) + x(12) <= 2);

        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        option.neighborhood.selection_mode    = option::selection_mode::Off;
        model.builder().build(option, false);
        model.updater().update();

        auto matrix_model =
            model.matrix_model_handler().export_matrix_model(false, false);
        auto     static_model = CDCLStaticModelBuilder::build(&matrix_model);
        CDCLCore core(&static_model, std::nullopt, option);
        core.run();

        EXPECT_EQ(CDCLCoreTerminationStatus::FEASIBLE,
                  core.result().termination_status);
        const auto& SOL = core.result().solution;
        ASSERT_EQ(13u, SOL.size());
        int lhs = 10 * (SOL[0] + SOL[1] + SOL[2]);
        for (int i = 3; i < 13; i++) {
            lhs += SOL[i];
        }
        EXPECT_GE(lhs, 22);
        EXPECT_LE(SOL[0] + SOL[1] + SOL[2], 2);
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

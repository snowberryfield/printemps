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
TEST(TestIncumbentHolder, constructor) {
    solution::IncumbentHolder<int, double> incumbent_holder;

    EXPECT_FALSE(incumbent_holder.is_found_feasible_solution());
    EXPECT_EQ(HUGE_VALF,
              incumbent_holder.local_augmented_incumbent_objective());
    EXPECT_EQ(HUGE_VALF,
              incumbent_holder.global_augmented_incumbent_objective());
    EXPECT_EQ(HUGE_VALF, incumbent_holder.feasible_incumbent_objective());
    EXPECT_DOUBLE_EQ(0.0, incumbent_holder.dual_bound());
}

/*****************************************************************************/
TEST(TestIncumbentHolder, initialize) {
    solution::IncumbentHolder<int, double> incumbent_holder;

    solution::DenseSolution<int, double> solution;
    solution::SolutionScore              score;
    score.is_feasible                = true;
    score.objective                  = 10.0;
    score.local_augmented_objective  = 10.0;
    score.global_augmented_objective = 10.0;
    incumbent_holder.try_update_incumbent(solution, score);
    incumbent_holder.update_dual_bound(10.0);

    EXPECT_TRUE(incumbent_holder.is_found_feasible_solution());
    EXPECT_DOUBLE_EQ(10.0,
                     incumbent_holder.local_augmented_incumbent_objective());
    EXPECT_DOUBLE_EQ(10.0,
                     incumbent_holder.global_augmented_incumbent_objective());
    EXPECT_DOUBLE_EQ(10.0, incumbent_holder.feasible_incumbent_objective());
    EXPECT_DOUBLE_EQ(10.0, incumbent_holder.dual_bound());

    incumbent_holder.initialize();

    EXPECT_FALSE(incumbent_holder.is_found_feasible_solution());
    EXPECT_EQ(HUGE_VALF,
              incumbent_holder.local_augmented_incumbent_objective());
    EXPECT_EQ(HUGE_VALF,
              incumbent_holder.global_augmented_incumbent_objective());
    EXPECT_EQ(HUGE_VALF, incumbent_holder.feasible_incumbent_objective());
    EXPECT_DOUBLE_EQ(0.0, incumbent_holder.dual_bound());
}

/*****************************************************************************/
TEST(TestIncumbentHolder, try_update_incumbent_arg_model_ptr) {
    solution::IncumbentHolder<int, double> incumbent_holder;
    model::Model<int, double>              model;

    auto& x = model.create_variables("x", 2, 0, 1);
    auto& g = model.create_constraints("g", 2);

    g(0) = x(0) + x(1) <= 1;
    g(1) = x(0) - x(1) == 1;
    model.minimize(x(0) + x(1));
    model.builder().update_derived_components(true, false, 1);

    {
        x(0) = 1;
        x(1) = 1;
        model.updater().update();

        solution::SolutionScore score;
        score.is_feasible                = false;
        score.objective                  = 2.0;
        score.local_augmented_objective  = 10.0;
        score.global_augmented_objective = 20.0;
        auto status = incumbent_holder.try_update_incumbent(&model, score);

        EXPECT_EQ(3, status);
        EXPECT_DOUBLE_EQ(  //
            10.0,          //
            incumbent_holder.local_augmented_incumbent_objective());
        EXPECT_DOUBLE_EQ(  //
            20.0,          //
            incumbent_holder.global_augmented_incumbent_objective());
        EXPECT_DOUBLE_EQ(  //
            HUGE_VALF,     //
            incumbent_holder.feasible_incumbent_objective());

        EXPECT_DOUBLE_EQ(  //
            2.0,           //
            incumbent_holder.local_augmented_incumbent_score().objective);
        EXPECT_DOUBLE_EQ(  //
            2.0,           //
            incumbent_holder.global_augmented_incumbent_score().objective);
        EXPECT_DOUBLE_EQ(  //
            0,             //
            incumbent_holder.feasible_incumbent_score().objective);

        EXPECT_DOUBLE_EQ(  //
            2.0,           //
            incumbent_holder.local_augmented_incumbent_solution().objective);
        EXPECT_DOUBLE_EQ(  //
            2.0,           //
            incumbent_holder.global_augmented_incumbent_solution().objective);
        EXPECT_DOUBLE_EQ(  //
            0,             //
            incumbent_holder.feasible_incumbent_solution().objective);

        EXPECT_FALSE(incumbent_holder.is_found_feasible_solution());
    }

    {
        x(0) = 1;
        x(1) = 0;
        model.updater().update();

        solution::SolutionScore score;
        score.is_feasible                = true;
        score.objective                  = 1.0;
        score.local_augmented_objective  = 1.0;
        score.global_augmented_objective = 1.0;
        auto status = incumbent_holder.try_update_incumbent(&model, score);

        EXPECT_EQ(7, status);
        EXPECT_DOUBLE_EQ(  //
            1.0,           //
            incumbent_holder.local_augmented_incumbent_objective());
        EXPECT_DOUBLE_EQ(  //
            1.0,           //
            incumbent_holder.global_augmented_incumbent_objective());
        EXPECT_DOUBLE_EQ(  //
            1.0,           //
            incumbent_holder.feasible_incumbent_objective());

        EXPECT_DOUBLE_EQ(  //
            1.0,           //
            incumbent_holder.local_augmented_incumbent_score().objective);
        EXPECT_DOUBLE_EQ(  //
            1.0,           //
            incumbent_holder.global_augmented_incumbent_score().objective);
        EXPECT_DOUBLE_EQ(  //
            1.0,           //
            incumbent_holder.feasible_incumbent_score().objective);

        EXPECT_DOUBLE_EQ(  //
            1.0,           //
            incumbent_holder.local_augmented_incumbent_solution().objective);
        EXPECT_DOUBLE_EQ(  //
            1.0,           //
            incumbent_holder.global_augmented_incumbent_solution().objective);
        EXPECT_DOUBLE_EQ(  //
            1.0,           //
            incumbent_holder.feasible_incumbent_solution().objective);

        EXPECT_TRUE(incumbent_holder.is_found_feasible_solution());
    }
}

/*****************************************************************************/
TEST(TestIncumbentHolder, try_update_incumbent_arg_solution) {
    solution::IncumbentHolder<int, double> incumbent_holder;

    {
        solution::DenseSolution<int, double> solution;
        solution.is_feasible = false;
        solution.objective   = 100.0;

        solution::SolutionScore score;
        score.is_feasible                = false;
        score.objective                  = 200.0;
        score.local_augmented_objective  = 300.0;
        score.global_augmented_objective = 400.0;
        auto status = incumbent_holder.try_update_incumbent(solution, score);

        EXPECT_EQ(3, status);
        EXPECT_DOUBLE_EQ(  //
            300.0,         //
            incumbent_holder.local_augmented_incumbent_objective());
        EXPECT_DOUBLE_EQ(  //
            400.0,         //
            incumbent_holder.global_augmented_incumbent_objective());
        EXPECT_DOUBLE_EQ(  //
            HUGE_VALF,     //
            incumbent_holder.feasible_incumbent_objective());

        EXPECT_DOUBLE_EQ(  //
            200.0,         //
            incumbent_holder.local_augmented_incumbent_score().objective);
        EXPECT_DOUBLE_EQ(  //
            200.0,         //
            incumbent_holder.global_augmented_incumbent_score().objective);
        EXPECT_DOUBLE_EQ(  //
            0,             //
            incumbent_holder.feasible_incumbent_score().objective);

        EXPECT_DOUBLE_EQ(  //
            100.0,         //
            incumbent_holder.local_augmented_incumbent_solution().objective);
        EXPECT_DOUBLE_EQ(  //
            100.0,         //
            incumbent_holder.global_augmented_incumbent_solution().objective);
        EXPECT_DOUBLE_EQ(  //
            0,             //
            incumbent_holder.feasible_incumbent_solution().objective);

        EXPECT_FALSE(incumbent_holder.is_found_feasible_solution());
    }

    {
        solution::DenseSolution<int, double> solution;
        solution.is_feasible = true;
        solution.objective   = 50.0;

        solution::SolutionScore score;
        score.is_feasible                = true;
        score.objective                  = 100.0;
        score.local_augmented_objective  = 150.0;
        score.global_augmented_objective = 200.0;
        auto status = incumbent_holder.try_update_incumbent(solution, score);

        EXPECT_EQ(7, status);
        EXPECT_DOUBLE_EQ(  //
            150.0,         //
            incumbent_holder.local_augmented_incumbent_objective());
        EXPECT_DOUBLE_EQ(  //
            200.0,         //
            incumbent_holder.global_augmented_incumbent_objective());
        EXPECT_DOUBLE_EQ(  //
            100.0,         //
            incumbent_holder.feasible_incumbent_objective());

        EXPECT_DOUBLE_EQ(  //
            100.0,         //
            incumbent_holder.local_augmented_incumbent_score().objective);
        EXPECT_DOUBLE_EQ(  //
            100.0,         //
            incumbent_holder.global_augmented_incumbent_score().objective);
        EXPECT_DOUBLE_EQ(  //
            100.0,         //
            incumbent_holder.feasible_incumbent_score().objective);

        EXPECT_DOUBLE_EQ(  //
            50.0,          //
            incumbent_holder.local_augmented_incumbent_solution().objective);
        EXPECT_DOUBLE_EQ(  //
            50.0,          //
            incumbent_holder.global_augmented_incumbent_solution().objective);
        EXPECT_DOUBLE_EQ(  //
            50.0,          //
            incumbent_holder.feasible_incumbent_solution().objective);

        EXPECT_TRUE(incumbent_holder.is_found_feasible_solution());
    }
}

/*****************************************************************************/
TEST(TestIncumbentHolder,
     try_update_incumbent_incremental_diff_and_lazy_materialization) {
    solution::IncumbentHolder<int, double> incumbent_holder;
    model::Model<int, double>              model;

    auto& x = model.create_variables("x", 3, 0, 5);
    model.minimize(x(0) + x(1) + x(2));
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    x(0) = 3;
    x(1) = 3;
    x(2) = 3;
    model.updater().update();

    solution::SolutionScore score;
    score.is_feasible                = true;
    score.objective                  = 9.0;
    score.local_augmented_objective  = 9.0;
    score.global_augmented_objective = 9.0;
    incumbent_holder.try_update_incumbent(&model, score);

    // Univariable move incremental update
    x(0) = 1;
    model.updater().update();
    neighborhood::Move<int, double> univariable_move;
    univariable_move.is_univariable_move      = true;
    univariable_move.univariable.variable_ptr = &x(0);
    univariable_move.univariable.target_value = 1;

    score.objective                  = 7.0;
    score.local_augmented_objective  = 7.0;
    score.global_augmented_objective = 7.0;
    incumbent_holder.try_update_incumbent(&model, score, &univariable_move);
    EXPECT_EQ(1, incumbent_holder.local_augmented_incumbent_variables()[0]);
    EXPECT_EQ(3, incumbent_holder.local_augmented_incumbent_variables()[1]);

    // Bivariable move incremental update
    x(1) = 0;
    x(2) = 2;
    model.updater().update();
    neighborhood::Move<int, double> bivariable_move;
    bivariable_move.as_bivariable();
    bivariable_move.bivariable.alterations[0] = {&x(1), 0};
    bivariable_move.bivariable.alterations[1] = {&x(2), 2};

    score.objective                  = 3.0;
    score.local_augmented_objective  = 3.0;
    score.global_augmented_objective = 3.0;
    incumbent_holder.try_update_incumbent(&model, score, &bivariable_move);

    // Reset local augmented incumbent while global/feasible variables are
    // dirty; global and feasible incumbents must be materialized before base
    // clear.
    incumbent_holder.reset_local_augmented_incumbent();
    const auto& FEASIBLE_VARIABLES =
        incumbent_holder.feasible_incumbent_variables();
    ASSERT_EQ(3u, FEASIBLE_VARIABLES.size());
    EXPECT_EQ(1, FEASIBLE_VARIABLES[0]);
    EXPECT_EQ(0, FEASIBLE_VARIABLES[1]);
    EXPECT_EQ(2, FEASIBLE_VARIABLES[2]);
}

/*****************************************************************************/
TEST(TestIncumbentHolder, reset_local_augmented_incumbent) {
    solution::IncumbentHolder<int, double> incumbent_holder;

    solution::DenseSolution<int, double> solution;
    solution::SolutionScore              score;
    score.is_feasible                = true;
    score.objective                  = 10.0;
    score.local_augmented_objective  = 10.0;
    score.global_augmented_objective = 10.0;

    incumbent_holder.try_update_incumbent(solution, score);
    EXPECT_DOUBLE_EQ(10.0,
                     incumbent_holder.local_augmented_incumbent_objective());

    incumbent_holder.reset_local_augmented_incumbent();
    EXPECT_DOUBLE_EQ(HUGE_VALF,
                     incumbent_holder.local_augmented_incumbent_objective());
}

/*****************************************************************************/
TEST(TestIncumbentHolder, is_found_feasible_solution) {
    /// This test is covered by try_update_incumbent_arg_solution().
}

/*****************************************************************************/
TEST(TestIncumbentHolder, restore_local_augmented_incumbent_to_model) {
    solution::IncumbentHolder<int, double> incumbent_holder;
    model::Model<int, double>              model;

    auto& x = model.create_variables("x", 2, 0, 1);
    model.minimize(x(0) + x(1));
    model.builder().update_derived_components(true, false, 1);

    x(0) = 1;
    x(1) = 0;
    model.updater().update();

    solution::SolutionScore score;
    score.is_feasible                = true;
    score.objective                  = 1.0;
    score.local_augmented_objective  = 1.0;
    score.global_augmented_objective = 1.0;
    incumbent_holder.try_update_incumbent(&model, score);

    /// Modify model variables
    x(0) = 0;
    x(1) = 1;
    model.updater().update();
    EXPECT_EQ(0, x(0).value());
    EXPECT_EQ(1, x(1).value());

    /// Restore back
    incumbent_holder.restore_local_augmented_incumbent_to_model();
    EXPECT_EQ(1, x(0).value());
    EXPECT_EQ(0, x(1).value());
}

/*****************************************************************************/
TEST(TestIncumbentHolder, update_dual_bound) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestIncumbentHolder, setup) {
    /// This test is covered by try_update_dual_bound().
}

/*****************************************************************************/
TEST(TestIncumbentHolder, try_update_dual_bound) {
    /// Null model pointer or non-finite bound
    {
        solution::IncumbentHolder<int, double> holder;
        EXPECT_FALSE(holder.try_update_dual_bound(1.5));

        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 1);
        model.minimize(x(0) + x(1));
        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        model.builder().build(option, false);

        holder.setup(&model);
        holder.update_dual_bound(-10.0);

        EXPECT_FALSE(holder.try_update_dual_bound(
            std::numeric_limits<double>::infinity()));
        EXPECT_FALSE(holder.try_update_dual_bound(
            std::numeric_limits<double>::quiet_NaN()));
        EXPECT_DOUBLE_EQ(-10.0, holder.dual_bound());
    }

    /// Minimization with integer objective coefficients -> ceiling
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 1);
        model.minimize(2 * x(0) + 3 * x(1) + 1);
        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        model.builder().build(option, false);

        solution::IncumbentHolder<int, double> holder;
        holder.setup(&model);
        holder.update_dual_bound(0.0);

        EXPECT_TRUE(holder.try_update_dual_bound(2.2));
        EXPECT_DOUBLE_EQ(3.0, holder.dual_bound());

        /// Slight numerical overshoot above integer should not round up to 4.0
        EXPECT_FALSE(holder.try_update_dual_bound(3.0 + 1e-8));
        EXPECT_DOUBLE_EQ(3.0, holder.dual_bound());

        /// Strictly worse bound does not overwrite
        EXPECT_FALSE(holder.try_update_dual_bound(1.5));
        EXPECT_DOUBLE_EQ(3.0, holder.dual_bound());
    }

    /// Maximization with integer objective coefficients -> floor
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 1);
        model.maximize(2 * x(0) + 3 * x(1) + 1);
        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        model.builder().build(option, false);

        solution::IncumbentHolder<int, double> holder;
        holder.setup(&model);
        holder.update_dual_bound(10.0);

        EXPECT_TRUE(holder.try_update_dual_bound(4.8));
        EXPECT_DOUBLE_EQ(4.0, holder.dual_bound());

        /// Slight numerical undershoot below integer should not round down to 3
        EXPECT_FALSE(holder.try_update_dual_bound(4.0 - 1e-8));
        EXPECT_DOUBLE_EQ(4.0, holder.dual_bound());
    }

    /// Integer objective coefficients with non-integer constant offset
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 1);
        model.minimize(2 * x(0) + 3 * x(1) + 0.5);
        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        model.builder().build(option, false);

        solution::IncumbentHolder<int, double> holder;
        holder.setup(&model);
        holder.update_dual_bound(0.0);

        EXPECT_TRUE(holder.try_update_dual_bound(1.2));
        EXPECT_DOUBLE_EQ(1.5, holder.dual_bound());
    }

    /// Non-integer objective coefficients -> no rounding
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 1);
        model.minimize(1.5 * x(0) + 2 * x(1));
        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        model.builder().build(option, false);

        solution::IncumbentHolder<int, double> holder;
        holder.setup(&model);
        holder.update_dual_bound(0.0);

        EXPECT_TRUE(holder.try_update_dual_bound(1.2));
        EXPECT_DOUBLE_EQ(1.2, holder.dual_bound());
    }
}

/*****************************************************************************/
TEST(TestIncumbentHolder, is_proven_optimal) {
    /// Minimization
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 1);
        model.minimize(2 * x(0) + 3 * x(1));
        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        model.builder().build(option, false);
        model.updater().update();

        solution::IncumbentHolder<int, double> holder;
        holder.setup(&model);
        holder.update_dual_bound(5.0);
        EXPECT_FALSE(holder.is_proven_optimal());

        solution::SolutionScore score;
        score.is_feasible                = true;
        score.objective                  = 6.0;
        score.local_augmented_objective  = 6.0;
        score.global_augmented_objective = 6.0;
        holder.try_update_incumbent(&model, score);
        EXPECT_FALSE(holder.is_proven_optimal());

        score.objective                  = 5.0;
        score.local_augmented_objective  = 5.0;
        score.global_augmented_objective = 5.0;
        holder.try_update_incumbent(&model, score);
        EXPECT_TRUE(holder.is_proven_optimal());
    }

    /// Maximization
    {
        model::IPModel model;
        auto&          x = model.create_variables("x", 2, 0, 1);
        model.maximize(4 * x(0) + 5 * x(1));
        option::Option option;
        option.output.verbose                 = option::verbose::Off;
        option.preprocess.is_enabled_presolve = false;
        model.builder().build(option, false);
        model.updater().update();

        solution::IncumbentHolder<int, double> holder;
        holder.setup(&model);
        holder.update_dual_bound(9.0);
        EXPECT_FALSE(holder.is_proven_optimal());

        solution::SolutionScore score;
        score.is_feasible                = true;
        score.objective                  = -7.0;
        score.local_augmented_objective  = -7.0;
        score.global_augmented_objective = -7.0;
        holder.try_update_incumbent(&model, score);
        EXPECT_FALSE(holder.is_proven_optimal());

        score.objective                  = -9.0;
        score.local_augmented_objective  = -9.0;
        score.global_augmented_objective = -9.0;
        holder.try_update_incumbent(&model, score);
        EXPECT_TRUE(holder.is_proven_optimal());
    }
}

/*****************************************************************************/
TEST(TestIncumbentHolder, is_reached_target) {
    model::IPModel model;
    auto&          x = model.create_variables("x", 2, 0, 1);
    model.minimize(2 * x(0) + 3 * x(1));
    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    model.builder().build(option, false);
    model.updater().update();

    solution::IncumbentHolder<int, double> holder;
    holder.setup(&model);
    EXPECT_FALSE(holder.is_reached_target(10.0));

    solution::SolutionScore score;
    score.is_feasible                = true;
    score.objective                  = 5.0;
    score.local_augmented_objective  = 5.0;
    score.global_augmented_objective = 5.0;
    holder.try_update_incumbent(&model, score);

    EXPECT_FALSE(holder.is_reached_target(4.0));
    EXPECT_TRUE(holder.is_reached_target(5.0));
    EXPECT_TRUE(holder.is_reached_target(6.0));
}

/*****************************************************************************/
TEST(TestIncumbentHolder, dual_bound) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestIncumbentHolder, local_augmented_incumbent_objective) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestIncumbentHolder, global_augmented_incumbent_objective) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestIncumbentHolder, feasible_incumbent_objective) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST(TestIncumbentHolder, objective_gap) {
    solution::IncumbentHolder<int, double> incumbent_holder;
    EXPECT_DOUBLE_EQ(0.0, incumbent_holder.objective_gap());

    solution::DenseSolution<int, double> solution;
    solution.is_feasible = true;
    solution.objective   = 10.0;

    solution::SolutionScore score_first;
    score_first.is_feasible                = true;
    score_first.objective                  = 10.0;
    score_first.local_augmented_objective  = 10.0;
    score_first.global_augmented_objective = 10.0;
    incumbent_holder.try_update_incumbent(solution, score_first);
    EXPECT_DOUBLE_EQ(0.0, incumbent_holder.objective_gap());

    /// Reset local incumbent and update with a worse local objective (14.0)
    incumbent_holder.reset_local_augmented_incumbent();
    solution::SolutionScore score_second;
    score_second.is_feasible                = true;
    score_second.objective                  = 14.0;
    score_second.local_augmented_objective  = 14.0;
    score_second.global_augmented_objective = 20.0;
    incumbent_holder.try_update_incumbent(solution, score_second);
    EXPECT_DOUBLE_EQ(-4.0, incumbent_holder.objective_gap());
}

/*****************************************************************************/
TEST(TestIncumbentHolder, local_augmented_incumbent_solution) {
    /// This test is covered by try_update_incumbent_arg_solution().
}

/*****************************************************************************/
TEST(TestIncumbentHolder, global_augmented_incumbent_solution) {
    /// This test is covered by try_update_incumbent_arg_solution().
}

/*****************************************************************************/
TEST(TestIncumbentHolder, feasible_incumbent_solution) {
    /// This test is covered by try_update_incumbent_arg_solution().
}

/*****************************************************************************/
TEST(TestIncumbentHolder, local_augmented_incumbent_score) {
    /// This test is covered by try_update_incumbent_arg_solution().
}

/*****************************************************************************/
TEST(TestIncumbentHolder, global_augmented_incumbent_score) {
    /// This test is covered by try_update_incumbent_arg_solution().
}

/*****************************************************************************/
TEST(TestIncumbentHolder, feasible_incumbent_score) {
    /// This test is covered by try_update_incumbent_arg_solution().
}

/*****************************************************************************/
TEST(TestIncumbentHolder, incumbent_sparse_solution_and_variables) {
    solution::IncumbentHolder<int, double> incumbent_holder;
    model::Model<int, double>              model;

    auto& x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("g", x(0) + x(1) <= 1);
    model.minimize(x(0) + x(1));
    model.builder().update_derived_components(true, false, 1);

    x(0) = 1;
    x(1) = 0;
    model.updater().update();

    solution::SolutionScore score;
    score.is_feasible                = true;
    score.objective                  = 1.0;
    score.local_augmented_objective  = 1.0;
    score.global_augmented_objective = 1.0;
    incumbent_holder.try_update_incumbent(&model, score);

    EXPECT_EQ(2u,
              incumbent_holder.local_augmented_incumbent_variables().size());
    EXPECT_EQ(1, incumbent_holder.local_augmented_incumbent_variables()[0]);
    EXPECT_EQ(0, incumbent_holder.local_augmented_incumbent_variables()[1]);

    EXPECT_EQ(2u, incumbent_holder.feasible_incumbent_variables().size());
    EXPECT_EQ(1, incumbent_holder.feasible_incumbent_variables()[0]);
    EXPECT_EQ(0, incumbent_holder.feasible_incumbent_variables()[1]);

    auto sparse = incumbent_holder.feasible_incumbent_sparse_solution();
    EXPECT_TRUE(sparse.is_feasible);
    EXPECT_DOUBLE_EQ(1.0, sparse.objective);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
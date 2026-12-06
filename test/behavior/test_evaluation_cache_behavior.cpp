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
class TestEvaluationCacheBehavior : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestEvaluationCacheBehavior, consistency_between_cached_and_uncached) {
    auto build_and_solve = [](const bool a_CACHE_ENABLED) {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 4, 0, 1);
        auto& y = model.create_variables("y", 4, 0, 5);

        model.create_constraint("c1", x(0) + x(1) + y(0) <= 4);
        model.create_constraint("c2", x(2) + x(3) + y(1) >= 2);
        model.create_constraint("c3", y(2) + y(3) <= 6);

        model.minimize(3 * x(0) + 2 * x(1) - x(2) + x(3) + 2 * y(0) - y(1) +
                       y(2) + 2 * y(3));

        option::Option option;
        option.local_search.is_enabled = false;
        option.neighborhood.improvability_screening_mode =
            option::improvability_screening_mode::Off;
        option.tabu_search.iteration_max                = 50;
        option.tabu_search.time_max                     = 5.0;
        option.general.seed                             = 0;
        option.evaluation_cache.is_enabled              = a_CACHE_ENABLED;
        option.evaluation_cache.survival_rate_threshold = 0.50;
        option.output.verbose                           = option::verbose::Off;

        solver::Solver<int, double> solver(&model, option);
        auto                        result = solver.solve();
        if (a_CACHE_ENABLED) {
            EXPECT_TRUE(model.neighborhood().evaluation_cache().is_enabled());
            EXPECT_GT(model.neighborhood().evaluation_cache().cache_accesses(),
                      0);
            EXPECT_GT(model.neighborhood().evaluation_cache().cache_hits(), 0);
            EXPECT_GT(model.neighborhood().evaluation_cache().cache_hit_rate(),
                      0.0);
            EXPECT_EQ(result.status.evaluation_cache_hits,
                      model.neighborhood().evaluation_cache().cache_hits());
            EXPECT_EQ(result.status.evaluation_cache_misses,
                      model.neighborhood().evaluation_cache().cache_misses());
            EXPECT_DOUBLE_EQ(
                result.status.evaluation_cache_hit_rate,
                model.neighborhood().evaluation_cache().cache_hit_rate());
        }
        return result;
    };

    auto result_cached   = build_and_solve(true);
    auto result_uncached = build_and_solve(false);

    EXPECT_TRUE(result_cached.solution.is_feasible());
    EXPECT_TRUE(result_uncached.solution.is_feasible());
    EXPECT_NEAR(result_cached.solution.objective(),
                result_uncached.solution.objective(), constant::EPSILON);
}

/*****************************************************************************/
TEST_F(TestEvaluationCacheBehavior, local_search_and_tabu_search_interaction) {
    model::Model<int, double> model;

    // 4 independent pairs of binary variables
    auto& x = model.create_variables("x", 8, 0, 1);

    model.create_constraint("c0", 2 * x(0) + x(1) <= 2);
    model.create_constraint("c1", 2 * x(2) + x(3) <= 2);
    model.create_constraint("c2", 2 * x(4) + x(5) <= 2);
    model.create_constraint("c3", 2 * x(6) + x(7) <= 2);
    model.create_constraint("c_coupling", x(0) + x(2) + x(4) + x(6) <= 2);

    // Minimize -x(0) - x(2) - x(4) - x(6)
    model.minimize(-x(0) - x(2) - x(4) - x(6));

    option::Option option;
    option.preprocess.is_enabled_presolve           = false;
    option.local_search.is_enabled                  = true;
    option.local_search.iteration_max               = 10;
    option.tabu_search.iteration_max                = 10;
    option.tabu_search.time_max                     = 5.0;
    option.general.seed                             = 0;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.50;
    option.output.verbose                           = option::verbose::Off;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_DOUBLE_EQ(-2.0, result.solution.objective());
    EXPECT_GT(model.neighborhood().evaluation_cache().cache_accesses(), 0);
}

/*****************************************************************************/
TEST_F(TestEvaluationCacheBehavior, dense_variable_screening_and_fallback) {
    model::Model<int, double> model;

    // Create a dense clique constraint connecting 20 binary variables
    constexpr int NUMBER_OF_VARIABLES = 20;
    auto&         x = model.create_variables("x", NUMBER_OF_VARIABLES, 0, 1);

    auto& expression = model.create_expression("expression", x.sum());
    model.create_constraint("c_dense", expression == 10);
    model.minimize(expression);

    option::Option option;
    option.preprocess.is_enabled_presolve = false;
    option.evaluation_cache.is_enabled    = true;
    // Default survival threshold is 0.85; clique of 20 has survival 0.05
    option.evaluation_cache.survival_rate_threshold = 0.85;
    option.tabu_search.iteration_max                = 5;
    option.tabu_search.time_max                     = 5.0;
    option.general.seed                             = 0;
    option.output.verbose                           = option::verbose::Off;

    solver::Solver<int, double> solver(&model, option);
    auto                        result = solver.solve();

    // Cache should be automatically disabled due to screening
    EXPECT_FALSE(model.neighborhood().evaluation_cache().is_enabled());
    EXPECT_EQ(evaluation_cache::EvaluationCacheDisabledReason::
                  SingleConstraintScreening,
              model.neighborhood().evaluation_cache().disabled_reason());
    EXPECT_NE(
        "", model.neighborhood().evaluation_cache().disabled_reason_message());
    EXPECT_TRUE(result.solution.is_feasible());
}

/*****************************************************************************/
TEST_F(TestEvaluationCacheBehavior, selection_constraint_consistency) {
    auto build_and_solve = [](const bool a_CACHE_ENABLED) {
        model::Model<int, double> model;

        auto& s1 = model.create_variables("s1", 3, 0, 1);
        auto& s2 = model.create_variables("s2", 3, 0, 1);
        auto& y  = model.create_variables("y", 2, 0, 10);

        model.create_constraint("selection_1", s1(0) + s1(1) + s1(2) == 1);
        model.create_constraint("selection_2", s2(0) + s2(1) + s2(2) == 1);
        model.create_constraint("coupling_1",
                                2 * s1(0) + 3 * s1(1) + y(0) >= 3);
        model.create_constraint("coupling_2",
                                3 * s2(0) + 2 * s2(2) + y(1) <= 8);

        model.minimize(4 * s1(0) + 2 * s1(1) + s1(2) + 2 * s2(0) + 3 * s2(1) +
                       s2(2) + y(0) + 2 * y(1));

        option::Option option;
        option.local_search.is_enabled = false;
        option.neighborhood.improvability_screening_mode =
            option::improvability_screening_mode::Off;
        option.tabu_search.iteration_max                = 30;
        option.tabu_search.time_max                     = 5.0;
        option.general.seed                             = 0;
        option.evaluation_cache.is_enabled              = a_CACHE_ENABLED;
        option.evaluation_cache.survival_rate_threshold = 0.50;
        option.output.verbose                           = option::verbose::Off;

        solver::Solver<int, double> solver(&model, option);
        auto                        result = solver.solve();
        if (a_CACHE_ENABLED) {
            EXPECT_TRUE(model.neighborhood().evaluation_cache().is_enabled());
            EXPECT_GT(model.neighborhood().evaluation_cache().cache_accesses(),
                      0);
            EXPECT_GT(model.neighborhood().evaluation_cache().cache_hits(), 0);
        }
        return result;
    };

    auto result_cached   = build_and_solve(true);
    auto result_uncached = build_and_solve(false);

    EXPECT_TRUE(result_cached.solution.is_feasible());
    EXPECT_TRUE(result_uncached.solution.is_feasible());
    EXPECT_NEAR(result_cached.solution.objective(),
                result_uncached.solution.objective(), constant::EPSILON);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

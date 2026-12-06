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
class TestEvaluationCache : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestEvaluationCache, constructor) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, initialize) {
    evaluation_cache::EvaluationCache<int, double> cache;
    EXPECT_FALSE(cache.is_enabled());
    EXPECT_EQ(0, cache.number_of_moves());
    EXPECT_EQ(0, cache.cache_hits());
    EXPECT_EQ(0, cache.cache_misses());
    EXPECT_EQ(0, cache.cache_accesses());
    EXPECT_DOUBLE_EQ(0.0, cache.cache_hit_rate());

    cache.initialize();
    EXPECT_EQ(0, cache.number_of_moves());
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, setup) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 3, 0, 1);
    auto& y = model.create_variables("y", 2, 0, 10);
    auto& s = model.create_variables("s", 3, 0, 1);

    model.create_constraint("c1", x(0) + y(0) <= 5);
    model.create_constraint("c2", x(1) + y(1) <= 5);
    model.create_constraint("cs", s.selection());
    model.minimize(x(0) + y(0) + s(0));

    option::Option option;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.50;
    option.neighborhood.is_enabled_chain_move       = false;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);
    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.run(option::selection_mode::Defined, false, false, 1);
    model.builder().update_derived_components(false, false, 1);
    model.neighborhood().setup(&model, option);

    auto& cache = model.neighborhood().evaluation_cache();
    EXPECT_TRUE(cache.is_enabled());
    // 3 binary moves + 4 * 2 integer moves = 11 univariable moves
    // 3 selection bivariable moves
    EXPECT_EQ(14, cache.number_of_moves());
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, is_enabled) {
    /// This test is covered by set_enabled().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, set_enabled) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) <= 1);
    model.minimize(x(0) + x(1));

    option::Option option;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.50;
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);
    model.neighborhood().setup(&model, option);

    auto& cache = model.neighborhood().evaluation_cache();
    EXPECT_TRUE(cache.is_enabled());
    cache.set_enabled(false);
    EXPECT_FALSE(cache.is_enabled());
    cache.set_enabled(true);
    EXPECT_TRUE(cache.is_enabled());
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, disable) {
    evaluation_cache::EvaluationCache<int, double> cache;
    cache.disable(evaluation_cache::EvaluationCacheDisabledReason::UserDisabled,
                  "Manual Detail");
    EXPECT_FALSE(cache.is_enabled());
    EXPECT_EQ(evaluation_cache::EvaluationCacheDisabledReason::UserDisabled,
              cache.disabled_reason());
    EXPECT_EQ("Manual Detail", cache.disabled_reason_detail());
    EXPECT_EQ("User Disabled (Manual Detail)", cache.disabled_reason_message());
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, disabled_reason) {
    /// This test is covered by disable().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, disabled_reason_detail) {
    /// This test is covered by disable().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, disabled_reason_message) {
    /// This test is covered by disable().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, setup_cache_parameters) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) <= 1);
    model.minimize(x(0) + x(1));

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    option::Option option;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.50;
    model.neighborhood().setup(&model, option);

    auto& cache = model.neighborhood().evaluation_cache();

    // Disable via setup_cache_parameters (OptionDisabled)
    cache.setup_cache_parameters(false, 1000, 0.5, 0.5, 0.5, false, 1);
    EXPECT_FALSE(cache.is_enabled());
    EXPECT_EQ(evaluation_cache::EvaluationCacheDisabledReason::OptionDisabled,
              cache.disabled_reason());
    EXPECT_EQ("Option Disabled", cache.disabled_reason_message());

    // LowSurvivalRate via setup_cache_parameters on an enabled cache
    model.neighborhood().setup(&model, option);
    EXPECT_TRUE(cache.is_enabled());
    cache.setup_cache_parameters(true, 1000, 0.99, 0.99, 0.5, false, 1);
    EXPECT_FALSE(cache.is_enabled());
    EXPECT_EQ(evaluation_cache::EvaluationCacheDisabledReason::LowSurvivalRate,
              cache.disabled_reason());

    // SingleConstraintScreening (1 constraint with 4 variables -> survival
    // 0.25)
    {
        model::Model<int, double> dense_model;
        auto& y = dense_model.create_variables("y", 4, 0, 1);
        dense_model.create_constraint("c", y.sum() <= 2);
        dense_model.minimize(y.sum());
        dense_model.builder().setup_unique_names();
        dense_model.builder().update_derived_components(true, false, 1);

        option::Option strict_option;
        strict_option.evaluation_cache.is_enabled              = true;
        strict_option.evaluation_cache.survival_rate_threshold = 0.90;
        dense_model.neighborhood().setup(&dense_model, strict_option);
        EXPECT_FALSE(
            dense_model.neighborhood().evaluation_cache().is_enabled());
        EXPECT_EQ(
            evaluation_cache::EvaluationCacheDisabledReason::
                SingleConstraintScreening,
            dense_model.neighborhood().evaluation_cache().disabled_reason());
    }

    // DegreeLowerBoundScreening (2 disjoint pairs: single constraint has
    // 2*1=2 pairs <= max_edge_count=2, degree lower bound = 4 > 2)
    {
        model::Model<int, double> pair_model;
        auto&                     z = pair_model.create_variables("z", 4, 0, 1);
        pair_model.create_constraint("c0", z(0) + z(1) <= 1);
        pair_model.create_constraint("c1", z(2) + z(3) <= 1);
        pair_model.minimize(z.sum());
        pair_model.builder().setup_unique_names();
        pair_model.builder().update_derived_components(true, false, 1);

        option::Option edge_option;
        edge_option.evaluation_cache.is_enabled              = true;
        edge_option.evaluation_cache.max_edge_count          = 2;
        edge_option.evaluation_cache.survival_rate_threshold = 0.01;
        pair_model.neighborhood().setup(&pair_model, edge_option);
        EXPECT_FALSE(pair_model.neighborhood().evaluation_cache().is_enabled());
        EXPECT_EQ(
            evaluation_cache::EvaluationCacheDisabledReason::
                DegreeLowerBoundScreening,
            pair_model.neighborhood().evaluation_cache().disabled_reason());
    }
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, setup_bivariable_moves) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 4, 0, 1);
    model.create_constraint("c", x(0) + x(1) <= 1);
    model.minimize(x(0));

    option::Option option;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.50;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);
    model.neighborhood().setup(&model, option);

    auto& cache = model.neighborhood().evaluation_cache();
    EXPECT_TRUE(cache.is_enabled());

    std::vector<neighborhood::Move<int, double>> moves(2);
    moves[0].as_bivariable();
    moves[0].bivariable.alterations[0].first = &x(0);
    moves[0].bivariable.alterations[1].first = &x(1);
    moves[1].as_bivariable();
    moves[1].bivariable.alterations[0].first = &x(2);
    moves[1].bivariable.alterations[1].first = &x(3);

    std::vector<neighborhood::Move<int, double>*> move_ptrs = {&moves[0],
                                                               &moves[1]};
    cache.setup_bivariable_moves(move_ptrs, 50);

    EXPECT_EQ(2, cache.number_of_static_bivariable_moves());
    EXPECT_EQ(50, cache.dynamic_move_capacity());
    EXPECT_GE(moves[0].bivariable.move_index, 0);
    EXPECT_GE(moves[1].bivariable.move_index, 0);
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, reset_cache) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) <= 1);
    model.minimize(x(0) + x(1));

    option::Option option;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.50;
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);
    model.neighborhood().setup(&model, option);

    auto& cache = model.neighborhood().evaluation_cache();
    cache.entry_reference(0).set_cached_iteration(10);
    cache.reset_cache();
    EXPECT_EQ(0, cache.entry_reference(0).cached_iteration);
    EXPECT_FALSE(cache.is_valid(0));
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, is_cachable) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) <= 1);
    model.minimize(x(0) + x(1));

    option::Option option;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.50;
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);
    model.neighborhood().setup(&model, option);

    auto& cache = model.neighborhood().evaluation_cache();
    EXPECT_TRUE(cache.is_cachable(0));
    EXPECT_TRUE(cache.is_cachable(1));
    EXPECT_FALSE(cache.is_cachable(-1));
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, is_valid) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) <= 1);
    model.minimize(x(0) + x(1));

    option::Option option;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.50;
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);
    model.neighborhood().setup(&model, option);

    auto& cache = model.neighborhood().evaluation_cache();
    EXPECT_FALSE(cache.is_valid(-1));
    EXPECT_FALSE(cache.is_valid(100));
    EXPECT_FALSE(cache.is_valid(0));

    cache.entry_reference(0).set_cached_iteration(1);
    EXPECT_TRUE(cache.is_valid(0));

    // Global invalidation
    cache.invalidate_entire_cache(2);
    EXPECT_FALSE(cache.is_valid(0));
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, set_difference) {
    /// This test is covered by entry_reference().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, number_of_moves) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, dynamic_move_capacity) {
    /// This test is covered by setup_bivariable_moves().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, number_of_static_bivariable_moves) {
    /// This test is covered by setup_bivariable_moves().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, register_dynamic_move) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) <= 1);
    model.minimize(x(0) + x(1));

    option::Option option;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.50;
    option.neighborhood.is_enabled_chain_move       = true;
    option.neighborhood.chain_move_capacity         = 1;
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);
    model.neighborhood().setup(&model, option);

    auto& cache = model.neighborhood().evaluation_cache();

    neighborhood::Move<int, double> move1;
    move1.as_bivariable();
    move1.bivariable.alterations[0].first  = &x(0);
    move1.bivariable.alterations[0].second = 1;
    move1.bivariable.alterations[1].first  = &x(1);
    move1.bivariable.alterations[1].second = 0;

    cache.register_dynamic_move(&move1);
    EXPECT_GE(move1.bivariable.move_index, 0);

    // Register second move when capacity = 1: should exceed capacity
    neighborhood::Move<int, double> move2;
    move2.as_bivariable();
    cache.register_dynamic_move(&move2);
    EXPECT_EQ(-1, move2.bivariable.move_index);
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, reset_dynamic_cache) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) <= 1);
    model.minimize(x(0) + x(1));

    option::Option option;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.50;
    option.neighborhood.is_enabled_chain_move       = true;
    option.neighborhood.chain_move_capacity         = 2;
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);
    model.neighborhood().setup(&model, option);

    auto& cache = model.neighborhood().evaluation_cache();

    neighborhood::Move<int, double> move;
    move.as_bivariable();
    move.bivariable.alterations[0].first  = &x(0);
    move.bivariable.alterations[0].second = 1;
    move.bivariable.alterations[1].first  = &x(1);
    move.bivariable.alterations[1].second = 0;

    cache.register_dynamic_move(&move);
    EXPECT_GE(move.bivariable.move_index, 0);

    cache.reset_dynamic_cache();
    // After reset, registering moves starts again from base
    neighborhood::Move<int, double> move_new;
    move_new.as_bivariable();
    move_new.bivariable.alterations[0].first  = &x(0);
    move_new.bivariable.alterations[0].second = 0;
    move_new.bivariable.alterations[1].first  = &x(1);
    move_new.bivariable.alterations[1].second = 1;
    cache.register_dynamic_move(&move_new);
    EXPECT_EQ(move.bivariable.move_index, move_new.bivariable.move_index);
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, reindex_dynamic_moves) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) <= 1);
    model.minimize(x(0) + x(1));

    option::Option option;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.50;
    option.neighborhood.is_enabled_chain_move       = true;
    option.neighborhood.chain_move_capacity         = 2;
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);
    model.neighborhood().setup(&model, option);

    auto& cache = model.neighborhood().evaluation_cache();

    std::vector<neighborhood::Move<int, double>> dynamic_moves(1);
    dynamic_moves[0].as_bivariable();
    dynamic_moves[0].bivariable.alterations[0].first  = &x(0);
    dynamic_moves[0].bivariable.alterations[0].second = 1;
    dynamic_moves[0].bivariable.alterations[1].first  = &x(1);
    dynamic_moves[0].bivariable.alterations[1].second = 0;

    cache.reindex_dynamic_moves(&dynamic_moves);
    EXPECT_GE(dynamic_moves[0].bivariable.move_index, 0);
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, record_cache_access) {
    evaluation_cache::EvaluationCache<int, double> cache;
    cache.record_cache_access(10, 5);
    EXPECT_EQ(10, cache.cache_hits());
    EXPECT_EQ(5, cache.cache_misses());
    EXPECT_EQ(15, cache.cache_accesses());
    EXPECT_NEAR(10.0 / 15.0, cache.cache_hit_rate(), constant::EPSILON);

    cache.reset_hit_statistics();
    EXPECT_EQ(0, cache.cache_hits());
    EXPECT_EQ(0, cache.cache_misses());
    EXPECT_EQ(0, cache.cache_accesses());
    EXPECT_DOUBLE_EQ(0.0, cache.cache_hit_rate());
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, cache_hits) {
    /// This test is covered by record_cache_access().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, cache_misses) {
    /// This test is covered by record_cache_access().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, cache_accesses) {
    /// This test is covered by record_cache_access().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, cache_hit_rate) {
    /// This test is covered by record_cache_access().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, reset_hit_statistics) {
    /// This test is covered by record_cache_access().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, invalidate_entire_cache) {
    /// This test is covered by is_valid().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, invalidate_cache) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 2, 0, 1);
    auto& y = model.create_variables("y", 2, 0, 10);

    model.create_constraint("c1", x(0) + y(0) <= 5);
    model.create_constraint("c2", x(1) + y(1) <= 5);
    model.minimize(x(0) + 2 * x(1) + 3 * y(0) + 4 * y(1));

    option::Option option;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.50;

    model.set_global_penalty_coefficient(10000);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);
    model.neighborhood().setup(&model, option);
    model.updater().update();

    auto& cache = model.neighborhood().evaluation_cache();
    EXPECT_TRUE(cache.is_enabled());

    const int X0_MOVE_INDEX =
        model.neighborhood().binary().moves()[0].move_index();
    const int Y1_MOVE_INDEX =
        model.neighborhood().integer().moves()[4].move_index();

    // Mark x(0) and y(1) valid
    cache.entry_reference(X0_MOVE_INDEX).set_cached_iteration(1);
    cache.entry_reference(Y1_MOVE_INDEX).set_cached_iteration(1);
    EXPECT_TRUE(cache.is_valid(X0_MOVE_INDEX));
    EXPECT_TRUE(cache.is_valid(Y1_MOVE_INDEX));

    // Variable-based invalidation directly (pointer overload)
    cache.invalidate_cache(&x(0), 2);
    EXPECT_FALSE(cache.is_valid(X0_MOVE_INDEX));
    EXPECT_TRUE(cache.is_valid(Y1_MOVE_INDEX));

    // Variable-based invalidation directly (reference overload)
    cache.entry_reference(X0_MOVE_INDEX).set_cached_iteration(2);
    EXPECT_TRUE(cache.is_valid(X0_MOVE_INDEX));
    cache.invalidate_cache(x(0), 3);
    EXPECT_FALSE(cache.is_valid(X0_MOVE_INDEX));
    EXPECT_TRUE(cache.is_valid(Y1_MOVE_INDEX));

    // Univariable move on x(0) invalidates x(0) but NOT independent y(1)
    cache.entry_reference(X0_MOVE_INDEX).set_cached_iteration(3);
    neighborhood::Move<int, double> applied_move_x;
    applied_move_x.is_univariable_move      = true;
    applied_move_x.is_binary_move           = true;
    applied_move_x.univariable.variable_ptr = &x(0);
    applied_move_x.univariable.move_index   = X0_MOVE_INDEX;

    cache.invalidate_cache(applied_move_x, 4);
    EXPECT_FALSE(cache.is_valid(X0_MOVE_INDEX));
    EXPECT_TRUE(cache.is_valid(Y1_MOVE_INDEX));

    // Bivariable move invalidation
    cache.entry_reference(Y1_MOVE_INDEX).set_cached_iteration(4);
    neighborhood::Move<int, double> applied_move_bivariable;
    applied_move_bivariable.is_univariable_move              = false;
    applied_move_bivariable.is_bivariable_move               = true;
    applied_move_bivariable.bivariable.alterations[0].first  = &x(1);
    applied_move_bivariable.bivariable.alterations[0].second = 1;
    applied_move_bivariable.bivariable.alterations[1].first  = &y(1);
    applied_move_bivariable.bivariable.alterations[1].second = 0;

    cache.invalidate_cache(applied_move_bivariable, 5);
    EXPECT_FALSE(cache.is_valid(Y1_MOVE_INDEX));

    // General move invalidation
    cache.entry_reference(X0_MOVE_INDEX).set_cached_iteration(5);
    neighborhood::Move<int, double> applied_move_general;
    applied_move_general.as_general();
    applied_move_general.general.alterations.emplace_back(&x(0), 1);

    cache.invalidate_cache(applied_move_general, 6);
    EXPECT_FALSE(cache.is_valid(X0_MOVE_INDEX));
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, entry_reference) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("c", x(0) + x(1) <= 1);
    model.minimize(x(0) + x(1));

    option::Option option;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.50;
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);
    model.neighborhood().setup(&model, option);

    auto& cache = model.neighborhood().evaluation_cache();
    auto& entry = cache.entry_reference(0);
    entry.set_cached_iteration(42);
    EXPECT_EQ(42, cache.entry_reference(0).cached_iteration);

    solution::EvaluationScoreDiff diff;
    diff.diff_local_augmented_objective  = -3.5;
    diff.diff_global_augmented_objective = -2.5;
    diff.flags = solution::EvaluationScoreDiff::FLAG_OBJECTIVE_IMPROVABLE;

    cache.set_difference(0, diff, 50);
    EXPECT_EQ(50, cache.tag(0).cached_iteration);
    const auto& CONST_CACHE = cache;
    EXPECT_EQ(50, CONST_CACHE.tag(0).cached_iteration);
    EXPECT_DOUBLE_EQ(-3.5, cache.difference(0).diff_local_augmented_objective);
    EXPECT_DOUBLE_EQ(-2.5, cache.difference(0).diff_global_augmented_objective);
    EXPECT_EQ(solution::EvaluationScoreDiff::FLAG_OBJECTIVE_IMPROVABLE,
              cache.difference(0).flags);
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, difference) {
    /// This test is covered by entry_reference().
}

/*****************************************************************************/
TEST_F(TestEvaluationCache, tag) {
    /// This test is covered by entry_reference().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

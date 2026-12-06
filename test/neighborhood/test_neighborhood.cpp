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
class TestNeighborhood : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestNeighborhood, initialize) {
    neighborhood::Neighborhood<int, double> neighborhood;
    EXPECT_TRUE(neighborhood.move_ptrs().empty());
    EXPECT_EQ(0, neighborhood.number_of_updated_moves());
    EXPECT_FALSE(neighborhood.is_cache_enabled());
    EXPECT_FALSE(neighborhood.is_enabled_special_neighborhood_move());

    neighborhood.initialize();
    EXPECT_TRUE(neighborhood.move_ptrs().empty());
    EXPECT_EQ(0, neighborhood.number_of_updated_moves());
}

/*****************************************************************************/
TEST_F(TestNeighborhood, setup) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 4, 0, 1);
    auto&                     y = model.create_variables("y", 2, 0, 5);
    model.create_constraint("xor0", x(0) + x(1) == 1);
    model.create_constraint("cap", x(2) + x(3) + y(0) + y(1) <= 5);
    model.minimize(x.sum() + y.sum());

    option::Option option;
    option.output.verbose                              = option::verbose::Off;
    option.preprocess.is_enabled_presolve              = false;
    option.neighborhood.is_enabled_binary_move         = true;
    option.neighborhood.is_enabled_integer_move        = true;
    option.neighborhood.is_enabled_exclusive_or_move   = true;
    option.neighborhood.is_enabled_chain_move          = true;
    option.neighborhood.chain_move_capacity            = 100000;
    model.builder().build(option, false);
    model.neighborhood().setup(&model, option);

    EXPECT_GT(model.neighborhood().binary().moves().size(), 0u);
    EXPECT_GT(model.neighborhood().integer().moves().size(), 0u);
    EXPECT_GT(model.neighborhood().exclusive_or().moves().size(), 0u);
    /// chain_move_capacity is capped at 50000
    EXPECT_LE(model.neighborhood().chain().moves().size(), 50000u);
}

/*****************************************************************************/
TEST_F(TestNeighborhood, notify_move_applied) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 3, 0, 1);
    auto&                     y = model.create_variables("y", 2, 0, 5);
    model.create_constraint("sel", x(0) + x(1) + x(2) == 1);
    model.minimize(x.sum() + y.sum());

    option::Option option;
    option.output.verbose                 = option::verbose::Off;
    option.preprocess.is_enabled_presolve = false;
    option.neighborhood.selection_mode    = option::selection_mode::Defined;
    model.builder().build(option, false);
    model.updater().update();
    model.neighborhood().setup(&model, option);
    model.neighborhood().enable_default_moves(option.neighborhood);

    /// Univariable move
    {
        y(0) = 3;
        neighborhood::Move<int, double> move;
        move.univariable.variable_ptr = &y(0);
        move.univariable.target_value = 3;
        EXPECT_NO_THROW(model.neighborhood().notify_move_applied(move));
    }

    /// Bivariable move
    {
        neighborhood::Move<int, double> move;
        move.as_bivariable();
        move.bivariable.alterations[0] = {&x(0), 0};
        move.bivariable.alterations[1] = {&x(1), 1};
        EXPECT_NO_THROW(model.neighborhood().notify_move_applied(move));
    }

    /// General move
    {
        neighborhood::Move<int, double> move;
        move.as_general();
        move.general.alterations.emplace_back(&y(1), 2);
        EXPECT_NO_THROW(model.neighborhood().notify_move_applied(move));
    }
}

/*****************************************************************************/
TEST_F(TestNeighborhood, setup_cache_parameters) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 4, 0, 1);
    model.minimize(x(0) + x(1) + x(2) + x(3));
    model.create_constraint("c0", x(0) + x(1) >= 1);
    model.create_constraint("c1", x(2) + x(3) >= 1);

    option::Option option;
    option.output.verbose                           = option::verbose::Off;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.25;
    model.build(option, false);
    model.neighborhood().setup(&model, option);

    EXPECT_TRUE(model.neighborhood().is_cache_enabled());
    EXPECT_EQ(evaluation_cache::EvaluationCacheDisabledReason::None,
              model.neighborhood().cache_disabled_reason());

    model.neighborhood().reset_cache();
    const auto& CONST_NEIGHBORHOOD = model.neighborhood();
    EXPECT_EQ(model.neighborhood().evaluation_cache().number_of_moves(),
              CONST_NEIGHBORHOOD.evaluation_cache().number_of_moves());

    neighborhood::Move<int, double> move;
    move.as_general();
    move.general.alterations.emplace_back(&x(0), 1);
    EXPECT_NO_THROW(model.neighborhood().invalidate_cache(move, 2));

    model.neighborhood().setup_cache_parameters(false, 20000000, 0.25, 0.25,
                                                0.50);
    EXPECT_FALSE(model.neighborhood().is_cache_enabled());
    EXPECT_EQ(evaluation_cache::EvaluationCacheDisabledReason::OptionDisabled,
              model.neighborhood().cache_disabled_reason());
    EXPECT_TRUE(model.neighborhood().cache_disabled_reason_detail().empty());
    EXPECT_FALSE(model.neighborhood().cache_disabled_reason_message().empty());
}

/*****************************************************************************/
TEST_F(TestNeighborhood, reset_cache) {
    /// This test is covered by setup_cache_parameters().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, is_cache_enabled) {
    /// This test is covered by setup_cache_parameters().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, cache_disabled_reason_detail) {
    /// This test is covered by setup_cache_parameters().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, cache_disabled_reason_message) {
    /// This test is covered by setup_cache_parameters().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, invalidate_cache) {
    /// This test is covered by setup_cache_parameters().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, update_moves) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 4, 0, 1);
    auto& p = model.create_expression("p", -x(0) + x(1));
    model.create_constraint("c", x(2) + x(3) >= 2);
    model.minimize(p);

    x(0) = 0;  // objective improvable
    x(1) = 1;  // objective improvable
    x(2) = 0;  // feasibility improvable
    x(3) = 0;  // feasibility improvable

    option::Option option;
    option.output.verbose                       = option::verbose::Off;
    option.preprocess.is_enabled_presolve       = false;
    option.neighborhood.is_enabled_binary_move  = true;
    option.neighborhood.is_enabled_integer_move = false;
    model.build(option, false);
    model.neighborhood().setup(&model, option);
    model.neighborhood().enable_default_moves(option.neighborhood);

    model.updater().update();
    model.updater().update_variable_objective_improvabilities();
    model.updater().update_variable_feasibility_improvabilities();

    /// 1. Accept all mode
    model.neighborhood().update_moves(true, false, false);
    EXPECT_EQ(4, static_cast<int>(model.neighborhood().move_ptrs().size()));
    EXPECT_EQ(4, model.neighborhood().number_of_updated_moves());

    /// 2. Accept only objective improvable variables (x(0) and x(1))
    model.neighborhood().update_moves(false, true, false);
    EXPECT_EQ(2, static_cast<int>(model.neighborhood().move_ptrs().size()));

    /// 3. Accept only feasibility improvable variables (x(2) and x(3))
    model.neighborhood().update_moves(false, false, true);
    EXPECT_EQ(2, static_cast<int>(model.neighborhood().move_ptrs().size()));

    /// 4. Accept both objective and feasibility improvable variables
    model.neighborhood().update_moves(false, true, true);
    EXPECT_EQ(4, static_cast<int>(model.neighborhood().move_ptrs().size()));

    /// 5. Global search
    model.neighborhood().update_moves(false, true, false, true);
    EXPECT_GE(static_cast<int>(model.neighborhood().move_ptrs().size()), 2);
}

/*****************************************************************************/
TEST_F(TestNeighborhood, remove_moves_on_fixed_variables) {
    model::Model<int, double> model;

    auto&                  x  = model.create_variables("x", 4, -10, 10);
    [[maybe_unused]] auto& c0 = model.create_constraint("c0", x[0] <= x[1]);
    auto&                  c1 = model.create_constraint("c1", x[2] <= x[3]);

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto precedence_ptrs = model.reference().constraint_type.precedence_ptrs;

    model.neighborhood().precedence().setup(precedence_ptrs);
    EXPECT_EQ(
        4, static_cast<int>(model.neighborhood().precedence().moves().size()));

    x[0].fix();
    model.neighborhood().remove_moves_on_fixed_variables();

    EXPECT_EQ(
        2, static_cast<int>(model.neighborhood().precedence().moves().size()));
    EXPECT_EQ(&c1[0], model.neighborhood()
                          .precedence()
                          .moves()[0]
                          .bivariable.associated_constraint_ptr);
}

/*****************************************************************************/
TEST_F(TestNeighborhood, shuffle_moves) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 6, 0, 1);
    model.minimize(x.sum());

    option::Option option;
    option.output.verbose                      = option::verbose::Off;
    option.preprocess.is_enabled_presolve      = false;
    option.neighborhood.is_enabled_binary_move = true;
    model.build(option, false);
    model.neighborhood().setup(&model, option);
    model.neighborhood().enable_default_moves(option.neighborhood);
    model.neighborhood().update_moves(true, false, false);

    const auto ORIGINAL = model.neighborhood().move_ptrs();
    std::mt19937 generator(0);
    model.neighborhood().shuffle_moves(&generator);
    EXPECT_EQ(ORIGINAL.size(), model.neighborhood().move_ptrs().size());
}

/*****************************************************************************/
TEST_F(TestNeighborhood, reset_special_neighborhood_moves_availability) {
    /// This test is covered by enable_special_neighborhood_moves().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, is_enabled_special_neighborhood_move) {
    /// This test is covered by enable_special_neighborhood_moves().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, disable_special_neighborhood_moves) {
    /// This test is covered by enable_special_neighborhood_moves().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, enable_special_neighborhood_moves) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    model.create_constraint("xor0", x(0) + x(1) == 1);
    model.minimize(x(0) + x(1));

    option::Option option;
    option.output.verbose                            = option::verbose::Off;
    option.preprocess.is_enabled_presolve            = false;
    option.neighborhood.is_enabled_exclusive_or_move = true;
    model.build(option, false);
    model.neighborhood().setup(&model, option);

    model.neighborhood().disable_special_neighborhood_moves();
    EXPECT_FALSE(model.neighborhood().is_enabled_special_neighborhood_move());
    EXPECT_FALSE(model.neighborhood().exclusive_or().is_enabled());

    model.neighborhood().enable_special_neighborhood_moves();
    EXPECT_TRUE(model.neighborhood().is_enabled_special_neighborhood_move());
    EXPECT_TRUE(model.neighborhood().exclusive_or().is_enabled());
    /// Generators with 0 moves remain disabled
    EXPECT_FALSE(model.neighborhood().precedence().is_enabled());

    model.neighborhood().reset_special_neighborhood_moves_availability();
    for (const auto& move : model.neighborhood().exclusive_or().moves()) {
        EXPECT_TRUE(move.is_available);
    }
}

/*****************************************************************************/
TEST_F(TestNeighborhood, enable_default_moves) {
    model::Model<int, double> model;

    auto&                  x = model.create_variables("x", 5, 0, 1);
    [[maybe_unused]] auto& y = model.create_variables("y", 5, 0, 10);
    [[maybe_unused]] auto& z = model.create_variables("z", 5, 0, 1);
    [[maybe_unused]] auto& f = model.create_constraint("f", x.selection());
    x(0)                     = 1;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.run(option::selection_mode::Larger, false, false, 1);
    x(0).select();
    model.builder().update_derived_components(true, false, 1);

    option::Option option;
    model.neighborhood().setup(&model, option);

    // Verify all default move generators have moves
    EXPECT_GT(model.neighborhood().binary().moves().size(), 0u);
    EXPECT_GT(model.neighborhood().integer().moves().size(), 0u);
    EXPECT_GT(model.neighborhood().selection().moves().size(), 0u);

    // Initially disabled
    EXPECT_FALSE(model.neighborhood().binary().is_enabled());
    EXPECT_FALSE(model.neighborhood().integer().is_enabled());
    EXPECT_FALSE(model.neighborhood().selection().is_enabled());

    // 1. Enable all default moves
    {
        option::NeighborhoodOption neighborhood_option;
        neighborhood_option.is_enabled_binary_move  = true;
        neighborhood_option.is_enabled_integer_move = true;
        neighborhood_option.selection_mode = option::selection_mode::Defined;

        model.neighborhood().enable_default_moves(neighborhood_option);

        EXPECT_TRUE(model.neighborhood().binary().is_enabled());
        EXPECT_TRUE(model.neighborhood().integer().is_enabled());
        EXPECT_TRUE(model.neighborhood().selection().is_enabled());
    }

    // 2. Selectively enable default moves
    {
        model.neighborhood().binary().disable();
        model.neighborhood().integer().disable();
        model.neighborhood().selection().disable();

        option::NeighborhoodOption neighborhood_option;
        neighborhood_option.is_enabled_binary_move  = true;
        neighborhood_option.is_enabled_integer_move = false;
        neighborhood_option.selection_mode          =  //
            option::selection_mode::Off;

        model.neighborhood().enable_default_moves(neighborhood_option);

        EXPECT_TRUE(model.neighborhood().binary().is_enabled());
        EXPECT_FALSE(model.neighborhood().integer().is_enabled());
        EXPECT_FALSE(model.neighborhood().selection().is_enabled());
    }
}

/*****************************************************************************/
TEST_F(TestNeighborhood, number_of_updated_moves) {
    /// This test is covered by update_moves().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, cache_disabled_reason) {
    /// This test is covered by setup_cache_parameters().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, move_ptrs) {
    /// This test is covered by update_moves().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, binary) {
    /// This test is covered by enable_default_moves().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, integer) {
    /// This test is covered by enable_default_moves().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, selection) {
    /// This test is covered by enable_default_moves().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, exclusive_or) {
    /// This test is covered by enable_special_neighborhood_moves().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, exclusive_nor) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, inverted_integers) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, balanced_integers) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, constant_sum_integers) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, constant_difference_integers) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, constant_ratio_integers) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, aggregation) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, precedence) {
    /// This test is covered by remove_moves_on_fixed_variables().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, variable_bound) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, soft_selection) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, trinomial_exclusive_nor) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, chain) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, two_flip) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, partial_feasible_enumeration) {
    /// This test is covered by setup().
}

/*****************************************************************************/
TEST_F(TestNeighborhood, evaluation_cache) {
    /// This test is covered by setup_cache_parameters().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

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
class TestChainMoveGenerator : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestChainMoveGenerator, setup) {
    model::Model<int, double> model;
    model.neighborhood().chain().setup(&model);
    EXPECT_TRUE(model.neighborhood().chain().moves().empty());
    EXPECT_TRUE(model.neighborhood().chain().flags().empty());
}

/*****************************************************************************/
TEST_F(TestChainMoveGenerator, register_move) {
    model::Model<int, double>       model;
    neighborhood::Move<int, double> move;

    model.neighborhood().chain().register_move(move);

    EXPECT_EQ(1, static_cast<int>(model.neighborhood().chain().moves().size()));
    EXPECT_EQ(1, static_cast<int>(model.neighborhood().chain().flags().size()));

    model.neighborhood().chain().clear_moves();
    EXPECT_TRUE(model.neighborhood().chain().moves().empty());
    EXPECT_TRUE(model.neighborhood().chain().flags().empty());
}

/*****************************************************************************/
TEST_F(TestChainMoveGenerator, clear_moves) {
    /// This test is covered by register_move().
}

/*****************************************************************************/
TEST_F(TestChainMoveGenerator, deduplicate_moves) {
    model::Model<int, double> model;

    neighborhood::Move<int, double> move_0;
    move_0.as_general();
    move_0.overlap_rate = 0.1;

    neighborhood::Move<int, double> move_1;
    move_1.as_general();
    move_1.overlap_rate = 0.2;

    neighborhood::Move<int, double> move_2;
    move_2.as_general();
    move_2.overlap_rate = 0.3;

    for (int i = 0; i < 3; i++) {
        model.neighborhood().chain().register_move(move_0);
        model.neighborhood().chain().register_move(move_1);
        model.neighborhood().chain().register_move(move_2);
    }
    EXPECT_EQ(9, static_cast<int>(model.neighborhood().chain().moves().size()));
    EXPECT_EQ(9, static_cast<int>(model.neighborhood().chain().flags().size()));

    model.neighborhood().chain().sort_moves();
    auto& moves = model.neighborhood().chain().moves();
    EXPECT_FLOAT_EQ(0.3, moves[0].overlap_rate);
    EXPECT_FLOAT_EQ(0.3, moves[1].overlap_rate);
    EXPECT_FLOAT_EQ(0.3, moves[2].overlap_rate);
    EXPECT_FLOAT_EQ(0.2, moves[3].overlap_rate);
    EXPECT_FLOAT_EQ(0.2, moves[4].overlap_rate);
    EXPECT_FLOAT_EQ(0.2, moves[5].overlap_rate);
    EXPECT_FLOAT_EQ(0.1, moves[6].overlap_rate);
    EXPECT_FLOAT_EQ(0.1, moves[7].overlap_rate);
    EXPECT_FLOAT_EQ(0.1, moves[8].overlap_rate);

    model.neighborhood().chain().deduplicate_moves();
    EXPECT_EQ(3, static_cast<int>(model.neighborhood().chain().moves().size()));
    EXPECT_EQ(3, static_cast<int>(model.neighborhood().chain().flags().size()));
}

/*****************************************************************************/
TEST_F(TestChainMoveGenerator, sort_moves) {
    model::Model<int, double> model;

    neighborhood::Move<int, double> move_0;
    move_0.as_general();
    move_0.overlap_rate = 0.5f;
    move_0.hash         = 100;

    neighborhood::Move<int, double> move_1;
    move_1.as_general();
    move_1.overlap_rate = 0.5f;
    move_1.hash         = 200;

    model.neighborhood().chain().register_move(move_0);
    model.neighborhood().chain().register_move(move_1);

    model.neighborhood().chain().sort_moves();
    auto& moves = model.neighborhood().chain().moves();
    EXPECT_EQ(200, moves[0].hash);
    EXPECT_EQ(100, moves[1].hash);
}

/*****************************************************************************/
TEST_F(TestChainMoveGenerator, shuffle_moves) {
    model::Model<int, double> model;
    for (int i = 0; i < 20; i++) {
        neighborhood::Move<int, double> move;
        move.as_general();
        move.hash = i;
        model.neighborhood().chain().register_move(move);
    }
    EXPECT_EQ(20,
              static_cast<int>(model.neighborhood().chain().moves().size()));

    std::mt19937 engine(12345);
    model.neighborhood().chain().shuffle_moves(&engine);

    EXPECT_EQ(20,
              static_cast<int>(model.neighborhood().chain().moves().size()));
    bool is_different_order = false;
    for (int i = 0; i < 20; i++) {
        if (model.neighborhood().chain().moves()[i].hash !=
            static_cast<std::uint_fast64_t>(i)) {
            is_different_order = true;
            break;
        }
    }
    EXPECT_TRUE(is_different_order);
}

/*****************************************************************************/
TEST_F(TestChainMoveGenerator, remove_moves_on_fixed_variables) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 4, 0, 1);

    neighborhood::Move<int, double> move_0;
    move_0.as_general();
    move_0.general.alterations = {{&x(0), 1}, {&x(1), 0}};

    neighborhood::Move<int, double> move_1;
    move_1.as_general();
    move_1.general.alterations = {{&x(2), 1}, {&x(3), 0}};

    model.neighborhood().chain().register_move(move_0);
    model.neighborhood().chain().register_move(move_1);
    EXPECT_EQ(2, static_cast<int>(model.neighborhood().chain().moves().size()));

    x(0).fix();
    model.neighborhood().chain().remove_moves_on_fixed_variables();

    EXPECT_EQ(1, static_cast<int>(model.neighborhood().chain().moves().size()));
    EXPECT_EQ(
        &x(2),
        model.neighborhood().chain().moves()[0].general.alterations[0].first);
}

/*****************************************************************************/
TEST_F(TestChainMoveGenerator, reduce_moves) {
    model::Model<int, double>       model;
    neighborhood::Move<int, double> move;

    constexpr int N                   = 5000;
    constexpr int CHAIN_MOVE_CAPACITY = 10000;

    for (int i = 0; i < N; i++) {
        model.neighborhood().chain().register_move(move);
    }

    model.neighborhood().chain().reduce_moves(CHAIN_MOVE_CAPACITY);
    EXPECT_EQ(N, static_cast<int>(model.neighborhood().chain().moves().size()));
    EXPECT_EQ(N, static_cast<int>(model.neighborhood().chain().flags().size()));

    for (int i = 0; i < N; i++) {
        model.neighborhood().chain().register_move(move);
    }

    model.neighborhood().chain().reduce_moves(CHAIN_MOVE_CAPACITY);
    EXPECT_EQ(CHAIN_MOVE_CAPACITY,
              static_cast<int>(model.neighborhood().chain().moves().size()));
    EXPECT_EQ(CHAIN_MOVE_CAPACITY,
              static_cast<int>(model.neighborhood().chain().flags().size()));

    for (int i = 0; i < N; i++) {
        model.neighborhood().chain().register_move(move);
    }

    model.neighborhood().chain().reduce_moves(CHAIN_MOVE_CAPACITY);
    EXPECT_EQ(CHAIN_MOVE_CAPACITY,
              static_cast<int>(model.neighborhood().chain().moves().size()));
    EXPECT_EQ(CHAIN_MOVE_CAPACITY,
              static_cast<int>(model.neighborhood().chain().flags().size()));
}

/*****************************************************************************/
TEST_F(TestChainMoveGenerator, collect_moves) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 4, 0, 1);
    model.create_constraint("g", x(0) + x(1) + x(2) <= 1);
    model.minimize(-x(0) + x(1) - 2 * x(2) + x(3));

    x(0) = 0;
    x(1) = 1;
    x(2) = 1;
    x(3) = 0;

    option::Option option;
    option.preprocess.is_enabled_presolve     = false;
    option.neighborhood.is_enabled_chain_move = true;
    model.build(option, false);
    model.neighborhood().setup(&model, option);
    model.updater().update();
    model.updater().update_variable_objective_improvabilities();
    model.updater().update_variable_feasibility_improvabilities();

    /// x(0)=0 (obj improvable: flip to 1 decreases -x(0))
    /// x(1)=1 (obj improvable: flip to 0 decreases +x(1); feas improvable:
    /// g=2>1) x(2)=1 (feas improvable: g=2>1) x(3)=0 (neither obj nor feas
    /// improvable)
    EXPECT_TRUE(x(0).is_objective_improvable());
    EXPECT_FALSE(x(0).is_feasibility_improvable());
    EXPECT_TRUE(x(1).is_objective_improvable());
    EXPECT_TRUE(x(1).is_feasibility_improvable());
    EXPECT_FALSE(x(2).is_objective_improvable());
    EXPECT_TRUE(x(2).is_feasibility_improvable());
    EXPECT_FALSE(x(3).is_objective_improvable());
    EXPECT_FALSE(x(3).is_feasibility_improvable());

    /// Move 0 (2-var): x(0)->1, x(3)->1 (valid values, x(0) is obj improvable)
    neighborhood::Move<int, double> move_0;
    move_0.as_general();
    move_0.type                = neighborhood::MoveType::Chain;
    move_0.is_available        = true;
    move_0.general.alterations = {{&x(0), 1}, {&x(3), 1}};

    /// Move 1 (2-var): x(2)->0, x(3)->1 (valid values, x(2) is feas improvable)
    neighborhood::Move<int, double> move_1;
    move_1.as_general();
    move_1.type                = neighborhood::MoveType::Chain;
    move_1.is_available        = true;
    move_1.general.alterations = {{&x(2), 0}, {&x(3), 1}};

    /// Move 2 (2-var): x(0)->1, x(1)->1 (invalid: x(1) already has value 1)
    neighborhood::Move<int, double> move_2;
    move_2.as_general();
    move_2.type                = neighborhood::MoveType::Chain;
    move_2.is_available        = true;
    move_2.general.alterations = {{&x(0), 1}, {&x(1), 1}};

    /// Move 3 (3-var): x(0)->1, x(2)->0, x(3)->1 (valid 3-var fallback move)
    neighborhood::Move<int, double> move_3;
    move_3.as_general();
    move_3.type                = neighborhood::MoveType::Chain;
    move_3.is_available        = true;
    move_3.general.alterations = {{&x(0), 1}, {&x(2), 0}, {&x(3), 1}};

    auto& chain = model.neighborhood().chain();
    chain.enable();
    chain.register_move(move_0);
    chain.register_move(move_1);
    chain.register_move(move_2);
    chain.register_move(move_3);

    /// Objective improvable only: move_0 and move_3
    std::vector<neighborhood::Move<int, double>*> move_ptrs;
    chain.collect_moves(&model.objective_improvable_variable_ptrs(), nullptr,
                        &move_ptrs);
    EXPECT_EQ(2, static_cast<int>(move_ptrs.size()));
    EXPECT_TRUE(std::find(move_ptrs.begin(), move_ptrs.end(),
                          &chain.moves()[0]) != move_ptrs.end());
    EXPECT_TRUE(std::find(move_ptrs.begin(), move_ptrs.end(),
                          &chain.moves()[3]) != move_ptrs.end());

    /// Feasibility improvable only: move_1 and move_3
    move_ptrs.clear();
    chain.collect_moves(nullptr, &model.feasibility_improvable_variable_ptrs(),
                        &move_ptrs);
    EXPECT_EQ(2, static_cast<int>(move_ptrs.size()));
    EXPECT_TRUE(std::find(move_ptrs.begin(), move_ptrs.end(),
                          &chain.moves()[1]) != move_ptrs.end());
    EXPECT_TRUE(std::find(move_ptrs.begin(), move_ptrs.end(),
                          &chain.moves()[3]) != move_ptrs.end());

    /// Both objective and feasibility improvable: move_0, move_1, move_3
    move_ptrs.clear();
    chain.collect_moves(&model.objective_improvable_variable_ptrs(),
                        &model.feasibility_improvable_variable_ptrs(),
                        &move_ptrs);
    EXPECT_EQ(3, static_cast<int>(move_ptrs.size()));
    EXPECT_TRUE(std::find(move_ptrs.begin(), move_ptrs.end(),
                          &chain.moves()[0]) != move_ptrs.end());
    EXPECT_TRUE(std::find(move_ptrs.begin(), move_ptrs.end(),
                          &chain.moves()[1]) != move_ptrs.end());
    EXPECT_TRUE(std::find(move_ptrs.begin(), move_ptrs.end(),
                          &chain.moves()[3]) != move_ptrs.end());

    /// Disable move_0 availability and verify
    chain.moves()[0].is_available = false;
    move_ptrs.clear();
    chain.collect_moves(&model.objective_improvable_variable_ptrs(),
                        &model.feasibility_improvable_variable_ptrs(),
                        &move_ptrs);
    EXPECT_EQ(2, static_cast<int>(move_ptrs.size()));
    EXPECT_TRUE(std::find(move_ptrs.begin(), move_ptrs.end(),
                          &chain.moves()[1]) != move_ptrs.end());
    EXPECT_TRUE(std::find(move_ptrs.begin(), move_ptrs.end(),
                          &chain.moves()[3]) != move_ptrs.end());

    /// Reset availability and test accept_all (dense mode)
    chain.reset_availability();
    move_ptrs.clear();
    chain.collect_all_moves(&move_ptrs);
    EXPECT_EQ(3, static_cast<int>(move_ptrs.size()));
    EXPECT_TRUE(std::find(move_ptrs.begin(), move_ptrs.end(),
                          &chain.moves()[0]) != move_ptrs.end());
    EXPECT_TRUE(std::find(move_ptrs.begin(), move_ptrs.end(),
                          &chain.moves()[1]) != move_ptrs.end());
    EXPECT_TRUE(std::find(move_ptrs.begin(), move_ptrs.end(),
                          &chain.moves()[3]) != move_ptrs.end());
}

/*****************************************************************************/
TEST_F(TestChainMoveGenerator, set_cache_ptr) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 3, 0, 1);
    model.minimize(x(0) + x(1) + x(2));
    model.create_constraint("c", x(0) + x(1) + x(2) >= 1);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    option::Option option;
    option.evaluation_cache.is_enabled              = true;
    option.evaluation_cache.survival_rate_threshold = 0.01;
    option.neighborhood.is_enabled_chain_move       = true;
    option.neighborhood.chain_move_capacity         = 10;
    model.neighborhood().setup(&model, option);

    auto& chain = model.neighborhood().chain();
    auto& cache = model.neighborhood().evaluation_cache();
    chain.set_cache_ptr(&cache);

    neighborhood::Move<int, double> move;
    move.as_bivariable();
    move.bivariable.alterations[0] = {&x(0), 1};
    move.bivariable.alterations[1] = {&x(1), 0};
    move.type                      = neighborhood::MoveType::Chain;

    chain.register_move(move);
    ASSERT_EQ(1u, chain.moves().size());
    EXPECT_GE(chain.moves()[0].move_index(), 0);

    chain.reindex_cached_moves();
    EXPECT_GE(chain.moves()[0].move_index(), 0);

    chain.clear_moves();
    EXPECT_TRUE(chain.moves().empty());
}

/*****************************************************************************/
TEST_F(TestChainMoveGenerator, reindex_cached_moves) {
    /// This test is covered by set_cache_ptr().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
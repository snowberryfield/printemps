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
class TestTwoFlipMoveGenerator : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestTwoFlipMoveGenerator, setup) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 3, 0, 1);
    model.builder().setup_unique_names();

    std::vector<std::pair<model_component::Variable<int, double>*,
                          model_component::Variable<int, double>*>>
        flippable_variable_pairs;
    flippable_variable_pairs.push_back({&x(0), &x(1)});
    flippable_variable_pairs.push_back({&x(1), &x(2)});

    model.neighborhood().two_flip().setup(flippable_variable_pairs);
    std::vector<neighborhood::Move<int, double>*> move_ptrs;
    model.neighborhood().two_flip().collect_all_moves(&move_ptrs);

    auto& moves = model.neighborhood().two_flip().moves();
    auto& flags = model.neighborhood().two_flip().flags();
    EXPECT_EQ(4, static_cast<int>(moves.size()));
    EXPECT_EQ(4, static_cast<int>(flags.size()));

    EXPECT_TRUE(moves[0].is_special_neighborhood_move);
    EXPECT_EQ(2, static_cast<int>(moves[0].general.alterations.size()));
    EXPECT_EQ(&x(0), moves[0].general.alterations[0].first);
    EXPECT_EQ(1, moves[0].general.alterations[0].second);
    EXPECT_EQ(&x(1), moves[0].general.alterations[1].first);
    EXPECT_EQ(0, moves[0].general.alterations[1].second);
    EXPECT_FALSE(moves[0].is_univariable_move);
    EXPECT_EQ(neighborhood::MoveType::TwoFlip, moves[0].type);

    EXPECT_TRUE(moves[1].is_special_neighborhood_move);
    EXPECT_EQ(2, static_cast<int>(moves[1].general.alterations.size()));
    EXPECT_EQ(&x(0), moves[1].general.alterations[0].first);
    EXPECT_EQ(0, moves[1].general.alterations[0].second);
    EXPECT_EQ(&x(1), moves[1].general.alterations[1].first);
    EXPECT_EQ(1, moves[1].general.alterations[1].second);
    EXPECT_FALSE(moves[1].is_univariable_move);
    EXPECT_EQ(neighborhood::MoveType::TwoFlip, moves[1].type);

    EXPECT_TRUE(moves[2].is_special_neighborhood_move);
    EXPECT_EQ(2, static_cast<int>(moves[2].general.alterations.size()));
    EXPECT_EQ(&x(1), moves[2].general.alterations[0].first);
    EXPECT_EQ(1, moves[2].general.alterations[0].second);
    EXPECT_EQ(&x(2), moves[2].general.alterations[1].first);
    EXPECT_EQ(0, moves[2].general.alterations[1].second);
    EXPECT_FALSE(moves[2].is_univariable_move);
    EXPECT_EQ(neighborhood::MoveType::TwoFlip, moves[2].type);

    EXPECT_TRUE(moves[3].is_special_neighborhood_move);
    EXPECT_EQ(2, static_cast<int>(moves[3].general.alterations.size()));
    EXPECT_EQ(&x(1), moves[3].general.alterations[0].first);
    EXPECT_EQ(0, moves[3].general.alterations[0].second);
    EXPECT_EQ(&x(2), moves[3].general.alterations[1].first);
    EXPECT_EQ(1, moves[3].general.alterations[1].second);
    EXPECT_FALSE(moves[3].is_univariable_move);
    EXPECT_EQ(neighborhood::MoveType::TwoFlip, moves[3].type);
}

/*****************************************************************************/
TEST_F(TestTwoFlipMoveGenerator, remove_moves_on_fixed_variables) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 5, 0, 1);
    model.builder().setup_unique_names();

    std::vector<std::pair<model_component::Variable<int, double>*,
                          model_component::Variable<int, double>*>>
        flippable_variable_pairs;
    flippable_variable_pairs.push_back({&x(0), &x(1)});
    flippable_variable_pairs.push_back({&x(1), &x(2)});
    flippable_variable_pairs.push_back({&x(3), &x(4)});

    model.neighborhood().two_flip().setup(flippable_variable_pairs);
    EXPECT_EQ(6,
              static_cast<int>(model.neighborhood().two_flip().moves().size()));

    x(1).fix();
    model.neighborhood().two_flip().remove_moves_on_fixed_variables();

    EXPECT_EQ(2,
              static_cast<int>(model.neighborhood().two_flip().moves().size()));
    EXPECT_EQ(&x(3), model.neighborhood()
                         .two_flip()
                         .moves()[0]
                         .general.alterations[0]
                         .first);
    EXPECT_EQ(&x(4), model.neighborhood()
                         .two_flip()
                         .moves()[0]
                         .general.alterations[1]
                         .first);
}

/*****************************************************************************/
TEST_F(TestTwoFlipMoveGenerator, sparse_update) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 2, 0, 1);
    auto& p = model.create_expression("p", x(0) - x(1));
    model.minimize(p);

    x(0) = 1;
    x(1) = 0;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    std::vector<std::pair<model_component::Variable<int, double>*,
                          model_component::Variable<int, double>*>>
        flippable_variable_pairs;
    flippable_variable_pairs.push_back({&x(0), &x(1)});

    model.neighborhood().two_flip().setup(flippable_variable_pairs);
    model.updater().update();
    model.updater().update_variable_objective_improvabilities();

    EXPECT_TRUE(x(0).is_objective_improvable());

    std::vector<neighborhood::Move<int, double>*> move_ptrs;
    model.neighborhood().two_flip().collect_moves(
        &model.objective_improvable_variable_ptrs(), nullptr, &move_ptrs);

    EXPECT_GT(static_cast<int>(move_ptrs.size()), 0);
    for (const auto* move_ptr : move_ptrs) {
        EXPECT_EQ(neighborhood::MoveType::TwoFlip, move_ptr->type);
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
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
class TestIntegerMoveGenerator : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestIntegerMoveGenerator, setup) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 10, 0, 20);

    for (int i = 0; i < 10; i++) {
        x(i) = 2 * i;
    }
    x(0).fix();
    x(9).fix();

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto integer_variable_ptrs =
        model.reference().variable_type.integer_variable_ptrs;

    model.neighborhood().integer().setup(integer_variable_ptrs);
    std::vector<neighborhood::Move<int, double>*> move_ptrs;
    model.neighborhood().integer().collect_all_moves(&move_ptrs);

    auto& moves = model.neighborhood().integer().moves();
    EXPECT_EQ(32, static_cast<int>(moves.size()));  // (10 - 2) * 4

    for (const auto& move : moves) {
        EXPECT_EQ(neighborhood::MoveType::Integer, move.type);
        EXPECT_FALSE(move.univariable.variable_ptr->is_fixed());
        EXPECT_TRUE(move.is_univariable_move);
    }

    for (int i = 0; i < 8; i++) {
        if (moves[4 * i].univariable.variable_ptr->value() ==
            moves[4 * i].univariable.variable_ptr->upper_bound()) {
            EXPECT_FALSE(moves[4 * i].is_available);
        } else {
            EXPECT_TRUE(moves[4 * i].is_available);
            EXPECT_EQ(moves[4 * i].univariable.target_value,
                      moves[4 * i].univariable.variable_ptr->value() + 1);
        }

        if (moves[4 * i + 1].univariable.variable_ptr->value() ==
            moves[4 * i + 1].univariable.variable_ptr->lower_bound()) {
            EXPECT_FALSE(moves[4 * i + 1].is_available);
        } else {
            EXPECT_TRUE(moves[4 * i + 1].is_available);
            EXPECT_EQ(moves[4 * i + 1].univariable.target_value,
                      moves[4 * i + 1].univariable.variable_ptr->value() - 1);
        }

        if (moves[4 * i + 2].univariable.variable_ptr->value() >=
            moves[4 * i + 2].univariable.variable_ptr->upper_bound() - 4) {
            EXPECT_FALSE(moves[4 * i + 2].is_available);
        } else {
            EXPECT_TRUE(moves[4 * i + 2].is_available);
            EXPECT_EQ(
                moves[4 * i + 2].univariable.target_value,
                (moves[4 * i + 2].univariable.variable_ptr->value() +
                 moves[4 * i + 2].univariable.variable_ptr->upper_bound()) /
                    2);
        }

        if (moves[4 * i + 3].univariable.variable_ptr->value() <=
            moves[4 * i + 3].univariable.variable_ptr->lower_bound() + 4) {
            EXPECT_FALSE(moves[4 * i + 3].is_available);
        } else {
            EXPECT_TRUE(moves[4 * i + 3].is_available);
            EXPECT_EQ(
                moves[4 * i + 3].univariable.target_value,
                (moves[4 * i + 3].univariable.variable_ptr->value() +
                 moves[4 * i + 3].univariable.variable_ptr->lower_bound()) /
                    2);
        }
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
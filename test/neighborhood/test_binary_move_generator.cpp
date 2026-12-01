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
class TestBinaryMoveGenerator : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestBinaryMoveGenerator, setup) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 10, 0, 1);
    x(0).fix_by(0);

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto binary_variable_ptrs =
        model.reference().variable_type.binary_variable_ptrs;

    model.neighborhood().binary().setup(binary_variable_ptrs, &model);
    std::vector<neighborhood::Move<int, double>*> move_ptrs;
    model.neighborhood().binary().collect_all_moves(&move_ptrs);

    auto& moves = model.neighborhood().binary().moves();
    EXPECT_EQ(9, static_cast<int>(moves.size()));
    EXPECT_EQ(9, static_cast<int>(move_ptrs.size()));
    EXPECT_EQ(
        9, static_cast<int>(
               model.neighborhood().binary().mutable_variable_ptrs().size()));

    for (int i = 0; i < static_cast<int>(moves.size()); i++) {
        EXPECT_EQ(i, moves[i].move_index());
    }

    for (const auto& move : moves) {
        EXPECT_EQ(neighborhood::MoveType::Binary, move.type);
        EXPECT_FALSE(move.univariable.variable_ptr->is_fixed());
        EXPECT_TRUE(move.is_univariable_move);
        EXPECT_TRUE(move.is_binary_move);
    }
}

/*****************************************************************************/
TEST_F(TestBinaryMoveGenerator, sparse_update) {
    model::Model<int, double> model;

    constexpr int N = 5;
    auto&         x = model.create_variables("x", N, 0, 1);
    auto&         p = model.create_expression("p", -x(2));
    model.minimize(p);

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto binary_variable_ptrs =
        model.reference().variable_type.binary_variable_ptrs;

    model.neighborhood().binary().setup(binary_variable_ptrs, &model);
    model.updater().update();
    model.updater().update_variable_objective_improvabilities();

    EXPECT_TRUE(x(2).is_objective_improvable());

    std::vector<neighborhood::Move<int, double>*> move_ptrs;
    model.neighborhood().binary().collect_moves(
        &model.objective_improvable_variable_ptrs(), nullptr, &move_ptrs);
    EXPECT_EQ(1, static_cast<int>(move_ptrs.size()));
    EXPECT_EQ(x(2).reference(), move_ptrs[0]->univariable.variable_ptr);
}

/*****************************************************************************/
TEST_F(TestBinaryMoveGenerator, mutable_variable_ptrs) {
    /// This test is covered by setup().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
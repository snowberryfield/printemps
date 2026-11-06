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
class TestSelectionMoveGenerator : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestSelectionMoveGenerator, setup) {
    model::Model<int, double> model;

    constexpr int          N = 10;
    auto&                  x = model.create_variables("x", N, 0, 1);
    [[maybe_unused]] auto& f = model.create_constraint("f", x.selection());
    auto&                  g = model.create_constraint("g", x.sum() <= 5);

    x(0) = 1;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.run(option::selection_mode::Larger, false, false, 1);
    x(0).select();
    model.builder().update_derived_components(true, false, 1);

    auto selection_variable_ptrs =
        model.reference().variable_type.selection_variable_ptrs;

    model.neighborhood().selection().setup(selection_variable_ptrs);
    model.neighborhood().selection().update_moves(true, false, false, false, 1);

    auto& moves = model.neighborhood().selection().moves();
    auto& flags = model.neighborhood().selection().flags();
    EXPECT_EQ(N, static_cast<int>(moves.size()));
    EXPECT_EQ(N, static_cast<int>(flags.size()));

    for (int i = 0; i < N; i++) {
        if (moves[i].alterations[1].first->value() == 1) {
            EXPECT_EQ(0, flags[i]);
        } else {
            EXPECT_EQ(1, flags[i]);
        }
    }

    for (auto& move : moves) {
        EXPECT_EQ(neighborhood::MoveType::Selection, move.type);
        EXPECT_EQ(2, static_cast<int>(move.alterations.size()));

        EXPECT_EQ(1, move.alterations.front().first->value());
        EXPECT_EQ(0, move.alterations.front().second);

        if (move.alterations[0].first != move.alterations[1].first) {
            EXPECT_EQ(0, move.alterations[1].first->value());
            EXPECT_EQ(1, move.alterations[1].second);
        }
        EXPECT_FALSE(move.is_univariable_move);

        EXPECT_TRUE(std::find(move.related_constraint_ptrs.begin(),
                              move.related_constraint_ptrs.end(),
                              &(g(0))) != move.related_constraint_ptrs.end());

        EXPECT_TRUE(std::find(move.related_constraint_ptrs.begin(),
                              move.related_constraint_ptrs.end(),
                              &(g(0))) != move.related_constraint_ptrs.end());
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
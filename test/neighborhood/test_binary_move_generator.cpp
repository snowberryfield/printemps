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

    model.neighborhood().binary().setup(binary_variable_ptrs);
    model.neighborhood().binary().update_moves(  //
        true, false, false, false, 1);

    auto& moves = model.neighborhood().binary().moves();
    auto& flags = model.neighborhood().binary().flags();
    EXPECT_EQ(9, static_cast<int>(moves.size()));
    EXPECT_EQ(9, static_cast<int>(flags.size()));

    for (int i = 0; i < flags.size(); i++) {
        EXPECT_EQ(1, flags[i]);
    }

    for (const auto& move : moves) {
        EXPECT_EQ(neighborhood::MoveType::Binary, move.type);
        EXPECT_FALSE(move.alterations.front().first->is_fixed());
        EXPECT_EQ(move.alterations.front().second,
                  1 - move.alterations.front().first->value());

        EXPECT_TRUE(move.is_univariable_move);
        EXPECT_EQ(1, static_cast<int>(move.alterations.size()));

        for (auto& constraint_ptr :
             move.alterations.front().first->related_constraint_ptrs()) {
            EXPECT_TRUE(std::find(move.related_constraint_ptrs.begin(),
                                  move.related_constraint_ptrs.end(),
                                  constraint_ptr) !=
                        move.related_constraint_ptrs.end());
        }
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
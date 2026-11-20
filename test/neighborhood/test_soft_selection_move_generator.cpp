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
class TestSoftSelectionMoveGenerator : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestSoftSelectionMoveGenerator, setup) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 10, 0, 1);
    auto& y = model.create_variable("y", 0, 1);
    auto& c = model.create_constraint("c", -x.sum() == -y);

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto soft_selection_ptrs =
        model.reference().constraint_type.soft_selection_ptrs;

    model.neighborhood().soft_selection().setup(soft_selection_ptrs);

    auto& moves = model.neighborhood().soft_selection().moves();
    auto& flags = model.neighborhood().soft_selection().flags();
    EXPECT_EQ(20, static_cast<int>(moves.size()));
    EXPECT_EQ(20, static_cast<int>(flags.size()));

    EXPECT_EQ(&c[0], moves[0].general.associated_constraint_ptr);
    EXPECT_EQ(&c[0], moves[20 - 1].general.associated_constraint_ptr);

    /// (x_0,y) = (0,0) -> (1,1)
    EXPECT_FALSE(moves[0].is_univariable_move);
    EXPECT_TRUE(moves[0].is_special_neighborhood_move);
    EXPECT_EQ(0, moves[0].overlap_rate);
    EXPECT_EQ(2, static_cast<int>(moves[0].general.alterations.size()));
    EXPECT_EQ(&(y[0]), moves[0].general.alterations[1].first);
    EXPECT_EQ(0, moves[0].general.alterations[0].second);
    EXPECT_EQ(0, moves[0].general.alterations[1].second);
    EXPECT_EQ(neighborhood::MoveType::SoftSelection, moves[0].type);
    EXPECT_TRUE(std::find(moves[0].general.related_constraint_ptrs.begin(),
                          moves[0].general.related_constraint_ptrs.end(),
                          &c[0]) !=
                moves[0].general.related_constraint_ptrs.end());

    /// (x_0,y) = (1,1) -> (0,0)
    EXPECT_FALSE(moves[1].is_univariable_move);
    EXPECT_TRUE(moves[1].is_special_neighborhood_move);
    EXPECT_EQ(0, moves[1].overlap_rate);
    EXPECT_EQ(2, static_cast<int>(moves[1].general.alterations.size()));
    EXPECT_EQ(&(y[0]), moves[1].general.alterations[1].first);
    EXPECT_EQ(1, moves[1].general.alterations[0].second);
    EXPECT_EQ(1, moves[1].general.alterations[1].second);
    EXPECT_EQ(neighborhood::MoveType::SoftSelection, moves[1].type);
    EXPECT_TRUE(std::find(moves[1].general.related_constraint_ptrs.begin(),
                          moves[1].general.related_constraint_ptrs.end(),
                          &c[0]) !=
                moves[1].general.related_constraint_ptrs.end());
}

/*****************************************************************************/
TEST_F(TestSoftSelectionMoveGenerator, remove_moves_on_fixed_variables) {
    model::Model<int, double> model;

    auto&                  x0 = model.create_variables("x0", 2, 0, 1);
    auto&                  y0 = model.create_variable("y0", 0, 1);
    [[maybe_unused]] auto& c0 = model.create_constraint("c0", -x0.sum() == -y0);
    auto&                  x1 = model.create_variables("x1", 2, 0, 1);
    auto&                  y1 = model.create_variable("y1", 0, 1);
    auto&                  c1 = model.create_constraint("c1", -x1.sum() == -y1);

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto soft_selection_ptrs =
        model.reference().constraint_type.soft_selection_ptrs;

    model.neighborhood().soft_selection().setup(soft_selection_ptrs);
    EXPECT_EQ(8, static_cast<int>(
                     model.neighborhood().soft_selection().moves().size()));

    x0[0].fix();
    model.neighborhood().soft_selection().remove_moves_on_fixed_variables();

    EXPECT_EQ(4, static_cast<int>(
                     model.neighborhood().soft_selection().moves().size()));
    EXPECT_EQ(&c1[0], model.neighborhood()
                          .soft_selection()
                          .moves()[0]
                          .general.associated_constraint_ptr);
}

/*****************************************************************************/
TEST_F(TestSoftSelectionMoveGenerator, sparse_update) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 2, 0, 1);
    auto& y = model.create_variable("y", 0, 1);
    model.create_constraint("c", -x.sum() == -y);
    auto& p = model.create_expression("p", x[0] - 10 * y);
    model.minimize(p);

    x(0) = 0;
    x(1) = 0;
    y    = 0;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto soft_selection_ptrs =
        model.reference().constraint_type.soft_selection_ptrs;

    model.neighborhood().soft_selection().setup(soft_selection_ptrs);
    model.updater().update();
    model.updater().update_variable_objective_improvabilities();

    EXPECT_TRUE(y[0].is_objective_improvable());

    std::vector<neighborhood::Move<int, double>*> move_ptrs;
    model.neighborhood().soft_selection().collect_moves(
        &model.objective_improvable_variable_ptrs(), nullptr, &move_ptrs);

    EXPECT_EQ(2, static_cast<int>(move_ptrs.size()));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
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
class TestConstantDifferenceIntegersMoveGenerator : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestConstantDifferenceIntegersMoveGenerator, setup) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 2, -10, 10);
    auto& c = model.create_constraint("c", x[0] - x[1] == 5);

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto& constant_difference_integers_ptrs =
        model.reference().constraint_type.constant_difference_integers_ptrs;

    model.neighborhood().constant_difference_integers().setup(  //
        constant_difference_integers_ptrs);
    std::vector<neighborhood::Move<int, double>*> move_ptrs;
    model.neighborhood().constant_difference_integers().collect_all_moves(
        &move_ptrs);

    auto& moves = model.neighborhood().constant_difference_integers().moves();
    auto& flags = model.neighborhood().constant_difference_integers().flags();
    EXPECT_EQ(2, static_cast<int>(moves.size()));
    EXPECT_EQ(2, static_cast<int>(flags.size()));

    EXPECT_EQ(&c[0], moves[0].general.associated_constraint_ptr);
    EXPECT_EQ(&c[0], moves[1].general.associated_constraint_ptr);

    /// (x0,x1) = (1,-4)
    EXPECT_FALSE(moves[0].is_univariable_move);
    EXPECT_TRUE(moves[0].is_special_neighborhood_move);
    EXPECT_EQ(0, moves[0].overlap_rate);
    EXPECT_EQ(2, static_cast<int>(moves[0].general.alterations.size()));
    EXPECT_EQ(1, moves[0].general.alterations[0].second);
    EXPECT_EQ(-4, moves[0].general.alterations[1].second);
    EXPECT_EQ(neighborhood::MoveType::ConstantDifferenceIntegers,
              moves[0].type);
    EXPECT_TRUE(std::find(moves[0].general.related_constraint_ptrs.begin(),
                          moves[0].general.related_constraint_ptrs.end(),
                          &c[0]) !=
                moves[0].general.related_constraint_ptrs.end());

    /// (x0,x1) = (-1,-6)
    EXPECT_FALSE(moves[1].is_univariable_move);
    EXPECT_TRUE(moves[1].is_special_neighborhood_move);
    EXPECT_EQ(0, moves[1].overlap_rate);
    EXPECT_EQ(2, static_cast<int>(moves[0].general.alterations.size()));
    EXPECT_EQ(-1, moves[1].general.alterations[0].second);
    EXPECT_EQ(-6, moves[1].general.alterations[1].second);
    EXPECT_EQ(neighborhood::MoveType::ConstantDifferenceIntegers,
              moves[1].type);
    EXPECT_TRUE(std::find(moves[1].general.related_constraint_ptrs.begin(),
                          moves[1].general.related_constraint_ptrs.end(),
                          &c[0]) !=
                moves[1].general.related_constraint_ptrs.end());
}

/*****************************************************************************/
TEST_F(TestConstantDifferenceIntegersMoveGenerator,
       remove_moves_on_fixed_variables) {
    model::Model<int, double> model;

    auto&                  x  = model.create_variables("x", 4, -10, 10);
    [[maybe_unused]] auto& c0 = model.create_constraint("c0", x[0] - x[1] == 5);
    auto&                  c1 = model.create_constraint("c1", x[2] - x[3] == 5);

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto& constant_difference_integers_ptrs =
        model.reference().constraint_type.constant_difference_integers_ptrs;

    model.neighborhood().constant_difference_integers().setup(
        constant_difference_integers_ptrs);
    EXPECT_EQ(
        4,
        static_cast<int>(
            model.neighborhood().constant_difference_integers().moves().size()));

    x[0].fix();
    model.neighborhood().constant_difference_integers().remove_moves_on_fixed_variables();

    EXPECT_EQ(
        2,
        static_cast<int>(
            model.neighborhood().constant_difference_integers().moves().size()));
    EXPECT_EQ(&c1[0], model.neighborhood()
                          .constant_difference_integers()
                          .moves()[0]
                          .general.associated_constraint_ptr);
}

/*****************************************************************************/
TEST_F(TestConstantDifferenceIntegersMoveGenerator, sparse_update) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 2, -10, 10);
    model.create_constraint("c", x[0] - x[1] == 5);
    auto& p = model.create_expression("p", x[0] + x[1]);
    model.minimize(p);

    x(0) = 1;
    x(1) = -4;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto& constant_difference_integers_ptrs =
        model.reference().constraint_type.constant_difference_integers_ptrs;

    model.neighborhood().constant_difference_integers().setup(
        constant_difference_integers_ptrs);
    model.updater().update();
    model.updater().update_variable_objective_improvabilities();

    EXPECT_TRUE(x(0).is_objective_improvable());

    std::vector<neighborhood::Move<int, double>*> move_ptrs;
    model.neighborhood().constant_difference_integers().collect_moves(
        &model.objective_improvable_variable_ptrs(), nullptr, &move_ptrs);

    EXPECT_EQ(2, static_cast<int>(move_ptrs.size()));
    EXPECT_EQ(2, move_ptrs[0]->general.alterations[0].second);
    EXPECT_EQ(-3, move_ptrs[0]->general.alterations[1].second);
    EXPECT_EQ(0, move_ptrs[1]->general.alterations[0].second);
    EXPECT_EQ(-5, move_ptrs[1]->general.alterations[1].second);
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
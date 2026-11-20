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
class TestVariableBoundMoveGenerator : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestVariableBoundMoveGenerator, setup) {
    /// Less
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 2, -10, 10);
        auto& c = model.create_constraint("c", 2 * x[0] + 3 * x[1] <= 10);

        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);

        auto variable_bound_ptrs =
            model.reference().constraint_type.variable_bound_ptrs;

        model.neighborhood().variable_bound().setup(variable_bound_ptrs);
        std::vector<neighborhood::Move<int, double>*> move_ptrs;
        model.neighborhood().variable_bound().collect_all_moves(&move_ptrs);

        auto& moves = model.neighborhood().variable_bound().moves();
        auto& flags = model.neighborhood().variable_bound().flags();
        EXPECT_EQ(4, static_cast<int>(moves.size()));
        EXPECT_EQ(4, static_cast<int>(flags.size()));

        EXPECT_EQ(&c[0], moves[0].general.associated_constraint_ptr);
        EXPECT_EQ(&c[0], moves[1].general.associated_constraint_ptr);
        EXPECT_EQ(&c[0], moves[2].general.associated_constraint_ptr);
        EXPECT_EQ(&c[0], moves[3].general.associated_constraint_ptr);

        /// (x,y) = (0,0) -> (1,2)
        EXPECT_TRUE(moves[0].is_special_neighborhood_move);
        EXPECT_EQ(0, moves[0].overlap_rate);
        EXPECT_EQ(2, static_cast<int>(moves[0].general.alterations.size()));
        EXPECT_EQ(1, moves[0].general.alterations[0].second);
        EXPECT_EQ(2, moves[0].general.alterations[1].second);
        EXPECT_FALSE(moves[0].is_univariable_move);
        EXPECT_EQ(neighborhood::MoveType::VariableBound, moves[0].type);
        EXPECT_TRUE(std::find(moves[0].general.related_constraint_ptrs.begin(),
                              moves[0].general.related_constraint_ptrs.end(),
                              &c[0]) !=
                    moves[0].general.related_constraint_ptrs.end());

        /// (x,y) = (0,0) -> (-1,4)
        EXPECT_TRUE(moves[1].is_special_neighborhood_move);
        EXPECT_EQ(0, moves[1].overlap_rate);
        EXPECT_EQ(2, static_cast<int>(moves[1].general.alterations.size()));
        EXPECT_EQ(-1, moves[1].general.alterations[0].second);
        EXPECT_EQ(4, moves[1].general.alterations[1].second);
        EXPECT_EQ(neighborhood::MoveType::VariableBound, moves[1].type);
        EXPECT_TRUE(std::find(moves[1].general.related_constraint_ptrs.begin(),
                              moves[1].general.related_constraint_ptrs.end(),
                              &c[0]) !=
                    moves[1].general.related_constraint_ptrs.end());

        /// (x,y) = (0,0) -> (3,1)
        EXPECT_TRUE(moves[2].is_special_neighborhood_move);
        EXPECT_EQ(0, moves[2].overlap_rate);
        EXPECT_EQ(2, static_cast<int>(moves[2].general.alterations.size()));
        EXPECT_EQ(3, moves[2].general.alterations[0].second);
        EXPECT_EQ(1, moves[2].general.alterations[1].second);
        EXPECT_EQ(neighborhood::MoveType::VariableBound, moves[2].type);
        EXPECT_TRUE(std::find(moves[2].general.related_constraint_ptrs.begin(),
                              moves[2].general.related_constraint_ptrs.end(),
                              &c[0]) !=
                    moves[2].general.related_constraint_ptrs.end());

        /// (x,y) = (0,0) -> (6,-1)
        EXPECT_TRUE(moves[3].is_special_neighborhood_move);
        EXPECT_EQ(0, moves[3].overlap_rate);
        EXPECT_EQ(2, static_cast<int>(moves[3].general.alterations.size()));
        EXPECT_EQ(6, moves[3].general.alterations[0].second);
        EXPECT_EQ(-1, moves[3].general.alterations[1].second);
        EXPECT_EQ(neighborhood::MoveType::VariableBound, moves[3].type);
        EXPECT_TRUE(std::find(moves[3].general.related_constraint_ptrs.begin(),
                              moves[3].general.related_constraint_ptrs.end(),
                              &c[0]) !=
                    moves[3].general.related_constraint_ptrs.end());
    }
    /// Greater
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 2, -10, 10);
        auto& c = model.create_constraint("c", 2 * x[0] + 3 * x[1] >= 10);

        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);

        auto variable_bound_ptrs =
            model.reference().constraint_type.variable_bound_ptrs;

        model.neighborhood().variable_bound().setup(variable_bound_ptrs);
        std::vector<neighborhood::Move<int, double>*> move_ptrs;
        model.neighborhood().variable_bound().collect_all_moves(&move_ptrs);

        auto& moves = model.neighborhood().variable_bound().moves();
        auto& flags = model.neighborhood().variable_bound().flags();
        EXPECT_EQ(4, static_cast<int>(moves.size()));
        EXPECT_EQ(4, static_cast<int>(flags.size()));

        /// (x,y) = (0,0) -> (1,3)
        EXPECT_TRUE(moves[0].is_special_neighborhood_move);
        EXPECT_EQ(0, moves[0].overlap_rate);
        EXPECT_EQ(2, static_cast<int>(moves[0].general.alterations.size()));
        EXPECT_EQ(1, moves[0].general.alterations[0].second);
        EXPECT_EQ(3, moves[0].general.alterations[1].second);
        EXPECT_EQ(neighborhood::MoveType::VariableBound, moves[0].type);
        EXPECT_TRUE(std::find(moves[0].general.related_constraint_ptrs.begin(),
                              moves[0].general.related_constraint_ptrs.end(),
                              &c[0]) !=
                    moves[0].general.related_constraint_ptrs.end());

        /// (x,y) = (0,0) -> (-1,4)
        EXPECT_TRUE(moves[1].is_special_neighborhood_move);
        EXPECT_EQ(0, moves[1].overlap_rate);
        EXPECT_EQ(2, static_cast<int>(moves[1].general.alterations.size()));
        EXPECT_EQ(-1, moves[1].general.alterations[0].second);
        EXPECT_EQ(4, moves[1].general.alterations[1].second);
        EXPECT_EQ(neighborhood::MoveType::VariableBound, moves[1].type);
        EXPECT_TRUE(std::find(moves[1].general.related_constraint_ptrs.begin(),
                              moves[1].general.related_constraint_ptrs.end(),
                              &c[0]) !=
                    moves[1].general.related_constraint_ptrs.end());

        /// (x,y) = (0,0) -> (4,1)
        EXPECT_TRUE(moves[2].is_special_neighborhood_move);
        EXPECT_EQ(0, moves[2].overlap_rate);
        EXPECT_EQ(2, static_cast<int>(moves[2].general.alterations.size()));
        EXPECT_EQ(4, moves[2].general.alterations[0].second);
        EXPECT_EQ(1, moves[2].general.alterations[1].second);
        EXPECT_EQ(neighborhood::MoveType::VariableBound, moves[2].type);
        EXPECT_TRUE(std::find(moves[2].general.related_constraint_ptrs.begin(),
                              moves[2].general.related_constraint_ptrs.end(),
                              &c[0]) !=
                    moves[2].general.related_constraint_ptrs.end());

        /// (x,y) = (0,0) -> (7,-1)
        EXPECT_TRUE(moves[3].is_special_neighborhood_move);
        EXPECT_EQ(0, moves[3].overlap_rate);
        EXPECT_EQ(2, static_cast<int>(moves[3].general.alterations.size()));
        EXPECT_EQ(7, moves[3].general.alterations[0].second);
        EXPECT_EQ(-1, moves[3].general.alterations[1].second);
        EXPECT_EQ(neighborhood::MoveType::VariableBound, moves[3].type);
        EXPECT_TRUE(std::find(moves[3].general.related_constraint_ptrs.begin(),
                              moves[3].general.related_constraint_ptrs.end(),
                              &c[0]) !=
                    moves[3].general.related_constraint_ptrs.end());
    }
}

/*****************************************************************************/
TEST_F(TestVariableBoundMoveGenerator, remove_moves_on_fixed_variables) {
    model::Model<int, double> model;

    auto&                  x = model.create_variables("x", 4, -10, 10);
    [[maybe_unused]] auto& c0 =
        model.create_constraint("c0", 2 * x[0] + 3 * x[1] <= 10);
    auto& c1 = model.create_constraint("c1", 2 * x[2] + 3 * x[3] <= 10);

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto variable_bound_ptrs =
        model.reference().constraint_type.variable_bound_ptrs;

    model.neighborhood().variable_bound().setup(variable_bound_ptrs);
    EXPECT_EQ(8, static_cast<int>(
                     model.neighborhood().variable_bound().moves().size()));

    x[0].fix();
    model.neighborhood().variable_bound().remove_moves_on_fixed_variables();

    EXPECT_EQ(4, static_cast<int>(
                     model.neighborhood().variable_bound().moves().size()));
    EXPECT_EQ(&c1[0], model.neighborhood()
                          .variable_bound()
                          .moves()[0]
                          .general.associated_constraint_ptr);
}

/*****************************************************************************/
TEST_F(TestVariableBoundMoveGenerator, sparse_update) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 2, -10, 10);
    model.create_constraint("c", 2 * x[0] + 3 * x[1] <= 10);
    auto& p = model.create_expression("p", x[0] + x[1]);
    model.minimize(p);

    x(0) = 0;
    x(1) = 0;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    auto variable_bound_ptrs =
        model.reference().constraint_type.variable_bound_ptrs;

    model.neighborhood().variable_bound().setup(variable_bound_ptrs);
    model.updater().update();
    model.updater().update_variable_objective_improvabilities();

    EXPECT_TRUE(x(0).is_objective_improvable());

    std::vector<neighborhood::Move<int, double>*> move_ptrs;
    model.neighborhood().variable_bound().collect_moves(
        &model.objective_improvable_variable_ptrs(), nullptr, &move_ptrs);

    EXPECT_EQ(4, static_cast<int>(move_ptrs.size()));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
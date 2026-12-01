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

    model.neighborhood().selection().setup(selection_variable_ptrs, &model);
    std::vector<neighborhood::Move<int, double>*> move_ptrs;
    model.neighborhood().selection().collect_all_moves(&move_ptrs);

    auto& moves = model.neighborhood().selection().moves();
    EXPECT_EQ(N, static_cast<int>(moves.size()));
    EXPECT_EQ(N - 1, static_cast<int>(move_ptrs.size()));
    EXPECT_EQ(
        N,
        static_cast<int>(
            model.neighborhood().selection().mutable_variable_ptrs().size()));

    for (int i = 0; i < N; i++) {
        if (moves[i].bivariable.alterations[1].first->value() == 1) {
            EXPECT_FALSE(moves[i].is_available);
        } else {
            EXPECT_TRUE(moves[i].is_available);
        }
    }

    for (auto& move : moves) {
        EXPECT_EQ(neighborhood::MoveType::Selection, move.type);
        EXPECT_TRUE(move.is_bivariable_move);

        EXPECT_EQ(1, move.bivariable.alterations[0].first->value());
        EXPECT_EQ(0, move.bivariable.alterations[0].second);

        if (move.bivariable.alterations[0].first !=
            move.bivariable.alterations[1].first) {
            EXPECT_EQ(0, move.bivariable.alterations[1].first->value());
            EXPECT_EQ(1, move.bivariable.alterations[1].second);
        }
        EXPECT_FALSE(move.is_univariable_move);

        auto transition_move = move.create_bivariable_transition_move();
        EXPECT_TRUE(
            std::find(transition_move.general.related_constraint_ptrs.begin(),
                      transition_move.general.related_constraint_ptrs.end(),
                      &(g(0))) !=
            transition_move.general.related_constraint_ptrs.end());
    }
}

/*****************************************************************************/
TEST_F(TestSelectionMoveGenerator, sparse_update) {
    model::Model<int, double> model;

    constexpr int N = 5;
    auto&         x = model.create_variables("x", N, 0, 1);
    model.create_constraint("f", x.selection());
    auto& p = model.create_expression("p", -x(2));
    model.minimize(p);

    x(0) = 1;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.run(option::selection_mode::Larger, false, false, 1);
    x(0).select();
    model.builder().update_derived_components(true, false, 1);

    auto selection_variable_ptrs =
        model.reference().variable_type.selection_variable_ptrs;

    model.neighborhood().selection().setup(selection_variable_ptrs, &model);

    /// When target variable x(2) is objective improvable:
    model.updater().update();
    model.updater().update_variable_objective_improvabilities();
    std::vector<neighborhood::Move<int, double>*> move_ptrs_target;
    model.neighborhood().selection().collect_moves(
        &model.objective_improvable_variable_ptrs(), nullptr,
        &move_ptrs_target);
    EXPECT_EQ(1, static_cast<int>(move_ptrs_target.size()));
    EXPECT_EQ(x(2).reference(),
              move_ptrs_target[0]->bivariable.alterations[1].first);

    /// When selected variable x(0) is objective improvable:
    {
        model::Model<int, double> model2;
        auto&                     x2 = model2.create_variables("x", N, 0, 1);
        model2.create_constraint("f", x2.selection());
        auto& p2 = model2.create_expression("p", x2(0));
        model2.minimize(p2);

        x2(0) = 1;

        model2.builder().setup_unique_names();
        model2.builder().update_derived_components(true, false, 1);

        preprocess::SelectionExtractor<int, double> extractor2(&model2);
        extractor2.run(option::selection_mode::Larger, false, false, 1);
        x2(0).select();
        model2.builder().update_derived_components(true, false, 1);

        auto sel_vars =
            model2.reference().variable_type.selection_variable_ptrs;

        model2.neighborhood().selection().setup(sel_vars, &model2);
        model2.updater().update();
        model2.updater().update_variable_objective_improvabilities();
        EXPECT_TRUE(x2(0).is_objective_improvable());

        std::vector<neighborhood::Move<int, double>*> move_ptrs_sel;
        model2.neighborhood().selection().collect_moves(
            &model2.objective_improvable_variable_ptrs(), nullptr,
            &move_ptrs_sel);
        EXPECT_EQ(N - 1, static_cast<int>(move_ptrs_sel.size()));
    }
}

/*****************************************************************************/
TEST_F(TestSelectionMoveGenerator, global_search) {
    model::Model<int, double> model;

    constexpr int N = 4;
    auto&         x = model.create_variables("x", N, 0, 1);
    model.create_constraint("f", x.selection());
    auto& p = model.create_expression("p", x(0));
    model.minimize(p);

    x(0) = 1;
    x(1) = 0;
    x(2) = 0;
    x(3) = 0;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.run(option::selection_mode::Larger, false, false, 1);
    x(0).select();
    model.builder().update_derived_components(true, false, 1);

    auto selection_variable_ptrs =
        model.reference().variable_type.selection_variable_ptrs;

    model.neighborhood().selection().setup(selection_variable_ptrs, &model);
    model.updater().update();
    model.updater().update_variable_objective_improvabilities();
    EXPECT_TRUE(x(0).is_objective_improvable());

    /// Global search with selected variable improvable collects all other N-1
    /// swap moves
    std::vector<neighborhood::Move<int, double>*> move_ptrs;
    model.neighborhood().selection().collect_moves(
        &model.objective_improvable_variable_ptrs(), nullptr, &move_ptrs, true);

    EXPECT_EQ(N - 1, static_cast<int>(move_ptrs.size()));
    for (auto* move_ptr : move_ptrs) {
        EXPECT_EQ(neighborhood::MoveType::Selection, move_ptr->type);
        EXPECT_TRUE(move_ptr->is_bivariable_move);
        EXPECT_EQ(x(0).reference(), move_ptr->bivariable.alterations[0].first);
        EXPECT_EQ(0, move_ptr->bivariable.alterations[0].second);
        EXPECT_EQ(1, move_ptr->bivariable.alterations[1].second);
    }
}

/*****************************************************************************/
TEST_F(TestSelectionMoveGenerator, deduplication) {
    model::Model<int, double> model;

    constexpr int N = 3;
    auto&         x = model.create_variables("x", N, 0, 1);
    model.create_constraint("f", x.selection());
    x(0) = 1;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.run(option::selection_mode::Larger, false, false, 1);
    x(0).select();
    model.builder().update_derived_components(true, false, 1);

    auto selection_variable_ptrs =
        model.reference().variable_type.selection_variable_ptrs;

    model.neighborhood().selection().setup(selection_variable_ptrs, &model);

    /// Both objective and feasibility improvable lists contain x(1)
    std::vector<model_component::Variable<int, double>*> obj_improvable = {
        &x(1)};
    std::vector<model_component::Variable<int, double>*> feas_improvable = {
        &x(1)};

    std::vector<neighborhood::Move<int, double>*> move_ptrs;
    model.neighborhood().selection().collect_moves(
        &obj_improvable, &feas_improvable, &move_ptrs, false);

    /// Should not be duplicated in move_ptrs
    EXPECT_EQ(1, static_cast<int>(move_ptrs.size()));
    EXPECT_EQ(x(1).reference(), move_ptrs[0]->bivariable.alterations[1].first);
}

/*****************************************************************************/
TEST_F(TestSelectionMoveGenerator, mutable_variable_ptrs) {
    /// This test is covered by setup().
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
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
TEST(TestPartialFeasibleEnumerationMoveGenerator, setup) {
    /// case 01: basic
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 4, 0, 1);
        auto& f = model.create_constraints("f", 2);
        f(0)    = x(0) + x(1) - x(2) - x(3) == 1;
        f(1)    = x(0) + x(1) + x(2) + x(3) == 3;
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        model.partial_feasible_enumerator().run(false, false, 1);

        const auto SMALL_CONSTRAINT_GROUPS =
            model.partial_feasible_enumerator().small_constraint_groups();

        EXPECT_EQ(1, static_cast<int>(SMALL_CONSTRAINT_GROUPS.size()));
        EXPECT_EQ(2, static_cast<int>(
                         SMALL_CONSTRAINT_GROUPS[0].constraint_ptrs.size()));
        EXPECT_EQ(4, static_cast<int>(
                         SMALL_CONSTRAINT_GROUPS[0].variable_ptrs.size()));
        EXPECT_EQ(
            2, static_cast<int>(SMALL_CONSTRAINT_GROUPS[0].solutions.size()));

        model.neighborhood().partial_feasible_enumeration().setup(
            SMALL_CONSTRAINT_GROUPS);
        std::vector<neighborhood::Move<int, double>*> move_ptrs;
        model.neighborhood().partial_feasible_enumeration().collect_all_moves(
            &move_ptrs);

        auto& moves =
            model.neighborhood().partial_feasible_enumeration().moves();
        auto& flags =
            model.neighborhood().partial_feasible_enumeration().flags();
        EXPECT_EQ(2, static_cast<int>(moves.size()));
        EXPECT_EQ(2, static_cast<int>(flags.size()));

        EXPECT_TRUE(moves[0].is_special_neighborhood_move);
        EXPECT_EQ(4, static_cast<int>(moves[0].general.alterations.size()));
        EXPECT_FALSE(moves[0].is_univariable_move);
        EXPECT_EQ(neighborhood::MoveType::PartialFeasibleEnumeration,
                  moves[0].type);
    }

    /// case 02: selection variables excluded
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 4, 0, 1);
        auto& y = model.create_variables("y", 2, 0, 1);
        auto& s = model.create_constraint("s", x(0) + y(0) + y(1) == 1);
        (void)s;
        auto& f = model.create_constraints("f", 2);
        f(0)    = x(0) + x(1) - x(2) - x(3) == 1;
        f(1)    = x(0) + x(1) + x(2) + x(3) == 3;

        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        model.partial_feasible_enumerator().run(false, false, 1);

        const auto SMALL_CONSTRAINT_GROUPS =
            model.partial_feasible_enumerator().small_constraint_groups();
        EXPECT_EQ(1, static_cast<int>(SMALL_CONSTRAINT_GROUPS.size()));

        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Defined, false, false,
                                1);
        model.builder().update_derived_components(false, false, 1);
        ASSERT_EQ(model_component::VariableType::Selection, x(0).type());

        model.neighborhood().partial_feasible_enumeration().setup(
            SMALL_CONSTRAINT_GROUPS);
        EXPECT_EQ(0, static_cast<int>(model.neighborhood()
                                          .partial_feasible_enumeration()
                                          .moves()
                                          .size()));
    }
}

/*****************************************************************************/
TEST(TestPartialFeasibleEnumerationMoveGenerator,
     remove_moves_on_fixed_variables) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 4, 0, 1);
    auto& y = model.create_variables("y", 4, 0, 1);
    auto& f = model.create_constraints("f", 2);
    f(0)    = x(0) + x(1) - x(2) - x(3) == 1;
    f(1)    = x(0) + x(1) + x(2) + x(3) == 3;
    auto& g = model.create_constraints("g", 2);
    g(0)    = y(0) + y(1) - y(2) - y(3) == 1;
    g(1)    = y(0) + y(1) + y(2) + y(3) == 3;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);
    model.partial_feasible_enumerator().run(false, false, 1);

    const auto SMALL_CONSTRAINT_GROUPS =
        model.partial_feasible_enumerator().small_constraint_groups();

    EXPECT_EQ(2, static_cast<int>(SMALL_CONSTRAINT_GROUPS.size()));

    model.neighborhood().partial_feasible_enumeration().setup(
        SMALL_CONSTRAINT_GROUPS);
    EXPECT_EQ(4, static_cast<int>(model.neighborhood()
                                      .partial_feasible_enumeration()
                                      .moves()
                                      .size()));

    x[0].fix();
    model.neighborhood()
        .partial_feasible_enumeration()
        .remove_moves_on_fixed_variables();

    EXPECT_EQ(2, static_cast<int>(model.neighborhood()
                                      .partial_feasible_enumeration()
                                      .moves()
                                      .size()));
}

/*****************************************************************************/
TEST(TestPartialFeasibleEnumerationMoveGenerator, collect_moves) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 4, 0, 1);
    auto& f = model.create_constraints("f", 2);
    f(0)    = x(0) + x(1) - x(2) - x(3) == 1;
    f(1)    = x(0) + x(1) + x(2) + x(3) == 3;

    auto& p = model.create_expression("p", x[2] - x[3]);
    model.minimize(p);

    x(0) = 1;
    x(1) = 1;
    x(2) = 1;
    x(3) = 0;

    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);
    model.partial_feasible_enumerator().run(false, false, 1);

    const auto SMALL_CONSTRAINT_GROUPS =
        model.partial_feasible_enumerator().small_constraint_groups();

    model.neighborhood().partial_feasible_enumeration().setup(
        SMALL_CONSTRAINT_GROUPS);
    model.updater().update();
    model.updater().update_variable_objective_improvabilities();

    EXPECT_TRUE(x(3).is_objective_improvable());

    std::vector<neighborhood::Move<int, double>*> move_ptrs;
    model.neighborhood().partial_feasible_enumeration().collect_moves(
        &model.objective_improvable_variable_ptrs(), nullptr, &move_ptrs);

    EXPECT_EQ(1, static_cast<int>(move_ptrs.size()));
    EXPECT_EQ(0, move_ptrs[0]->general.alterations[2].second);
    EXPECT_EQ(1, move_ptrs[0]->general.alterations[3].second);
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

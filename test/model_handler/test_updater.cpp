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
TEST(TestUpdater, update_arg_void) {
    model::Model<int, double> model;

    auto sequence = utility::sequence(10);

    auto& x = model.create_variables("x", 10, 0, 1);
    auto& p = model.create_expression("p", x.dot(sequence) + 1);
    model.create_constraint("g", x.selection());

    for (auto&& element : x.flat_indexed_variables()) {
        element = 1;
    }
    model.minimize(p);
    model.updater().update();

    // 0 + 1 + 2 + ... + 9 + 1 = 46
    EXPECT_EQ(46, p.value());
    EXPECT_EQ(46, p(0).value());
    EXPECT_EQ(46, model.objective().value());
}

/*****************************************************************************/
TEST(TestUpdater, update_arg_move) {
    model::Model<int, double> model;

    auto sequence = utility::sequence(10);

    auto& x = model.create_variables("x", 10, 0, 1);
    auto& p = model.create_expression("p", x.dot(sequence) + 1);
    model.create_constraint("g", x.selection());

    x(0) = 1;

    model.minimize(p);
    model.builder().update_derived_components(true, false, 1);
    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.run(option::selection_mode::Independent, false, false,
                            1);

    model.updater().update();

    neighborhood::Move<int, double> move;
    move.as_general();
    move.type = neighborhood::MoveType::Selection;
    move.general.alterations.emplace_back(&x(0), 0);
    move.general.alterations.emplace_back(&x(9), 1);

    model.updater().update(move);

    EXPECT_EQ(10, p.value());
    EXPECT_EQ(10, p(0).value());
    EXPECT_EQ(10, model.objective().value());
    EXPECT_EQ(&x(9), model.selections().front().selected_variable_ptr);

    // Second general selection move back to x(3)
    {
        neighborhood::Move<int, double> move_back;
        move_back.as_general();
        move_back.type = neighborhood::MoveType::Selection;
        move_back.general.alterations.emplace_back(&x(9), 0);
        move_back.general.alterations.emplace_back(&x(3), 1);
        model.updater().update(move_back);

        EXPECT_EQ(4, p.value());
        EXPECT_EQ(4, model.objective().value());
        EXPECT_EQ(&x(3), model.selections().front().selected_variable_ptr);
    }
}

/*****************************************************************************/
TEST(TestUpdater, update_variable_improvability) {
    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x", -10, 10);
        auto& y = model.create_variable("y", -10, 10);

        [[maybe_unused]] auto& g = model.create_constraint("g", x - y <= 0);

        model.minimize(-x + y);
        model.builder().update_derived_components(true, false, 1);
        model.builder()
            .setup_positive_and_negative_coefficient_mutable_variable_ptrs(
                false, 1);

        x = -10;
        y = -10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_TRUE(x(0).is_objective_improvable());
        EXPECT_FALSE(y(0).is_objective_improvable());
        EXPECT_FALSE(x(0).is_feasibility_improvable());
        EXPECT_FALSE(y(0).is_feasibility_improvable());

        x = 10;
        y = 10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_FALSE(x(0).is_objective_improvable());
        EXPECT_TRUE(y(0).is_objective_improvable());
        EXPECT_FALSE(x(0).is_feasibility_improvable());
        EXPECT_FALSE(y(0).is_feasibility_improvable());

        x = 10;
        y = -10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_FALSE(x(0).is_objective_improvable());
        EXPECT_FALSE(y(0).is_objective_improvable());
        EXPECT_TRUE(x(0).is_feasibility_improvable());
        EXPECT_TRUE(y(0).is_feasibility_improvable());
    }
    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x", -10, 10);
        auto& y = model.create_variable("y", -10, 10);

        [[maybe_unused]] auto& g = model.create_constraint("g", x - y == 0);

        model.minimize(-x + y);
        model.builder().update_derived_components(true, false, 1);
        model.builder()
            .setup_positive_and_negative_coefficient_mutable_variable_ptrs(
                false, 1);

        x = -10;
        y = -10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_TRUE(x(0).is_objective_improvable());
        EXPECT_FALSE(y(0).is_objective_improvable());
        EXPECT_FALSE(x(0).is_feasibility_improvable());
        EXPECT_FALSE(y(0).is_feasibility_improvable());

        x = 10;
        y = 10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_FALSE(x(0).is_objective_improvable());
        EXPECT_TRUE(y(0).is_objective_improvable());
        EXPECT_FALSE(x(0).is_feasibility_improvable());
        EXPECT_FALSE(y(0).is_feasibility_improvable());

        x = 10;
        y = -10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_FALSE(x(0).is_objective_improvable());
        EXPECT_FALSE(y(0).is_objective_improvable());
        EXPECT_TRUE(x(0).is_feasibility_improvable());
        EXPECT_TRUE(y(0).is_feasibility_improvable());
    }
    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x", -10, 10);
        auto& y = model.create_variable("y", -10, 10);

        [[maybe_unused]] auto& g = model.create_constraint("g", x - y >= 0);

        model.minimize(-x + y);
        model.builder().update_derived_components(true, false, 1);
        model.builder()
            .setup_positive_and_negative_coefficient_mutable_variable_ptrs(
                false, 1);

        x = -10;
        y = -10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_TRUE(x(0).is_objective_improvable());
        EXPECT_FALSE(y(0).is_objective_improvable());
        EXPECT_FALSE(x(0).is_feasibility_improvable());
        EXPECT_FALSE(y(0).is_feasibility_improvable());

        x = 10;
        y = 10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_FALSE(x(0).is_objective_improvable());
        EXPECT_TRUE(y(0).is_objective_improvable());
        EXPECT_FALSE(x(0).is_feasibility_improvable());
        EXPECT_FALSE(y(0).is_feasibility_improvable());

        x = -10;
        y = 10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_TRUE(x(0).is_objective_improvable());
        EXPECT_TRUE(y(0).is_objective_improvable());
        EXPECT_TRUE(x(0).is_feasibility_improvable());
        EXPECT_TRUE(y(0).is_feasibility_improvable());
    }
    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x", -10, 10);
        auto& y = model.create_variable("y", -10, 10);

        [[maybe_unused]] auto& g = model.create_constraint("g", x - y <= 0);

        model.maximize(-x + y);
        model.builder().update_derived_components(true, false, 1);
        model.builder()
            .setup_positive_and_negative_coefficient_mutable_variable_ptrs(
                false, 1);

        x = -10;
        y = -10;

        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_FALSE(x(0).is_objective_improvable());
        EXPECT_TRUE(y(0).is_objective_improvable());
        EXPECT_FALSE(x(0).is_feasibility_improvable());
        EXPECT_FALSE(y(0).is_feasibility_improvable());

        x = 10;
        y = 10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_TRUE(x(0).is_objective_improvable());
        EXPECT_FALSE(y(0).is_objective_improvable());
        EXPECT_FALSE(x(0).is_feasibility_improvable());
        EXPECT_FALSE(y(0).is_feasibility_improvable());

        x = 10;
        y = -10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_TRUE(x(0).is_objective_improvable());
        EXPECT_TRUE(y(0).is_objective_improvable());
        EXPECT_TRUE(x(0).is_feasibility_improvable());
        EXPECT_TRUE(y(0).is_feasibility_improvable());
    }
    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x", -10, 10);
        auto& y = model.create_variable("y", -10, 10);

        [[maybe_unused]] auto& g = model.create_constraint("g", x - y == 0);

        model.maximize(-x + y);
        model.builder().update_derived_components(true, false, 1);
        model.builder()
            .setup_positive_and_negative_coefficient_mutable_variable_ptrs(
                false, 1);

        x = -10;
        y = -10;

        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_FALSE(x(0).is_objective_improvable());
        EXPECT_TRUE(y(0).is_objective_improvable());
        EXPECT_FALSE(x(0).is_feasibility_improvable());
        EXPECT_FALSE(y(0).is_feasibility_improvable());

        x = 10;
        y = 10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_TRUE(x(0).is_objective_improvable());
        EXPECT_FALSE(y(0).is_objective_improvable());
        EXPECT_FALSE(x(0).is_feasibility_improvable());
        EXPECT_FALSE(y(0).is_feasibility_improvable());

        x = 10;
        y = -10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_TRUE(x(0).is_objective_improvable());
        EXPECT_TRUE(y(0).is_objective_improvable());
        EXPECT_TRUE(x(0).is_feasibility_improvable());
        EXPECT_TRUE(y(0).is_feasibility_improvable());
    }
    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x", -10, 10);
        auto& y = model.create_variable("y", -10, 10);

        [[maybe_unused]] auto& g = model.create_constraint("g", x - y >= 0);

        model.maximize(-x + y);
        model.builder().update_derived_components(true, false, 1);
        model.builder()
            .setup_positive_and_negative_coefficient_mutable_variable_ptrs(
                false, 1);

        x = -10;
        y = -10;

        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_FALSE(x(0).is_objective_improvable());
        EXPECT_TRUE(y(0).is_objective_improvable());
        EXPECT_FALSE(x(0).is_feasibility_improvable());
        EXPECT_FALSE(y(0).is_feasibility_improvable());

        x = 10;
        y = 10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_TRUE(x(0).is_objective_improvable());
        EXPECT_FALSE(y(0).is_objective_improvable());
        EXPECT_FALSE(x(0).is_feasibility_improvable());
        EXPECT_FALSE(y(0).is_feasibility_improvable());

        x = -10;
        y = 10;
        model.updater().update();
        model.updater().update_variable_objective_improvabilities();
        model.updater().update_variable_feasibility_improvabilities();
        EXPECT_FALSE(x(0).is_objective_improvable());
        EXPECT_FALSE(y(0).is_objective_improvable());
        EXPECT_TRUE(x(0).is_feasibility_improvable());
        EXPECT_TRUE(y(0).is_feasibility_improvable());
    }
}

/*****************************************************************************/
TEST(TestUpdater, update_fast) {
    model::Model<int, double> model;

    auto sequence = utility::sequence(10);

    auto& x = model.create_variables("x", 10, 0, 1);
    auto& p = model.create_expression("p", x.dot(sequence) + 1);
    model.create_constraint("g", x.selection());

    x(0) = 1;

    model.minimize(p);
    model.builder().update_derived_components(true, false, 1);
    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.run(option::selection_mode::Independent, false, false,
                            1);

    model.updater().update();

    neighborhood::Move<int, double> move;
    move.as_general();
    move.type = neighborhood::MoveType::Selection;
    move.general.alterations.emplace_back(&x(0), 0);
    move.general.alterations.emplace_back(&x(9), 1);

    /// 1. update_fast with is_off_screening = false
    model.updater().update_fast(move, 10.0, true, false);

    EXPECT_EQ(10, model.objective().value());
    EXPECT_EQ(0, x(0).value());
    EXPECT_EQ(1, x(9).value());
    EXPECT_EQ(&x(9), model.selections().front().selected_variable_ptr);
    EXPECT_TRUE(model.is_feasible());

    /// 2. update_fast with is_off_screening = true
    neighborhood::Move<int, double> move_back;
    move_back.as_general();
    move_back.type = neighborhood::MoveType::Selection;
    move_back.general.alterations.emplace_back(&x(9), 0);
    move_back.general.alterations.emplace_back(&x(0), 1);

    model.updater().update_fast(move_back, 1.0, true, true);
    EXPECT_EQ(1, model.objective().value());
    EXPECT_EQ(1, x(0).value());
    EXPECT_EQ(0, x(9).value());
    EXPECT_EQ(&x(0), model.selections().front().selected_variable_ptr);
    EXPECT_TRUE(model.is_feasible());
}

/*****************************************************************************/
TEST(TestUpdater, update_dependent_variables_and_disabled_constraints) {
    model::Model<int, double> model;
    option::Option            option;

    auto& x = model.create_variable("x", 0, 10);
    auto& y = model.create_variable("y", 0, 10);

    auto& g = model.create_constraint("g", x == 2 * y);
    auto& h = model.create_constraint("h", x + y <= 100);
    h.disable();

    model.builder().update_derived_components(true, false, 1);
    EXPECT_EQ("Constant Ratio Integers", g(0).type_label());
    preprocess::DependentIntegerVariableExtractor<int, double>
        dependent_integer_variable_extractor(&model);
    dependent_integer_variable_extractor.run(option, false);
    model.builder().update_derived_components(true, false, 1);

    x(0) = 0;
    y(0) = 10;
    EXPECT_EQ(0, x.value());
    EXPECT_EQ(0, h.constraint_value());
    model.updater().update_dependent_variables_and_disabled_constraints();
    EXPECT_EQ(20, x.value());
    EXPECT_EQ(-70, h.constraint_value());
}

/*****************************************************************************/
TEST(TestUpdater, update_variable_bounds) {
    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x", 0, 200);
        auto& y = model.create_variable("y", 0, 200);
        model.minimize(x + 3 * y);
        model.problem_size_reducer().setup(&model);
        model.updater().update_variable_bounds(100, true, false);

        EXPECT_EQ(100, x(0).upper_bound());
        EXPECT_EQ(33, y(0).upper_bound());
    }

    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x", 0, 200);
        auto& y = model.create_variable("y", 0, 200);
        model.minimize(x - 3 * y);
        model.problem_size_reducer().setup(&model);
        model.updater().update_variable_bounds(100, true, false);

        EXPECT_EQ(200, x(0).upper_bound());
        EXPECT_EQ(200, y(0).upper_bound());
    }

    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x", 0, 200);
        auto& y = model.create_variable("y", 0, 200);
        model.maximize(x + 3 * y);
        model.problem_size_reducer().setup(&model);
        model.updater().update_variable_bounds(100, true, false);

        EXPECT_EQ(0, x(0).lower_bound());
        EXPECT_EQ(0, y(0).lower_bound());
    }

    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x", 0, 200);
        auto& y = model.create_variable("y", 0, 200);
        model.maximize(x - 3 * y);
        model.problem_size_reducer().setup(&model);
        model.updater().update_variable_bounds(100, true, false);

        EXPECT_EQ(100, x(0).lower_bound());
        EXPECT_EQ(0, y(0).lower_bound());
    }

    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x", 0, 200);
        auto& y = model.create_variable("y", 0, 200);
        model.maximize(x + 3 * y);
        model.problem_size_reducer().setup(&model);
        model.updater().update_variable_bounds(100, false, false);

        EXPECT_EQ(100, x(0).upper_bound());
        EXPECT_EQ(33, y(0).upper_bound());
    }

    {
        model::Model<int, double> model;

        auto& x = model.create_variable("x", 0, 100);
        auto& y = model.create_variable("y", 0, 100);
        model.minimize(x + 3 * y);

        option::Option option;
        model.reference().setup(&model);
        model.reference().update_variable_reference();
        model.neighborhood().setup(&model, option);

        model.neighborhood().integer().enable();
        EXPECT_TRUE(model.neighborhood().integer().is_enabled());

        model.problem_size_reducer().setup(&model);
        // Tighten bounds: y in [0, 1] becomes binary
        model.updater().update_variable_bounds(3, true, false);

        EXPECT_TRUE(model.neighborhood().integer().is_enabled());
        EXPECT_EQ(model_component::VariableType::Binary, y(0).type());
        EXPECT_EQ(1u,
                  model.reference().variable_type.binary_variable_ptrs.size());
        EXPECT_EQ(1u,
                  model.reference().variable_type.integer_variable_ptrs.size());
    }
}

/*****************************************************************************/
TEST(TestUpdater, update_violative_constraint_ptrs_and_feasibility) {
    model::Model<int, double> model;

    auto&                  x = model.create_variable("x", 0, 10);
    [[maybe_unused]] auto& g = model.create_constraint("g", x <= 5);

    model.builder().update_derived_components(true, false, 1);

    x = 4;
    model.updater().update();  // include update_feasibility()
    EXPECT_TRUE(model.is_feasible());
    EXPECT_TRUE(model.current_violative_constraint_ptrs().empty());

    x = 5;
    model.updater().update();
    EXPECT_TRUE(model.is_feasible());
    EXPECT_TRUE(model.current_violative_constraint_ptrs().empty());

    x = 6;
    model.updater().update();
    EXPECT_FALSE(model.is_feasible());
    EXPECT_EQ(
        1, static_cast<int>(model.current_violative_constraint_ptrs().size()));

    x = 5;
    model.updater().update();
    EXPECT_TRUE(model.is_feasible());
    EXPECT_TRUE(model.current_violative_constraint_ptrs().empty());
}

/*****************************************************************************/
TEST(TestUpdater, reset_variable_objective_improvabilities_arg_void) {
    model::Model<int, double> model;

    auto& x = model.create_variable("x", 0, 1);
    auto& y = model.create_variables("y", 10, 0, 1);
    model.minimize(x + y.sum());
    model.builder().update_derived_components(true, false, 1);
    model.builder()
        .setup_positive_and_negative_coefficient_mutable_variable_ptrs(false,
                                                                       1);

    x(0) = 1;
    for (int i = 0; i < 10; i++) {
        y(i) = 1;
    }
    model.updater().update();
    model.updater().update_variable_objective_improvabilities();

    EXPECT_TRUE(x(0).is_objective_improvable());
    for (int i = 0; i < 10; i++) {
        EXPECT_TRUE(y(i).is_objective_improvable());
    }
    model.updater().reset_variable_objective_improvabilities();

    EXPECT_FALSE(x(0).is_objective_improvable());
    for (int i = 0; i < 10; i++) {
        EXPECT_FALSE(y(i).is_objective_improvable());
    }
}

/*****************************************************************************/
TEST(TestUpdater, reset_variable_feasibility_improvabilities_arg_void) {
    model::Model<int, double> model;

    auto& x = model.create_variable("x", 0, 1);
    auto& y = model.create_variables("y", 10, 0, 1);
    auto& g = model.create_constraints("g", 11);
    g(0)    = x <= 0;
    for (int i = 0; i < 10; i++) {
        g(i + 1) = y(i) <= 0;
    }
    model.builder().update_derived_components(true, false, 1);
    model.builder()
        .setup_positive_and_negative_coefficient_mutable_variable_ptrs(false,
                                                                       1);

    x(0) = 1;
    for (int i = 0; i < 10; i++) {
        y(i) = 1;
    }
    model.updater().update();
    model.updater().update_variable_feasibility_improvabilities();

    EXPECT_TRUE(x(0).is_feasibility_improvable());
    for (int i = 0; i < 10; i++) {
        EXPECT_TRUE(y(i).is_feasibility_improvable());
    }
    model.updater().reset_variable_feasibility_improvabilities();

    EXPECT_FALSE(x(0).is_feasibility_improvable());
    for (int i = 0; i < 10; i++) {
        EXPECT_FALSE(y(i).is_feasibility_improvable());
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

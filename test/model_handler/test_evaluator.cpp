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
class TestEvaluator : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestEvaluator, create_evaluation_score) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 2, 0, 1);
    model.minimize(x(0) + x(1));
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.set_global_penalty_coefficient(1000.0);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    x(0) = 1;
    x(1) = 1;
    model.updater().update();

    const auto SCORE_IMPROVING =
        model.evaluator().create_evaluation_score(1.0, 0.0, 0.0, true);
    EXPECT_TRUE(SCORE_IMPROVING.is_feasible());
    EXPECT_TRUE(SCORE_IMPROVING.is_objective_improvable());
    EXPECT_TRUE(SCORE_IMPROVING.is_feasibility_improvable());
    EXPECT_TRUE(SCORE_IMPROVING.is_improvable());
    EXPECT_DOUBLE_EQ(1.0, SCORE_IMPROVING.local_augmented_objective);
    EXPECT_DOUBLE_EQ(1.0, SCORE_IMPROVING.global_augmented_objective);

    const auto SCORE_INFEASIBLE =
        model.evaluator().create_evaluation_score(3.0, 2.0, 50.0, false);
    EXPECT_FALSE(SCORE_INFEASIBLE.is_feasible());
    EXPECT_FALSE(SCORE_INFEASIBLE.is_objective_improvable());
    EXPECT_FALSE(SCORE_INFEASIBLE.is_feasibility_improvable());
    EXPECT_FALSE(SCORE_INFEASIBLE.is_improvable());
    EXPECT_DOUBLE_EQ(53.0, SCORE_INFEASIBLE.local_augmented_objective);
    EXPECT_DOUBLE_EQ(2003.0, SCORE_INFEASIBLE.global_augmented_objective);
}

/*****************************************************************************/
TEST_F(TestEvaluator, evaluate) {
    /// minimize
    {
        model::Model<int, double> model;

        auto sequence = utility::sequence(10);

        auto& x = model.create_variables("x", 10, 0, 1);
        auto& p = model.create_expression("p", x.dot(sequence) + 1);
        [[maybe_unused]] auto& g = model.create_constraint("g", x.sum() <= 5);
        [[maybe_unused]] auto& h =
            model.create_constraint("h", x(0) + x(1) <= 1);

        g(0).local_penalty_coefficient_less()    = 100;
        g(0).local_penalty_coefficient_greater() = 100;
        h(0).local_penalty_coefficient_less()    = 100;
        h(0).local_penalty_coefficient_greater() = 100;

        model.minimize(p);
        model.set_global_penalty_coefficient(10000);
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Independent, false,
                                false, 1);

        for (auto&& element : x.flat_indexed_variables()) {
            element = 1;
        }

        model.updater().update();
        auto score_before = model.evaluator().evaluate({});

        {
            neighborhood::Move<int, double> move;
            move.as_general();
            for (auto&& element : x.flat_indexed_variables()) {
                move.general.alterations.emplace_back(&element, 1);
                for (auto&& constraint_ptr :
                     element.related_constraint_ptrs()) {
                    move.general.related_constraint_ptrs.push_back(
                        constraint_ptr);
                }
            }
            move.sort_and_unique_related_constraint_ptrs();

            auto score_after_0 = model.evaluator().evaluate(move);
            auto score_after_1 = model.evaluator().evaluate(move, score_before);

            EXPECT_EQ(46, score_after_0.objective);
            EXPECT_EQ(5 + 1, score_after_0.total_violation);
            EXPECT_EQ(5 * 100 + 100, score_after_0.local_penalty);
            EXPECT_EQ(5 * 10000 + 10000, score_after_0.global_penalty);
            EXPECT_EQ(46 + 5 * 100 + 100,
                      score_after_0.local_augmented_objective);
            EXPECT_EQ(46 + 5 * 10000 + 10000,
                      score_after_0.global_augmented_objective);
            EXPECT_FALSE(score_after_0.is_objective_improvable);
            EXPECT_FALSE(score_after_0.is_feasibility_improvable);
            EXPECT_FALSE(score_after_0.is_feasible);

            EXPECT_EQ(46, score_after_1.objective);
            EXPECT_EQ(5 + 1, score_after_1.total_violation);
            EXPECT_EQ(5 * 100 + 100, score_after_1.local_penalty);
            EXPECT_EQ(5 * 10000 + 10000, score_after_1.global_penalty);
            EXPECT_EQ(46 + 5 * 100 + 100,
                      score_after_1.local_augmented_objective);
            EXPECT_EQ(46 + 5 * 10000 + 10000,
                      score_after_1.global_augmented_objective);
            EXPECT_FALSE(score_after_1.is_objective_improvable);
            EXPECT_FALSE(score_after_1.is_feasibility_improvable);
            EXPECT_FALSE(score_after_1.is_feasible);

            model.updater().update(move);
            score_before = score_after_1;
        }

        {
            neighborhood::Move<int, double> move;
            move.as_general();
            for (auto&& element : x.flat_indexed_variables()) {
                move.general.alterations.emplace_back(&element, 0);
                for (auto&& constraint_ptr :
                     element.related_constraint_ptrs()) {
                    move.general.related_constraint_ptrs.push_back(
                        constraint_ptr);
                }
            }
            move.sort_and_unique_related_constraint_ptrs();

            auto score_after_0 = model.evaluator().evaluate(move);
            auto score_after_1 = model.evaluator().evaluate(move, score_before);

            EXPECT_EQ(1, score_after_0.objective);
            EXPECT_EQ(0, score_after_0.total_violation);
            EXPECT_EQ(0, score_after_0.local_penalty);
            EXPECT_EQ(0, score_after_0.global_penalty);
            EXPECT_EQ(1, score_after_0.local_augmented_objective);
            EXPECT_EQ(1, score_after_0.global_augmented_objective);
            EXPECT_TRUE(score_after_0.is_objective_improvable);
            EXPECT_TRUE(score_after_0.is_feasibility_improvable);
            EXPECT_TRUE(score_after_0.is_feasible);

            EXPECT_EQ(1, score_after_1.objective);
            EXPECT_EQ(0, score_after_1.total_violation);
            EXPECT_EQ(0, score_after_1.local_penalty);
            EXPECT_EQ(0, score_after_1.global_penalty);
            EXPECT_EQ(1, score_after_1.local_augmented_objective);
            EXPECT_EQ(1, score_after_1.global_augmented_objective);
            EXPECT_TRUE(score_after_1.is_objective_improvable);
            EXPECT_TRUE(score_after_1.is_feasibility_improvable);
            EXPECT_TRUE(score_after_1.is_feasible);

            model.updater().update(move);
            score_before = score_after_1;
        }

        {
            neighborhood::Move<int, double> move;
            move.as_general();
            for (int i = 0; i < 5; i++) {
                move.general.alterations.emplace_back(&x(i), 1);
                for (auto&& constraint_ptr : x(i).related_constraint_ptrs()) {
                    move.general.related_constraint_ptrs.push_back(
                        constraint_ptr);
                }
            }
            move.sort_and_unique_related_constraint_ptrs();

            auto score_after_0 = model.evaluator().evaluate(move);
            auto score_after_1 = model.evaluator().evaluate(move, score_before);

            EXPECT_EQ(11, score_after_0.objective);
            EXPECT_EQ(1, score_after_0.total_violation);
            EXPECT_EQ(100, score_after_0.local_penalty);
            EXPECT_EQ(10000, score_after_0.global_penalty);
            EXPECT_EQ(11 + 100, score_after_0.local_augmented_objective);
            EXPECT_EQ(11 + 10000, score_after_0.global_augmented_objective);
            EXPECT_FALSE(score_after_0.is_objective_improvable);
            EXPECT_FALSE(score_after_0.is_feasibility_improvable);
            EXPECT_FALSE(score_after_0.is_feasible);

            EXPECT_EQ(11, score_after_1.objective);
            EXPECT_EQ(1, score_after_1.total_violation);
            EXPECT_EQ(100, score_after_1.local_penalty);
            EXPECT_EQ(10000, score_after_1.global_penalty);
            EXPECT_EQ(11 + 100, score_after_1.local_augmented_objective);
            EXPECT_EQ(11 + 10000, score_after_1.global_augmented_objective);
            EXPECT_FALSE(score_after_1.is_objective_improvable);
            EXPECT_FALSE(score_after_1.is_feasibility_improvable);
            EXPECT_FALSE(score_after_1.is_feasible);

            model.updater().update(move);
            score_before = score_after_1;
        }

        {
            /// Single
            neighborhood::Move<int, double> move;
            move.as_general();
            move.general.alterations.emplace_back(&x(1), 0);
            move.general.related_constraint_ptrs =
                x(1).related_constraint_ptrs();

            auto score_after_0 = model.evaluator().evaluate(move);
            auto score_after_1 = model.evaluator().evaluate(move, score_before);

            EXPECT_EQ(10, score_after_0.objective);
            EXPECT_EQ(0, score_after_0.total_violation);
            EXPECT_EQ(0, score_after_0.local_penalty);
            EXPECT_EQ(0, score_after_0.global_penalty);
            EXPECT_EQ(10, score_after_0.local_augmented_objective);
            EXPECT_EQ(10, score_after_0.global_augmented_objective);
            EXPECT_TRUE(score_after_0.is_objective_improvable);
            EXPECT_TRUE(score_after_0.is_feasibility_improvable);
            EXPECT_TRUE(score_after_0.is_feasible);

            EXPECT_EQ(10, score_after_1.objective);
            EXPECT_EQ(0, score_after_1.total_violation);
            EXPECT_EQ(0, score_after_1.local_penalty);
            EXPECT_EQ(0, score_after_1.global_penalty);
            EXPECT_EQ(10, score_after_1.local_augmented_objective);
            EXPECT_EQ(10, score_after_1.global_augmented_objective);
            EXPECT_TRUE(score_after_1.is_objective_improvable);
            EXPECT_TRUE(score_after_1.is_feasibility_improvable);
            EXPECT_TRUE(score_after_1.is_feasible);

            model.updater().update(move);
            score_before = score_after_1;
        }
    }

    /// maximize
    {
        model::Model<int, double> model;

        auto sequence = utility::sequence(10);

        auto& x = model.create_variables("x", 10, 0, 1);
        auto& p = model.create_expression("p", x.dot(sequence) + 1);
        [[maybe_unused]] auto& g = model.create_constraint("g", x.sum() <= 5);
        [[maybe_unused]] auto& h =
            model.create_constraint("h", x(0) + x(1) <= 1);

        g(0).local_penalty_coefficient_less()    = 100;
        g(0).local_penalty_coefficient_greater() = 100;
        h(0).local_penalty_coefficient_less()    = 100;
        h(0).local_penalty_coefficient_greater() = 100;

        model.maximize(p);
        model.set_global_penalty_coefficient(10000);
        model.builder().setup_unique_names();
        model.builder().update_derived_components(true, false, 1);
        preprocess::SelectionExtractor<int, double> selection_extractor(&model);
        selection_extractor.run(option::selection_mode::Independent, false,
                                false, 1);

        for (auto&& element : x.flat_indexed_variables()) {
            element = 1;
        }
        model.updater().update();
        auto score_before = model.evaluator().evaluate({});

        {
            neighborhood::Move<int, double> move;
            move.as_general();
            for (auto&& element : x.flat_indexed_variables()) {
                move.general.alterations.emplace_back(&element, 1);
                for (auto&& constraint_ptr :
                     element.related_constraint_ptrs()) {
                    move.general.related_constraint_ptrs.push_back(
                        constraint_ptr);
                }
            }
            move.sort_and_unique_related_constraint_ptrs();

            auto score_after_0 = model.evaluator().evaluate(move);
            auto score_after_1 = model.evaluator().evaluate(move, score_before);

            EXPECT_EQ(-46, score_after_0.objective);
            EXPECT_EQ(5 + 1, score_after_0.total_violation);
            EXPECT_EQ(5 * 100 + 100, score_after_0.local_penalty);
            EXPECT_EQ(5 * 10000 + 10000, score_after_0.global_penalty);
            EXPECT_EQ(-46 + 5 * 100 + 100,
                      score_after_0.local_augmented_objective);
            EXPECT_EQ(-46 + 5 * 10000 + 10000,
                      score_after_0.global_augmented_objective);
            EXPECT_FALSE(score_after_0.is_objective_improvable);
            EXPECT_FALSE(score_after_0.is_feasibility_improvable);
            EXPECT_FALSE(score_after_0.is_feasible);

            EXPECT_EQ(-46, score_after_1.objective);
            EXPECT_EQ(5 + 1, score_after_1.total_violation);
            EXPECT_EQ(5 * 100 + 100, score_after_1.local_penalty);
            EXPECT_EQ(5 * 10000 + 10000, score_after_1.global_penalty);
            EXPECT_EQ(-46 + 5 * 100 + 100,
                      score_after_1.local_augmented_objective);
            EXPECT_EQ(-46 + 5 * 10000 + 10000,
                      score_after_1.global_augmented_objective);
            EXPECT_FALSE(score_after_1.is_objective_improvable);
            EXPECT_FALSE(score_after_1.is_feasibility_improvable);
            EXPECT_FALSE(score_after_1.is_feasible);

            model.updater().update(move);
            score_before = score_after_1;
        }
        {
            neighborhood::Move<int, double> move;
            move.as_general();
            for (auto&& element : x.flat_indexed_variables()) {
                move.general.alterations.emplace_back(&element, 0);
                for (auto&& constraint_ptr :
                     element.related_constraint_ptrs()) {
                    move.general.related_constraint_ptrs.push_back(
                        constraint_ptr);
                }
            }
            move.sort_and_unique_related_constraint_ptrs();

            auto score_after_0 = model.evaluator().evaluate(move);
            auto score_after_1 = model.evaluator().evaluate(move, score_before);

            EXPECT_EQ(-1, score_after_0.objective);
            EXPECT_EQ(0, score_after_0.total_violation);
            EXPECT_EQ(0, score_after_0.local_penalty);
            EXPECT_EQ(0, score_after_0.global_penalty);
            EXPECT_EQ(-1, score_after_0.local_augmented_objective);
            EXPECT_EQ(-1, score_after_0.global_augmented_objective);
            EXPECT_FALSE(score_after_0.is_objective_improvable);
            EXPECT_TRUE(score_after_0.is_feasibility_improvable);
            EXPECT_TRUE(score_after_0.is_feasible);

            EXPECT_EQ(-1, score_after_1.objective);
            EXPECT_EQ(0, score_after_0.total_violation);
            EXPECT_EQ(0, score_after_1.local_penalty);
            EXPECT_EQ(0, score_after_1.global_penalty);
            EXPECT_EQ(-1, score_after_1.local_augmented_objective);
            EXPECT_EQ(-1, score_after_1.global_augmented_objective);
            EXPECT_FALSE(score_after_1.is_objective_improvable);
            EXPECT_TRUE(score_after_1.is_feasibility_improvable);
            EXPECT_TRUE(score_after_1.is_feasible);

            model.updater().update(move);
            score_before = score_after_1;
        }

        {
            neighborhood::Move<int, double> move;
            move.as_general();
            for (int i = 0; i < 5; i++) {
                move.general.alterations.emplace_back(&x(i), 1);
                for (auto&& constraint_ptr : x(i).related_constraint_ptrs()) {
                    move.general.related_constraint_ptrs.push_back(
                        constraint_ptr);
                }
            }
            move.sort_and_unique_related_constraint_ptrs();

            auto score_after_0 = model.evaluator().evaluate(move);
            auto score_after_1 = model.evaluator().evaluate(move, score_before);

            EXPECT_EQ(-11, score_after_0.objective);
            EXPECT_EQ(1, score_after_0.total_violation);
            EXPECT_EQ(100, score_after_0.local_penalty);
            EXPECT_EQ(10000, score_after_0.global_penalty);
            EXPECT_EQ(-11 + 100, score_after_0.local_augmented_objective);
            EXPECT_EQ(-11 + 10000, score_after_0.global_augmented_objective);
            EXPECT_TRUE(score_after_0.is_objective_improvable);
            EXPECT_FALSE(score_after_0.is_feasibility_improvable);
            EXPECT_FALSE(score_after_0.is_feasible);

            EXPECT_EQ(-11, score_after_1.objective);
            EXPECT_EQ(1, score_after_1.total_violation);
            EXPECT_EQ(100, score_after_1.local_penalty);
            EXPECT_EQ(10000, score_after_1.global_penalty);
            EXPECT_EQ(-11 + 100, score_after_1.local_augmented_objective);
            EXPECT_EQ(-11 + 10000, score_after_1.global_augmented_objective);
            EXPECT_TRUE(score_after_1.is_objective_improvable);
            EXPECT_FALSE(score_after_1.is_feasibility_improvable);
            EXPECT_FALSE(score_after_1.is_feasible);

            model.updater().update(move);
            score_before = score_after_1;
        }

        {
            /// Single
            neighborhood::Move<int, double> move;
            move.as_general();
            move.general.alterations.emplace_back(&x(1), 0);
            move.general.related_constraint_ptrs =
                x(1).related_constraint_ptrs();

            auto score_after_0 = model.evaluator().evaluate(move);
            auto score_after_1 = model.evaluator().evaluate(move, score_before);

            EXPECT_EQ(-10, score_after_0.objective);
            EXPECT_EQ(0, score_after_0.total_violation);
            EXPECT_EQ(0, score_after_0.local_penalty);
            EXPECT_EQ(0, score_after_0.global_penalty);
            EXPECT_EQ(-10, score_after_0.local_augmented_objective);
            EXPECT_EQ(-10, score_after_0.global_augmented_objective);
            EXPECT_FALSE(score_after_0.is_objective_improvable);
            EXPECT_TRUE(score_after_0.is_feasibility_improvable);
            EXPECT_TRUE(score_after_0.is_feasible);

            EXPECT_EQ(-10, score_after_1.objective);
            EXPECT_EQ(0, score_after_1.total_violation);
            EXPECT_EQ(0, score_after_1.local_penalty);
            EXPECT_EQ(0, score_after_1.global_penalty);
            EXPECT_EQ(-10, score_after_1.local_augmented_objective);
            EXPECT_EQ(-10, score_after_1.global_augmented_objective);
            EXPECT_FALSE(score_after_1.is_objective_improvable);
            EXPECT_TRUE(score_after_1.is_feasibility_improvable);
            EXPECT_TRUE(score_after_1.is_feasible);

            model.updater().update(move);
            score_before = score_after_1;
        }
    }
}

/*****************************************************************************/
TEST_F(TestEvaluator, evaluate_binary_diff) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 4, 0, 1);
    auto& p =
        model.create_expression("p", 2 * x(0) + 3 * x(1) + 4 * x(2) + 5 * x(3));
    auto& g = model.create_constraint("g", x(0) + x(1) <= 1);
    g(0).local_penalty_coefficient_less()    = 100;
    g(0).local_penalty_coefficient_greater() = 100;

    model.minimize(p);
    model.set_global_penalty_coefficient(10000);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    for (auto&& element : x.flat_indexed_variables()) {
        element = 0;
    }
    model.updater().update();

    const auto SCORE_BEFORE = model.evaluator().evaluate({});

    // Binary move: flip x(0) from 0 to 1
    neighborhood::Move<int, double> move;
    move.is_univariable_move      = true;
    move.is_binary_move           = true;
    move.univariable.variable_ptr = &x(0);
    move.univariable.target_value = 1;

    const auto DIFF = model.evaluator().evaluate_binary_diff(move);

    x(0) = 1;
    model.updater().update();
    const auto SCORE_AFTER = model.evaluator().evaluate({});

    EXPECT_DOUBLE_EQ(SCORE_AFTER.local_augmented_objective -
                         SCORE_BEFORE.local_augmented_objective,
                     DIFF.diff_local_augmented_objective);
    EXPECT_DOUBLE_EQ(SCORE_AFTER.global_augmented_objective -
                         SCORE_BEFORE.global_augmented_objective,
                     DIFF.diff_global_augmented_objective);
}

/*****************************************************************************/
TEST_F(TestEvaluator, evaluate_integer_diff) {
    model::Model<int, double> model;

    auto& y = model.create_variables("y", 2, 0, 10);
    auto& p = model.create_expression("p", 3 * y(0) + 5 * y(1));
    auto& g = model.create_constraint("g", y(0) + y(1) <= 5);
    g(0).local_penalty_coefficient_less()    = 50;
    g(0).local_penalty_coefficient_greater() = 50;

    model.minimize(p);
    model.set_global_penalty_coefficient(5000);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    y(0) = 2;
    y(1) = 1;
    model.updater().update();

    const auto SCORE_BEFORE = model.evaluator().evaluate({});

    // Integer move: change y(0) from 2 to 5
    neighborhood::Move<int, double> move;
    move.is_univariable_move      = true;
    move.is_binary_move           = false;
    move.type                     = neighborhood::MoveType::Integer;
    move.univariable.variable_ptr = &y(0);
    move.univariable.target_value = 5;

    const auto DIFF = model.evaluator().evaluate_integer_diff(move);

    y(0) = 5;
    model.updater().update();
    const auto SCORE_AFTER = model.evaluator().evaluate({});

    EXPECT_DOUBLE_EQ(SCORE_AFTER.local_augmented_objective -
                         SCORE_BEFORE.local_augmented_objective,
                     DIFF.diff_local_augmented_objective);
    EXPECT_DOUBLE_EQ(SCORE_AFTER.global_augmented_objective -
                         SCORE_BEFORE.global_augmented_objective,
                     DIFF.diff_global_augmented_objective);
}

/*****************************************************************************/
TEST_F(TestEvaluator, evaluate_single) {
    model::Model<int, double> model;

    auto sequence = utility::sequence(10);

    auto& x = model.create_variables("x", 10, 0, 1);
    auto& p = model.create_expression("p", x.dot(sequence) + 1);
    [[maybe_unused]] auto& g = model.create_constraint("g", x.sum() <= 5);
    [[maybe_unused]] auto& h = model.create_constraint("h", x(0) + x(1) <= 1);

    g(0).local_penalty_coefficient_less()    = 100;
    g(0).local_penalty_coefficient_greater() = 100;
    h(0).local_penalty_coefficient_less()    = 100;
    h(0).local_penalty_coefficient_greater() = 100;

    model.minimize(p);
    model.set_global_penalty_coefficient(10000);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    for (auto&& element : x.flat_indexed_variables()) {
        element = 0;
    }

    model.updater().update();
    auto score_before = model.evaluator().evaluate({});

    // Univariable move: x(1) changed from 0 to 1
    neighborhood::Move<int, double> move;
    move.univariable.variable_ptr = &x(1);
    move.univariable.target_value = 1;
    move.is_univariable_move      = true;

    auto score_default = model.evaluator().evaluate_single(move, score_before);
    auto score_true =
        model.evaluator().evaluate_single<true>(move, score_before);
    auto score_false =
        model.evaluator().evaluate_single<false>(move, score_before);

    // Default template argument must equal evaluate_single<true>
    EXPECT_EQ(score_true.objective, score_default.objective);
    EXPECT_EQ(score_true.total_violation, score_default.total_violation);
    EXPECT_EQ(score_true.local_penalty, score_default.local_penalty);
    EXPECT_EQ(score_true.global_penalty, score_default.global_penalty);
    EXPECT_EQ(score_true.local_augmented_objective,
              score_default.local_augmented_objective);
    EXPECT_EQ(score_true.global_augmented_objective,
              score_default.global_augmented_objective);
    EXPECT_EQ(score_true.is_feasible, score_default.is_feasible);

    // Verify calculated score for x(1) = 1: p = 1*1 + 1 = 2
    EXPECT_DOUBLE_EQ(2.0, score_true.objective);
    EXPECT_DOUBLE_EQ(0.0, score_true.total_violation);
    EXPECT_DOUBLE_EQ(0.0, score_true.local_penalty);
    EXPECT_DOUBLE_EQ(0.0, score_true.global_penalty);
    EXPECT_DOUBLE_EQ(2.0, score_true.local_augmented_objective);
    EXPECT_DOUBLE_EQ(2.0, score_true.global_augmented_objective);
    EXPECT_TRUE(score_true.is_feasible);

    // evaluate_single<false> should yield same feasible result here
    EXPECT_DOUBLE_EQ(2.0, score_false.objective);
    EXPECT_DOUBLE_EQ(0.0, score_false.total_violation);
    EXPECT_DOUBLE_EQ(0.0, score_false.local_penalty);
    EXPECT_DOUBLE_EQ(0.0, score_false.global_penalty);
    EXPECT_DOUBLE_EQ(2.0, score_false.local_augmented_objective);
    EXPECT_DOUBLE_EQ(2.0, score_false.global_augmented_objective);
    EXPECT_TRUE(score_false.is_feasible);

    // Now test violation case: set x(0) = 1, then evaluate changing x(1) to 1
    // (violates h: x(0)+x(1) <= 1)
    x(0) = 1;
    model.updater().update();
    score_before = model.evaluator().evaluate({});

    score_default = model.evaluator().evaluate_single(move, score_before);
    score_true    = model.evaluator().evaluate_single<true>(move, score_before);
    score_false = model.evaluator().evaluate_single<false>(move, score_before);

    EXPECT_EQ(score_true.objective, score_default.objective);
    EXPECT_EQ(score_true.total_violation, score_default.total_violation);
    EXPECT_EQ(score_true.local_penalty, score_default.local_penalty);
    EXPECT_EQ(score_true.global_penalty, score_default.global_penalty);

    EXPECT_DOUBLE_EQ(2.0, score_true.objective);
    EXPECT_DOUBLE_EQ(1.0, score_true.total_violation);
    EXPECT_DOUBLE_EQ(100.0, score_true.local_penalty);
    EXPECT_DOUBLE_EQ(10000.0, score_true.global_penalty);
    EXPECT_EQ(2.0 + 100.0, score_true.local_augmented_objective);
    EXPECT_EQ(2.0 + 10000.0, score_true.global_augmented_objective);
    EXPECT_FALSE(score_true.is_feasible);

    EXPECT_DOUBLE_EQ(2.0, score_false.objective);
    EXPECT_DOUBLE_EQ(1.0, score_false.total_violation);
    EXPECT_DOUBLE_EQ(100.0, score_false.local_penalty);
    EXPECT_DOUBLE_EQ(10000.0, score_false.global_penalty);
    EXPECT_EQ(2.0 + 100.0, score_false.local_augmented_objective);
    EXPECT_EQ(2.0 + 10000.0, score_false.global_augmented_objective);
    EXPECT_FALSE(score_false.is_feasible);
}

/*****************************************************************************/
TEST_F(TestEvaluator, evaluate_bivariable_diff) {
    model::Model<int, double> model;

    auto& x = model.create_variables("x", 2, 0, 1);
    auto& y = model.create_variables("y", 2, 0, 10);
    auto& p = model.create_expression("p", 2 * x(0) + 3 * y(0));
    auto& g = model.create_constraint("g", x(0) + y(0) <= 4);
    g(0).local_penalty_coefficient_less()    = 100;
    g(0).local_penalty_coefficient_greater() = 100;

    model.minimize(p);
    model.set_global_penalty_coefficient(10000);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    x(0) = 0;
    y(0) = 2;
    model.updater().update();

    const auto SCORE_BEFORE = model.evaluator().evaluate({});

    // Bivariable move: alter x(0) to 1, y(0) to 5
    neighborhood::Move<int, double> move;
    move.is_univariable_move              = false;
    move.is_bivariable_move               = true;
    move.bivariable.alterations[0].first  = &x(0);
    move.bivariable.alterations[0].second = 1;
    move.bivariable.alterations[1].first  = &y(0);
    move.bivariable.alterations[1].second = 5;

    const auto DIFF = model.evaluator().evaluate_bivariable_diff(move);

    x(0) = 1;
    y(0) = 5;
    model.updater().update();
    const auto SCORE_AFTER = model.evaluator().evaluate({});

    EXPECT_DOUBLE_EQ(SCORE_AFTER.local_augmented_objective -
                         SCORE_BEFORE.local_augmented_objective,
                     DIFF.diff_local_augmented_objective);
    EXPECT_DOUBLE_EQ(SCORE_AFTER.global_augmented_objective -
                         SCORE_BEFORE.global_augmented_objective,
                     DIFF.diff_global_augmented_objective);
}

/*****************************************************************************/
TEST_F(TestEvaluator, evaluate_selection_diff) {
    model::Model<int, double> model;

    auto sequence = utility::sequence(3);

    auto& x = model.create_variables("x", 3, 0, 1);
    auto& p = model.create_expression("p", x.dot(sequence) + 1);
    model.create_constraint("g", x.selection());
    auto& h = model.create_constraint("h", 2 * x(1) + x(2) <= 1);
    h(0).local_penalty_coefficient_less()    = 100;
    h(0).local_penalty_coefficient_greater() = 100;

    model.minimize(p);
    model.set_global_penalty_coefficient(10000);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.run(option::selection_mode::Independent, false, false,
                            1);

    x(0) = 1;
    x(1) = 0;
    x(2) = 0;
    x(0).select();

    model.updater().update();
    const auto SCORE_BEFORE = model.evaluator().evaluate({});

    // Selection move: swap from x(0)=1, x(1)=0 to x(0)=0, x(1)=1
    neighborhood::Move<int, double> move;
    move.is_univariable_move              = false;
    move.is_selection_move                = true;
    move.is_bivariable_move               = true;
    move.type                             = neighborhood::MoveType::Selection;
    move.bivariable.alterations[0].first  = &x(0);
    move.bivariable.alterations[0].second = 0;
    move.bivariable.alterations[1].first  = &x(1);
    move.bivariable.alterations[1].second = 1;

    const auto DIFF = model.evaluator().evaluate_selection_diff(move);

    x(0) = 0;
    x(1) = 1;
    x(1).select();
    model.updater().update();
    const auto SCORE_AFTER = model.evaluator().evaluate({});

    EXPECT_DOUBLE_EQ(SCORE_AFTER.local_augmented_objective -
                         SCORE_BEFORE.local_augmented_objective,
                     DIFF.diff_local_augmented_objective);
    EXPECT_DOUBLE_EQ(SCORE_AFTER.global_augmented_objective -
                         SCORE_BEFORE.global_augmented_objective,
                     DIFF.diff_global_augmented_objective);
}

/*****************************************************************************/
TEST_F(TestEvaluator, evaluate_multi_diff) {
    model::Model<int, double> model;
    auto&                     x = model.create_variables("x", 3, 0, 5);
    auto&                     c = model.create_constraint("c", x.sum() >= 5);
    c(0).local_penalty_coefficient_less()    = 100.0;
    c(0).local_penalty_coefficient_greater() = 100.0;
    model.minimize(x(0) + 2 * x(1) + 3 * x(2));
    model.set_global_penalty_coefficient(1000.0);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    x(0) = 1;
    x(1) = 1;
    x(2) = 0;
    model.updater().update();
    const auto SCORE_BEFORE = model.evaluator().evaluate({});

    neighborhood::Move<int, double> move;
    move.as_general();
    move.general.alterations.emplace_back(&x(0), 2);
    move.general.alterations.emplace_back(&x(1), 2);
    move.general.alterations.emplace_back(&x(2), 1);
    move.general.related_constraint_ptrs.push_back(&c(0));

    const auto DIFF            = model.evaluator().evaluate_multi_diff(move);
    const auto DIFF_DISPATCHED = model.evaluator().evaluate_diff(move);

    x(0) = 2;
    x(1) = 2;
    x(2) = 1;
    model.updater().update();
    const auto SCORE_AFTER = model.evaluator().evaluate({});

    EXPECT_DOUBLE_EQ(SCORE_AFTER.local_augmented_objective -
                         SCORE_BEFORE.local_augmented_objective,
                     DIFF.diff_local_augmented_objective);
    EXPECT_DOUBLE_EQ(SCORE_AFTER.global_augmented_objective -
                         SCORE_BEFORE.global_augmented_objective,
                     DIFF.diff_global_augmented_objective);
    EXPECT_TRUE(DIFF.is_feasibility_improvable());
    EXPECT_FALSE(DIFF.is_objective_improvable());
    EXPECT_DOUBLE_EQ(DIFF.diff_local_augmented_objective,
                     DIFF_DISPATCHED.diff_local_augmented_objective);
    EXPECT_DOUBLE_EQ(DIFF.diff_global_augmented_objective,
                     DIFF_DISPATCHED.diff_global_augmented_objective);
    EXPECT_EQ(DIFF.flags, DIFF_DISPATCHED.flags);
}

/*****************************************************************************/
TEST_F(TestEvaluator, evaluate_selection) {
    model::Model<int, double> model;

    auto sequence = utility::sequence(3);

    auto& x = model.create_variables("x", 3, 0, 1);
    auto& p = model.create_expression("p", x.dot(sequence) + 1);
    model.create_constraint("g", x.selection());
    auto& h = model.create_constraint("h", 2 * x(1) + x(2) <= 1);
    h(0).local_penalty_coefficient_less()    = 100;
    h(0).local_penalty_coefficient_greater() = 100;

    model.minimize(p);
    model.set_global_penalty_coefficient(10000);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    preprocess::SelectionExtractor<int, double> selection_extractor(&model);
    selection_extractor.run(option::selection_mode::Independent, false, false,
                            1);

    x(0) = 1;
    x(1) = 0;
    x(2) = 0;
    x(0).select();

    model.updater().update();
    auto score_before = model.evaluator().evaluate({});

    /// Selection move: swap from x(0)=1, x(1)=0 to x(0)=0, x(1)=1
    neighborhood::Move<int, double> move;
    move.as_general();
    move.type              = neighborhood::MoveType::Selection;
    move.is_selection_move = true;
    move.general.alterations.emplace_back(&x(0), 0);
    move.general.alterations.emplace_back(&x(1), 1);
    move.general.related_constraint_ptrs =
        x(0).selection_ptr()->related_constraint_ptrs;

    auto score_full = model.evaluator().evaluate(move);
    auto score_selection =
        model.evaluator().evaluate_selection(move, score_before);
    auto score_selection_false =
        model.evaluator().evaluate_selection<false>(move, score_before);

    /// evaluate_selection must match full evaluation
    EXPECT_EQ(score_full.objective, score_selection.objective);
    EXPECT_EQ(score_full.total_violation, score_selection.total_violation);
    EXPECT_EQ(score_full.local_penalty, score_selection.local_penalty);
    EXPECT_EQ(score_full.global_penalty, score_selection.global_penalty);
    EXPECT_EQ(score_full.local_augmented_objective,
              score_selection.local_augmented_objective);
    EXPECT_EQ(score_full.global_augmented_objective,
              score_selection.global_augmented_objective);
    EXPECT_EQ(score_full.is_feasible, score_selection.is_feasible);

    EXPECT_EQ(score_selection.objective, score_selection_false.objective);
    EXPECT_EQ(score_selection.total_violation,
              score_selection_false.total_violation);
}

/*****************************************************************************/
TEST_F(TestEvaluator, evaluate_diff) {
    /// This test is covered by evaluate_multi_diff().
}

/*****************************************************************************/
TEST_F(TestEvaluator, compute_lagrangian) {
    model::Model<int, double> model;

    auto sequence = utility::sequence(10);

    auto& x = model.create_variables("x", 10, 0, 1);
    auto& p = model.create_expression("p", x.dot(sequence) + 1);
    [[maybe_unused]] auto& g = model.create_constraint("g", x.sum() <= 5);
    [[maybe_unused]] auto& h = model.create_constraint("h", x(0) + x(1) <= 1);

    model.minimize(p);
    model.builder().update_derived_components(true, false, 1);

    multi_array::ValueProxy<double> dual_value_proxy(1);
    dual_value_proxy.value() = 100;

    std::vector<multi_array::ValueProxy<double>> dual = {dual_value_proxy,
                                                         dual_value_proxy};

    for (auto&& element : x.flat_indexed_variables()) {
        element = 1;
    }

    model.updater().update();
    auto lagrangian = model.evaluator().compute_lagrangian(dual);

    EXPECT_EQ(46 + 100 * (10 - 5) + 100 * (2 - 1), lagrangian);
}

/*****************************************************************************/
TEST_F(TestEvaluator, compute_naive_dual_bound) {
    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 10, -1, 1);

        model.minimize(x.sum() + 1);
        model.builder().update_derived_components(true, false, 1);

        EXPECT_EQ(-10 + 1, model.evaluator().compute_naive_dual_bound());
    }

    {
        model::Model<int, double> model;

        auto& x = model.create_variables("x", 10, -1, 1);

        model.maximize(x.sum() + 1);
        model.builder().update_derived_components(true, false, 1);

        EXPECT_EQ(10 + 1, model.evaluator().compute_naive_dual_bound());
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
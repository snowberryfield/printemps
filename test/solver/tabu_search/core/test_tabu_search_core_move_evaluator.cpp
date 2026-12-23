/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver;
using namespace printemps::solver::tabu_search::core;

/*****************************************************************************/
class TestTabuSearchCoreMoveEvaluator : public ::testing::Test {
   protected:
    option::Option m_option;

    void SetUp(void) override {
        m_option.output.verbose = option::verbose::Off;
    }

    void build_model(model::IPModel*       a_model_ptr,
                     const option::Option& a_OPTION) const {
        model_handler::Builder<int, double> builder(a_model_ptr);
        builder.build(a_OPTION, false);
    }
};

/*****************************************************************************/
/// Covers: constructor, initialize(), setup()
TEST_F(TestTabuSearchCoreMoveEvaluator, setup) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    auto option = m_option;
    build_model(&model, option);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator;
    EXPECT_NO_THROW(evaluator.setup(&model, &memory, option));

    neighborhood::Move<int, double> move;
    move.as_general();
    EXPECT_EQ(0, evaluator.compute_total_update_count(move));
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, compute_permissibility) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    auto option = m_option;
    build_model(&model, option);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> move;
    move.as_general();
    move.general.alterations.emplace_back(
        x.flat_indexed_variables(0).reference(), 1);

    // Initial local_last_update_iteration is -1000 -> permissible
    EXPECT_TRUE(evaluator.compute_permissibility(move, 0));

    // Variable updated at iteration 5 -> not permissible at duration 4,
    // permissible at duration 5
    x.flat_indexed_variables(0).set_local_last_update_iteration(5);
    EXPECT_FALSE(evaluator.compute_permissibility(move, 4));
    EXPECT_TRUE(evaluator.compute_permissibility(move, 5));
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, compute_total_update_count) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    auto option = m_option;
    build_model(&model, option);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> move;
    move.as_general();
    move.general.alterations.emplace_back(
        x.flat_indexed_variables(0).reference(), 1);

    EXPECT_EQ(0, evaluator.compute_total_update_count(move));

    memory.update(move, 1);
    EXPECT_EQ(1, evaluator.compute_total_update_count(move));
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, evaluate) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    auto option = m_option;
    build_model(&model, option);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> move;
    move.univariable.variable_ptr = x.flat_indexed_variables(0).reference();
    move.univariable.target_value = 1;
    move.is_univariable_move      = true;

    auto score = evaluator.evaluate(move, 0);
    EXPECT_TRUE(score.is_permissible);
    EXPECT_DOUBLE_EQ(score.frequency_penalty, 0.0);
    EXPECT_DOUBLE_EQ(score.lagrangian_penalty, 0.0);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, evaluate_single) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 5);
    model.minimize(x);

    auto option = m_option;
    build_model(&model, option);

    Memory<int, double>                      memory(&model);
    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> move;
    move.univariable.variable_ptr = x.flat_indexed_variables(0).reference();
    move.univariable.target_value = 2;
    move.is_univariable_move      = true;

    const auto SCORE = evaluator.evaluate_single(move, 0);
    EXPECT_TRUE(SCORE.is_permissible);
    EXPECT_DOUBLE_EQ(0.0, SCORE.frequency_penalty);
    EXPECT_DOUBLE_EQ(0.0, SCORE.lagrangian_penalty);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, update_iteration_coefficient) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 5);
    model.minimize(x);

    auto option                                      = m_option;
    option.tabu_search.frequency_penalty_coefficient = 2.0;
    build_model(&model, option);

    Memory<int, double>                      memory(&model);
    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> general_move;
    general_move.as_general();
    general_move.general.alterations.emplace_back(
        x.flat_indexed_variables(0).reference(), 2);
    memory.update(general_move, 1);

    neighborhood::Move<int, double> move;
    move.univariable.variable_ptr = x.flat_indexed_variables(0).reference();
    move.univariable.target_value = 2;
    move.is_univariable_move      = true;

    evaluator.update_iteration_coefficient(0);
    EXPECT_DOUBLE_EQ(0.0, evaluator.evaluate_single(move, 0).frequency_penalty);

    evaluator.update_iteration_coefficient(10);
    EXPECT_GT(evaluator.evaluate_single(move, 0).frequency_penalty, 0.0);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, evaluate_binary) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    auto option = m_option;
    build_model(&model, option);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> move;
    move.univariable.variable_ptr = x.flat_indexed_variables(0).reference();
    move.univariable.target_value = 1;
    move.is_univariable_move      = true;
    move.is_binary_move           = true;

    auto score = evaluator.evaluate(move, 0);
    EXPECT_TRUE(score.is_permissible);
    EXPECT_DOUBLE_EQ(score.frequency_penalty, 0.0);
    EXPECT_DOUBLE_EQ(score.lagrangian_penalty, 0.0);

    auto direct_score = evaluator.evaluate_binary(move, 0);
    EXPECT_TRUE(direct_score.is_permissible);
    EXPECT_DOUBLE_EQ(direct_score.frequency_penalty, 0.0);
    EXPECT_DOUBLE_EQ(direct_score.lagrangian_penalty, 0.0);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, compute_minimum_update_count) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    auto option = m_option;
    build_model(&model, option);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> move;
    move.univariable.variable_ptr = x.flat_indexed_variables(0).reference();
    move.is_univariable_move      = true;

    EXPECT_EQ(0, evaluator.compute_minimum_update_count(move));
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, compute_frequency_penalty) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    auto option = m_option;
    build_model(&model, option);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> move;
    move.univariable.variable_ptr = x.flat_indexed_variables(0).reference();
    move.is_univariable_move      = true;

    EXPECT_DOUBLE_EQ(0.0, evaluator.compute_frequency_penalty(move, 0));
    EXPECT_DOUBLE_EQ(0.0, evaluator.compute_frequency_penalty(move, 1));
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, compute_lagrangian_penalty) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    auto option = m_option;
    build_model(&model, option);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> move;
    move.univariable.variable_ptr = x.flat_indexed_variables(0).reference();
    move.univariable.target_value = 1;
    move.is_univariable_move      = true;
    move.is_binary_move           = true;

    EXPECT_DOUBLE_EQ(0.0, evaluator.compute_lagrangian_penalty(move));

    x.flat_indexed_variables(0).set_lagrangian_coefficient(3.5);
    EXPECT_DOUBLE_EQ(3.5, evaluator.compute_lagrangian_penalty(move));
}

/*****************************************************************************/
TEST(TestTabuSearchCoreMoveSelectionResult, initialize) {
    TabuSearchCoreMoveSelectionResult result;

    EXPECT_EQ(0, result.selected_move_index);
    EXPECT_FALSE(result.is_aspirated);
    EXPECT_FALSE(result.has_permissible);
    EXPECT_DOUBLE_EQ(-1.0, result.cache_hit_rate);
    EXPECT_FALSE(result.selected_solution_score.is_feasible);
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

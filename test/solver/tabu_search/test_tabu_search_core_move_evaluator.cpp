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
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, constructor) {
    /// This test is covered by compute_permissibility().
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, initialize) {
    TabuSearchCoreMoveEvaluator<int, double> evaluator;
    EXPECT_NO_THROW(evaluator.initialize());
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, setup) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    option::Option                      option;
    option.output.verbose = option::verbose::Off;
    model_handler::Builder<int, double> builder(&model);
    builder.build(option, false);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator;
    EXPECT_NO_THROW(evaluator.setup(&model, &memory, option));

    neighborhood::Move<int, double> move;
    move.as_general();
    EXPECT_EQ(evaluator.compute_total_update_count(move), 0);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, compute_permissibility) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    option::Option                      option;
    option.output.verbose = option::verbose::Off;
    model_handler::Builder<int, double> builder(&model);
    builder.build(option, false);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> move;
    move.as_general();
    move.general.alterations.emplace_back(
        x.flat_indexed_variables(0).reference(), 1);

    // Initial local_last_update_iteration is -1000, duration 0 >= -1000 ->
    // permissible
    EXPECT_TRUE(evaluator.compute_permissibility(move, 0));
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, compute_total_update_count) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    option::Option                      option;
    option.output.verbose = option::verbose::Off;
    model_handler::Builder<int, double> builder(&model);
    builder.build(option, false);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> move;
    move.as_general();
    move.general.alterations.emplace_back(
        x.flat_indexed_variables(0).reference(), 1);

    EXPECT_EQ(evaluator.compute_total_update_count(move), 0);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, evaluate) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    option::Option                      option;
    option.output.verbose = option::verbose::Off;
    model_handler::Builder<int, double> builder(&model);
    builder.build(option, false);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> move;
    move.univariable.variable_ptr = x.flat_indexed_variables(0).reference();
    move.univariable.target_value = 1;
    move.is_univariable_move      = true;

    auto score = evaluator.evaluate(move, 0);
    EXPECT_TRUE(score.is_permissible);
    EXPECT_EQ(score.frequency_penalty, 0.0);
    EXPECT_EQ(score.lagrangian_penalty, 0.0);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, evaluate_single) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 5);
    model.minimize(x);

    option::Option                      option;
    option.output.verbose = option::verbose::Off;
    model_handler::Builder<int, double> builder(&model);
    builder.build(option, false);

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

    option::Option option;
    option.output.verbose = option::verbose::Off;
    option.tabu_search.frequency_penalty_coefficient = 2.0;
    model_handler::Builder<int, double> builder(&model);
    builder.build(option, false);

    Memory<int, double>                      memory(&model);
    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);
    EXPECT_NO_THROW(evaluator.update_iteration_coefficient(10));
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, evaluate_binary) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    option::Option                      option;
    option.output.verbose = option::verbose::Off;
    model_handler::Builder<int, double> builder(&model);
    builder.build(option, false);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> move;
    move.univariable.variable_ptr = x.flat_indexed_variables(0).reference();
    move.univariable.target_value = 1;
    move.is_univariable_move      = true;
    move.is_binary_move           = true;

    auto score = evaluator.evaluate(move, 0);
    EXPECT_TRUE(score.is_permissible);
    EXPECT_EQ(score.frequency_penalty, 0.0);
    EXPECT_EQ(score.lagrangian_penalty, 0.0);

    auto direct_score = evaluator.evaluate_binary(move, 0);
    EXPECT_TRUE(direct_score.is_permissible);
    EXPECT_EQ(direct_score.frequency_penalty, 0.0);
    EXPECT_EQ(direct_score.lagrangian_penalty, 0.0);
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, compute_minimum_update_count) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    option::Option                      option;
    option.output.verbose = option::verbose::Off;
    model_handler::Builder<int, double> builder(&model);
    builder.build(option, false);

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

    option::Option                      option;
    option.output.verbose = option::verbose::Off;
    model_handler::Builder<int, double> builder(&model);
    builder.build(option, false);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> move;
    move.univariable.variable_ptr = x.flat_indexed_variables(0).reference();
    move.is_univariable_move      = true;

    EXPECT_EQ(0.0, evaluator.compute_frequency_penalty(move, 0));
    EXPECT_EQ(0.0, evaluator.compute_frequency_penalty(move, 1));
}

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveEvaluator, compute_lagrangian_penalty) {
    model::IPModel model;
    auto&          x = model.create_variable("x", 0, 1);
    model.minimize(x);

    option::Option                      option;
    option.output.verbose = option::verbose::Off;
    model_handler::Builder<int, double> builder(&model);
    builder.build(option, false);

    Memory<int, double> memory(&model);

    TabuSearchCoreMoveEvaluator<int, double> evaluator(&model, &memory, option);

    neighborhood::Move<int, double> move;
    move.univariable.variable_ptr = x.flat_indexed_variables(0).reference();
    move.univariable.target_value = 1;
    move.is_univariable_move      = true;
    move.is_binary_move           = true;

    EXPECT_EQ(0.0, evaluator.compute_lagrangian_penalty(move));
}

/*****************************************************************************/
class TestTabuSearchCoreMoveSelectionResult : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestTabuSearchCoreMoveSelectionResult, initialize) {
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
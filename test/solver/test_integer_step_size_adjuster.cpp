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

/*****************************************************************************/
/// Covers: constructor, initialize(), setup(), adjust()
TEST(TestIntegerStepSizeAdjuster, adjust) {
    // Positive direction: minimize -5*x on [0, 10] from x = 0 with target = 1
    {
        model::IPModel model;
        auto&          x = model.create_variable("x", 0, 10);
        model.minimize(-5 * x);

        option::Option option;
        option.output.verbose = option::verbose::Off;
        model.builder().build(option, false);
        model.updater().update();

        IntegerStepSizeAdjuster<int, double> adjuster;
        adjuster.setup(&model, option);

        neighborhood::Move<int, double> move;
        move.as_general();
        move.type = neighborhood::MoveType::Integer;
        move.general.alterations.emplace_back(
            x.flat_indexed_variables(0).reference(), 1);

        const auto REFERENCE_SCORE = model.evaluator().evaluate({});
        adjuster.adjust(&move, REFERENCE_SCORE);

        EXPECT_GT(move.general.alterations.front().second, 1);
        EXPECT_LE(move.general.alterations.front().second, 10);
    }

    // Negative direction: minimize 5*x on [0, 10] from x = 10 with target = 9
    {
        model::IPModel model;
        auto&          x = model.create_variable("x", 0, 10);
        model.minimize(5 * x);
        x = 10;

        option::Option option;
        option.output.verbose = option::verbose::Off;
        model.builder().build(option, false);
        model.updater().update();

        IntegerStepSizeAdjuster<int, double> adjuster(&model, option);

        neighborhood::Move<int, double> move;
        move.as_general();
        move.type = neighborhood::MoveType::Integer;
        move.general.alterations.emplace_back(
            x.flat_indexed_variables(0).reference(), 9);

        const auto REFERENCE_SCORE = model.evaluator().evaluate({});
        adjuster.adjust(&move, REFERENCE_SCORE);

        EXPECT_LT(move.general.alterations.front().second, 9);
        EXPECT_GE(move.general.alterations.front().second, 0);
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

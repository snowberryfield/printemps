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
TEST(TestKnapsack, knapsack) {
    /*************************************************************************/
    /// Problem statement
    /*************************************************************************/
    int number_of_items = 10000;

    std::vector<int> weights;
    std::vector<int> volumes;
    std::vector<int> prices;

    std::mt19937 engine(0);
    for (int n = 0; n < number_of_items; n++) {
        prices.push_back(static_cast<int>(engine() % 100));
        weights.push_back(prices.back() + static_cast<int>(engine() % 10));
        volumes.push_back(prices.back() + static_cast<int>(engine() % 10));
    }

    /*************************************************************************/
    /// Model object definition
    /*************************************************************************/
    model::IPModel model;

    /*************************************************************************/
    /// Decision variable definitions
    /*************************************************************************/
    auto& x = model.create_variables("x", number_of_items, 0, 1);

    /*************************************************************************/
    /// Expression definitions
    /*************************************************************************/
    auto& total_weight =
        model.create_expression("total_weight", x.dot(weights));

    auto& total_volume =
        model.create_expression("total_volume", x.dot(volumes));

    auto& total_price =  //
        model.create_expression("total_price", x.dot(prices));

    /*************************************************************************/
    /// Constraint definitions
    /*************************************************************************/
    model.create_constraint("total_weight", total_weight <= 30000);
    model.create_constraint("total_volume", total_volume <= 30000);

    /*************************************************************************/
    /// Objective function definition
    /*************************************************************************/
    model.maximize(total_price);

    /// initial value definition
    for (int n = 0; n < number_of_items; n++) {
        x(n) = 0;
    }

    /// solve
    option::Option option;
    option.output.verbose                  = option::verbose::Off;
    option.general.time_max                = 5.0;
    option.tabu_search.outer_iteration_max = 10;

    auto result = solver::solve(&model, option);
    EXPECT_TRUE(result.solution.is_feasible());
    EXPECT_GT(result.solution.objective(), 0.0);

    ASSERT_THROW(solver::solve(&model, option), std::runtime_error);
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

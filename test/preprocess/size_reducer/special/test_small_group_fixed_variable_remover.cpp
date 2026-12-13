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
TEST(TestSmallGroupFixedVariableRemover, initialize) {
    model::Model<int, double>                               model;
    preprocess::SmallGroupFixedVariableRemover<int, double> remover(&model);
    remover.initialize();
}

/*****************************************************************************/
TEST(TestSmallGroupFixedVariableRemover, setup) {
    model::Model<int, double>                               model;
    preprocess::SmallGroupFixedVariableRemover<int, double> remover;
    remover.setup(&model);
}

/*****************************************************************************/
TEST(TestSmallGroupFixedVariableRemover, apply) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST(TestSmallGroupFixedVariableRemover, run) {
    /// case 01: fallback extraction from explicit solutions
    {
        model::Model<int, double> model;

        auto &x = model.create_variables("x", 3, 0, 1);
        model.create_constraint("g_0", x(0) + x(1) <= 1);

        model.builder().update_derived_components(true, false, 1);

        std::vector<model_component::ConstraintGroup<int, double>>
                                                      small_constraint_groups;
        model_component::ConstraintGroup<int, double> group;
        group.solutions.push_back({{&x(0), 0}, {&x(1), 0}});
        group.solutions.push_back({{&x(0), 0}, {&x(1), 1}});
        small_constraint_groups.push_back(group);

        preprocess::SmallGroupFixedVariableRemover<int, double> remover(&model);
        remover.run(small_constraint_groups, false);

        EXPECT_TRUE(x(0).is_fixed());
        EXPECT_EQ(0, x(0).value());
        EXPECT_FALSE(x(1).is_fixed());
    }

    /// case 02: direct extraction from precomputed fixed_variables
    {
        model::Model<int, double> model;

        auto &x = model.create_variables("x", 3, 0, 1);
        model.create_constraint("g_0", x(0) + x(1) + x(2) <= 2);

        model.builder().update_derived_components(true, false, 1);

        std::vector<model_component::ConstraintGroup<int, double>>
                                                      small_constraint_groups;
        model_component::ConstraintGroup<int, double> group;
        group.number_of_solutions = 4;
        group.fixed_variables.emplace_back(&x(0), 1);
        group.fixed_variables.emplace_back(&x(2), 0);
        small_constraint_groups.push_back(group);

        preprocess::SmallGroupFixedVariableRemover<int, double> remover(&model);
        const auto RESULT = remover.run(small_constraint_groups, false);

        EXPECT_EQ(2, RESULT.number_of_fixed_variables);
        EXPECT_TRUE(x(0).is_fixed());
        EXPECT_EQ(1, x(0).value());
        EXPECT_FALSE(x(1).is_fixed());
        EXPECT_TRUE(x(2).is_fixed());
        EXPECT_EQ(0, x(2).value());
    }
}

/*****************************************************************************/
TEST(TestSmallGroupFixedVariableRemover, LABEL) {
    EXPECT_EQ("Small Group Fixed Variable Remover",
              (preprocess::SmallGroupFixedVariableRemover<int, double>::LABEL));
}

/*****************************************************************************/
TEST(TestSmallGroupFixedVariableRemover, extract) {
    /// This test is covered by run().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

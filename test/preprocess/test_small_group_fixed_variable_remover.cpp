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
class TestSmallGroupFixedVariableRemover : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestSmallGroupFixedVariableRemover, LABEL) {
    EXPECT_EQ(
        "Small Group Fixed Variable Remover",
        (preprocess::SmallGroupFixedVariableRemover<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestSmallGroupFixedVariableRemover, setup) {
    model::Model<int, double>                              model;
    preprocess::SmallGroupFixedVariableRemover<int, double> remover;
    remover.setup(&model);
}

/*****************************************************************************/
TEST_F(TestSmallGroupFixedVariableRemover, initialize) {
    model::Model<int, double>                              model;
    preprocess::SmallGroupFixedVariableRemover<int, double> remover(&model);
    remover.initialize();
}

/*****************************************************************************/
TEST_F(TestSmallGroupFixedVariableRemover, extract) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestSmallGroupFixedVariableRemover, apply) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestSmallGroupFixedVariableRemover, print) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestSmallGroupFixedVariableRemover, run) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 3, 0, 1);
    model.create_constraint("g_0", x(0) + x(1) <= 1);

    model.builder().update_derived_components();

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

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

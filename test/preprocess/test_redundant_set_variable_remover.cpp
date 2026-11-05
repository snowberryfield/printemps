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
class TestRedundantSetVariableRemover : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestRedundantSetVariableRemover, LABEL) {
    EXPECT_EQ(
        "Redundant Set Variable Remover",
        (preprocess::RedundantSetVariableRemover<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestRedundantSetVariableRemover, setup) {
    model::Model<int, double>                            model;
    preprocess::RedundantSetVariableRemover<int, double> remover;
    remover.setup(&model);
}

/*****************************************************************************/
TEST_F(TestRedundantSetVariableRemover, initialize) {
    model::Model<int, double>                            model;
    preprocess::RedundantSetVariableRemover<int, double> remover(&model);
    remover.initialize();
}

/*****************************************************************************/
TEST_F(TestRedundantSetVariableRemover, extract) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestRedundantSetVariableRemover, apply) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestRedundantSetVariableRemover, print) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestRedundantSetVariableRemover, run) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 9, 0, 1);
    auto &g = model.create_constraints("g", 9);

    g(0) = x(0) + x(1) + x(2) <= 1;
    g(1) = x(0) + x(1) + x(2) == 1;
    g(2) = x(0) + x(1) + x(2) >= 1;
    g(3) = x(3) + x(4) + x(5) <= 1;
    g(4) = x(3) + x(4) + x(5) == 1;
    g(5) = x(3) + x(4) + x(5) >= 1;
    g(6) = x(6) + x(7) + x(8) <= 1;
    g(7) = x(6) + x(7) + x(8) == 1;
    g(8) = x(6) + x(7) + x(8) >= 1;

    model.minimize(x(0) + x(1) + x(2)        //
                   + x(3) - x(4) - 2 * x(5)  //
                   + x(6) + x(7) + 2 * x(8));

    model.builder().update_derived_components();

    preprocess::RedundantSetVariableRemover<int, double> remover(&model);
    remover.run(false);

    EXPECT_TRUE(x(3).is_fixed());
    EXPECT_TRUE(x(4).is_fixed());
    EXPECT_TRUE(x(8).is_fixed());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

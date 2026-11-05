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
class TestPrecedenceFixedVariableRemover : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestPrecedenceFixedVariableRemover, LABEL) {
    EXPECT_EQ(
        "Precedence Fixed Variable Remover",
        (preprocess::PrecedenceFixedVariableRemover<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestPrecedenceFixedVariableRemover, setup) {
    model::Model<int, double>                              model;
    preprocess::PrecedenceFixedVariableRemover<int, double> remover;
    remover.setup(&model);
}

/*****************************************************************************/
TEST_F(TestPrecedenceFixedVariableRemover, initialize) {
    model::Model<int, double>                              model;
    preprocess::PrecedenceFixedVariableRemover<int, double> remover(&model);
    remover.initialize();
}

/*****************************************************************************/
TEST_F(TestPrecedenceFixedVariableRemover, extract) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestPrecedenceFixedVariableRemover, apply) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestPrecedenceFixedVariableRemover, print) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestPrecedenceFixedVariableRemover, run) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 4, 0, 1);
    model.create_constraint("g_0", x(0) + x(1) + x(2) + x(3) <= 1);
    model.create_constraint("g_1", x(0) <= x(1));

    model.builder().update_derived_components();

    preprocess::PrecedenceFixedVariableRemover<int, double> remover(&model);
    remover.run(false);

    EXPECT_TRUE(x(0).is_fixed());
    EXPECT_EQ(0, x(0).value());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

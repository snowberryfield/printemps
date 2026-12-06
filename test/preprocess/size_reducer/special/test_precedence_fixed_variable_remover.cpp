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
TEST(TestPrecedenceFixedVariableRemover, initialize) {
    model::Model<int, double>                               model;
    preprocess::PrecedenceFixedVariableRemover<int, double> remover(&model);
    remover.initialize();
}

/*****************************************************************************/
TEST(TestPrecedenceFixedVariableRemover, setup) {
    model::Model<int, double>                               model;
    preprocess::PrecedenceFixedVariableRemover<int, double> remover;
    remover.setup(&model);
}

/*****************************************************************************/
TEST(TestPrecedenceFixedVariableRemover, apply) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST(TestPrecedenceFixedVariableRemover, run) {
    model::Model<int, double> model;

    auto &x = model.create_variables("x", 4, 0, 1);
    model.create_constraint("g_0", x(0) + x(1) + x(2) + x(3) <= 1);
    model.create_constraint("g_1", x(0) <= x(1));

    model.builder().update_derived_components(true, false, 1);

    preprocess::PrecedenceFixedVariableRemover<int, double> remover(&model);
    remover.run(false);

    EXPECT_TRUE(x(0).is_fixed());
    EXPECT_EQ(0, x(0).value());
}

/*****************************************************************************/
TEST(TestPrecedenceFixedVariableRemover, LABEL) {
    EXPECT_EQ("Precedence Fixed Variable Remover",
              (preprocess::PrecedenceFixedVariableRemover<int, double>::LABEL));
}

/*****************************************************************************/
TEST(TestPrecedenceFixedVariableRemover, extract) {
    /// This test is covered by run().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

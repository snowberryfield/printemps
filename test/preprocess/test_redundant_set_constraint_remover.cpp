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
class TestRedundantSetConstraintRemover : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestRedundantSetConstraintRemover, LABEL) {
    EXPECT_EQ(
        "Redundant Set Constraint Remover",
        (preprocess::RedundantSetConstraintRemover<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestRedundantSetConstraintRemover, setup) {
    model::Model<int, double>                              model;
    preprocess::RedundantSetConstraintRemover<int, double> remover;
    remover.setup(&model);
}

/*****************************************************************************/
TEST_F(TestRedundantSetConstraintRemover, initialize) {
    model::Model<int, double>                              model;
    preprocess::RedundantSetConstraintRemover<int, double> remover(&model);
    remover.initialize();
}

/*****************************************************************************/
TEST_F(TestRedundantSetConstraintRemover, extract) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestRedundantSetConstraintRemover, apply) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestRedundantSetConstraintRemover, print) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestRedundantSetConstraintRemover, run) {
    model::Model<int, double> model;
    auto                     &x = model.create_variables("x", 10, 0, 1);

    model.create_constraint("c0", x(0) + x(1) == 1);
    model.create_constraint("c1", x.selection());

    model.builder().update_derived_components();

    preprocess::RedundantSetConstraintRemover<int, double> remover(&model);
    const auto RESULT = remover.run(false);

    EXPECT_EQ(8, RESULT.number_of_fixed_variables);
    EXPECT_EQ(1, RESULT.number_of_disabled_constraints);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

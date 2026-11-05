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
class TestDuplicatedConstraintRemover : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestDuplicatedConstraintRemover, LABEL) {
    EXPECT_EQ(
        "Duplicated Constraint Remover",
        (preprocess::DuplicatedConstraintRemover<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestDuplicatedConstraintRemover, setup) {
    model::Model<int, double>                            model;
    preprocess::DuplicatedConstraintRemover<int, double> remover;
    remover.setup(&model);
}

/*****************************************************************************/
TEST_F(TestDuplicatedConstraintRemover, initialize) {
    model::Model<int, double>                            model;
    preprocess::DuplicatedConstraintRemover<int, double> remover(&model);
    remover.initialize();
}

/*****************************************************************************/
TEST_F(TestDuplicatedConstraintRemover, extract) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestDuplicatedConstraintRemover, apply) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestDuplicatedConstraintRemover, print) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestDuplicatedConstraintRemover, run) {
    model::Model<int, double> model;
    auto                     &x  = model.create_variables("x", 4, 0, 10);
    auto                     &c0 = model.create_constraint("c0", 2 * x(0) + x(1) == 10);
    auto                     &c1 = model.create_constraint("c1", 2 * x(0) + x(1) == 10);

    model.builder().update_derived_components();

    preprocess::DuplicatedConstraintRemover<int, double> remover(&model);
    const auto RESULT = remover.run(false);

    EXPECT_EQ(1, RESULT.number_of_disabled_constraints);
    EXPECT_TRUE(c0.is_enabled());
    EXPECT_FALSE(c1.is_enabled());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

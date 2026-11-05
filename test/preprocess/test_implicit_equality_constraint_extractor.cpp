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
class TestImplicitEqualityConstraintExtractor : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown() {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestImplicitEqualityConstraintExtractor, LABEL) {
    EXPECT_EQ(
        "Implicit Equality Constraint Extractor",
        (preprocess::ImplicitEqualityConstraintExtractor<int, double>::LABEL));
}

/*****************************************************************************/
TEST_F(TestImplicitEqualityConstraintExtractor, setup) {
    model::Model<int, double>                                   model;
    preprocess::ImplicitEqualityConstraintExtractor<int, double> extractor;
    extractor.setup(&model);
}

/*****************************************************************************/
TEST_F(TestImplicitEqualityConstraintExtractor, initialize) {
    model::Model<int, double>                                   model;
    preprocess::ImplicitEqualityConstraintExtractor<int, double> extractor(
        &model);
    extractor.initialize();
}

/*****************************************************************************/
TEST_F(TestImplicitEqualityConstraintExtractor, extract) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestImplicitEqualityConstraintExtractor, apply) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestImplicitEqualityConstraintExtractor, print) {
    /// This test is covered by run().
}

/*****************************************************************************/
TEST_F(TestImplicitEqualityConstraintExtractor, run) {
    model::Model<int, double> model;
    auto                     &x  = model.create_variables("x", 4, -10, 10);
    auto                     &c0 = model.create_constraint("c0", x(0) + x(1) <= 10);
    auto                     &c1 = model.create_constraint("c1", x(0) + x(1) >= 10);

    model.builder().update_derived_components();

    preprocess::ImplicitEqualityConstraintExtractor<int, double> extractor(
        &model);
    const auto RESULT = extractor.run(false);

    EXPECT_EQ(1, RESULT.number_of_disabled_constraints);
    EXPECT_FALSE(c0.is_enabled());
    EXPECT_FALSE(c1.is_enabled());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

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
class TestConstraintCompact : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestConstraintCompact, initialize) {
    model_component::ConstraintCompact<int, double> compact;
    EXPECT_DOUBLE_EQ(0.0, compact.constraint_value);
    EXPECT_DOUBLE_EQ(0.0, compact.local_penalty_coefficient_less);
    EXPECT_DOUBLE_EQ(0.0, compact.local_penalty_coefficient_greater);
    EXPECT_EQ(-1, compact.global_index);
    EXPECT_EQ(0, compact.flags);
    EXPECT_EQ(32u, sizeof(compact));

    /// Mutate and reset via initialize()
    compact.constraint_value                  = 5.5;
    compact.local_penalty_coefficient_less    = 2.0;
    compact.local_penalty_coefficient_greater = 3.0;
    compact.global_index                      = 7;
    compact.flags =
        model_component::CONSTRAINT_COMPACT_ENABLED |
        model_component::CONSTRAINT_COMPACT_EVALUATION_IGNORABLE |
        model_component::CONSTRAINT_COMPACT_LESS_OR_EQUAL |
        model_component::CONSTRAINT_COMPACT_GREATER_OR_EQUAL;

    EXPECT_EQ(0x0F, compact.flags);

    compact.initialize();
    EXPECT_DOUBLE_EQ(0.0, compact.constraint_value);
    EXPECT_DOUBLE_EQ(0.0, compact.local_penalty_coefficient_less);
    EXPECT_DOUBLE_EQ(0.0, compact.local_penalty_coefficient_greater);
    EXPECT_EQ(-1, compact.global_index);
    EXPECT_EQ(0, compact.flags);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

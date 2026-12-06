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
TEST(TestMPSConstraint, initialize) {
    mps::MPSConstraint constraint;
    EXPECT_EQ(mps::MPSConstraintSense::Less, constraint.sense);
    EXPECT_EQ("", constraint.name);
    EXPECT_TRUE(constraint.sensitivities.empty());
    EXPECT_DOUBLE_EQ(0.0, constraint.rhs);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
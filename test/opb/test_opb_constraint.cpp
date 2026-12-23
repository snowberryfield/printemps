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
TEST(TestOPBConstraint, initialize) {
    opb::OPBConstraint constraint;
    EXPECT_EQ(opb::OPBConstraintSense::Less, constraint.sense);
    EXPECT_EQ("", constraint.name);
    EXPECT_TRUE(constraint.terms.empty());
    EXPECT_DOUBLE_EQ(0.0, constraint.rhs);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

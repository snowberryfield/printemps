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
TEST(TestOPBObjective, initialize) {
    opb::OPBObjective objective;
    EXPECT_TRUE(objective.is_minimization);
    EXPECT_EQ("", objective.name);
    EXPECT_TRUE(objective.terms.empty());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

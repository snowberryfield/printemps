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
TEST(TestOPBTopCost, initialize) {
    opb::OPBTopCost top_cost;
    EXPECT_FALSE(top_cost.is_defined);
    EXPECT_EQ(std::numeric_limits<int64_t>::max(), top_cost.value);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

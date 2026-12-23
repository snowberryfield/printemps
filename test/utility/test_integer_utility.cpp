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
TEST(TestIntegerUtility, is_integer) {
    EXPECT_TRUE(utility::is_integer(0.0));
    EXPECT_TRUE(utility::is_integer(0));
    EXPECT_TRUE(utility::is_integer(1.0E6));
    EXPECT_FALSE(utility::is_integer(1.1));
}

/*****************************************************************************/
TEST(TestIntegerUtility, ceil_with_offset) {
    EXPECT_DOUBLE_EQ(3.0, utility::ceil_with_offset(2.2, 0.0, 1e-5));
    EXPECT_DOUBLE_EQ(3.0, utility::ceil_with_offset(3.0 + 1e-8, 0.0, 1e-5));
    EXPECT_DOUBLE_EQ(0.0, utility::ceil_with_offset(-0.5, 0.0, 1e-5));
    EXPECT_DOUBLE_EQ(-4.0, utility::ceil_with_offset(-4.8, 0.0, 1e-5));
    EXPECT_DOUBLE_EQ(1.5, utility::ceil_with_offset(1.2, 0.5, 1e-5));
    EXPECT_DOUBLE_EQ(-4.5, utility::ceil_with_offset(-4.8, -0.5, 1e-5));
    EXPECT_TRUE(std::isinf(utility::ceil_with_offset(
        std::numeric_limits<double>::infinity(), 0.0, 1e-5)));
}

/*****************************************************************************/
TEST(TestIntegerUtility, decimal_places) {
    EXPECT_EQ(0, utility::decimal_places(0.0));
    EXPECT_EQ(0, utility::decimal_places(2.0));
    EXPECT_EQ(1, utility::decimal_places(0.5));
    EXPECT_EQ(2, utility::decimal_places(0.25));
    EXPECT_EQ(3, utility::decimal_places(0.125));
    EXPECT_EQ(6, utility::decimal_places(0.333333333333));
}

/*****************************************************************************/
TEST(TestIntegerUtility, luby_value) {
    std::vector<int> expected = {1, 1, 2, 1, 1, 2, 4, 1, 1,
                                 2, 1, 1, 2, 4, 8, 1, 1, 2};
    for (size_t i = 0; i < expected.size(); i++) {
        EXPECT_EQ(expected[i], utility::luby_value(i + 1));
    }

    // Boundary/edge conditions
    EXPECT_EQ(1, utility::luby_value(0));
    EXPECT_EQ(1, utility::luby_value(-1));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

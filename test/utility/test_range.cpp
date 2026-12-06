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
TEST(TestRange, update) {
    {
        utility::Range<int> range;
        range.update(10);
        range.update(-20);
        EXPECT_EQ(-20, range.min());
        EXPECT_EQ(10, range.max());
        EXPECT_EQ(20, range.max_abs());
        EXPECT_EQ(30, range.range());
    }

    {
        utility::Range<double> range;
        range.update(10.0);
        range.update(-20.0);
        EXPECT_DOUBLE_EQ(-20.0, range.min());
        EXPECT_DOUBLE_EQ(10.0, range.max());
        EXPECT_DOUBLE_EQ(20, range.max_abs());
        EXPECT_DOUBLE_EQ(30.0, range.range());
    }
}

/*****************************************************************************/
TEST(TestRange, initialize) {
    {
        utility::Range<int> range;
        EXPECT_EQ(std::numeric_limits<int>::max(), range.min());
        EXPECT_EQ(std::numeric_limits<int>::lowest(), range.max());
    }

    {
        utility::Range<double> range;
        EXPECT_EQ(std::numeric_limits<double>::max(), range.min());
        EXPECT_EQ(std::numeric_limits<double>::lowest(), range.max());
    }
}

/*****************************************************************************/
TEST(TestRange, min) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST(TestRange, max) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST(TestRange, max_abs) {
    /// This test is covered by update().
}

/*****************************************************************************/
TEST(TestRange, range) {
    /// This test is covered by update().
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/
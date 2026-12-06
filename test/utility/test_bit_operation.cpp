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
class TestBitOperation : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestBitOperation, countr_zero) {
    EXPECT_EQ(64, utility::countr_zero(0ULL));
    EXPECT_EQ(0, utility::countr_zero(1ULL));
    EXPECT_EQ(1, utility::countr_zero(2ULL));
    EXPECT_EQ(3, utility::countr_zero(8ULL));
    EXPECT_EQ(0, utility::countr_zero(~0ULL));
    EXPECT_EQ(63, utility::countr_zero(1ULL << 63));
    EXPECT_EQ(32, utility::countr_zero(1ULL << 32));
    EXPECT_EQ(4, utility::countr_zero((1ULL << 4) | (1ULL << 60)));
}

/*****************************************************************************/
TEST_F(TestBitOperation, popcount) {
    EXPECT_EQ(0, utility::popcount(0ULL));
    EXPECT_EQ(1, utility::popcount(1ULL));
    EXPECT_EQ(1, utility::popcount(1ULL << 63));
    EXPECT_EQ(64, utility::popcount(~0ULL));
    EXPECT_EQ(32, utility::popcount(0x5555555555555555ULL));
    EXPECT_EQ(32, utility::popcount(0xAAAAAAAAAAAAAAAAULL));
    EXPECT_EQ(16, utility::popcount(0x0000FFFF00000000ULL));
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

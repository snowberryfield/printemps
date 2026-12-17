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
class TestMIPUtility : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestMIPUtility, parse_double) {
    EXPECT_DOUBLE_EQ(0.0, mip::parse_double("0"));
    EXPECT_DOUBLE_EQ(1.0, mip::parse_double("1"));
    EXPECT_DOUBLE_EQ(-1.0, mip::parse_double("-1"));
    EXPECT_DOUBLE_EQ(3.14159, mip::parse_double("3.14159"));
    EXPECT_DOUBLE_EQ(1.5e-4, mip::parse_double("1.5e-4"));
}

/*****************************************************************************/
TEST_F(TestMIPUtility, parse_double_throws) {
    EXPECT_THROW(mip::parse_double("invalid"), std::runtime_error);
    EXPECT_THROW(mip::parse_double("NaN"), std::runtime_error);
    EXPECT_THROW(mip::parse_double("Inf"), std::runtime_error);
    EXPECT_THROW(mip::parse_double("-inf"), std::runtime_error);
    EXPECT_THROW(mip::parse_double("1e400"), std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestMIPUtility, read_file_to_string) {
    const std::string CONTENT =
        mip::read_file_to_string("./dat/mps/test_03.mps");
    EXPECT_FALSE(CONTENT.empty());
    EXPECT_THROW(mip::read_file_to_string("nonexistent_file.mps"),
                 std::runtime_error);
}

/*****************************************************************************/
TEST_F(TestMIPUtility, format_number) {
    EXPECT_EQ("0", mip::format_number(0.0));
    EXPECT_EQ("0", mip::format_number(-1e-12));
    EXPECT_EQ("42", mip::format_number(42.0));
    EXPECT_EQ("-7", mip::format_number(-7.0));
    EXPECT_EQ("3.5", mip::format_number(3.5));
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

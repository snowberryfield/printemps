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
TEST(TestDateTimeUtility, date_time) {
    const std::string TIMESTAMP = utility::date_time();
    EXPECT_FALSE(TIMESTAMP.empty());
    /// Expected format contains date separators '-' or ':'
    EXPECT_NE(std::string::npos, TIMESTAMP.find(':'));
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

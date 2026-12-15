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
TEST(TestConsoleUtility, is_terminal) {
    const bool RESULT = utility::is_terminal();
    EXPECT_TRUE(RESULT == true || RESULT == false);
}

/*****************************************************************************/
TEST(TestConsoleUtility, is_styling_enabled) {
    const bool RESULT = utility::is_styling_enabled();
#ifdef _PRINTEMPS_STYLING
    EXPECT_EQ(utility::is_terminal(), RESULT);
#else
    EXPECT_FALSE(RESULT);
#endif
}

/*****************************************************************************/
TEST(TestConsoleUtility, compute_visible_length) {
    EXPECT_EQ(0, utility::compute_visible_length(""));
    EXPECT_EQ(5, utility::compute_visible_length("hello"));
    EXPECT_EQ(10, utility::compute_visible_length("\033[36m0.0000e+00\033[0m"));
    EXPECT_EQ(
        14, utility::compute_visible_length("ab\033[1;31m0.0000e+00\033[0mcd"));
}

/*****************************************************************************/
TEST(TestConsoleUtility, print_with_label) {
    testing::internal::CaptureStdout();
    utility::print_with_label("INFO    : ", "short message", false);
    EXPECT_EQ("", testing::internal::GetCapturedStdout());

    const std::string STYLED_MESSAGE =
        "Viol: \033[36m0.0000e+00\033[0m | short";
    testing::internal::CaptureStdout();
    utility::print_with_label("INFO    : ", STYLED_MESSAGE, true);
    const std::string SINGLE_LINE_OUTPUT =
        testing::internal::GetCapturedStdout();
    EXPECT_EQ("INFO    : " + STYLED_MESSAGE + "\n", SINGLE_LINE_OUTPUT);

    const std::string LONG_MESSAGE(100, 'a');
    testing::internal::CaptureStdout();
    utility::print_with_label("INFO    : ", LONG_MESSAGE, true);
    const std::string WRAPPED_OUTPUT = testing::internal::GetCapturedStdout();
    EXPECT_NE(std::string::npos, WRAPPED_OUTPUT.find('\n'));
    EXPECT_GT(WRAPPED_OUTPUT.size(), LONG_MESSAGE.size() + 10);
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

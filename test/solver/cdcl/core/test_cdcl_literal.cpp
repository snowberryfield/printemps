/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::cdcl::core;

/*****************************************************************************/
TEST(TestCDCLLiteral, make_literal) {
    // Variable index 3, positive polarity (sign = 0)
    const int LITERAL_POSITIVE = make_literal(3, 0);
    EXPECT_EQ(literal_variable(LITERAL_POSITIVE), 3);
    EXPECT_EQ(literal_sign(LITERAL_POSITIVE), 0);

    // Variable index 3, negative polarity (sign = 1)
    const int LITERAL_NEGATIVE = make_literal(3, 1);
    EXPECT_EQ(literal_variable(LITERAL_NEGATIVE), 3);
    EXPECT_EQ(literal_sign(LITERAL_NEGATIVE), 1);

    // Literal negate
    EXPECT_EQ(literal_negate(LITERAL_POSITIVE), LITERAL_NEGATIVE);
    EXPECT_EQ(literal_negate(LITERAL_NEGATIVE), LITERAL_POSITIVE);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

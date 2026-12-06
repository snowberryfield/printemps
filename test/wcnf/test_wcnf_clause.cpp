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
TEST(TestWCNFClause, initialize) {
    wcnf::WCNFClause clause;
    EXPECT_TRUE(clause.literals.empty());
    EXPECT_EQ(0u, clause.weight);
    EXPECT_FALSE(clause.is_hard);
    EXPECT_EQ("", clause.name);
}

/*****************************************************************************/
TEST(TestWCNFClause, number_of_negative_literals) {
    wcnf::WCNFClause clause;
    clause.literals = {1, -2, 3, -4, -5};
    EXPECT_EQ(3, clause.number_of_negative_literals());

    clause.literals = {1, 2, 3};
    EXPECT_EQ(0, clause.number_of_negative_literals());

    clause.literals = {-1, -2};
    EXPECT_EQ(2, clause.number_of_negative_literals());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

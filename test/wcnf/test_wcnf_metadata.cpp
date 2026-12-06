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
TEST(TestWCNFMetadata, initialize) {
    wcnf::WCNFMetadata metadata;
    EXPECT_EQ(0, metadata.number_of_variables);
    EXPECT_EQ(0, metadata.number_of_clauses);
    EXPECT_EQ(0, metadata.number_of_hard_clauses);
    EXPECT_EQ(0, metadata.number_of_soft_clauses);
    EXPECT_EQ(0u, metadata.weight_sum);
    EXPECT_EQ(0u, metadata.max_weight);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

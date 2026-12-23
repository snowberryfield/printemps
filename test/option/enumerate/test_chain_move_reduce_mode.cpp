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
TEST(TestChainMoveReduceMode, ChainMoveReduceModeMap) {
    using namespace printemps::option::chain_move_reduce_mode;
    EXPECT_EQ(OverlapRate, ChainMoveReduceModeMap.at("OverlapRate"));
    EXPECT_EQ(Shuffle, ChainMoveReduceModeMap.at("Shuffle"));
}

/*****************************************************************************/
TEST(TestChainMoveReduceMode, ChainMoveReduceModeInverseMap) {
    using namespace printemps::option::chain_move_reduce_mode;
    EXPECT_EQ("OverlapRate", ChainMoveReduceModeInverseMap.at(OverlapRate));
    EXPECT_EQ("Shuffle", ChainMoveReduceModeInverseMap.at(Shuffle));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

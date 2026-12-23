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
TEST(TestTabuMode, TabuModeMap) {
    using namespace printemps::option::tabu_mode;
    EXPECT_EQ(All, TabuModeMap.at("All"));
    EXPECT_EQ(Any, TabuModeMap.at("Any"));
}

/*****************************************************************************/
TEST(TestTabuMode, TabuModeInverseMap) {
    using namespace printemps::option::tabu_mode;
    EXPECT_EQ("All", TabuModeInverseMap.at(All));
    EXPECT_EQ("Any", TabuModeInverseMap.at(Any));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

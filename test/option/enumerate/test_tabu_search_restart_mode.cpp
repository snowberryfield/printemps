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
TEST(TestTabuSearchRestartMode, TabuSearchRestartModeMap) {
    using namespace printemps::option::tabu_search_restart_mode;
    EXPECT_EQ(TabuSearchRestartMode::Simple,
              TabuSearchRestartModeMap.at("Simple"));
    EXPECT_EQ(TabuSearchRestartMode::Smart,
              TabuSearchRestartModeMap.at("Smart"));
    EXPECT_EQ(2, static_cast<int>(TabuSearchRestartModeMap.size()));
}

/*****************************************************************************/
TEST(TestTabuSearchRestartMode, TabuSearchRestartModeInverseMap) {
    using namespace printemps::option::tabu_search_restart_mode;
    EXPECT_EQ("Simple", TabuSearchRestartModeInverseMap.at(
                            TabuSearchRestartMode::Simple));
    EXPECT_EQ("Smart",
              TabuSearchRestartModeInverseMap.at(TabuSearchRestartMode::Smart));
    EXPECT_EQ(2, static_cast<int>(TabuSearchRestartModeInverseMap.size()));
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

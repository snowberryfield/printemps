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
TEST(TestLocalSearchOption, initialize) {
    using namespace printemps::option;
    LocalSearchOption option;
    option.is_enabled    = !LocalSearchOption::DEFAULT_IS_ENABLED;
    option.iteration_max = 123;
    option.initialize();
    EXPECT_EQ(                                  //
        LocalSearchOption::DEFAULT_IS_ENABLED,  //
        option.is_enabled);

    EXPECT_EQ(                                     //
        LocalSearchOption::DEFAULT_ITERATION_MAX,  //
        option.iteration_max);

    EXPECT_DOUBLE_EQ(                         //
        LocalSearchOption::DEFAULT_TIME_MAX,  //
        option.time_max);

    EXPECT_EQ(                                    //
        LocalSearchOption::DEFAULT_LOG_INTERVAL,  //
        option.log_interval);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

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
TEST(TestLagrangeDualOption, initialize) {
    using namespace printemps::option;
    LagrangeDualOption option;
    option.is_enabled    = !LagrangeDualOption::DEFAULT_IS_ENABLED;
    option.iteration_max = 123;
    option.initialize();
    EXPECT_EQ(                                   //
        LagrangeDualOption::DEFAULT_IS_ENABLED,  //
        option.is_enabled);
    EXPECT_FALSE(option.is_enabled);

    EXPECT_EQ(                                      //
        LagrangeDualOption::DEFAULT_ITERATION_MAX,  //
        option.iteration_max);

    EXPECT_DOUBLE_EQ(                          //
        LagrangeDualOption::DEFAULT_TIME_MAX,  //
        option.time_max);

    EXPECT_DOUBLE_EQ(  //
        LagrangeDualOption::DEFAULT_STEP_SIZE_EXTEND_RATE,
        option.step_size_extend_rate);

    EXPECT_DOUBLE_EQ(  //
        LagrangeDualOption::DEFAULT_STEP_SIZE_REDUCE_RATE,
        option.step_size_reduce_rate);

    EXPECT_DOUBLE_EQ(                           //
        LagrangeDualOption::DEFAULT_TOLERANCE,  //
        option.tolerance);

    EXPECT_DOUBLE_EQ(                            //
        LagrangeDualOption::DEFAULT_QUEUE_SIZE,  //
        option.queue_size);

    EXPECT_EQ(                                     //
        LagrangeDualOption::DEFAULT_LOG_INTERVAL,  //
        option.log_interval);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

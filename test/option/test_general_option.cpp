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
TEST(TestGeneralOption, initialize) {
    using namespace printemps::option;
    GeneralOption option;
    option.time_max = 12.5;
    option.seed     = 42;
    option.initialize();
    EXPECT_DOUBLE_EQ(                     //
        GeneralOption::DEFAULT_TIME_MAX,  //
        option.time_max);

    EXPECT_DOUBLE_EQ(                                   //
        GeneralOption::DEFAULT_TARGET_OBJECTIVE_VALUE,  //
        option.target_objective_value);

    EXPECT_EQ(                        //
        GeneralOption::DEFAULT_SEED,  //
        option.seed);

    EXPECT_EQ(                                      //
        GeneralOption::DEFAULT_ALGORITHM_SEQUENCE,  //
        option.algorithm_sequence);
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

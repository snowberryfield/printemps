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
TEST(TestEvaluationCacheOption, initialize) {
    using namespace printemps::option;
    EvaluationCacheOption option;
    EXPECT_EQ(                                      //
        EvaluationCacheOption::DEFAULT_IS_ENABLED,  //
        option.is_enabled);

    EXPECT_EQ(                                          //
        EvaluationCacheOption::DEFAULT_MAX_EDGE_COUNT,  //
        option.max_edge_count);

    EXPECT_DOUBLE_EQ(                                            //
        EvaluationCacheOption::DEFAULT_SURVIVAL_RATE_THRESHOLD,  //
        option.survival_rate_threshold);

    EXPECT_DOUBLE_EQ(                                             //
        EvaluationCacheOption::DEFAULT_SCREENING_RATE_THRESHOLD,  //
        option.screening_rate_threshold);

    EXPECT_DOUBLE_EQ(                                                  //
        EvaluationCacheOption::DEFAULT_DENSE_VARIABLE_RATE_THRESHOLD,  //
        option.dense_variable_rate_threshold);
}

/*****************************************************************************/
TEST(TestEvaluationCacheOption, print) {
    /// This test is covered by test_option.cpp.
}

/*****************************************************************************/
TEST(TestEvaluationCacheOption, setup) {
    /// This test is covered by test_option.cpp.
}

/*****************************************************************************/
TEST(TestEvaluationCacheOption, to_json) {
    /// This test is covered by test_option.cpp.
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

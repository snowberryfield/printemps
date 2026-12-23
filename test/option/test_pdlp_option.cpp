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
TEST(TestPDLPOption, initialize) {
    using namespace printemps::option;
    PDLPOption option;
    option.is_enabled    = !PDLPOption::DEFAULT_IS_ENABLED;
    option.iteration_max = 123;
    option.initialize();
    EXPECT_EQ(                           //
        PDLPOption::DEFAULT_IS_ENABLED,  //
        option.is_enabled);
    EXPECT_FALSE(option.is_enabled);

    EXPECT_EQ(                       //
        PDLPOption::DEFAULT_TARGET,  //
        option.target);
    EXPECT_EQ(pdlp_target::Binary, option.target);

    EXPECT_EQ(                              //
        PDLPOption::DEFAULT_ITERATION_MAX,  //
        option.iteration_max);

    EXPECT_DOUBLE_EQ(                  //
        PDLPOption::DEFAULT_TIME_MAX,  //
        option.time_max);

    EXPECT_DOUBLE_EQ(                   //
        PDLPOption::DEFAULT_TOLERANCE,  //
        option.tolerance);

    EXPECT_DOUBLE_EQ(                                   //
        PDLPOption::DEFAULT_STEP_SIZE_EXTEND_EXPONENT,  //
        option.step_size_extend_exponent);

    EXPECT_DOUBLE_EQ(                                   //
        PDLPOption::DEFAULT_STEP_SIZE_REDUCE_EXPONENT,  //
        option.step_size_reduce_exponent);

    EXPECT_DOUBLE_EQ(                                      //
        PDLPOption::DEFAULT_RESTART_THRESHOLD_SUFFICIENT,  //
        option.restart_threshold_sufficient);

    EXPECT_DOUBLE_EQ(                                     //
        PDLPOption::DEFAULT_RESTART_THRESHOLD_NECESSARY,  //
        option.restart_threshold_necessary);

    EXPECT_DOUBLE_EQ(                                      //
        PDLPOption::DEFAULT_RESTART_THRESHOLD_ARTIFICIAL,  //
        option.restart_threshold_artificial);

    EXPECT_EQ(                                       //
        PDLPOption::DEFAULT_RESTART_CHECK_INTERVAL,  //
        option.restart_check_interval);

    EXPECT_EQ(                                           //
        PDLPOption::DEFAULT_CONVERGENCE_CHECK_INTERVAL,  //
        option.convergence_check_interval);

    EXPECT_EQ(                                       //
        PDLPOption::DEFAULT_NUMBER_OF_RUIZ_SCALING,  //
        option.number_of_ruiz_scaling);

    EXPECT_EQ(                                                  //
        PDLPOption::DEFAULT_IS_ENABLED_POCK_CHAMBOLLE_SCALING,  //
        option.is_enabled_pock_chambolle_scaling);

    EXPECT_EQ(                             //
        PDLPOption::DEFAULT_LOG_INTERVAL,  //
        option.log_interval);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

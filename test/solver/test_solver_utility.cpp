/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver;

/*****************************************************************************/
class TestSolverUtility : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestSolverUtility, print_total_elapsed_time) {
    utility::TimeKeeper time_keeper;
    time_keeper.set_start_time();

    testing::internal::CaptureStdout();
    print_total_elapsed_time(time_keeper, 10.0, false);
    const std::string OUTPUT_DISABLED = testing::internal::GetCapturedStdout();
    EXPECT_TRUE(OUTPUT_DISABLED.empty());

    testing::internal::CaptureStdout();
    print_total_elapsed_time(time_keeper, 10.0, true);
    const std::string OUTPUT_ENABLED = testing::internal::GetCapturedStdout();
    EXPECT_NE(std::string::npos, OUTPUT_ENABLED.find("Total elapsed time:"));
    EXPECT_NE(std::string::npos, OUTPUT_ENABLED.find("Limit: 10.000sec"));
}

/*****************************************************************************/
TEST_F(TestSolverUtility, print_memory_usage) {
    testing::internal::CaptureStdout();
    print_memory_usage(false);
    const std::string OUTPUT_DISABLED = testing::internal::GetCapturedStdout();
    EXPECT_TRUE(OUTPUT_DISABLED.empty());

    testing::internal::CaptureStdout();
    print_memory_usage(true);
    const std::string OUTPUT_ENABLED = testing::internal::GetCapturedStdout();
    EXPECT_NE(std::string::npos, OUTPUT_ENABLED.find("Memory usage:"));
    EXPECT_NE(std::string::npos, OUTPUT_ENABLED.find("MB"));
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

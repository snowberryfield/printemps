/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>
#include <thread>

namespace {
using namespace printemps;
/*****************************************************************************/
class TestTimeKeeper : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestTimeKeeper, get_time) {
    const double FIRST_TIME  = utility::TimeKeeper::get_time();
    const double SECOND_TIME = utility::TimeKeeper::get_time();
    EXPECT_LE(FIRST_TIME, SECOND_TIME);
}

/*****************************************************************************/
TEST_F(TestTimeKeeper, constructor) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestTimeKeeper, initialize) {
    utility::TimeKeeper time_keeper;
    EXPECT_FALSE(time_keeper.is_started());
    EXPECT_DOUBLE_EQ(0.0, time_keeper.start_time());
    EXPECT_DOUBLE_EQ(0.0, time_keeper.elapsed_time());

    time_keeper.set_start_time();
    EXPECT_TRUE(time_keeper.is_started());
    time_keeper.initialize();
    EXPECT_FALSE(time_keeper.is_started());
    EXPECT_DOUBLE_EQ(0.0, time_keeper.start_time());
    EXPECT_DOUBLE_EQ(0.0, time_keeper.elapsed_time());
}

/*****************************************************************************/
TEST_F(TestTimeKeeper, set_start_time) {
    utility::TimeKeeper time_keeper;
    time_keeper.set_start_time();
    EXPECT_TRUE(time_keeper.is_started());
    EXPECT_GT(time_keeper.start_time(), 0.0);
}

/*****************************************************************************/
TEST_F(TestTimeKeeper, clock) {
    utility::TimeKeeper time_keeper;
    time_keeper.set_start_time();
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    const double CLOCKED_TIME = time_keeper.clock();
    EXPECT_GE(CLOCKED_TIME, 0.0);
}

/*****************************************************************************/
TEST_F(TestTimeKeeper, start_time) {
    /// This test is covered by set_start_time().
}

/*****************************************************************************/
TEST_F(TestTimeKeeper, elapsed_time) {
    utility::TimeKeeper time_keeper;
    EXPECT_DOUBLE_EQ(0.0, time_keeper.elapsed_time());

    time_keeper.set_start_time();
    const double FIRST_ELAPSED = time_keeper.elapsed_time();
    EXPECT_GE(FIRST_ELAPSED, 0.0);

    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    const double SECOND_ELAPSED = time_keeper.elapsed_time();
    EXPECT_GT(SECOND_ELAPSED, FIRST_ELAPSED);
}

/*****************************************************************************/
TEST_F(TestTimeKeeper, is_started) {
    /// This test is covered by initialize() and set_start_time().
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

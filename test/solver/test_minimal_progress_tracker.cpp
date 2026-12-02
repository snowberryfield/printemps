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
class TestMinimalProgressTracker : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestMinimalProgressTracker, constructor) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestMinimalProgressTracker, initialize) {
    solver::MinimalProgressTracker tracker;
    EXPECT_TRUE(tracker.is_improved(false, 0.0, 10.0));
    EXPECT_TRUE(tracker.is_improved(true, 100.0, 0.0));

    tracker.update_state(true, 10.0, 0.0);
    EXPECT_FALSE(tracker.is_improved(true, 10.0, 0.0));

    tracker.initialize();
    EXPECT_TRUE(tracker.is_improved(true, 10.0, 0.0));
    EXPECT_TRUE(tracker.is_improved(false, 0.0, 100.0));
}

/*****************************************************************************/
TEST_F(TestMinimalProgressTracker, stop_spinner) {
    solver::MinimalProgressTracker tracker;
    EXPECT_NO_THROW(tracker.stop_spinner());
    EXPECT_NO_THROW(tracker.stop_spinner());
}

/*****************************************************************************/
TEST_F(TestMinimalProgressTracker, format_elapsed_time) {
    EXPECT_EQ("  0.50s",
              solver::MinimalProgressTracker::format_elapsed_time(0.5));
    EXPECT_EQ("123.45s",
              solver::MinimalProgressTracker::format_elapsed_time(123.45));
    EXPECT_EQ("1234.5s",
              solver::MinimalProgressTracker::format_elapsed_time(1234.5));
    EXPECT_EQ(" 12345s",
              solver::MinimalProgressTracker::format_elapsed_time(12345.0));
    EXPECT_EQ(" 300.0h",
              solver::MinimalProgressTracker::format_elapsed_time(1080000.0));
}

/*****************************************************************************/
TEST_F(TestMinimalProgressTracker, format_memory) {
    EXPECT_EQ("123.4MB", solver::MinimalProgressTracker::format_memory(123.4));
    EXPECT_EQ("  2.0GB", solver::MinimalProgressTracker::format_memory(2048.0));
    EXPECT_EQ("  1.0TB",
              solver::MinimalProgressTracker::format_memory(1048576.0));
}

/*****************************************************************************/
TEST_F(TestMinimalProgressTracker, is_improved) {
    solver::MinimalProgressTracker tracker;

    EXPECT_TRUE(tracker.is_improved(false, 0.0, 5.0));
    tracker.update_state(false, 0.0, 5.0);

    EXPECT_FALSE(tracker.is_improved(false, 0.0, 5.0));
    EXPECT_FALSE(tracker.is_improved(false, 0.0, 6.0));
    EXPECT_TRUE(tracker.is_improved(false, 0.0, 4.0));
    tracker.update_state(false, 0.0, 4.0);

    EXPECT_TRUE(tracker.is_improved(true, 100.0, 0.0));
    tracker.update_state(true, 100.0, 0.0);

    EXPECT_FALSE(tracker.is_improved(false, 0.0, 0.0));
    EXPECT_FALSE(tracker.is_improved(true, 100.0, 0.0));
    EXPECT_FALSE(tracker.is_improved(true, 101.0, 0.0));
    EXPECT_TRUE(tracker.is_improved(true, 99.0, 0.0));
}

/*****************************************************************************/
TEST_F(TestMinimalProgressTracker, update_state) {
    /// This test is covered by is_improved().
}

/*****************************************************************************/
TEST_F(TestMinimalProgressTracker, update_running_status) {
    solver::MinimalProgressTracker tracker;
    utility::TimeKeeper            time_keeper;
    time_keeper.set_start_time();

    EXPECT_NO_THROW(
        tracker.update_running_status("TabuSearch", time_keeper, false));
    EXPECT_NO_THROW(tracker.update_running_status("TabuSearch", "Running...",
                                                  time_keeper, false));
    tracker.stop_spinner();
}

/*****************************************************************************/
TEST_F(TestMinimalProgressTracker, clear_running_status) {
    solver::MinimalProgressTracker tracker;
    EXPECT_NO_THROW(tracker.clear_running_status(false));
}

/*****************************************************************************/
TEST_F(TestMinimalProgressTracker, check_and_print) {
    model::IPModel model;
    auto          &x = model.create_variables("x", 2, 0, 1);
    model.minimize(x(0) + 2 * x(1));
    model.create_constraint("c", x(0) + x(1) >= 1);
    model.builder().setup_unique_names();
    model.builder().update_derived_components(true, false, 1);

    solver::GlobalState<int, double> global_state;
    global_state.initialize();

    utility::TimeKeeper time_keeper;
    time_keeper.set_start_time();

    solver::MinimalProgressTracker tracker;

    EXPECT_FALSE(tracker.check_and_print("Presolve", &model, &global_state,
                                         time_keeper, false, true));
    EXPECT_FALSE(tracker.check_and_print(
        "Presolve", static_cast<model::IPModel *>(nullptr), &global_state,
        time_keeper, true, true));

    testing::internal::CaptureStdout();
    const bool PRINTED_FORCED = tracker.check_and_print(
        "Presolve", &model, &global_state, time_keeper, true, true);
    const std::string OUTPUT_FORCED = testing::internal::GetCapturedStdout();
    EXPECT_TRUE(PRINTED_FORCED);
    EXPECT_NE(std::string::npos, OUTPUT_FORCED.find("Presolve"));
    EXPECT_NE(std::string::npos, OUTPUT_FORCED.find("Obj.:"));
    EXPECT_NE(std::string::npos, OUTPUT_FORCED.find("Viol.:"));

    testing::internal::CaptureStdout();
    const bool PRINTED_DUPLICATE = tracker.check_and_print(
        "TabuSearch", &model, &global_state, time_keeper, true, false);
    const std::string OUTPUT_DUPLICATE = testing::internal::GetCapturedStdout();
    EXPECT_FALSE(PRINTED_DUPLICATE);
    EXPECT_EQ("", OUTPUT_DUPLICATE);
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

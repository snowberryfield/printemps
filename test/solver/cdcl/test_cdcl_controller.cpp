/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::cdcl::core;
using namespace printemps::solver::cdcl::controller;

/*****************************************************************************/
class TestCDCLController : public ::testing::Test {
   protected:
    CDCLController<int, double> m_controller;

    void SetUp(void) override {
        m_controller.initialize();
    }
};

/*****************************************************************************/
TEST_F(TestCDCLController, constructor) {
    /// This test is covered by initialize().
}

/*****************************************************************************/
TEST_F(TestCDCLController, initialize) {
    CDCLController<int, double> controller;
    EXPECT_EQ(controller.result().core.termination_status,
              CDCLCoreTerminationStatus::NOT_SOLVED);
    EXPECT_TRUE(controller.result().core.solution.empty());
}

/*****************************************************************************/
TEST_F(TestCDCLController, setup) {
    /// This test is covered by test_cdcl_behavior.cpp.
}

/*****************************************************************************/
TEST_F(TestCDCLController, check_interrupt) {
    /// This test is covered by test_cdcl_behavior.cpp.
}

/*****************************************************************************/
TEST_F(TestCDCLController, satisfy_solved_skip_condition) {
    /// This test is covered by test_cdcl_behavior.cpp.
}

/*****************************************************************************/
TEST_F(TestCDCLController, satisfy_not_applicable_skip_condition) {
    /// This test is covered by test_cdcl_behavior.cpp.
}

/*****************************************************************************/
TEST_F(TestCDCLController, satisfy_feasible_solution_found_skip_condition) {
    /// This test is covered by test_cdcl_behavior.cpp.
}

/*****************************************************************************/
TEST_F(TestCDCLController, satisfy_interrupted_skip_condition) {
    /// This test is covered by test_cdcl_behavior.cpp.
}

/*****************************************************************************/
TEST_F(TestCDCLController, satisfy_time_over_skip_condition) {
    /// This test is covered by test_cdcl_behavior.cpp.
}

/*****************************************************************************/
TEST_F(TestCDCLController, satisfy_reach_target_skip_condition) {
    /// This test is covered by test_cdcl_behavior.cpp.
}

/*****************************************************************************/
TEST_F(TestCDCLController, compute_portfolio_feedback_rate) {
    EXPECT_DOUBLE_EQ(m_controller.compute_portfolio_feedback_rate(0), 0.0);
    EXPECT_DOUBLE_EQ(m_controller.compute_portfolio_feedback_rate(1), 0.99);
    EXPECT_NEAR(m_controller.compute_portfolio_feedback_rate(2), 0.9, 1e-12);
    EXPECT_NEAR(m_controller.compute_portfolio_feedback_rate(3), 0.81, 1e-12);
    EXPECT_NEAR(m_controller.compute_portfolio_feedback_rate(4), 0.729, 1e-12);
    EXPECT_NEAR(m_controller.compute_portfolio_feedback_rate(5), 0.6561, 1e-12);
    EXPECT_NEAR(m_controller.compute_portfolio_feedback_rate(6), 0.59049,
                1e-12);
    EXPECT_NEAR(m_controller.compute_portfolio_feedback_rate(7), 0.531441,
                1e-12);
}

/*****************************************************************************/
TEST_F(TestCDCLController, generate_portfolio_options) {
    /// Single-thread portfolio preserves all user-specified parameters.
    {
        option::Option base_option;
        base_option.general.seed   = 42;
        base_option.output.verbose = option::verbose::Outer;
        base_option.cdcl.random_variable_selection_rate  = 0.05;
        base_option.cdcl.initial_activity_noise_ratio    = 0.15;
        base_option.cdcl.initial_phase_perturbation_rate = 0.25;
        base_option.cdcl.variable_activity_feedback_rate = 0.50;

        const auto PORTFOLIO =
            m_controller.generate_portfolio_options(base_option, 1);
        ASSERT_EQ(PORTFOLIO.size(), 1U);

        EXPECT_EQ(PORTFOLIO[0].general.seed, 42);
        EXPECT_EQ(PORTFOLIO[0].output.verbose, option::verbose::Outer);
        EXPECT_DOUBLE_EQ(PORTFOLIO[0].cdcl.random_variable_selection_rate,
                         0.05);
        EXPECT_DOUBLE_EQ(PORTFOLIO[0].cdcl.initial_activity_noise_ratio, 0.15);
        EXPECT_DOUBLE_EQ(PORTFOLIO[0].cdcl.initial_phase_perturbation_rate,
                         0.25);
        EXPECT_DOUBLE_EQ(PORTFOLIO[0].cdcl.variable_activity_feedback_rate,
                         0.50);
    }

    /// Multi-thread portfolio preserves user-specified perturbation parameters
    /// while assigning per-thread seeds, silencing per-thread output, and
    /// assigning per-thread feedback rates via the portfolio schedule.
    {
        option::Option base_option;
        base_option.general.seed   = 10;
        base_option.output.verbose = option::verbose::Outer;
        base_option.cdcl.random_variable_selection_rate  = 0.03;
        base_option.cdcl.initial_activity_noise_ratio    = 0.10;
        base_option.cdcl.initial_phase_perturbation_rate = 0.20;
        base_option.cdcl.variable_activity_feedback_rate = 0.50;

        const auto PORTFOLIO =
            m_controller.generate_portfolio_options(base_option, 4);
        ASSERT_EQ(PORTFOLIO.size(), 4U);

        for (int i = 0; i < 4; i++) {
            EXPECT_EQ(PORTFOLIO[i].general.seed, 10 + i);
            EXPECT_EQ(PORTFOLIO[i].output.verbose, option::verbose::Off);
            EXPECT_DOUBLE_EQ(PORTFOLIO[i].cdcl.random_variable_selection_rate,
                             0.03);
            EXPECT_DOUBLE_EQ(PORTFOLIO[i].cdcl.initial_activity_noise_ratio,
                             0.10);
            EXPECT_DOUBLE_EQ(PORTFOLIO[i].cdcl.initial_phase_perturbation_rate,
                             0.20);
            EXPECT_DOUBLE_EQ(PORTFOLIO[i].cdcl.variable_activity_feedback_rate,
                             m_controller.compute_portfolio_feedback_rate(i));
        }
    }
}

/*****************************************************************************/
TEST_F(TestCDCLController, format_intensity) {
    const std::string FORMATTED = m_controller.format_intensity(1.5e-2);
    EXPECT_EQ(FORMATTED.size(), 6U);
}

/*****************************************************************************/
TEST_F(TestCDCLController, monitor_search_progress) {
    /// This test is covered by test_cdcl_behavior.cpp.
}

/*****************************************************************************/
TEST_F(TestCDCLController, run) {
    /// This test is covered by test_cdcl_behavior.cpp.
}

/*****************************************************************************/
TEST_F(TestCDCLController, result) {
    /// This test is covered by initialize().
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

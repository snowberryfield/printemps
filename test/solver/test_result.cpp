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
TEST(TestResult, constructor) {
    solution::NamedSolution<int, double>   solution;
    Status<int, double>                    status;
    solution::SolutionArchive<int, double> archive;

    status.termination_status          = TerminationStatus::OPTIMAL;
    const auto&         CONST_SOLUTION = solution;
    const auto&         CONST_STATUS   = status;
    const auto&         CONST_ARCHIVE  = archive;
    Result<int, double> result(CONST_SOLUTION, CONST_STATUS, CONST_ARCHIVE);

    EXPECT_EQ(result.status.termination_status, TerminationStatus::OPTIMAL);
    EXPECT_TRUE(result.feasible_solution_archive.solutions().empty());
}

/*****************************************************************************/
TEST(TestResult, initialize) {
    Result<int, double> result;
    result.status.termination_status = TerminationStatus::TIME_OVER;
    result.initialize();

    EXPECT_EQ(result.status.termination_status, TerminationStatus::UNKNOWN);
    EXPECT_TRUE(result.feasible_solution_archive.solutions().empty());
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::pdlp::core;

/*****************************************************************************/
TEST(TestPDLPCoreResult, constructor) {
    PDLPCoreState state;
    state.total_iteration    = 100;
    state.elapsed_time       = 3.2;
    state.termination_status = PDLPCoreTerminationStatus::OPTIMAL;

    option::Option option;
    PDLPCoreResult result(state, option);

    EXPECT_EQ(result.number_of_iterations, 100);
    EXPECT_DOUBLE_EQ(result.elapsed_time, 3.2);
    EXPECT_EQ(result.termination_status, PDLPCoreTerminationStatus::OPTIMAL);
}

/*****************************************************************************/
TEST(TestPDLPCoreResult, initialize) {
    PDLPCoreResult result;
    result.number_of_iterations = 5;
    result.elapsed_time         = 1.2;
    result.initialize();

    EXPECT_EQ(result.number_of_iterations, 0);
    EXPECT_DOUBLE_EQ(result.elapsed_time, 0.0);
    EXPECT_EQ(result.termination_status,
              PDLPCoreTerminationStatus::ITERATION_OVER);
    EXPECT_EQ(result.primal.solution.size(), 0U);
    EXPECT_EQ(result.dual.solution.size(), 0U);
}

/*****************************************************************************/
TEST(TestPDLPCoreResult, scaling) {
    PDLPCoreState state;
    state.primal = PrimalDualState(2);
    state.dual   = PrimalDualState(2);

    state.primal.solution.values         = {2.0, 4.0};
    state.primal.solution_average.values = {6.0, 8.0};
    state.dual.solution.values           = {3.0, 6.0};
    state.dual.solution_average.values   = {9.0, 12.0};

    option::Option option;
    PDLPCoreResult result(state, option);

    utility::sparse::Diagonal row_scaler(2);
    row_scaler[0] = 3.0;
    row_scaler[1] = 3.0;
    utility::sparse::Diagonal column_scaler(2);
    column_scaler[0] = 2.0;
    column_scaler[1] = 2.0;

    result.scaling(row_scaler, column_scaler);

    // column scaler divides primal vectors; row scaler divides dual vectors
    EXPECT_DOUBLE_EQ(1.0, result.primal.solution.values[0]);
    EXPECT_DOUBLE_EQ(2.0, result.primal.solution.values[1]);
    EXPECT_DOUBLE_EQ(3.0, result.primal.solution_average.values[0]);
    EXPECT_DOUBLE_EQ(4.0, result.primal.solution_average.values[1]);
    EXPECT_DOUBLE_EQ(1.0, result.dual.solution.values[0]);
    EXPECT_DOUBLE_EQ(2.0, result.dual.solution.values[1]);
    EXPECT_DOUBLE_EQ(3.0, result.dual.solution_average.values[0]);
    EXPECT_DOUBLE_EQ(4.0, result.dual.solution_average.values[1]);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

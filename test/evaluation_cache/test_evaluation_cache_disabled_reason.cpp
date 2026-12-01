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
class TestEvaluationCacheDisabledReason : public ::testing::Test {
   protected:
    virtual void SetUp(void) {
        /// nothing to do
    }
    virtual void TearDown(void) {
        /// nothing to do
    }
};

/*****************************************************************************/
TEST_F(TestEvaluationCacheDisabledReason,
       EvaluationCacheDisabledReasonInverseMap) {
    using namespace printemps::evaluation_cache;
    EXPECT_EQ("None", EvaluationCacheDisabledReasonInverseMap.at(
                          EvaluationCacheDisabledReason::None));
    EXPECT_EQ("Option Disabled",
              EvaluationCacheDisabledReasonInverseMap.at(
                  EvaluationCacheDisabledReason::OptionDisabled));
    EXPECT_EQ("No Variables", EvaluationCacheDisabledReasonInverseMap.at(
                                  EvaluationCacheDisabledReason::NoVariables));
    EXPECT_EQ("Single Constraint Screening",
              EvaluationCacheDisabledReasonInverseMap.at(
                  EvaluationCacheDisabledReason::SingleConstraintScreening));
    EXPECT_EQ("Degree Lower Bound Screening",
              EvaluationCacheDisabledReasonInverseMap.at(
                  EvaluationCacheDisabledReason::DegreeLowerBoundScreening));
    EXPECT_EQ("Maximum Edge Count Exceeded",
              EvaluationCacheDisabledReasonInverseMap.at(
                  EvaluationCacheDisabledReason::MaximumEdgeCountExceeded));
    EXPECT_EQ("Maximum Moves Exceeded",
              EvaluationCacheDisabledReasonInverseMap.at(
                  EvaluationCacheDisabledReason::MaximumMovesExceeded));
    EXPECT_EQ("Low Survival Rate",
              EvaluationCacheDisabledReasonInverseMap.at(
                  EvaluationCacheDisabledReason::LowSurvivalRate));
    EXPECT_EQ("Dense Variable Degree",
              EvaluationCacheDisabledReasonInverseMap.at(
                  EvaluationCacheDisabledReason::DenseVariableDegree));
    EXPECT_EQ("User Disabled",
              EvaluationCacheDisabledReasonInverseMap.at(
                  EvaluationCacheDisabledReason::UserDisabled));
}

/*****************************************************************************/
TEST_F(TestEvaluationCacheDisabledReason, EvaluationCacheDisabledReasonMap) {
    using namespace printemps::evaluation_cache;
    EXPECT_EQ(EvaluationCacheDisabledReason::None,
              EvaluationCacheDisabledReasonMap.at("None"));
    EXPECT_EQ(EvaluationCacheDisabledReason::OptionDisabled,
              EvaluationCacheDisabledReasonMap.at("Option Disabled"));
    EXPECT_EQ(EvaluationCacheDisabledReason::NoVariables,
              EvaluationCacheDisabledReasonMap.at("No Variables"));
    EXPECT_EQ(
        EvaluationCacheDisabledReason::SingleConstraintScreening,
        EvaluationCacheDisabledReasonMap.at("Single Constraint Screening"));
    EXPECT_EQ(
        EvaluationCacheDisabledReason::DegreeLowerBoundScreening,
        EvaluationCacheDisabledReasonMap.at("Degree Lower Bound Screening"));
    EXPECT_EQ(
        EvaluationCacheDisabledReason::MaximumEdgeCountExceeded,
        EvaluationCacheDisabledReasonMap.at("Maximum Edge Count Exceeded"));
    EXPECT_EQ(EvaluationCacheDisabledReason::MaximumMovesExceeded,
              EvaluationCacheDisabledReasonMap.at("Maximum Moves Exceeded"));
    EXPECT_EQ(EvaluationCacheDisabledReason::LowSurvivalRate,
              EvaluationCacheDisabledReasonMap.at("Low Survival Rate"));
    EXPECT_EQ(EvaluationCacheDisabledReason::DenseVariableDegree,
              EvaluationCacheDisabledReasonMap.at("Dense Variable Degree"));
    EXPECT_EQ(EvaluationCacheDisabledReason::UserDisabled,
              EvaluationCacheDisabledReasonMap.at("User Disabled"));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

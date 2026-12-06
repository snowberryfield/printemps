/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_EVALUATION_CACHE_EVALUATION_CACHE_DISABLED_REASON_H__
#define PRINTEMPS_EVALUATION_CACHE_EVALUATION_CACHE_DISABLED_REASON_H__

namespace printemps::evaluation_cache {
/*****************************************************************************/
enum class EvaluationCacheDisabledReason {
    None,
    OptionDisabled,
    NoVariables,
    SingleConstraintScreening,
    DegreeLowerBoundScreening,
    MaximumEdgeCountExceeded,
    MaximumMovesExceeded,
    LowSurvivalRate,
    DenseVariableDegree,
    UserDisabled
};

/*****************************************************************************/
inline const std::unordered_map<EvaluationCacheDisabledReason, std::string>
    EvaluationCacheDisabledReasonInverseMap = {
        {EvaluationCacheDisabledReason::None, "None"},
        {EvaluationCacheDisabledReason::OptionDisabled, "Option Disabled"},
        {EvaluationCacheDisabledReason::NoVariables, "No Variables"},
        {EvaluationCacheDisabledReason::SingleConstraintScreening,
         "Single Constraint Screening"},
        {EvaluationCacheDisabledReason::DegreeLowerBoundScreening,
         "Degree Lower Bound Screening"},
        {EvaluationCacheDisabledReason::MaximumEdgeCountExceeded,
         "Maximum Edge Count Exceeded"},
        {EvaluationCacheDisabledReason::MaximumMovesExceeded,
         "Maximum Moves Exceeded"},
        {EvaluationCacheDisabledReason::LowSurvivalRate, "Low Survival Rate"},
        {EvaluationCacheDisabledReason::DenseVariableDegree,
         "Dense Variable Degree"},
        {EvaluationCacheDisabledReason::UserDisabled, "User Disabled"}};

/*****************************************************************************/
inline const std::unordered_map<std::string, EvaluationCacheDisabledReason>
    EvaluationCacheDisabledReasonMap = {
        {"None", EvaluationCacheDisabledReason::None},
        {"Option Disabled", EvaluationCacheDisabledReason::OptionDisabled},
        {"No Variables", EvaluationCacheDisabledReason::NoVariables},
        {"Single Constraint Screening",
         EvaluationCacheDisabledReason::SingleConstraintScreening},
        {"Degree Lower Bound Screening",
         EvaluationCacheDisabledReason::DegreeLowerBoundScreening},
        {"Maximum Edge Count Exceeded",
         EvaluationCacheDisabledReason::MaximumEdgeCountExceeded},
        {"Maximum Moves Exceeded",
         EvaluationCacheDisabledReason::MaximumMovesExceeded},
        {"Low Survival Rate", EvaluationCacheDisabledReason::LowSurvivalRate},
        {"Dense Variable Degree",
         EvaluationCacheDisabledReason::DenseVariableDegree},
        {"User Disabled", EvaluationCacheDisabledReason::UserDisabled}};

}  // namespace printemps::evaluation_cache

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

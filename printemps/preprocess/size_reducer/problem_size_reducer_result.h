/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_SIZE_REDUCER_PROBLEM_SIZE_REDUCER_RESULT_H__
#define PRINTEMPS_PREPROCESS_SIZE_REDUCER_PROBLEM_SIZE_REDUCER_RESULT_H__

#include "abstract_problem_size_reducer_result.h"

namespace printemps::preprocess {
/*****************************************************************************/
struct ProblemSizeReducerResult : public AbstractProblemSizeReducerResult {
    /*************************************************************************/
    ProblemSizeReducerResult(void) : AbstractProblemSizeReducerResult() {
        /// nothing to do
    }

    /*************************************************************************/
    ProblemSizeReducerResult(const int a_NUMBER_OF_FIXED_VARIABLES,
                             const int a_NUMBER_OF_DISABLED_CONSTRAINTS,
                             const int a_NUMBER_OF_UPDATED_VARIABLE_BOUNDS)
        : AbstractProblemSizeReducerResult(
              a_NUMBER_OF_FIXED_VARIABLES, a_NUMBER_OF_DISABLED_CONSTRAINTS,
              a_NUMBER_OF_UPDATED_VARIABLE_BOUNDS) {
        /// nothing to do
    }

    /*************************************************************************/
    ProblemSizeReducerResult(const AbstractProblemSizeReducerResult& a_RESULT)
        : AbstractProblemSizeReducerResult(a_RESULT) {
        /// nothing to do
    }
};

}  // namespace printemps::preprocess
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

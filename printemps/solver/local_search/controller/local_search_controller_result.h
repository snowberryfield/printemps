/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_LOCAL_SEARCH_CONTROLLER_LOCAL_SEARCH_CONTROLLER_RESULT_H__
#define PRINTEMPS_SOLVER_LOCAL_SEARCH_CONTROLLER_LOCAL_SEARCH_CONTROLLER_RESULT_H__

#include "../core/local_search_core_result.h"

namespace printemps::solver::local_search::controller {
/*****************************************************************************/
struct LocalSearchControllerResult {
    core::LocalSearchCoreResult core;

    /*************************************************************************/
    LocalSearchControllerResult(void) {
        this->initialize();
    }

    /*************************************************************************/
    LocalSearchControllerResult(
        const core::LocalSearchCoreResult& a_CORE_RESULT)
        : core(a_CORE_RESULT) {
        /// nothing to do
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->core.initialize();
    }
};
}  // namespace printemps::solver::local_search::controller

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_LOCAL_SEARCH_CORE_LOCAL_SEARCH_CORE_RESULT_H__
#define PRINTEMPS_SOLVER_LOCAL_SEARCH_CORE_LOCAL_SEARCH_CORE_RESULT_H__

namespace printemps::solver::local_search::core {
/*****************************************************************************/
struct LocalSearchCoreResult {
    int    total_update_status;
    int    number_of_iterations;
    double elapsed_time;

    LocalSearchCoreTerminationStatus termination_status;

    option::Option option;

    /*************************************************************************/
    LocalSearchCoreResult(void) {
        this->initialize();
    }

    /*************************************************************************/
    template <class T_Variable, class T_Expression>
    LocalSearchCoreResult(
        const LocalSearchCoreState<T_Variable, T_Expression>& a_STATE,
        const option::Option&                                 a_OPTION) {
        this->setup(a_STATE, a_OPTION);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->total_update_status  = 0;
        this->number_of_iterations = 0;
        this->elapsed_time         = 0.0;
        this->termination_status =
            LocalSearchCoreTerminationStatus::ITERATION_OVER;
        this->option.initialize();
    }

    /*************************************************************************/
    template <class T_Variable, class T_Expression>
    inline void setup(
        const LocalSearchCoreState<T_Variable, T_Expression>& a_STATE,
        const option::Option&                                 a_OPTION) {
        this->total_update_status  = a_STATE.total_update_status;
        this->number_of_iterations = a_STATE.iteration;
        this->elapsed_time         = a_STATE.elapsed_time;
        this->termination_status   = a_STATE.termination_status;
        this->option               = a_OPTION;
    }
};
}  // namespace printemps::solver::local_search::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

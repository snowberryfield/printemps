/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_TABU_SEARCH_CONTROLLER_STATE_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_TABU_SEARCH_CONTROLLER_STATE_H__

namespace printemps::solver::tabu_search::controller {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct TabuSearchControllerState {
    double total_elapsed_time;
    double tabu_search_start_time;
    double tabu_search_elapsed_time;
    int    iteration;

    component::Observation                            observation;
    component::Strategy                               strategy;
    component::PenaltyState                           penalty;
    component::RestartState<T_Variable, T_Expression> restart;
    component::OptionState                            option;
    component::NeighborhoodState                      neighborhood;
    component::ThreadCountState                       thread_count;

    /*************************************************************************/
    TabuSearchControllerState(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->total_elapsed_time       = 0.0;
        this->tabu_search_start_time   = 0.0;
        this->tabu_search_elapsed_time = 0.0;
        this->iteration                = 0;

        this->observation.initialize();
        this->strategy.initialize();
        this->penalty.initialize();
        this->restart.initialize();
        this->option.initialize();
        this->neighborhood.initialize();
        this->thread_count.initialize();
    }
};
}  // namespace printemps::solver::tabu_search::controller
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_RESULT_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_RESULT_H__

#include "cdcl_core_termination_status.h"
#include "cdcl_core_state.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
struct CDCLCoreResult {
    CDCLCoreTerminationStatus termination_status;
    std::vector<int>          solution;
    std::vector<int>          best_solution;
    double                    best_total_violation;

    int    number_of_iterations;
    int    number_of_conflicts;
    int    number_of_restarts;
    int    number_of_decisions;
    int    number_of_propagations;
    int    total_learned_count;
    int    unique_conflict_constraints_count;
    int    repeated_conflict_constraints_count;
    double average_learned_literal_block_distance;
    double average_learned_length;
    double decision_intensity;
    double conflict_intensity;
    double elapsed_time;

    /*************************************************************************/
    CDCLCoreResult(void) {
        this->initialize();
    }

    /*************************************************************************/
    CDCLCoreResult(const CDCLCoreState&  a_STATE,  //
                   const option::Option& a_OPTION = {}) {
        this->setup(a_STATE, a_OPTION);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->termination_status = CDCLCoreTerminationStatus::NOT_SOLVED;
        this->solution.clear();
        this->best_solution.clear();
        this->best_total_violation   = std::numeric_limits<double>::infinity();
        this->number_of_iterations   = 0;
        this->number_of_conflicts    = 0;
        this->number_of_restarts     = 0;
        this->number_of_decisions    = 0;
        this->number_of_propagations = 0;
        this->total_learned_count    = 0;
        this->unique_conflict_constraints_count      = 0;
        this->repeated_conflict_constraints_count    = 0;
        this->average_learned_literal_block_distance = 0.0;
        this->average_learned_length                 = 0.0;
        this->decision_intensity                     = 0.0;
        this->conflict_intensity                     = 0.0;
        this->elapsed_time                           = 0.0;
    }

    /*************************************************************************/
    inline void setup(const CDCLCoreState&                   a_STATE,  //
                      [[maybe_unused]] const option::Option& a_OPTION = {}) {
        this->initialize();
        this->termination_status     = a_STATE.termination_status;
        this->number_of_iterations   = a_STATE.iteration;
        this->number_of_conflicts    = a_STATE.number_of_conflicts;
        this->number_of_restarts     = a_STATE.number_of_restarts;
        this->number_of_decisions    = a_STATE.number_of_decisions;
        this->number_of_propagations = a_STATE.number_of_propagations;
        this->total_learned_count    = a_STATE.total_learned_count;
        this->unique_conflict_constraints_count =
            a_STATE.unique_conflict_constraints_count;
        this->repeated_conflict_constraints_count =
            a_STATE.repeated_conflict_constraints_count;
        this->decision_intensity = a_STATE.decision_intensity.value();
        this->conflict_intensity = a_STATE.conflict_intensity.value();
        this->elapsed_time       = a_STATE.elapsed_time;

        this->average_learned_literal_block_distance =
            (a_STATE.total_learned_count > 0)
                ? (static_cast<double>(
                       a_STATE.total_learned_literal_block_distance) /
                   a_STATE.total_learned_count)
                : 0.0;
        this->average_learned_length =
            (a_STATE.total_learned_count > 0)
                ? (static_cast<double>(a_STATE.total_learned_length) /
                   a_STATE.total_learned_count)
                : 0.0;

        this->solution             = a_STATE.solution;
        this->best_solution        = a_STATE.best_solution;
        this->best_total_violation = a_STATE.best_total_violation;
    }
};
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

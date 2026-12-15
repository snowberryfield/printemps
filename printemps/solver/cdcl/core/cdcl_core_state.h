/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_STATE_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_STATE_H__

#include "cdcl_core_constants.h"
#include "cdcl_core_termination_status.h"
#include "cdcl_variable.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
struct CDCLCoreState {
    int    number_of_conflicts;
    int    current_decision_level;
    int    iteration;
    double elapsed_time;

    CDCLCoreTerminationStatus termination_status;

    std::vector<int>        trail;
    std::vector<int>        trail_level_offsets;
    std::vector<int>        trail_indices;
    int                     propagation_queue_head;
    CDCLConstraintReference conflict_constraint;
    CDCLConstraintReference last_conflict_constraint;
    int                     repeated_conflict_constraints_count;
    int                     unique_conflict_constraints_count;

    utility::Intensity<int> decision_intensity;
    utility::Intensity<int> conflict_intensity;
    std::vector<int64_t>    decision_counts;
    std::vector<int64_t>    cardinality_conflict_counts;
    std::vector<int64_t>    pseudo_boolean_conflict_counts;
    std::vector<int64_t>    clause_conflict_counts;

    int conflict_limit;

    int     last_literal_block_distance;
    int     last_learned_length;
    int     number_of_assigned_zeros;
    int     number_of_assigned_ones;
    int64_t total_learned_literal_block_distance;
    int64_t total_learned_length;
    int     total_learned_count;
    int     number_of_restarts;
    int     number_of_decisions;
    int     number_of_propagations;

    int    restart_luby_count;
    int    conflicts_since_last_restart;
    double fast_literal_block_distance_average;
    double slow_literal_block_distance_average;

    std::vector<int> solution;
    std::vector<int> best_solution;
    double           best_total_violation;
    int              max_trail_size;

    /*************************************************************************/
    CDCLCoreState(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->number_of_conflicts    = 0;
        this->current_decision_level = 0;
        this->iteration              = 0;
        this->elapsed_time           = 0.0;
        this->termination_status     = CDCLCoreTerminationStatus::NOT_SOLVED;

        this->trail.clear();
        this->trail_level_offsets.clear();
        this->trail_indices.clear();
        this->propagation_queue_head = 0;

        this->conflict_constraint      = {CDCLConstraintType::NONE,
                                          CDCLCoreConstant::NO_CONFLICT};
        this->last_conflict_constraint = {CDCLConstraintType::NONE,
                                          CDCLCoreConstant::NO_CONFLICT};

        this->repeated_conflict_constraints_count = 0;
        this->unique_conflict_constraints_count   = 0;

        this->decision_intensity.reset();
        this->conflict_intensity.reset();
        this->decision_counts.clear();
        this->cardinality_conflict_counts.clear();
        this->pseudo_boolean_conflict_counts.clear();
        this->clause_conflict_counts.clear();

        this->conflict_limit = 100;

        this->last_literal_block_distance          = 0;
        this->last_learned_length                  = 0;
        this->number_of_assigned_zeros             = 0;
        this->number_of_assigned_ones              = 0;
        this->total_learned_literal_block_distance = 0;
        this->total_learned_length                 = 0;
        this->total_learned_count                  = 0;
        this->number_of_restarts                   = 0;
        this->number_of_decisions                  = 0;
        this->number_of_propagations               = 0;

        this->restart_luby_count                  = 0;
        this->conflicts_since_last_restart        = 0;
        this->fast_literal_block_distance_average = 0.0;
        this->slow_literal_block_distance_average = 0.0;

        this->solution.clear();
        this->best_solution.clear();
        this->best_total_violation = std::numeric_limits<double>::infinity();
        this->max_trail_size       = 0;
    }
};
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

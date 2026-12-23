/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_LAGRANGE_DUAL_CORE_LAGRANGE_DUAL_CORE_RESULT_H__
#define PRINTEMPS_SOLVER_LAGRANGE_DUAL_CORE_LAGRANGE_DUAL_CORE_RESULT_H__

#include "lagrange_dual_core_state.h"

namespace printemps::solver::lagrange_dual::core {
/*****************************************************************************/
struct LagrangeDualCoreResult {
    int    total_update_status;
    int    number_of_iterations;
    double elapsed_time;

    LagrangeDualCoreTerminationStatus termination_status;
    double                            lagrangian;
    std::vector<int>                  primal;
    utility::sparse::Vector           dual;
    utility::sparse::Vector           reduced_costs;

    bool             has_updated_local_augmented_incumbent;
    bool             has_updated_global_augmented_incumbent;
    bool             has_updated_feasible_incumbent;
    std::vector<int> best_local_augmented_primal;
    std::vector<int> best_global_augmented_primal;
    std::vector<int> best_feasible_primal;

    option::Option option;

    /*************************************************************************/
    LagrangeDualCoreResult(void) {
        this->initialize();
    }

    /*************************************************************************/
    LagrangeDualCoreResult(const LagrangeDualCoreState& a_STATE,
                           const option::Option&        a_OPTION) {
        this->setup(a_STATE, a_OPTION);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->total_update_status  = 0;
        this->number_of_iterations = 0;
        this->elapsed_time         = 0.0;
        this->termination_status =
            LagrangeDualCoreTerminationStatus::ITERATION_OVER;
        this->lagrangian = -HUGE_VALF;
        this->primal.clear();
        this->dual.initialize();
        this->reduced_costs.initialize();

        this->has_updated_local_augmented_incumbent  = false;
        this->has_updated_global_augmented_incumbent = false;
        this->has_updated_feasible_incumbent         = false;
        this->best_local_augmented_primal.clear();
        this->best_global_augmented_primal.clear();
        this->best_feasible_primal.clear();

        this->option.initialize();
    }

    /*************************************************************************/
    inline void setup(const LagrangeDualCoreState& a_STATE,
                      const option::Option&        a_OPTION) {
        this->total_update_status  = a_STATE.total_update_status;
        this->number_of_iterations = a_STATE.iteration;
        this->elapsed_time         = a_STATE.elapsed_time;
        this->termination_status   = a_STATE.termination_status;
        this->lagrangian           = a_STATE.lagrangian_incumbent;
        this->primal               = a_STATE.primal_incumbent;
        this->dual                 = a_STATE.dual_incumbent;
        this->reduced_costs        = a_STATE.reduced_costs_incumbent;

        this->has_updated_local_augmented_incumbent =
            a_STATE.has_updated_local_augmented_incumbent;
        this->has_updated_global_augmented_incumbent =
            a_STATE.has_updated_global_augmented_incumbent;
        this->has_updated_feasible_incumbent =
            a_STATE.has_updated_feasible_incumbent;
        this->best_local_augmented_primal = a_STATE.best_local_augmented_primal;
        this->best_global_augmented_primal =
            a_STATE.best_global_augmented_primal;
        this->best_feasible_primal = a_STATE.best_feasible_primal;

        this->option = a_OPTION;
    }
};
}  // namespace printemps::solver::lagrange_dual::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

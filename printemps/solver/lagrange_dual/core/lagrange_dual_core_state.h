/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_LAGRANGE_DUAL_CORE_LAGRANGE_DUAL_CORE_STATE_H__
#define PRINTEMPS_SOLVER_LAGRANGE_DUAL_CORE_LAGRANGE_DUAL_CORE_STATE_H__

#include "lagrange_dual_core_termination_status.h"

namespace printemps::solver::lagrange_dual::core {
/*****************************************************************************/
struct LagrangeDualCoreState {
    int    update_status;
    int    total_update_status;
    int    iteration;
    double elapsed_time;

    LagrangeDualCoreTerminationStatus termination_status;

    double lagrangian;
    double lagrangian_incumbent;
    double step_size;

    double current_primal_objective;
    double current_total_violation;

    solution::SolutionScore current_solution_score;
    solution::SolutionScore global_augmented_incumbent_score;

    double local_augmented_incumbent_objective;
    double global_augmented_incumbent_objective;
    double feasible_incumbent_objective;

    std::vector<int>        primal;
    std::vector<int>        primal_incumbent;
    utility::sparse::Vector reduced_costs;
    utility::sparse::Vector reduced_costs_incumbent;
    bool                    has_lagrangian_incumbent;

    utility::sparse::Vector dual;
    utility::sparse::Vector dual_product;
    utility::sparse::Vector dual_incumbent;

    bool             has_updated_local_augmented_incumbent;
    bool             has_updated_global_augmented_incumbent;
    bool             has_updated_feasible_incumbent;
    std::vector<int> best_local_augmented_primal;
    std::vector<int> best_global_augmented_primal;
    std::vector<int> best_feasible_primal;

    utility::FixedSizeQueue<double> queue;

    /*************************************************************************/
    LagrangeDualCoreState(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->update_status       = 0;
        this->total_update_status = 0;
        this->iteration           = 0;
        this->elapsed_time        = 0.0;

        this->termination_status =
            LagrangeDualCoreTerminationStatus::ITERATION_OVER;

        this->lagrangian           = 0.0;
        this->lagrangian_incumbent = 0.0;
        this->step_size            = 0.0;

        this->current_primal_objective = 0.0;
        this->current_total_violation  = 0.0;

        this->current_solution_score           = solution::SolutionScore();
        this->global_augmented_incumbent_score = solution::SolutionScore();

        this->local_augmented_incumbent_objective =
            solution::IncumbentHolderConstant::DEFAULT_OBJECTIVE;
        this->global_augmented_incumbent_objective =
            solution::IncumbentHolderConstant::DEFAULT_OBJECTIVE;
        this->feasible_incumbent_objective =
            solution::IncumbentHolderConstant::DEFAULT_OBJECTIVE;

        this->primal.clear();
        this->primal_incumbent.clear();
        this->reduced_costs.initialize();
        this->reduced_costs_incumbent.initialize();
        this->has_lagrangian_incumbent = false;

        this->dual.initialize();
        this->dual_product.initialize();
        this->dual_incumbent.initialize();

        this->has_updated_local_augmented_incumbent  = false;
        this->has_updated_global_augmented_incumbent = false;
        this->has_updated_feasible_incumbent         = false;
        this->best_local_augmented_primal.clear();
        this->best_global_augmented_primal.clear();
        this->best_feasible_primal.clear();

        this->queue.initialize();
    }
};
}  // namespace printemps::solver::lagrange_dual::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_LAGRANGE_DUAL_CORE_LAGRANGE_DUAL_CORE_STATE_MANAGER_H__
#define PRINTEMPS_SOLVER_LAGRANGE_DUAL_CORE_LAGRANGE_DUAL_CORE_STATE_MANAGER_H__

#include "matrix_model/matrix_model.h"
#include "lagrange_dual_core_state.h"
#include "lagrange_dual_core_solution_updater.h"

namespace printemps::solver::lagrange_dual::core {
/*****************************************************************************/
class LagrangeDualCoreStateManager {
   private:
    LagrangeDualCoreState            m_state;
    const matrix_model::MatrixModel* m_instance_ptr;
    option::Option                   m_option;
    double                           m_global_penalty_coefficient;
    LagrangeDualCoreSolutionUpdater  m_solution_updater;

    /*************************************************************************/
    inline solution::SolutionScore create_solution_score(
        const double a_OBJECTIVE,
        const double a_TOTAL_VIOLATION) const noexcept {
        const double GLOBAL_PENALTY =
            a_TOTAL_VIOLATION * m_global_penalty_coefficient;

        solution::SolutionScore score;
        score.objective                  = a_OBJECTIVE;
        score.objective_improvement      = 0.0;
        score.total_violation            = a_TOTAL_VIOLATION;
        score.local_penalty              = GLOBAL_PENALTY;
        score.global_penalty             = GLOBAL_PENALTY;
        score.local_augmented_objective  = a_OBJECTIVE + GLOBAL_PENALTY;
        score.global_augmented_objective = a_OBJECTIVE + GLOBAL_PENALTY;
        score.is_feasible = !(a_TOTAL_VIOLATION > constant::EPSILON);
        score.is_objective_improvable   = false;
        score.is_feasibility_improvable = false;
        return score;
    }

    /*************************************************************************/
    inline void finalize_score_lagrangian_and_step_size(
        const double a_PRIMAL_OBJECTIVE, const double a_TOTAL_VIOLATION,
        const double a_DUAL_TERM) {
        const auto SCORE =
            this->create_solution_score(a_PRIMAL_OBJECTIVE, a_TOTAL_VIOLATION);

        m_state.current_solution_score = SCORE;

        int status = solution::IncumbentHolderConstant::STATUS_NOT_UPDATED;

        const bool UPDATE_LOCAL_AUGMENTED =
            m_state.local_augmented_incumbent_objective ==
                solution::IncumbentHolderConstant::DEFAULT_OBJECTIVE ||
            (SCORE.local_augmented_objective + constant::EPSILON <
             m_state.local_augmented_incumbent_objective);

        const bool UPDATE_GLOBAL_AUGMENTED =
            m_state.global_augmented_incumbent_objective ==
                solution::IncumbentHolderConstant::DEFAULT_OBJECTIVE ||
            (SCORE.global_augmented_objective + constant::EPSILON <
             m_state.global_augmented_incumbent_objective);

        const bool UPDATE_FEASIBLE =
            SCORE.is_feasible &&
            (m_state.feasible_incumbent_objective ==
                 solution::IncumbentHolderConstant::DEFAULT_OBJECTIVE ||
             (SCORE.objective + constant::EPSILON <
              m_state.feasible_incumbent_objective));

        if (UPDATE_LOCAL_AUGMENTED || UPDATE_GLOBAL_AUGMENTED ||
            UPDATE_FEASIBLE) {
            if (UPDATE_LOCAL_AUGMENTED) {
                status |= solution::IncumbentHolderConstant::
                    STATUS_LOCAL_AUGMENTED_INCUMBENT_UPDATE;
                m_state.local_augmented_incumbent_objective =
                    SCORE.local_augmented_objective;
                m_state.has_updated_local_augmented_incumbent = true;
                m_state.best_local_augmented_primal           = m_state.primal;
            }

            if (UPDATE_GLOBAL_AUGMENTED) {
                status |= solution::IncumbentHolderConstant::
                    STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE;
                m_state.global_augmented_incumbent_objective =
                    SCORE.global_augmented_objective;
                m_state.global_augmented_incumbent_score       = SCORE;
                m_state.has_updated_global_augmented_incumbent = true;
                m_state.best_global_augmented_primal           = m_state.primal;
            }

            if (UPDATE_FEASIBLE) {
                status |= solution::IncumbentHolderConstant::
                    STATUS_FEASIBLE_INCUMBENT_UPDATE;
                m_state.feasible_incumbent_objective   = SCORE.objective;
                m_state.has_updated_feasible_incumbent = true;
                m_state.best_feasible_primal           = m_state.primal;
            }
        }

        m_state.update_status       = status;
        m_state.total_update_status = m_state.total_update_status | status;

        m_state.lagrangian = a_PRIMAL_OBJECTIVE + a_DUAL_TERM;

        if (m_state.lagrangian > m_state.lagrangian_incumbent) {
            m_state.lagrangian_incumbent     = m_state.lagrangian;
            m_state.dual_incumbent           = m_state.dual;
            m_state.has_lagrangian_incumbent = true;
        }

        m_state.queue.push(m_state.lagrangian);

        if (m_state.queue.size() > 0) {
            if (m_state.lagrangian > m_state.queue.average()) {
                m_state.step_size *=
                    m_option.lagrange_dual.step_size_extend_rate;
            }
            if (m_state.lagrangian < m_state.queue.max()) {
                m_state.step_size *=
                    m_option.lagrange_dual.step_size_reduce_rate;
            }
        }
    }

   public:
    /*************************************************************************/
    LagrangeDualCoreStateManager(void) {
        this->initialize();
    }

    /*************************************************************************/
    LagrangeDualCoreStateManager(
        const matrix_model::MatrixModel* a_INSTANCE_PTR,
        const option::Option&            a_OPTION) {
        this->setup(a_INSTANCE_PTR, a_OPTION);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_state.initialize();
        m_instance_ptr = nullptr;
        m_option.initialize();
        m_global_penalty_coefficient = 0.0;
        m_solution_updater.initialize();
    }

    /*************************************************************************/
    inline void setup(const matrix_model::MatrixModel* a_INSTANCE_PTR,
                      const option::Option&            a_OPTION) {
        this->initialize();
        m_instance_ptr = a_INSTANCE_PTR;
        m_option       = a_OPTION;
        m_global_penalty_coefficient =
            a_OPTION.penalty.initial_penalty_coefficient;

        m_solution_updater.setup(m_instance_ptr, &m_state);

        m_state.update_status =
            solution::IncumbentHolderConstant::STATUS_NOT_UPDATED;
        m_state.total_update_status =
            solution::IncumbentHolderConstant::STATUS_NOT_UPDATED;
        m_state.termination_status =
            LagrangeDualCoreTerminationStatus::ITERATION_OVER;

        m_state.lagrangian               = -HUGE_VALF;
        m_state.lagrangian_incumbent     = -HUGE_VALF;
        m_state.has_lagrangian_incumbent = false;

        m_state.step_size =
            1.0 / std::max(1, m_instance_ptr->number_of_variables);
        m_state.queue.setup(m_option.lagrange_dual.queue_size);

        const auto INITIAL_SCORE = this->create_solution_score(
            m_state.current_primal_objective, m_state.current_total_violation);
        m_state.current_solution_score           = INITIAL_SCORE;
        m_state.global_augmented_incumbent_score = INITIAL_SCORE;
        m_state.local_augmented_incumbent_objective =
            INITIAL_SCORE.local_augmented_objective;
        m_state.global_augmented_incumbent_objective =
            INITIAL_SCORE.global_augmented_objective;
        if (INITIAL_SCORE.is_feasible) {
            m_state.feasible_incumbent_objective = INITIAL_SCORE.objective;
        }
    }

    /*************************************************************************/
    inline void set_initial_step_size(const double a_INITIAL_STEP_SIZE) {
        if (a_INITIAL_STEP_SIZE > 0.0) {
            m_state.step_size = a_INITIAL_STEP_SIZE;
        }
    }

    /*************************************************************************/
    inline void set_global_penalty_coefficient(
        const double a_GLOBAL_PENALTY_COEFFICIENT) {
        m_global_penalty_coefficient = a_GLOBAL_PENALTY_COEFFICIENT;
    }

    /*************************************************************************/
    inline void set_initial_incumbent_state(
        const solution::SolutionScore& a_INITIAL_CURRENT_SCORE,
        const solution::SolutionScore& a_GLOBAL_AUGMENTED_INCUMBENT_SCORE,
        const double                   a_LOCAL_AUGMENTED_INCUMBENT_OBJECTIVE,
        const double                   a_GLOBAL_AUGMENTED_INCUMBENT_OBJECTIVE,
        const double                   a_FEASIBLE_INCUMBENT_OBJECTIVE) {
        m_state.current_solution_score = a_INITIAL_CURRENT_SCORE;
        m_state.global_augmented_incumbent_score =
            a_GLOBAL_AUGMENTED_INCUMBENT_SCORE;
        m_state.local_augmented_incumbent_objective =
            a_LOCAL_AUGMENTED_INCUMBENT_OBJECTIVE;
        m_state.global_augmented_incumbent_objective =
            a_GLOBAL_AUGMENTED_INCUMBENT_OBJECTIVE;
        m_state.feasible_incumbent_objective = a_FEASIBLE_INCUMBENT_OBJECTIVE;
    }

    /*************************************************************************/
    inline const std::vector<int>& export_current_primal_solution(void) const {
        return m_state.primal;
    }

    /*************************************************************************/
    inline void materialize_lagrangian_incumbent(void) {
        m_solution_updater.materialize_lagrangian_incumbent(&m_state);
    }

    /*************************************************************************/
    inline void update(void) {
        double dual_term = 0.0;

        m_solution_updater.update(&m_state, &dual_term);

        PROFILE("finalize") {
            this->finalize_score_lagrangian_and_step_size(
                m_state.current_primal_objective,
                m_state.current_total_violation, dual_term);
        }
    }

    /*************************************************************************/
    inline void set_termination_status(
        const LagrangeDualCoreTerminationStatus a_TERMINATION_STATUS) {
        m_state.termination_status = a_TERMINATION_STATUS;
    }

    /*************************************************************************/
    inline void set_elapsed_time(const double a_ELAPSED_TIME) {
        m_state.elapsed_time = a_ELAPSED_TIME;
    }

    /*************************************************************************/
    inline void reset_iteration(void) {
        m_state.iteration = 0;
    }

    /*************************************************************************/
    inline void next_iteration(void) {
        m_state.iteration++;
    }

    /*************************************************************************/
    inline LagrangeDualCoreState& state(void) {
        return m_state;
    }

    /*************************************************************************/
    inline const LagrangeDualCoreState& state(void) const {
        return m_state;
    }
};
}  // namespace printemps::solver::lagrange_dual::core
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

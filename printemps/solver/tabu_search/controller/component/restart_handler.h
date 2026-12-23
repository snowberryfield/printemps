/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_RESTART_HANDLER_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_RESTART_HANDLER_H__

namespace printemps::solver::tabu_search::controller::component {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct RestartState {
    solution::SparseSolution<T_Variable, T_Expression> current_solution;
    solution::SparseSolution<T_Variable, T_Expression> previous_solution;
    solution::SparseSolution<T_Variable, T_Expression> pending_solution;

    // This solution is used to calculate the solution distance.
    solution::SparseSolution<T_Variable, T_Expression>
        global_augmented_incumbent_solution;

    int restart_count;
    int employing_local_solution_count_after_relaxation;
    int employing_global_solution_count_after_relaxation;
    int employing_previous_solution_count_after_relaxation;

    /*************************************************************************/
    RestartState(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->current_solution.initialize();
        this->previous_solution.initialize();
        this->pending_solution.initialize();
        this->global_augmented_incumbent_solution.initialize();

        this->restart_count                                      = 0;
        this->employing_local_solution_count_after_relaxation    = 0;
        this->employing_global_solution_count_after_relaxation   = 0;
        this->employing_previous_solution_count_after_relaxation = 0;
    }
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class RestartHandler {
   private:
    const GlobalState<T_Variable, T_Expression>* m_global_state_ptr;

   public:
    /*************************************************************************/
    RestartHandler(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_global_state_ptr = nullptr;
    }

    /*************************************************************************/
    inline void setup(
        const GlobalState<T_Variable, T_Expression>* a_GLOBAL_STATE_PTR,
        RestartState<T_Variable, T_Expression>*      a_state_ptr) {
        this->initialize();
        m_global_state_ptr = a_GLOBAL_STATE_PTR;

        a_state_ptr->initialize();
        a_state_ptr->global_augmented_incumbent_solution =
            m_global_state_ptr->incumbent_holder
                .global_augmented_incumbent_sparse_solution(false);
        a_state_ptr->pending_solution =
            a_state_ptr->global_augmented_incumbent_solution;
    }

    /*************************************************************************/
    inline void update_reference_solutions(
        const Observation&                      a_OBSERVATION,
        const SearchMode                        a_PREVIOUS_SEARCH_MODE,
        RestartState<T_Variable, T_Expression>* a_state_ptr) const {
        /**
         * If the previous search mode is "Diversify", the pending solution is
         * set to the local augmented incumbent solution to diversify the
         * search.
         */
        if (a_PREVIOUS_SEARCH_MODE == SearchMode::Diversify) {
            a_state_ptr->pending_solution =
                m_global_state_ptr->incumbent_holder
                    .local_augmented_incumbent_sparse_solution(false);
        }

        if (a_OBSERVATION.is_global_augmented_incumbent_updated) {
            a_state_ptr->global_augmented_incumbent_solution =
                m_global_state_ptr->incumbent_holder
                    .global_augmented_incumbent_sparse_solution(false);
            a_state_ptr->pending_solution =
                a_state_ptr->global_augmented_incumbent_solution;
        }

        a_state_ptr->previous_solution = a_state_ptr->current_solution;
    }

    /*************************************************************************/
    inline void update_current_solution(
        const Strategy&                         a_STRATEGY,
        RestartState<T_Variable, T_Expression>* a_state_ptr) const {
        if (a_STRATEGY.is_restarted) {
            a_state_ptr->restart_count++;
        }

        switch (a_STRATEGY.initial_solution_mode) {
            case InitialSolutionMode::Global: {
                a_state_ptr->current_solution =
                    m_global_state_ptr->incumbent_holder
                        .global_augmented_incumbent_sparse_solution(false);
                a_state_ptr->employing_global_solution_count_after_relaxation++;
                break;
            }
            case InitialSolutionMode::Local: {
                a_state_ptr->current_solution =
                    m_global_state_ptr->incumbent_holder
                        .local_augmented_incumbent_sparse_solution(false);
                a_state_ptr->employing_local_solution_count_after_relaxation++;
                break;
            }
            case InitialSolutionMode::Previous: {
                a_state_ptr->current_solution = a_state_ptr->previous_solution;
                a_state_ptr
                    ->employing_previous_solution_count_after_relaxation++;
                break;
            }
            case InitialSolutionMode::Pending: {
                a_state_ptr->current_solution = a_state_ptr->pending_solution;
                break;
            }
            default: {
                throw std::logic_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "The specified initial solution mode is invalid."));
            }
        }

        if (a_STRATEGY.penalty_coefficient_update_mode ==
            PenaltyCoefficientUpdateMode::Relax) {
            this->reset_employing_counts_after_relaxation(a_state_ptr);
        }
    }

    /*************************************************************************/
    inline void reset_employing_counts_after_relaxation(
        RestartState<T_Variable, T_Expression>* a_state_ptr) const {
        a_state_ptr->employing_previous_solution_count_after_relaxation = 0;
        a_state_ptr->employing_global_solution_count_after_relaxation   = 0;
        a_state_ptr->employing_local_solution_count_after_relaxation    = 0;
    }
};
}  // namespace printemps::solver::tabu_search::controller::component
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

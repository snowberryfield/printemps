/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_TABU_SEARCH_CONTROLLER_STATE_MANAGER_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_TABU_SEARCH_CONTROLLER_STATE_MANAGER_H__

namespace printemps::solver::tabu_search::controller {
/*****************************************************************************/
struct TabuSearchControllerStateManagerConstant {
    static constexpr double RELATIVE_RANGE_THRESHOLD = 1E-2;
    static constexpr double GAP_TOLERANCE            = constant::EPSILON;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class TabuSearchControllerStateManager {
   private:
    TabuSearchControllerState<T_Variable, T_Expression> m_state;
    model::Model<T_Variable, T_Expression>*             m_model_ptr;
    GlobalState<T_Variable, T_Expression>*              m_global_state_ptr;
    option::Option                                      m_option;

   public:
    /*************************************************************************/
    TabuSearchControllerStateManager(
        model::Model<T_Variable, T_Expression>* a_model_ptr,         //
        GlobalState<T_Variable, T_Expression>*  a_global_state_ptr,  //
        const option::Option&                   a_OPTION) {
        this->setup(a_model_ptr, a_global_state_ptr, a_OPTION);
    }

    /*************************************************************************/
    TabuSearchControllerStateManager(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_state.initialize();
        m_model_ptr        = nullptr;
        m_global_state_ptr = nullptr;
        m_option.initialize();
    }

    /*************************************************************************/
    inline void setup(
        model::Model<T_Variable, T_Expression>* a_model_ptr,         //
        GlobalState<T_Variable, T_Expression>*  a_global_state_ptr,  //
        const option::Option&                   a_OPTION) {
        this->initialize();
        m_model_ptr        = a_model_ptr;
        m_global_state_ptr = a_global_state_ptr;
        m_option           = a_OPTION;

        /**
         * Initialize the primal and dual intensities.
         */
        m_state.current_primal_intensity =
            m_global_state_ptr->memory.primal_intensity();
        m_state.previous_primal_intensity = 0.0;

        m_state.current_dual_intensity =
            m_global_state_ptr->memory.dual_intensity();
        m_state.previous_dual_intensity = 0.0;

        /**
         * Initialize the current global augmented incumbent solution.
         */
        m_state.global_augmented_incumbent_solution =
            m_global_state_ptr->incumbent_holder
                .global_augmented_incumbent_sparse_solution(false);

        /**
         * Initialize the pending solution. The pending solution is a solution
         * to be employed as the initial solution for the next loop if the
         * employing_pending_solution_flag is set to true. By default, it is set
         * to the current global augmented incumbent solution.
         */
        m_state.pending_solution = m_state.global_augmented_incumbent_solution;

        /**
         * Initialize the option values.
         */
        m_state.initial_tabu_tenure = m_option.tabu_search.initial_tabu_tenure;
        m_state.pruning_rate_threshold =
            m_option.tabu_search.pruning_rate_threshold;
        m_state.number_of_initial_modification = 0;
        m_state.iteration_max = m_option.tabu_search.iteration_max;
        m_state.penalty_coefficient_relaxing_rate =
            m_option.penalty.penalty_coefficient_relaxing_rate;
        m_state.penalty_coefficient_tightening_rate =
            m_option.penalty.penalty_coefficient_tightening_rate;

        m_state.improvability_screening_mode =
            m_option.neighborhood.improvability_screening_mode;
        if (m_state.improvability_screening_mode ==
            option::improvability_screening_mode::Automatic) {
            m_state.improvability_screening_mode =
                option::improvability_screening_mode::Intensive;
        }

#ifdef _OPENMP
        m_state.max_number_of_threads_move_update =
            m_option.parallel.number_of_threads_move_update;
        m_state.max_number_of_threads_move_evaluation =
            m_option.parallel.number_of_threads_move_evaluation;
#pragma omp parallel
        {
#pragma omp single
            {
                const int MAX_THREADS = omp_get_max_threads();
                if (m_state.max_number_of_threads_move_update <= 0) {
                    m_state.max_number_of_threads_move_update = MAX_THREADS;
                } else {
                    m_state.max_number_of_threads_move_update = std::min(
                        m_state.max_number_of_threads_move_update, MAX_THREADS);
                }

                if (m_state.max_number_of_threads_move_evaluation <= 0) {
                    m_state.max_number_of_threads_move_evaluation = MAX_THREADS;
                } else {
                    m_state.max_number_of_threads_move_evaluation =
                        std::min(m_state.max_number_of_threads_move_evaluation,
                                 MAX_THREADS);
                }
            }
        }

        if (m_option.parallel.is_enabled_move_update_parallelization &&
            m_option.parallel.is_enabled_move_evaluation_parallelization &&
            m_option.parallel.is_enabled_thread_count_optimization) {
            std::vector<std::pair<int, int>> thread_patterns;

            int number_of_threads_move_update     = 1;
            int number_of_threads_move_evaluation = 1;

            while (number_of_threads_move_update <
                   m_state.max_number_of_threads_move_update) {
                number_of_threads_move_evaluation = 1;
                while (number_of_threads_move_evaluation <
                       m_state.max_number_of_threads_move_evaluation) {
                    thread_patterns.push_back(
                        std::make_pair(number_of_threads_move_update,
                                       number_of_threads_move_evaluation));
                    number_of_threads_move_evaluation <<= 1;
                }
                thread_patterns.push_back(std::make_pair(
                    number_of_threads_move_update,
                    m_state.max_number_of_threads_move_evaluation));
                number_of_threads_move_update <<= 1;
            }
            thread_patterns.push_back(
                std::make_pair(m_state.max_number_of_threads_move_update,
                               m_state.max_number_of_threads_move_evaluation));

            std::vector<utility::ucb1::Action<std::pair<int, int>>> actions;

            const int THREAD_PATTERNS_SIZE = thread_patterns.size();
            for (int i = 0; i < THREAD_PATTERNS_SIZE; i++) {
                if (thread_patterns[i].first == thread_patterns[i].second ||
                    thread_patterns[i].first == 1) {
                    actions.push_back(thread_patterns[i]);
                }
            }
            m_state.thread_count_optimizer.setup(
                actions,
                m_option.parallel.thread_count_optimization_decay_factor);

            m_state.number_of_threads_move_update =
                m_state.thread_count_optimizer.best_action().body.first;

            m_state.number_of_threads_move_evaluation =
                m_state.thread_count_optimizer.best_action().body.second;

        } else {
            if (m_option.parallel.is_enabled_move_update_parallelization) {
                m_state.number_of_threads_move_update =
                    m_state.max_number_of_threads_move_update;
            } else {
                m_state.number_of_threads_move_update = 1;
            }

            if (m_option.parallel.is_enabled_move_evaluation_parallelization) {
                m_state.number_of_threads_move_evaluation =
                    m_state.max_number_of_threads_move_evaluation;
            } else {
                m_state.number_of_threads_move_evaluation = 1;
            }
        }
#else
        m_state.number_of_threads_move_update     = 1;
        m_state.number_of_threads_move_evaluation = 1;
#endif
        m_state.is_enabled_move_update_parallelization =
            m_state.number_of_threads_move_update > 1;

        m_state.is_enabled_move_evaluation_parallelization =
            m_state.number_of_threads_move_evaluation > 1;
    }

    /*************************************************************************/
    inline option::Option create_option() const {
        option::Option option = m_option;

        option.parallel.is_enabled_move_update_parallelization =
            m_state.is_enabled_move_update_parallelization;
        option.parallel.number_of_threads_move_update =
            m_state.number_of_threads_move_update;

        option.parallel.is_enabled_move_evaluation_parallelization =
            m_state.is_enabled_move_evaluation_parallelization;
        option.parallel.number_of_threads_move_evaluation =
            m_state.number_of_threads_move_evaluation;

        option.neighborhood.improvability_screening_mode =
            m_state.improvability_screening_mode;
        option.tabu_search.iteration_max = m_state.iteration_max;
        option.tabu_search.time_offset   = m_state.total_elapsed_time;
        option.tabu_search.seed = m_option.tabu_search.seed + m_state.iteration;
        option.tabu_search.number_of_initial_modification =
            m_state.number_of_initial_modification;
        option.tabu_search.initial_tabu_tenure = m_state.initial_tabu_tenure;
        option.tabu_search.pruning_rate_threshold =
            m_state.pruning_rate_threshold;

        return option;
    }

    /*************************************************************************/
    inline void update(const tabu_search::core::TabuSearchCoreResult<
                           T_Variable, T_Expression>& a_RESULT,
                       std::mt19937*                  a_mt19937_ptr) {
        /**
         * Update the distances between local augmented solution and reference
         * solutions. This method must be called before
         * update_last_tabu_search_result().
         */
        PROFILE("update_distance") {
            this->update_distance();
        }

        /**
         * Update the last tabu search update status.
         */
        PROFILE("update_last_tabu_search_result") {
            this->update_last_tabu_search_result(a_RESULT);
        }

        /**
         * Update the intensity.
         */
        PROFILE("update_intensity") {
            this->update_intensity();
        }

        /**
         * Keep the previous solution.
         */
        PROFILE("keep_previous_solution") {
            this->keep_previous_solution();
        }

        /**
         * Update the status of improvement in the last tabu search.
         */
        PROFILE("update_is_improved") {
            this->update_is_improved();
        }

        /**
         * Update the status of stagnation.
         */
        PROFILE("update_is_inner_stagnation") {
            this->update_is_inner_stagnation();
        }
        PROFILE("update_is_outer_stagnation") {
            this->update_is_outer_stagnation();
        }

        /**
         * Turn off the flags for parameter control.
         */
        this->turn_flags_off();

        /**
         * If the improvability_screening_mode was set to "Automatic",
         * determine the mode according to the search status so far.
         */
        if (m_option.neighborhood.improvability_screening_mode ==
            option::improvability_screening_mode::Automatic) {
            PROFILE("update_improvability_screening_mode") {
                this->update_improvability_screening_mode();
            }
        }

        /**
         * Determine the initial solution for the next loop and whether penalty
         * coefficients are to be relaxed or tightened.
         */
        PROFILE("update_restart_mode") {
            switch (m_option.restart.restart_mode) {
                case option::restart_mode::Simple: {
                    this->update_initial_solution_and_penalty_coefficient_flags_simple();
                    break;
                }
                case option::restart_mode::Smart: {
                    this->update_initial_solution_and_penalty_coefficient_flags_smart();
                    break;
                }
                default: {
                    throw std::logic_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "The specified restart mode is invalid."));
                }
            }
        }

        /**
         * Update the penalty coefficients.
         */
        PROFILE("update_penalty_coefficients") {
            /**
             * Additional processes for cases when the penalty coefficients are
             * relaxed.
             */
            if (m_state.penalty_coefficient_update_mode ==
                PenaltyCoefficientUpdateMode::Relax) {
                this->update_penalty_coefficient_relaxing_rate();
            }

            /**
             * Update the local penalty coefficients.
             */
            switch (m_state.penalty_coefficient_update_mode) {
                case PenaltyCoefficientUpdateMode::Keep: {
                    break;
                }
                case PenaltyCoefficientUpdateMode::Relax: {
                    this->relax_local_penalty_coefficient();
                    break;
                }
                case PenaltyCoefficientUpdateMode::Tighten: {
                    this->tighten_local_penalty_coefficient();
                    break;
                }
                case PenaltyCoefficientUpdateMode::Reset: {
                    this->reset_local_penalty_coefficient();
                    break;
                }
                default: {
                    throw std::logic_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "The specified penalty coefficient update mode is "
                        "invalid."));
                }
            }

            this->pullback_local_penalty_coefficient();

            /**
             * Update the local penalty coefficient range.
             */
            this->update_local_penalty_coefficient_range();
        }

        /**
         * Update the initial tabu tenure for the next loop.
         */
        if (m_option.tabu_search.is_enabled_automatic_tabu_tenure_adjustment) {
            PROFILE("update_initial_tabu_tenure") {
                this->update_initial_tabu_tenure();
            }
        }

        /**
         * Update the number of initial modification for the next loop.
         */
        if (m_option.tabu_search.is_enabled_initial_modification) {
            PROFILE("update_number_of_initial_modification") {
                this->update_number_of_initial_modification(a_mt19937_ptr);
            }
        }

        /**
         * Update the maximum number of iterations and pruning rate threshold
         * for the next loop.
         */
        if (m_option.tabu_search.is_enabled_automatic_iteration_adjustment) {
            PROFILE("update_iteration_max") {
                this->update_iteration_max();
            }
            PROFILE("update_pruning_rate_threshold") {
                this->update_pruning_rate_threshold();
            }
        }

        /**
         * Update the neighborhood moves to be employed for the next loop.
         */
        PROFILE("update_special_neighborhood_moves") {
            if (m_state.is_global_augmented_incumbent_updated) {
                /**
                 * Disable the special neighborhood moves if the incumbent was
                 * updated.
                 */
                this->disable_special_neighborhood_moves();
            } else {
                /**
                 * Enable the special neighborhood moves if the incumbent was
                 * not updated.
                 */
                if (m_state.tabu_search_result.number_of_iterations ==
                    m_option.tabu_search.iteration_max) {
                    this->enable_special_neighborhood_moves();
                }
            }
        }

        /**
         * Update chain moves.
         */
        PROFILE("update_chain_moves") {
            /**
             * Reset chain moves if the global augmented objective was updated.
             */
            if (m_state.is_global_augmented_incumbent_updated) {
                if (m_option.neighborhood.is_enabled_chain_move) {
                    this->clear_chain_moves();
                }
            }

            /**
             * Sort and deduplicate registered chain moves.
             */
            if (m_model_ptr->neighborhood().chain().is_enabled() &&
                m_option.neighborhood.chain_move_capacity > 0) {
                this->sort_and_deduplicate_chain_moves();
            }

            /**
             * Reduce the registered chain moves.
             */
            if (static_cast<int>(
                    this->m_model_ptr->neighborhood().chain().moves().size()) >
                m_option.neighborhood.chain_move_capacity) {
                this->reduce_chain_moves(a_mt19937_ptr);
            }
        }

        /**
         * Update the current solution as the initial solution in the next tabu
         * search loop.
         */
        PROFILE("update_current_solution") {
            this->update_current_solution();
        }

        /**
         * Update the various counts about penalty coefficients relaxation.
         */
        PROFILE("update_relaxation_status") {
            this->update_relaxation_status();
        }

        /**
         * Update parallelization controllers.
         */
        PROFILE("update_parallelization") {
#ifdef _OPENMP
            this->update_thread_count_optimizers();
#endif
            this->update_parallelization();
        }
    }

    /*************************************************************************/
    inline void update_last_tabu_search_result(
        const tabu_search::core::TabuSearchCoreResult<T_Variable, T_Expression>&
            a_RESULT) {
        /**
         * Update the incumbent update flags.
         */
        m_state.tabu_search_result = a_RESULT;
        m_state.is_global_augmented_incumbent_updated =
            (m_state.tabu_search_result.total_update_status &
             solution::IncumbentHolderConstant::
                 STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE);

        m_state.previous_is_feasible_incumbent_updated =
            m_state.current_is_feasible_incumbent_updated;
        m_state.current_is_feasible_incumbent_updated =
            (m_state.tabu_search_result.total_update_status &
             solution::IncumbentHolderConstant::
                 STATUS_FEASIBLE_INCUMBENT_UPDATE);

        m_state.is_not_updated =
            (m_state.tabu_search_result.total_update_status ==
             solution::IncumbentHolderConstant::STATUS_NOT_UPDATED);

        if (m_state.is_global_augmented_incumbent_updated) {
            m_state.iteration_after_global_augmented_incumbent_update = 0;
            m_state.global_augmented_incumbent_solution =
                m_global_state_ptr->incumbent_holder
                    .global_augmented_incumbent_sparse_solution(false);
            m_state.pending_solution =
                m_state.global_augmented_incumbent_solution;
        } else {
            m_state.iteration_after_global_augmented_incumbent_update++;
        }

        /**
         * Update the total inner number of iterations and evaluated moves.
         */
        m_state.total_number_of_inner_iterations +=
            a_RESULT.number_of_iterations;
        m_state.total_number_of_evaluated_moves +=
            a_RESULT.number_of_evaluated_moves;

        m_state.averaged_inner_iteration_speed =
            m_state.total_number_of_inner_iterations /
            m_state.tabu_search_elapsed_time;

        m_state.averaged_move_evaluation_speed =
            m_state.total_number_of_evaluated_moves /
            m_state.tabu_search_elapsed_time;

        /**
         * Update the total update status.
         */
        m_state.total_update_status |= a_RESULT.total_update_status;

        /**
         * Update the improving flag.
         */
        this->update_is_improved();
    }

    /*************************************************************************/
    inline void update_intensity(void) {
        m_state.previous_primal_intensity = m_state.current_primal_intensity;
        m_state.current_primal_intensity =
            m_global_state_ptr->memory.primal_intensity();

        m_state.previous_dual_intensity = m_state.current_dual_intensity;
        m_state.current_dual_intensity =
            m_global_state_ptr->memory.dual_intensity();
    }

    /*************************************************************************/
    inline void update_distance(void) {
        const auto LOCAL_AUGMENTED_INCUMBENT_SOLUTION_SPARSE =
            m_global_state_ptr->incumbent_holder
                .local_augmented_incumbent_sparse_solution(false);

        m_state.distance_from_current_solution =
            LOCAL_AUGMENTED_INCUMBENT_SOLUTION_SPARSE.distance(
                m_state.current_solution);

        m_state.distance_from_global_solution =
            LOCAL_AUGMENTED_INCUMBENT_SOLUTION_SPARSE.distance(
                m_state.global_augmented_incumbent_solution);

        /**
         * If the search mode is "Diversify", the pending solution is set to the
         * local augmented incumbent solution to diversify the search.
         */
        if (m_state.search_mode == SearchMode::Diversify) {
            m_state.pending_solution =
                LOCAL_AUGMENTED_INCUMBENT_SOLUTION_SPARSE;
        }
    }

    /*************************************************************************/
    inline void keep_previous_solution(void) {
        m_state.previous_solution = m_state.current_solution;
    }

    /*************************************************************************/
    inline void update_is_inner_stagnation(void) {
        /**
         * "Inner stagnation" refers to when a long iteration has passed without
         * proper adjustment of the penalty coefficients.
         */
        m_state.is_inner_stagnation =
            !m_state.is_improved &&
            m_state.iteration_after_relaxation >
                m_option.penalty.inner_stagnation_threshold;
    }

    /*************************************************************************/
    inline void update_is_outer_stagnation(void) {
        /**
         * "Outer stagnation" refers to when no feasible solution was found so
         * far, and the iteration after global augmented incumbent update is not
         * less than m_option.penalty.outer_stagnation_threshold.
         */
        m_state.is_outer_stagnation =
            m_state.iteration_after_global_augmented_incumbent_update >=
            m_option.penalty.outer_stagnation_threshold;
    }

    /*************************************************************************/
    inline void update_is_improved(void) {
        const auto& LOCAL_AUGMENTED_INCUMBENT_SCORE =
            m_global_state_ptr->incumbent_holder
                .local_augmented_incumbent_score();

        m_state.is_objective_improved =
            (LOCAL_AUGMENTED_INCUMBENT_SCORE.objective <
             m_state.previous_solution.objective);

        m_state.is_feasibility_improved =
            (LOCAL_AUGMENTED_INCUMBENT_SCORE.total_violation <
             m_state.previous_solution.total_violation);

        m_state.is_improved =
            m_state.is_objective_improved || m_state.is_feasibility_improved;
    }

    /*************************************************************************/
    inline void turn_flags_off(void) {
        m_state.is_enabled_forcibly_initial_modification = false;
        m_state.is_enabled_special_neighborhood_move     = false;
    }

    /*************************************************************************/
    inline void update_improvability_screening_mode(void) {
        if (m_state.tabu_search_result.termination_status ==
            tabu_search::core::TabuSearchCoreTerminationStatus::NO_MOVE) {
            m_state.improvability_screening_mode =
                option::improvability_screening_mode::Soft;
            return;
        }

        /**
         * If the number of evaluated moves is less than 1% of the total
         * neighborhood size, it is likely that the search is trapped in a
         * local optimum. In this case, the improvability screening mode is
         * set to "Soft" for search diversity.
         */
        if (m_state.tabu_search_result.number_of_evaluated_moves <
            m_state.tabu_search_result.number_of_iterations *
                m_model_ptr->reference().number_of_mutable_variables() * 0.01) {
            m_state.improvability_screening_mode =
                option::improvability_screening_mode::Soft;
            return;
        }

        /**
         * If the incumbent solution was updated in the last loop, the
         * improvability screening mode is set to "Intensive" to search better
         * solutions by intensive search.
         */
        if (m_state.is_global_augmented_incumbent_updated) {
            m_state.improvability_screening_mode =
                option::improvability_screening_mode::Intensive;
            return;
        }

        /**
         * If the last loop encountered a situation where there is no
         * permissible solution, the improvability screening mode is set to
         * "Soft" for search diversity.
         */
        if (m_state.tabu_search_result.is_few_permissible_neighborhood) {
            m_state.improvability_screening_mode =
                option::improvability_screening_mode::Soft;
            return;
        }

        /**
         * If the last loop failed to find any feasible solution, the
         * improvability screening mode is set to "Aggressive" or "Intensive" to
         * prioritize the search for feasible solutions.
         */
        if (!m_state.tabu_search_result.is_found_new_feasible_solution) {
            if (m_state.is_outer_stagnation &&
                !m_global_state_ptr->incumbent_holder
                     .is_found_feasible_solution()) {
                if (m_state.relaxation_count % 2 == 0) {
                    m_state.improvability_screening_mode =
                        option::improvability_screening_mode::Intensive;
                } else {
                    m_state.improvability_screening_mode =
                        option::improvability_screening_mode::Aggressive;
                }
            } else {
                m_state.improvability_screening_mode =
                    option::improvability_screening_mode::Aggressive;
            }
            return;
        }
        /**
         * Otherwise, the improvability screening mode is set to "Soft" for
         * search diversity.
         */
        m_state.improvability_screening_mode =
            option::improvability_screening_mode::Soft;
    }
    /*************************************************************************/
    inline void update_initial_solution_and_penalty_coefficient_flags_simple(
        void) {
        const double RELATIVE_RANGE =
            m_state.tabu_search_result.global_augmented_objective_range /
            std::max(1.0,
                     std::fabs(m_global_state_ptr->incumbent_holder
                                   .global_augmented_incumbent_objective()));

        m_state.initial_solution_mode = InitialSolutionMode::Local;
        if (m_state.is_global_augmented_incumbent_updated) {
            m_state.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Relax;
            return;
        }

        if (m_state.is_not_updated) {
            m_state.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Relax;
            return;
        }

        if (m_global_state_ptr->incumbent_holder
                .local_augmented_incumbent_score()
                .is_feasible) {
            m_state.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Relax;
            return;
        }

        if (RELATIVE_RANGE < TabuSearchControllerStateManagerConstant::
                                 RELATIVE_RANGE_THRESHOLD) {
            m_state.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Relax;
        } else {
            m_state.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Tighten;
        }
    }

    /*************************************************************************/
    inline void update_initial_solution_and_penalty_coefficient_flags_smart(
        void) {
        /**
         * Determine the initial solution for the next loop and flags to tighten
         * or relax the penalty coefficients.
         */
        const auto& RESULT_LOCAL_AUGMENTED_INCUMBENT_SCORE =
            m_global_state_ptr->incumbent_holder
                .local_augmented_incumbent_score();

        /**
         *  NOTE: The gap can takes both of positive and negative value.
         */
        const double GAP = m_global_state_ptr->incumbent_holder
                               .global_augmented_incumbent_objective() -
                           m_global_state_ptr->incumbent_holder
                               .local_augmented_incumbent_objective();
        const double RELATIVE_RANGE =
            m_state.tabu_search_result.global_augmented_objective_range /
            std::max(1.0,
                     std::fabs(m_global_state_ptr->incumbent_holder
                                   .global_augmented_incumbent_objective()));

        /**
         * If the global incumbent solution was updated in the last loop, the
         * global incumbent is employed as the initial solution for the next
         * loop. The penalty coefficients are to be relaxed.
         */
        if (m_state.is_global_augmented_incumbent_updated) {
            m_state.initial_solution_mode = InitialSolutionMode::Global;
            m_state.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Relax;
            return;
        }

        /**
         * If the search stagnates (no updates or improvement below threshold):
         * - Periodically alternate between Intensify (employing the global
         *   incumbent with modifications) and Diversify (pending initial
         * solution) to break out of local optima.
         * - Relax the penalty coefficients to expand the search space.
         */
        if (m_state.is_not_updated ||
            GAP < TabuSearchControllerStateManagerConstant::GAP_TOLERANCE ||
            RELATIVE_RANGE < TabuSearchControllerStateManagerConstant::
                                 RELATIVE_RANGE_THRESHOLD) {
            if (m_state.restart_count % 4 != 0) {
                m_state.initial_solution_mode = InitialSolutionMode::Global;
                m_state.is_enabled_forcibly_initial_modification = true;
                m_state.search_mode = SearchMode::Intensify;

            } else {
                m_state.initial_solution_mode = InitialSolutionMode::Pending;
                m_state.search_mode           = SearchMode::Diversify;
            }

            m_state.restart_count++;
            m_state.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Relax;

            return;
        }

        /**
         * If the local incumbent is feasible, employ it as the initial solution
         * for the next loop, and relax the penalty coefficients.
         */
        if (RESULT_LOCAL_AUGMENTED_INCUMBENT_SCORE.is_feasible) {
            m_state.initial_solution_mode = InitialSolutionMode::Local;
            m_state.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Relax;
            return;
        }

        /**
         * If the local incumbent is infeasible:
         * - If a feasible solution was already found but no improvement was
         * made, revert to the previous initial solution with forced
         * modifications.
         * - Otherwise, employ the local incumbent as the next initial solution.
         * - Tighten the penalty coefficients to guide the search toward
         * feasibility.
         */
        if (m_global_state_ptr->incumbent_holder.is_found_feasible_solution()) {
            if (m_state.is_improved) {
                m_state.initial_solution_mode = InitialSolutionMode::Local;
            } else {
                m_state.initial_solution_mode = InitialSolutionMode::Previous;
                m_state.is_enabled_forcibly_initial_modification = true;
            }
        } else {
            m_state.initial_solution_mode = InitialSolutionMode::Local;
        }
        m_state.penalty_coefficient_update_mode =
            PenaltyCoefficientUpdateMode::Tighten;

        /**
         * If the search is stagnating in terms of both objective and
         * feasibility (indicated by small gap and relative range) and both
         * inner and outer stagnation are detected, reset the penalty
         * coefficients to escape from the stagnation.
         */
        if (m_state.search_mode != SearchMode::Diversify &&
            m_option.penalty.is_enabled_inner_stagnation_breaker &&
            m_state.is_outer_stagnation && m_state.is_inner_stagnation) {
            m_state.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Reset;
        }
    }

    /*************************************************************************/
    inline void update_penalty_coefficient_relaxing_rate(void) {
        /**
         * Decrease penalty coefficient relaxing rate if the current primal and
         * dual intensities are both greater than their values before the last
         * relaxation, and no feasible solution has been found yet. This
         * indicates that the search is not progressing towards feasibility, and
         * the penalty coefficients may be too relaxed, so we reduce the
         * relaxing rate to encourage more exploration of feasible regions.
         */
        if (!m_global_state_ptr->incumbent_holder
                 .is_found_feasible_solution() &&
            ((m_state.current_primal_intensity >
              m_state.current_primal_intensity_before_relaxation) &&
             (m_state.current_dual_intensity >
              m_state.current_dual_intensity_before_relaxation))) {
            m_state.penalty_coefficient_relaxing_rate = std::max(
                m_option.penalty.penalty_coefficient_relaxing_rate_min,
                m_state.penalty_coefficient_relaxing_rate *
                    m_option.penalty
                        .penalty_coefficient_relaxing_rate_decrease_rate);
            return;
        }

        /**
         * Revert penalty coefficient relaxing rate if the feasible incumbent
         * solution is updated.
         */
        if (m_state.current_is_feasible_incumbent_updated) {
            m_state.penalty_coefficient_relaxing_rate =
                m_option.penalty.penalty_coefficient_relaxing_rate;
            return;
        }

        /**
         * Increase penalty coefficient relaxing rate if previous solutions are
         * employed as initial solution frequently, which indicates
         * overrelaxation.
         */
        if (m_state.employing_previous_solution_count_after_relaxation >
            std::max(
                m_state.employing_local_solution_count_after_relaxation,
                m_state.employing_global_solution_count_after_relaxation)) {
            m_state.penalty_coefficient_relaxing_rate =
                std::min(m_option.penalty.penalty_coefficient_relaxing_rate_max,
                         sqrt(m_state.penalty_coefficient_relaxing_rate));
            return;
        }

        /**
         * Otherwise, draw back the penalty coefficient relaxing rate to the
         * original value.
         */
        m_state.penalty_coefficient_relaxing_rate +=
            m_option.penalty.penalty_coefficient_relaxing_rate_increase_rate *
            (m_option.penalty.penalty_coefficient_relaxing_rate -
             m_state.penalty_coefficient_relaxing_rate);
    }

    /*************************************************************************/
    inline void reset_local_penalty_coefficient(void) {
        const auto& ENABLED_CONSTRAINT_PTRS =
            m_model_ptr->reference().constraint.enabled_constraint_ptrs;
        for (auto&& constraint_ptr : ENABLED_CONSTRAINT_PTRS) {
            constraint_ptr->reset_local_penalty_coefficient();
        }
    }

    /*************************************************************************/
    inline void tighten_local_penalty_coefficient(void) {
        double total_violation         = 0.0;
        double total_squared_violation = 0.0;

        const auto& ENABLED_CONSTRAINT_PTRS =
            m_model_ptr->reference().constraint.enabled_constraint_ptrs;
        const int NUMBER_OF_ENABLED_CONSTRAINTS =
            ENABLED_CONSTRAINT_PTRS.size();

        const auto& CAPTURED_CONSTRAINT_VALUES =
            m_global_state_ptr->incumbent_holder
                .local_augmented_incumbent_constraint_values();
        const auto& CAPTURED_VIOLATION_VALUES =
            m_global_state_ptr->incumbent_holder
                .local_augmented_incumbent_violation_values();
        const bool HAS_CAPTURED_CONSTRAINT_VALUES =
            static_cast<int>(CAPTURED_CONSTRAINT_VALUES.size()) ==
            NUMBER_OF_ENABLED_CONSTRAINTS;

        if (!HAS_CAPTURED_CONSTRAINT_VALUES) {
            m_global_state_ptr->incumbent_holder
                .restore_local_augmented_incumbent_to_model();
        }

        for (int i = 0; i < NUMBER_OF_ENABLED_CONSTRAINTS; i++) {
            auto*        constraint_ptr = ENABLED_CONSTRAINT_PTRS[i];
            const double CONSTRAINT_VALUE =
                HAS_CAPTURED_CONSTRAINT_VALUES
                    ? CAPTURED_CONSTRAINT_VALUES[i]
                    : constraint_ptr->constraint_value();
            const double VIOLATION_VALUE =
                HAS_CAPTURED_CONSTRAINT_VALUES
                    ? CAPTURED_VIOLATION_VALUES[i]
                    : constraint_ptr->violation_value();
            const long VIOLATION_COUNT =
                m_global_state_ptr->memory.violation_count(constraint_ptr,
                                                           CONSTRAINT_VALUE);

            const double WEIGHT = 1.0 + std::log(1.0 + VIOLATION_COUNT);

            total_violation += VIOLATION_VALUE;
            total_squared_violation +=
                WEIGHT * VIOLATION_VALUE * VIOLATION_VALUE;
        }

        const double BALANCE =
            m_option.penalty.penalty_coefficient_updating_balance;
        const double GAP = m_global_state_ptr->incumbent_holder
                               .global_augmented_incumbent_objective() -
                           m_global_state_ptr->incumbent_holder
                               .local_augmented_incumbent_objective();
        const double POSITIVE_GAP = std::max(0.0, GAP);
        const double DELTA_PENALTY_COEFFICIENT_CONSTANT =
            POSITIVE_GAP / total_violation;
        const double PROPORTIONAL_FACTOR =
            POSITIVE_GAP / total_squared_violation;

        for (int i = 0; i < NUMBER_OF_ENABLED_CONSTRAINTS; i++) {
            auto*        constraint_ptr = ENABLED_CONSTRAINT_PTRS[i];
            const double CONSTRAINT_VALUE =
                HAS_CAPTURED_CONSTRAINT_VALUES
                    ? CAPTURED_CONSTRAINT_VALUES[i]
                    : constraint_ptr->constraint_value();
            const double VIOLATION_VALUE =
                HAS_CAPTURED_CONSTRAINT_VALUES
                    ? CAPTURED_VIOLATION_VALUES[i]
                    : constraint_ptr->violation_value();
            const long VIOLATION_COUNT =
                m_global_state_ptr->memory.violation_count(constraint_ptr);
            const double WEIGHT = 1.0 + std::log(1.0 + VIOLATION_COUNT);

            const double DELTA_PENALTY_COEFFICIENT_PROPORTIONAL =
                PROPORTIONAL_FACTOR * WEIGHT * VIOLATION_VALUE;

            switch (constraint_ptr->sense()) {
                case model_component::ConstraintSense::Less: {
                    const double DELTA_PENALTY_COEFFICIENT =
                        (BALANCE * DELTA_PENALTY_COEFFICIENT_CONSTANT +
                         (1.0 - BALANCE) *
                             DELTA_PENALTY_COEFFICIENT_PROPORTIONAL);
                    constraint_ptr->local_penalty_coefficient_less() +=
                        m_state.penalty_coefficient_tightening_rate *
                        DELTA_PENALTY_COEFFICIENT;
                    break;
                }
                case model_component::ConstraintSense::Greater: {
                    const double DELTA_PENALTY_COEFFICIENT =
                        (BALANCE * DELTA_PENALTY_COEFFICIENT_CONSTANT +
                         (1.0 - BALANCE) *
                             DELTA_PENALTY_COEFFICIENT_PROPORTIONAL);
                    constraint_ptr->local_penalty_coefficient_greater() +=
                        m_state.penalty_coefficient_tightening_rate *
                        DELTA_PENALTY_COEFFICIENT;
                    break;
                }
                case model_component::ConstraintSense::Equal: {
                    double delta_penalty_coefficient_less    = 0.0;
                    double delta_penalty_coefficient_greater = 0.0;
                    if (CONSTRAINT_VALUE > 0) {
                        delta_penalty_coefficient_less =
                            (BALANCE * DELTA_PENALTY_COEFFICIENT_CONSTANT +
                             (1.0 - BALANCE) *
                                 DELTA_PENALTY_COEFFICIENT_PROPORTIONAL);
                        delta_penalty_coefficient_greater =
                            BALANCE * DELTA_PENALTY_COEFFICIENT_CONSTANT;

                    } else {
                        delta_penalty_coefficient_less =
                            BALANCE * DELTA_PENALTY_COEFFICIENT_CONSTANT;

                        delta_penalty_coefficient_greater =
                            (BALANCE * DELTA_PENALTY_COEFFICIENT_CONSTANT +
                             (1.0 - BALANCE) *
                                 DELTA_PENALTY_COEFFICIENT_PROPORTIONAL);
                    }

                    constraint_ptr->local_penalty_coefficient_less() +=
                        m_state.penalty_coefficient_tightening_rate *
                        delta_penalty_coefficient_less;
                    constraint_ptr->local_penalty_coefficient_greater() +=
                        m_state.penalty_coefficient_tightening_rate *
                        delta_penalty_coefficient_greater;
                    break;
                }
                default: {
                    throw std::logic_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Invalid constraint sense."));
                }
            }
        }

        if (m_option.penalty.is_enabled_group_penalty_coefficient) {
            for (auto&& proxy : this->m_model_ptr->constraint_proxies()) {
                double max_local_penalty_coefficient = 0;
                for (auto&& constraint : proxy.flat_indexed_constraints()) {
                    if (!constraint.is_enabled()) {
                        continue;
                    }
                    max_local_penalty_coefficient =
                        std::max(max_local_penalty_coefficient,
                                 constraint.local_penalty_coefficient_less());
                    max_local_penalty_coefficient = std::max(
                        max_local_penalty_coefficient,
                        constraint.local_penalty_coefficient_greater());
                }
                for (auto&& constraint : proxy.flat_indexed_constraints()) {
                    if (!constraint.is_enabled()) {
                        continue;
                    }
                    constraint.local_penalty_coefficient_less() =
                        max_local_penalty_coefficient;
                    constraint.local_penalty_coefficient_greater() =
                        max_local_penalty_coefficient;
                }
            }
        }

        /**
         * Penalty coefficients are bounded by the initial penalty
         * coefficient specified in option.
         */
        const double INITIAL_PENALTY_COEFFICIENT =
            m_model_ptr->global_penalty_coefficient();
        for (auto&& constraint_ptr : ENABLED_CONSTRAINT_PTRS) {
            if (constraint_ptr->local_penalty_coefficient_less() >
                INITIAL_PENALTY_COEFFICIENT) {
                constraint_ptr->local_penalty_coefficient_less() =
                    INITIAL_PENALTY_COEFFICIENT;
            }

            if (constraint_ptr->local_penalty_coefficient_greater() >
                INITIAL_PENALTY_COEFFICIENT) {
                constraint_ptr->local_penalty_coefficient_greater() =
                    INITIAL_PENALTY_COEFFICIENT;
            }
        }
    }

    /*************************************************************************/
    inline void relax_local_penalty_coefficient(void) {
        double corrected_penalty_coefficient_relaxing_rate =
            m_state.penalty_coefficient_relaxing_rate;

        const auto& RESULT = m_state.tabu_search_result;
        if (RESULT.objective_constraint_rate > constant::EPSILON) {
            if (m_global_state_ptr->incumbent_holder
                    .local_augmented_incumbent_score()
                    .is_feasible) {
                constexpr double MARGIN = 1.0;
                corrected_penalty_coefficient_relaxing_rate =
                    std::min(m_state.penalty_coefficient_relaxing_rate,
                             RESULT.objective_constraint_rate * MARGIN);
            }
        }

        const auto& ENABLED_CONSTRAINT_PTRS =
            m_model_ptr->reference().constraint.enabled_constraint_ptrs;
        const int NUMBER_OF_ENABLED_CONSTRAINTS =
            ENABLED_CONSTRAINT_PTRS.size();

        const auto& CAPTURED_CONSTRAINT_VALUES =
            m_global_state_ptr->incumbent_holder
                .local_augmented_incumbent_constraint_values();
        const bool HAS_CAPTURED_CONSTRAINT_VALUES =
            static_cast<int>(CAPTURED_CONSTRAINT_VALUES.size()) ==
            NUMBER_OF_ENABLED_CONSTRAINTS;

        if (!HAS_CAPTURED_CONSTRAINT_VALUES) {
            m_global_state_ptr->incumbent_holder
                .restore_local_augmented_incumbent_to_model();
        }

        for (int i = 0; i < NUMBER_OF_ENABLED_CONSTRAINTS; i++) {
            auto*        constraint_ptr = ENABLED_CONSTRAINT_PTRS[i];
            const double CONSTRAINT_VALUE =
                HAS_CAPTURED_CONSTRAINT_VALUES
                    ? CAPTURED_CONSTRAINT_VALUES[i]
                    : constraint_ptr->constraint_value();
            const double POSITIVE_PART = std::max(CONSTRAINT_VALUE, 0.0);
            const double NEGATIVE_PART = std::max(-CONSTRAINT_VALUE, 0.0);

            if (constraint_ptr->is_less_or_equal() &&
                POSITIVE_PART < constant::EPSILON) {
                constraint_ptr->local_penalty_coefficient_less() *=
                    corrected_penalty_coefficient_relaxing_rate;
            }
            if (constraint_ptr->is_greater_or_equal() &&
                NEGATIVE_PART < constant::EPSILON) {
                constraint_ptr->local_penalty_coefficient_greater() *=
                    corrected_penalty_coefficient_relaxing_rate;
            }
        }
    }

    /*************************************************************************/
    inline void pullback_local_penalty_coefficient(void) {
        if (m_option.penalty.penalty_coefficient_pullback_rate <
            constant::EPSILON) {
            return;
        }
        const double RATE = m_option.penalty.penalty_coefficient_pullback_rate;
        const double ONE_MINUS_RATE = 1.0 - RATE;
        const double INITIAL_PENALTY_COEFFICIENT =
            m_model_ptr->global_penalty_coefficient();
        const auto& ENABLED_CONSTRAINT_PTRS =
            m_model_ptr->reference().constraint.enabled_constraint_ptrs;

        if (INITIAL_PENALTY_COEFFICIENT <= constant::EPSILON) {
            for (auto&& constraint_ptr : ENABLED_CONSTRAINT_PTRS) {
                if (constraint_ptr->is_less_or_equal()) {
                    constraint_ptr->local_penalty_coefficient_less() = 0.0;
                }
                if (constraint_ptr->is_greater_or_equal()) {
                    constraint_ptr->local_penalty_coefficient_greater() = 0.0;
                }
            }
            return;
        }

        const double INITIAL_PENALTY_POWER =
            std::pow(INITIAL_PENALTY_COEFFICIENT, RATE);

        for (auto&& constraint_ptr : ENABLED_CONSTRAINT_PTRS) {
            if (constraint_ptr->is_less_or_equal()) {
                const double CURRENT_PENALTY_COEFFICIENT =
                    constraint_ptr->local_penalty_coefficient_less();
                if (std::fabs(CURRENT_PENALTY_COEFFICIENT -
                              INITIAL_PENALTY_COEFFICIENT) <=
                    constant::EPSILON) {
                    constraint_ptr->local_penalty_coefficient_less() =
                        INITIAL_PENALTY_COEFFICIENT;
                } else {
                    constraint_ptr->local_penalty_coefficient_less() =
                        std::pow(CURRENT_PENALTY_COEFFICIENT, ONE_MINUS_RATE) *
                        INITIAL_PENALTY_POWER;
                }
            }
            if (constraint_ptr->is_greater_or_equal()) {
                const double CURRENT_PENALTY_COEFFICIENT =
                    constraint_ptr->local_penalty_coefficient_greater();
                if (std::fabs(CURRENT_PENALTY_COEFFICIENT -
                              INITIAL_PENALTY_COEFFICIENT) <=
                    constant::EPSILON) {
                    constraint_ptr->local_penalty_coefficient_greater() =
                        INITIAL_PENALTY_COEFFICIENT;
                } else {
                    constraint_ptr->local_penalty_coefficient_greater() =
                        std::pow(CURRENT_PENALTY_COEFFICIENT, ONE_MINUS_RATE) *
                        INITIAL_PENALTY_POWER;
                }
            }
        }
    }

    /*************************************************************************/
    inline void update_local_penalty_coefficient_range(void) {
        m_state.local_penalty_coefficient_range.initialize();
        const auto& ENABLED_CONSTRAINT_PTRS =
            m_model_ptr->reference().constraint.enabled_constraint_ptrs;
        for (auto&& constraint_ptr : ENABLED_CONSTRAINT_PTRS) {
            if (constraint_ptr->is_less_or_equal()) {
                m_state.local_penalty_coefficient_range.update(
                    constraint_ptr->local_penalty_coefficient_less());
            }

            if (constraint_ptr->is_greater_or_equal()) {
                m_state.local_penalty_coefficient_range.update(
                    constraint_ptr->local_penalty_coefficient_greater());
            }
        }
    }

    /*************************************************************************/
    inline void update_initial_tabu_tenure(void) {
        if (m_state.is_global_augmented_incumbent_updated) {
            m_state.initial_tabu_tenure = std::min(
                m_option.tabu_search.initial_tabu_tenure,
                m_model_ptr->reference().number_of_mutable_variables());
            return;
        }

        if (m_state.is_not_updated) {
            m_state.initial_tabu_tenure = std::max(
                m_state.initial_tabu_tenure - 1,
                std::min(
                    m_option.tabu_search.initial_tabu_tenure,
                    m_model_ptr->reference().number_of_mutable_variables()));
            return;
        }

        const auto LAST_TABU_TENURE = m_state.tabu_search_result.tabu_tenure;
        if (LAST_TABU_TENURE > m_state.initial_tabu_tenure) {
            m_state.initial_tabu_tenure = std::min(
                m_state.initial_tabu_tenure + 1,
                this->m_model_ptr->reference().number_of_mutable_variables());
            return;
        }

        if ((LAST_TABU_TENURE == m_state.initial_tabu_tenure) &&
            ((m_state.current_primal_intensity >
              m_state.previous_primal_intensity) ||
             (m_state.current_dual_intensity >
              m_state.previous_dual_intensity))) {
            return;
        }

        m_state.initial_tabu_tenure = std::max(
            m_state.initial_tabu_tenure - 1,
            std::min(m_option.tabu_search.initial_tabu_tenure,
                     m_model_ptr->reference().number_of_mutable_variables()));
    }

    /*************************************************************************/
    inline void update_number_of_initial_modification(
        std::mt19937* a_mt19937_ptr) {
        if (m_state.is_global_augmented_incumbent_updated) {
            m_state.number_of_initial_modification = 0;
            return;
        }

        if (!m_state.is_enabled_forcibly_initial_modification) {
            m_state.number_of_initial_modification = 0;
            return;
        }

        int number_of_initial_modification  //
            = static_cast<int>(std::floor(
                m_option.tabu_search.initial_modification_fixed_rate *
                m_state.initial_tabu_tenure));

        const int RANDOM_WIDTH = static_cast<int>(
            m_option.tabu_search.initial_modification_randomize_rate *
            number_of_initial_modification);

        if (RANDOM_WIDTH > 0) {
            number_of_initial_modification +=
                (*a_mt19937_ptr)() % (2 * RANDOM_WIDTH) - RANDOM_WIDTH;
        }

        number_of_initial_modification =
            std::max(1, number_of_initial_modification);

        m_state.number_of_initial_modification = number_of_initial_modification;
    }

    /*************************************************************************/
    inline void update_iteration_max(void) {
        if (m_state.tabu_search_result.number_of_iterations !=
            m_state.iteration_max) {
            return;
        }

        int iteration_max = 0;

        if (m_state.is_global_augmented_incumbent_updated) {
            iteration_max = static_cast<int>(
                ceil(m_state.tabu_search_result
                         .last_local_augmented_incumbent_update_iteration *
                     m_option.tabu_search.iteration_increase_rate));

        } else {
            iteration_max = static_cast<int>(
                ceil(m_state.iteration_max *
                     m_option.tabu_search.iteration_increase_rate));
        }

        m_state.iteration_max = std::max(
            m_option.tabu_search.initial_tabu_tenure,
            std::min(m_option.tabu_search.iteration_max, iteration_max));
    }

    /*************************************************************************/
    inline void update_pruning_rate_threshold(void) {
        m_state.pruning_rate_threshold =
            (m_state.iteration_max == m_option.tabu_search.iteration_max)
                ? m_option.tabu_search.pruning_rate_threshold
                : 1.0;
    }

    /*************************************************************************/
    inline void disable_special_neighborhood_moves(void) {
        m_model_ptr->neighborhood().disable_special_neighborhood_moves();
        m_state.is_enabled_special_neighborhood_move = false;
    }

    /*************************************************************************/
    inline void enable_special_neighborhood_moves(void) {
        m_model_ptr->neighborhood().enable_special_neighborhood_moves();
        m_state.is_enabled_special_neighborhood_move = true;
    }

    /*************************************************************************/
    inline void clear_chain_moves(void) {
        m_model_ptr->neighborhood().chain().clear_moves();
    }

    /*************************************************************************/
    inline void sort_and_deduplicate_chain_moves(void) {
        if (!m_model_ptr->neighborhood().chain().is_modified()) {
            return;
        }
        m_model_ptr->neighborhood().chain().sort_moves();
        m_model_ptr->neighborhood().chain().deduplicate_moves();
        m_model_ptr->neighborhood().chain().reset_is_modified();
    }

    /*************************************************************************/
    inline void reduce_chain_moves(std::mt19937* a_mt19937_ptr) {
        switch (m_option.neighborhood.chain_move_reduce_mode) {
            case option::chain_move_reduce_mode::OverlapRate: {
                m_model_ptr->neighborhood().chain().reduce_moves(
                    m_option.neighborhood.chain_move_capacity);
                break;
            }
            case option::chain_move_reduce_mode::Shuffle: {
                m_model_ptr->neighborhood().chain().shuffle_moves(
                    a_mt19937_ptr);
                m_model_ptr->neighborhood().chain().reduce_moves(
                    m_option.neighborhood.chain_move_capacity);
                break;
            }
            default: {
                throw std::logic_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "The specified chain move reduce mode is invalid."));
            }
        }
    }

    /*************************************************************************/
    inline void update_current_solution(void) {
        switch (m_state.initial_solution_mode) {
            case InitialSolutionMode::Global: {
                m_state.current_solution =  //
                    m_global_state_ptr->incumbent_holder
                        .global_augmented_incumbent_sparse_solution(false);
                m_state.employing_global_solution_count_after_relaxation++;
                break;
            }
            case InitialSolutionMode::Local: {
                m_state.current_solution =  //
                    m_global_state_ptr->incumbent_holder
                        .local_augmented_incumbent_sparse_solution(false);
                m_state.employing_local_solution_count_after_relaxation++;
                break;
            }
            case InitialSolutionMode::Previous: {
                m_state.current_solution = m_state.previous_solution;
                m_state.employing_previous_solution_count_after_relaxation++;
                break;
            }
            case InitialSolutionMode::Pending: {
                m_state.current_solution = m_state.pending_solution;
                m_state.employing_pending_solution_count_after_relaxation++;
                break;
            }
            default: {
                throw std::logic_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "The specified initial solution mode is invalid."));
            }
        }
    }

    /*************************************************************************/
    inline void update_relaxation_status(void) {
        if (m_state.penalty_coefficient_update_mode ==
            PenaltyCoefficientUpdateMode::Relax) {
            m_state.previous_primal_intensity_before_relaxation =
                m_state.current_primal_intensity_before_relaxation;
            m_state.current_primal_intensity_before_relaxation =
                m_state.current_primal_intensity;

            m_state.previous_dual_intensity_before_relaxation =
                m_state.current_dual_intensity_before_relaxation;
            m_state.current_dual_intensity_before_relaxation =
                m_state.current_dual_intensity;

            m_state.iteration_after_relaxation                         = 0;
            m_state.employing_previous_solution_count_after_relaxation = 0;
            m_state.employing_global_solution_count_after_relaxation   = 0;
            m_state.employing_local_solution_count_after_relaxation    = 0;
            m_state.employing_pending_solution_count_after_relaxation  = 0;
            m_state.relaxation_count++;
        } else {
            m_state.iteration_after_relaxation++;
        }
    }

    /*************************************************************************/
    inline void update_thread_count_optimizers(void) {
        const auto& TABU_SEARCH_RESULT = m_state.tabu_search_result;

        if (m_option.parallel.is_enabled_move_update_parallelization &&
            m_option.parallel.is_enabled_move_evaluation_parallelization &&
            m_option.parallel.is_enabled_thread_count_optimization) {
            const double SCORE =
                TABU_SEARCH_RESULT.number_of_evaluated_moves /
                std::max(
                    constant::EPSILON_10,
                    TABU_SEARCH_RESULT.elapsed_time_for_move_update +
                        TABU_SEARCH_RESULT.elapsed_time_for_move_evaluation);
            m_state.thread_count_optimizer.learn(SCORE);
        }
    }

    /*************************************************************************/
    inline void update_parallelization(void) {
        m_state.total_number_of_threads_move_update +=
            m_state.number_of_threads_move_update;

        m_state.averaged_number_of_threads_move_update =
            m_state.total_number_of_threads_move_update /
            static_cast<double>(m_state.iteration + 1);

        m_state.total_number_of_threads_move_evaluation +=
            m_state.number_of_threads_move_evaluation;

        m_state.averaged_number_of_threads_move_evaluation =
            m_state.total_number_of_threads_move_evaluation /
            static_cast<double>(m_state.iteration + 1);

#ifdef _OPENMP
        if (m_option.parallel.is_enabled_move_update_parallelization &&
            m_option.parallel.is_enabled_move_evaluation_parallelization &&
            m_option.parallel.is_enabled_thread_count_optimization) {
            auto& best_action = m_state.thread_count_optimizer.best_action();

            m_state.number_of_threads_move_update     = best_action.body.first;
            m_state.number_of_threads_move_evaluation = best_action.body.second;

        } else {
            if (m_option.parallel.is_enabled_move_update_parallelization) {
                m_state.number_of_threads_move_update =
                    m_state.max_number_of_threads_move_update;
            } else {
                m_state.number_of_threads_move_update = 1;
            }

            if (m_option.parallel.is_enabled_move_evaluation_parallelization) {
                m_state.number_of_threads_move_evaluation =
                    m_state.max_number_of_threads_move_evaluation;
            } else {
                m_state.number_of_threads_move_evaluation = 1;
            }
        }
#else
        m_state.number_of_threads_move_update     = 1;
        m_state.number_of_threads_move_evaluation = 1;
#endif

        m_state.is_enabled_move_update_parallelization =
            m_state.number_of_threads_move_update > 1;

        m_state.is_enabled_move_evaluation_parallelization =
            m_state.number_of_threads_move_evaluation > 1;
    }

    /*************************************************************************/
    inline void set_total_elapsed_time(const double a_TOTAL_ELAPSED_TIME) {
        m_state.total_elapsed_time = a_TOTAL_ELAPSED_TIME;
        m_state.tabu_search_elapsed_time =
            m_state.total_elapsed_time - m_state.tabu_search_start_time;
    }

    /*************************************************************************/
    inline void set_tabu_search_start_time(const double a_START_TIME) {
        m_state.tabu_search_start_time = a_START_TIME;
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
    inline TabuSearchControllerState<T_Variable, T_Expression>& state(void) {
        return m_state;
    }

    /*************************************************************************/
    inline const TabuSearchControllerState<T_Variable, T_Expression>& state(
        void) const {
        return m_state;
    }
};
}  // namespace printemps::solver::tabu_search::controller
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

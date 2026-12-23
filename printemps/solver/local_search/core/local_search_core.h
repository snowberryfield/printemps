/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_LOCAL_SEARCH_CORE_LOCAL_SEARCH_CORE_H__
#define PRINTEMPS_SOLVER_LOCAL_SEARCH_CORE_LOCAL_SEARCH_CORE_H__

#include "../../integer_step_size_adjuster.h"
#include "local_search_core_termination_status.h"
#include "local_search_core_state.h"
#include "local_search_core_state_manager.h"
#include "local_search_core_result.h"

namespace printemps::solver::local_search::core {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class LocalSearchCore {
   private:
    model::Model<T_Variable, T_Expression>*            m_model_ptr;
    GlobalState<T_Variable, T_Expression>*             m_global_state_ptr;
    solution::SparseSolution<T_Variable, T_Expression> m_initial_solution;
    std::optional<std::function<bool()>>               m_check_interrupt;
    option::Option                                     m_option;

    std::vector<solution::SparseSolution<T_Variable, T_Expression>>
        m_feasible_solutions;
    std::vector<solution::SparseSolution<T_Variable, T_Expression>>
        m_incumbent_solutions;

    LocalSearchCoreStateManager<T_Variable, T_Expression> m_state_manager;
    LocalSearchCoreResult                                 m_result;
    std::mt19937                                          m_mt19937;

    /*************************************************************************/
    inline void preprocess(void) {
        /**
         * Reset the local augmented incumbent.
         */
        m_global_state_ptr->incumbent_holder.reset_local_augmented_incumbent();

        /**
         * Reset the last update iterations.
         */
        m_global_state_ptr->memory.reset_local_last_update_iterations();

        /**
         * Reset the feasible solutions storage.
         */
        m_feasible_solutions.clear();

        /**
         * Reset the incumbent solutions storage.
         */
        m_incumbent_solutions.clear();

        /**
         * Prepare a random generator, which is used for shuffling moves.
         */
        m_mt19937.seed(m_option.general.seed);

        /**
         * Initialize the solution and update the model.
         */
        m_model_ptr->initial_solution_handler().import_solution(
            m_initial_solution, true);
        m_model_ptr->updater().update();

        /**
         * Reset the variable improvability.
         */
        m_model_ptr->updater().reset_variable_objective_improvabilities();
        m_model_ptr->updater().reset_variable_feasibility_improvabilities();

        m_state_manager.setup(m_model_ptr, m_global_state_ptr, m_option);

        m_model_ptr->neighborhood().setup_cache_parameters(
            m_option.evaluation_cache.is_enabled,
            m_option.evaluation_cache.max_edge_count,
            m_option.evaluation_cache.survival_rate_threshold,
            m_option.evaluation_cache.screening_rate_threshold,
            m_option.evaluation_cache.dense_variable_rate_threshold,
            m_option.parallel.is_enabled_preprocess_parallelization,
            m_option.parallel.number_of_threads_preprocess);
        if (!m_model_ptr->neighborhood().is_cache_enabled()) {
            m_option.evaluation_cache.is_enabled = false;
        }
        m_model_ptr->neighborhood().reset_cache();
    }

    /*************************************************************************/
    inline void postprocess(void) {
        /**
         * Reset the evaluation cache.
         */
        m_model_ptr->neighborhood().reset_cache();

        /**
         * Prepare the result.
         */
        m_result = LocalSearchCoreResult(m_state_manager.state(), m_option);
    }

    /*************************************************************************/
    inline bool satisfy_interrupted_terminate_condition(void) {
        if (this->check_interrupt()) {
            m_state_manager.set_termination_status(
                LocalSearchCoreTerminationStatus::INTERRUPTION);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_time_over_terminate_condition(
        const double a_TIME_OFFSET) {
        const auto& STATE = m_state_manager.state();

        if (STATE.elapsed_time > m_option.local_search.time_max) {
            m_state_manager.set_termination_status(
                LocalSearchCoreTerminationStatus::TIME_OVER);
            return true;
        }

        if (m_option.general.time_max >= 0 &&
            STATE.elapsed_time + a_TIME_OFFSET > m_option.general.time_max) {
            m_state_manager.set_termination_status(
                LocalSearchCoreTerminationStatus::TIME_OVER);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_iteration_over_terminate_condition(void) {
        const auto& STATE = m_state_manager.state();

        if (STATE.iteration >= m_option.local_search.iteration_max) {
            m_state_manager.set_termination_status(
                LocalSearchCoreTerminationStatus::ITERATION_OVER);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_reach_target_terminate_condition(void) {
        if (m_global_state_ptr->incumbent_holder.is_reached_target(
                m_option.general.target_objective_value)) {
            m_state_manager.set_termination_status(
                LocalSearchCoreTerminationStatus::REACH_TARGET);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_optimal_or_no_move_terminate_condition(void) {
        const auto& STATE = m_state_manager.state();

        if (m_global_state_ptr->incumbent_holder.is_proven_optimal()) {
            m_state_manager.set_termination_status(
                LocalSearchCoreTerminationStatus::OPTIMAL);
            return true;
        }

        if (STATE.number_of_moves > 0) {
            return false;
        }

        if (m_model_ptr->is_feasible()) {
            /**
             * NOTE: If the current solution is feasible and there is no
             * improvable solution, the solution should be an optimum. It can
             * happen for decomp2 instance in MIPLIB 2017.
             */
            m_state_manager.set_termination_status(
                LocalSearchCoreTerminationStatus::OPTIMAL);
            for (const auto& variable_ptr :
                 m_model_ptr->reference().variable.variable_ptrs) {
                if (variable_ptr->is_objective_improvable()) {
                    m_state_manager.set_termination_status(
                        LocalSearchCoreTerminationStatus::NO_MOVE);
                    break;
                }
            }
            return true;
        } else {
            m_state_manager.set_termination_status(
                LocalSearchCoreTerminationStatus::NO_MOVE);
            return true;
        }

        return false;
    }

    /*************************************************************************/
    inline bool satisfy_local_optimal_terminate_condition(
        const bool a_IS_FOUND_IMPROVING_SOLUTION) {
        if (!a_IS_FOUND_IMPROVING_SOLUTION) {
            m_state_manager.set_termination_status(
                LocalSearchCoreTerminationStatus::LOCAL_OPTIMAL);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline void update_moves(void) {
        const auto& STATE = m_state_manager.state();

        bool accept_all                    = true;
        bool accept_objective_improvable   = true;
        bool accept_feasibility_improvable = true;

        /**
         * NOTE: Checking whether the model is linear or not in this process can
         * be skipped because local search will be applied only for linear
         * model.
         */
        if (STATE.iteration == 0) {
            m_model_ptr->updater().update_variable_objective_improvabilities();
        } else {
            m_model_ptr->updater().update_variable_objective_improvabilities(
                STATE.current_move.related_variable_ptrs_vector());
        }

        if (m_model_ptr->is_feasible()) {
            accept_all                    = false;
            accept_objective_improvable   = true;
            accept_feasibility_improvable = false;
        } else {
            m_model_ptr->updater().reset_variable_feasibility_improvabilities();
            m_model_ptr->updater()
                .update_variable_feasibility_improvabilities();

            accept_all                    = false;
            accept_objective_improvable   = false;
            accept_feasibility_improvable = true;
        }

        const bool IS_GLOBAL_SEARCH = (STATE.iteration == 0);
        m_model_ptr->neighborhood().update_moves(
            accept_all,                     //
            accept_objective_improvable,    //
            accept_feasibility_improvable,  //
            IS_GLOBAL_SEARCH);

        m_state_manager.set_number_of_moves(
            m_model_ptr->neighborhood().move_ptrs().size());
    }

    /*************************************************************************/
    inline void update_memory(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE) {
        const auto& STATE = m_state_manager.state();
        m_global_state_ptr->memory.update(a_MOVE, STATE.iteration);
    }

    /*************************************************************************/
    inline void print_table_header(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        utility::print(
            "---------+------------------------+----------------------+--------"
            "--------------",
            true);
        utility::print(
            "Iteration| Number of Neighborhoods|   Current Solution   |"
            "  Incumbent Solution ",
            true);
        utility::print(
            "         |      All     Performed |   Objective (Viol.)  | "
            "  Objective (Viol.)  ",
            true);
        utility::print(
            "---------+------------------------+----------------------+--------"
            "--------------",
            true);
    }

    /*************************************************************************/
    inline void print_table_initial(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        const auto& STATE = m_state_manager.state();
        const auto  SIGN  = m_model_ptr->sign();

        const auto& CURRENT_SOLUTION_SCORE = STATE.current_solution_score;
        const auto& INCUMBENT_SOLUTION_SCORE =
            m_global_state_ptr->incumbent_holder
                .global_augmented_incumbent_score();

        std::string color_current_feasible_begin   = "";
        std::string color_current_feasible_end     = "";
        std::string color_incumbent_feasible_begin = "";
        std::string color_incumbent_feasible_end   = "";

        if (utility::is_styling_enabled()) {
            if (CURRENT_SOLUTION_SCORE.is_feasible) {
                color_current_feasible_begin = constant::CYAN;
                color_current_feasible_end   = constant::NO_COLOR;
            }

            if (INCUMBENT_SOLUTION_SCORE.is_feasible) {
                color_incumbent_feasible_begin = constant::CYAN;
                color_incumbent_feasible_end   = constant::NO_COLOR;
            }
        }

        std::printf(
            " INITIAL |          -           - | %9.2e %s(%8.2e)%s | %9.2e "
            "%s(%8.2e)%s\n",
            CURRENT_SOLUTION_SCORE.objective * SIGN,
            color_current_feasible_begin.c_str(),
            CURRENT_SOLUTION_SCORE.is_feasible
                ? 0.0
                : CURRENT_SOLUTION_SCORE.total_violation,  //
            color_current_feasible_end.c_str(),
            INCUMBENT_SOLUTION_SCORE.objective * SIGN,
            color_incumbent_feasible_begin.c_str(),
            std::max(INCUMBENT_SOLUTION_SCORE.total_violation, 0.0),
            color_incumbent_feasible_end.c_str());
    }

    /*************************************************************************/
    inline void print_table_body(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        const auto& STATE = m_state_manager.state();
        const auto  SIGN  = m_model_ptr->sign();

        const auto& CURRENT_SOLUTION_SCORE = STATE.current_solution_score;
        const auto& INCUMBENT_SOLUTION_SCORE =
            m_global_state_ptr->incumbent_holder
                .global_augmented_incumbent_score();

        char mark_current                    = ' ';
        char mark_global_augmented_incumbent = ' ';

        if (STATE.update_status &  //
            solution::IncumbentHolderConstant::
                STATUS_FEASIBLE_INCUMBENT_UPDATE) {
            mark_current                    = '*';
            mark_global_augmented_incumbent = '*';
        } else if (STATE.update_status &  //
                   solution::IncumbentHolderConstant::
                       STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE) {
            mark_current                    = '#';
            mark_global_augmented_incumbent = '#';
        }

        std::string color_current_feasible_begin   = "";
        std::string color_current_feasible_end     = "";
        std::string color_incumbent_feasible_begin = "";
        std::string color_incumbent_feasible_end   = "";
        std::string color_incumbent_update_begin   = "";
        std::string color_incumbent_update_end     = "";

        if (utility::is_styling_enabled()) {
            if (CURRENT_SOLUTION_SCORE.is_feasible) {
                color_current_feasible_begin = constant::CYAN;
                color_current_feasible_end   = constant::NO_COLOR;
            }

            if (INCUMBENT_SOLUTION_SCORE.is_feasible) {
                color_incumbent_feasible_begin = constant::CYAN;
                color_incumbent_feasible_end   = constant::NO_COLOR;
            }

            if (STATE.update_status &  //
                solution::IncumbentHolderConstant::
                    STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE) {
                color_current_feasible_begin = constant::YELLOW;
                color_current_feasible_end   = constant::NO_COLOR;

                color_incumbent_feasible_begin = constant::YELLOW;
                color_incumbent_feasible_end   = constant::NO_COLOR;

                color_incumbent_update_begin = constant::YELLOW;
                color_incumbent_update_end   = constant::NO_COLOR;
            }
        }

        std::printf(  //
            "%s | %10d  %10d |%s%c%9.2e%s %s(%8.2e)%s |%s%c%9.2e%s "
            "%s(%8.2e)%s\n",
            utility::int_format(STATE.iteration, 8).c_str(),  //
            STATE.number_of_moves,                            //
            STATE.number_of_performed_moves,                  //
            color_incumbent_update_begin.c_str(),
            mark_current,  //
            CURRENT_SOLUTION_SCORE.objective * SIGN,
            color_incumbent_update_end.c_str(),
            color_current_feasible_begin.c_str(),
            CURRENT_SOLUTION_SCORE.is_feasible
                ? 0.0
                : CURRENT_SOLUTION_SCORE.total_violation,
            color_current_feasible_end.c_str(),  //
            color_incumbent_update_begin.c_str(),
            mark_global_augmented_incumbent,
            INCUMBENT_SOLUTION_SCORE.objective * SIGN,
            color_incumbent_update_end.c_str(),
            color_incumbent_feasible_begin.c_str(),
            std::max(INCUMBENT_SOLUTION_SCORE.total_violation, 0.0),
            color_incumbent_feasible_end.c_str());
    }

    /*************************************************************************/
    inline void print_table_footer(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        utility::print(
            "---------+------------------------+----------------------+--------"
            "--------------",
            true);
        utility::print_info(  //
            " -- *: Feasible incumbent solution was updated.", true);
        utility::print_info(  //
            " -- #: Global incumbent solution was updated.", true);
        utility::print_single_line(true);
    }

   public:
    /*************************************************************************/
    LocalSearchCore(void) {
        this->initialize();
    }

    /*************************************************************************/
    LocalSearchCore(
        model::Model<T_Variable, T_Expression>* a_model_ptr,             //
        GlobalState<T_Variable, T_Expression>*  a_global_state_ptr,      //
        const solution::SparseSolution<T_Variable, T_Expression>&        //
                                                    a_INITIAL_SOLUTION,  //
        const std::optional<std::function<bool()>>& a_CHECK_INTERRUPT,   //
        const option::Option&                       a_OPTION) {
        this->setup(a_model_ptr,         //
                    a_global_state_ptr,  //
                    a_INITIAL_SOLUTION,  //
                    a_CHECK_INTERRUPT,   //
                    a_OPTION);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr        = nullptr;
        m_global_state_ptr = nullptr;

        m_initial_solution.initialize();
        m_check_interrupt.reset();
        m_option.initialize();

        m_feasible_solutions.clear();
        m_incumbent_solutions.clear();

        m_state_manager.initialize();
        m_result.initialize();
        m_mt19937.seed(0);
    }

    /*************************************************************************/
    inline void setup(                                               //
        model::Model<T_Variable, T_Expression>* a_model_ptr,         //
        GlobalState<T_Variable, T_Expression>*  a_global_state_ptr,  //
        const solution::SparseSolution<T_Variable, T_Expression>&
                                                    a_INITIAL_SOLUTION,  //
        const std::optional<std::function<bool()>>& a_CHECK_INTERRUPT,   //
        const option::Option&                       a_OPTION) {
        this->initialize();

        m_model_ptr        = a_model_ptr;
        m_global_state_ptr = a_global_state_ptr;
        m_initial_solution = a_INITIAL_SOLUTION;
        m_check_interrupt  = a_CHECK_INTERRUPT;
        m_option           = a_OPTION;
    }

    /*************************************************************************/
    inline void run(const double a_TIME_OFFSET = 0.0) {
        /**
         * Start to measure computational time.
         */
        utility::TimeKeeper time_keeper;
        time_keeper.set_start_time();

        const auto& STATE = m_state_manager.state();

        /**
         * Preprocess.
         */
        this->preprocess();

        /**
         * Prepare an step size adjuster for integer moves.
         */
        IntegerStepSizeAdjuster integer_step_size_adjuster(m_model_ptr,
                                                           m_option);
        std::vector<solution::SolutionScore> trial_solution_scores;
        struct MoveSortKey {
            double global_augmented_objective;
            int    constraint_count;
            int    index;

            /*****************************************************************/
            inline bool operator<(const MoveSortKey& a_OTHER) const noexcept {
                if (global_augmented_objective !=
                    a_OTHER.global_augmented_objective) {
                    return global_augmented_objective <
                           a_OTHER.global_augmented_objective;
                }
                if (constraint_count != a_OTHER.constraint_count) {
                    return constraint_count < a_OTHER.constraint_count;
                }
                return index < a_OTHER.index;
            }
        };
        std::vector<MoveSortKey> move_sort_keys;
        const auto*              COMPACT_BASE_PTR =
            m_model_ptr->constraint_compacts().data();
        std::vector<uint32_t> constraint_visited(
            m_model_ptr->reference().number_of_constraints(), 0);
        std::vector<uint32_t> variable_visited(
            m_model_ptr->reference().number_of_variables(), 0);
        uint32_t visit_marker = 0;

        neighborhood::Move<T_Variable, T_Expression> move;
        int number_of_performed_moves = 0;

        /**
         * Print the header of optimization progress table and print the initial
         * solution status.
         */
        utility::print_single_line(m_option.output.verbose >=
                                   option::verbose::Outer);
        utility::print_message(
            "Local search starts.",
            m_option.output.verbose >= option::verbose::Outer);

        this->print_table_header(m_option.output.verbose >=
                                 option::verbose::Inner);
        this->print_table_initial(m_option.output.verbose >=
                                  option::verbose::Inner);

        /**
         * Iterations start.
         */
        m_state_manager.reset_iteration();
        while (true) {
            m_state_manager.set_elapsed_time(time_keeper.clock());

            /**
             * Terminate the loop if interrupted
             */
            if (this->satisfy_interrupted_terminate_condition()) {
                break;
            }

            /**
             * Terminate the loop if the time is over.
             */
            if (this->satisfy_time_over_terminate_condition(a_TIME_OFFSET)) {
                break;
            }

            /**
             * Terminate the loop if the iteration is over.
             */
            if (this->satisfy_iteration_over_terminate_condition()) {
                break;
            }

            /**
             * Terminate the loop if the objective value of the feasible
             * incumbent reaches the target value.
             */
            if (this->satisfy_reach_target_terminate_condition()) {
                break;
            }

            /**
             * Update the moves.
             */
            this->update_moves();

            /**
             *  Check the terminating condition (2).
             */
            if (this->satisfy_optimal_or_no_move_terminate_condition()) {
                break;
            }

            /**
             * Reserve elements for vectors by the number of the moves.
             */
            const auto& TRIAL_MOVE_PTRS =
                m_model_ptr->neighborhood().move_ptrs();
            trial_solution_scores.resize(STATE.number_of_moves);

            const auto  NUMBER_OF_MOVES        = STATE.number_of_moves;
            const auto& CURRENT_SOLUTION_SCORE = STATE.current_solution_score;
            const auto& SOLUTION_EVALUATOR     = m_model_ptr->evaluator();

#ifdef _OPENMP
#pragma omp parallel for if (m_option.parallel                                \
                                 .is_enabled_move_evaluation_parallelization) \
    schedule(static)                                                          \
    num_threads(m_option.parallel.number_of_threads_move_evaluation.value())
#endif
            for (int i = 0; i < NUMBER_OF_MOVES; i++) {
                /**
                 * The neighborhood solutions will be evaluated in parallel by
                 * fast or ordinary(slow) evaluation methods.
                 */
                trial_solution_scores[i] =
                    SOLUTION_EVALUATOR.template evaluate<false>(
                        *TRIAL_MOVE_PTRS[i], CURRENT_SOLUTION_SCORE);
            }

            move_sort_keys.clear();
            move_sort_keys.reserve(NUMBER_OF_MOVES);

            auto for_each_related_constraint = [](const auto& a_MOVE,
                                                  auto&&      a_CALLBACK) {
                if (a_MOVE.is_univariable_move) {
                    if (a_MOVE.univariable.variable_ptr != nullptr) {
                        for (auto* constraint_ptr :
                             a_MOVE.univariable.variable_ptr
                                 ->related_constraint_ptrs()) {
                            a_CALLBACK(constraint_ptr);
                        }
                    }
                } else if (a_MOVE.is_bivariable_move) {
                    if (a_MOVE.is_selection_move &&
                        a_MOVE.bivariable.alterations[1].first != nullptr &&
                        a_MOVE.bivariable.alterations[1]
                                .first->selection_ptr() != nullptr) {
                        const auto* SELECTION_PTR =
                            a_MOVE.bivariable.alterations[1]
                                .first->selection_ptr();
                        if (SELECTION_PTR->constraint_ptr != nullptr) {
                            a_CALLBACK(SELECTION_PTR->constraint_ptr);
                        }
                        for (auto* constraint_ptr :
                             SELECTION_PTR->related_constraint_ptrs) {
                            a_CALLBACK(constraint_ptr);
                        }
                    } else {
                        if (a_MOVE.bivariable.alterations[0].first != nullptr) {
                            for (auto* constraint_ptr :
                                 a_MOVE.bivariable.alterations[0]
                                     .first->related_constraint_ptrs()) {
                                a_CALLBACK(constraint_ptr);
                            }
                        }
                        if (a_MOVE.bivariable.alterations[1].first != nullptr) {
                            for (auto* constraint_ptr :
                                 a_MOVE.bivariable.alterations[1]
                                     .first->related_constraint_ptrs()) {
                                a_CALLBACK(constraint_ptr);
                            }
                        }
                    }
                } else {
                    for (auto* constraint_ptr :
                         a_MOVE.general.related_constraint_ptrs) {
                        a_CALLBACK(constraint_ptr);
                    }
                }
            };

            auto for_each_altered_variable = [](const auto& a_MOVE,
                                                auto&&      a_CALLBACK) {
                if (a_MOVE.is_binary_move || a_MOVE.is_univariable_move) {
                    if (a_MOVE.univariable.variable_ptr != nullptr) {
                        a_CALLBACK(a_MOVE.univariable.variable_ptr);
                    }
                } else if (a_MOVE.is_bivariable_move) {
                    if (a_MOVE.bivariable.alterations[0].first != nullptr) {
                        a_CALLBACK(a_MOVE.bivariable.alterations[0].first);
                    }
                    if (a_MOVE.bivariable.alterations[1].first != nullptr) {
                        a_CALLBACK(a_MOVE.bivariable.alterations[1].first);
                    }
                } else {
                    for (const auto& alteration : a_MOVE.general.alterations) {
                        if (alteration.first != nullptr) {
                            a_CALLBACK(alteration.first);
                        }
                    }
                }
            };

            auto get_related_constraints_size =
                [&for_each_related_constraint](const auto& a_MOVE) -> int {
                int count = 0;
                for_each_related_constraint(
                    a_MOVE, [&count]([[maybe_unused]] auto* a_CONSTRAINT_PTR) {
                        count++;
                    });
                return count;
            };

            if (CURRENT_SOLUTION_SCORE.is_feasible) {
                for (int i = 0; i < NUMBER_OF_MOVES; i++) {
                    const auto& SCORE = trial_solution_scores[i];
                    if (SCORE.is_feasible && SCORE.is_objective_improvable) {
                        move_sort_keys.push_back(
                            {SCORE.global_augmented_objective,
                             get_related_constraints_size(*TRIAL_MOVE_PTRS[i]),
                             i});
                    }
                }
            } else {
                for (int i = 0; i < NUMBER_OF_MOVES; i++) {
                    const auto& SCORE = trial_solution_scores[i];
                    if (SCORE.is_feasible ||
                        SCORE.total_violation <
                            CURRENT_SOLUTION_SCORE.total_violation) {
                        move_sort_keys.push_back(
                            {SCORE.global_augmented_objective,
                             get_related_constraints_size(*TRIAL_MOVE_PTRS[i]),
                             i});
                    }
                }
            }

            std::sort(move_sort_keys.begin(), move_sort_keys.end());

            move.initialize();
            move.as_general();
            move.general.alterations.reserve(
                m_model_ptr->reference().number_of_variables());
            move.general.related_constraint_ptrs.reserve(
                m_model_ptr->reference().number_of_constraints());

            visit_marker++;
            if (visit_marker == 0) {
                std::fill(constraint_visited.begin(), constraint_visited.end(),
                          0);
                std::fill(variable_visited.begin(), variable_visited.end(), 0);
                visit_marker = 1;
            }

            number_of_performed_moves = 0;
            const int CANDIDATES_SIZE = static_cast<int>(move_sort_keys.size());
            for (int i = 0; i < CANDIDATES_SIZE; i++) {
                const int   MOVE_INDEX = move_sort_keys[i].index;
                const auto& MOVE       = *TRIAL_MOVE_PTRS[MOVE_INDEX];

                bool has_intersection = false;
                for_each_altered_variable(MOVE, [&](auto* a_VARIABLE_PTR) {
                    if (has_intersection) {
                        return;
                    }
                    const int VARIABLE_INDEX = a_VARIABLE_PTR->global_index();
                    if (variable_visited[VARIABLE_INDEX] == visit_marker) {
                        has_intersection = true;
                    }
                });

                if (!has_intersection) {
                    for_each_related_constraint(
                        MOVE, [&](auto* a_CONSTRAINT_PTR) {
                            if (has_intersection) {
                                return;
                            }
                            if (!a_CONSTRAINT_PTR->is_enabled() &&
                                !a_CONSTRAINT_PTR->is_selection()) {
                                return;
                            }
                            const int INDEX = a_CONSTRAINT_PTR->compact_ptr() -
                                              COMPACT_BASE_PTR;
                            if (constraint_visited[INDEX] == visit_marker) {
                                has_intersection = true;
                            }
                        });
                }

                if (has_intersection) {
                    continue;
                }

                for_each_altered_variable(MOVE, [&](auto* a_VARIABLE_PTR) {
                    variable_visited[a_VARIABLE_PTR->global_index()] =
                        visit_marker;
                });

                if (MOVE.is_binary_move) {
                    auto* const VARIABLE_PTR = MOVE.univariable.variable_ptr;
                    move.general.alterations.emplace_back(
                        VARIABLE_PTR, 1 - VARIABLE_PTR->value());
                } else if (MOVE.is_univariable_move) {
                    auto* const VARIABLE_PTR = MOVE.univariable.variable_ptr;
                    move.general.alterations.emplace_back(
                        VARIABLE_PTR, MOVE.univariable.target_value);
                } else if (MOVE.is_bivariable_move) {
                    move.general.alterations.emplace_back(
                        MOVE.bivariable.alterations[0]);
                    move.general.alterations.emplace_back(
                        MOVE.bivariable.alterations[1]);
                } else {
                    move.general.alterations.insert(
                        move.general.alterations.end(),
                        MOVE.general.alterations.begin(),
                        MOVE.general.alterations.end());
                }

                for_each_related_constraint(MOVE, [&](auto* a_CONSTRAINT_PTR) {
                    move.general.related_constraint_ptrs.push_back(
                        a_CONSTRAINT_PTR);
                    if (!a_CONSTRAINT_PTR->is_enabled() &&
                        !a_CONSTRAINT_PTR->is_selection()) {
                        return;
                    }
                    const int INDEX =
                        a_CONSTRAINT_PTR->compact_ptr() - COMPACT_BASE_PTR;
                    constraint_visited[INDEX] = visit_marker;
                });

                if (m_option.neighborhood
                        .is_enabled_integer_step_size_adjuster &&
                    MOVE.type == neighborhood::MoveType::Integer) {
                    integer_step_size_adjuster.adjust(&move,
                                                      CURRENT_SOLUTION_SCORE);
                }

                number_of_performed_moves++;
            }

            const bool IS_FOUND_IMPROVING_SOLUTION =
                move.general.alterations.size() > 0;

            /**
             * Terminate the loop if there is no improving solution in the
             * checked neighborhood.
             */
            if (this->satisfy_local_optimal_terminate_condition(
                    IS_FOUND_IMPROVING_SOLUTION)) {
                break;
            }

            const auto SOLUTION_SCORE =
                SOLUTION_EVALUATOR.evaluate_multi(move, CURRENT_SOLUTION_SCORE);

            /**
             * Update the memory.
             */
            this->update_memory(move);

            /**
             * Update the model by the selected move.
             */
            m_model_ptr->updater().update(move);

            for (auto&& alteration : move.general.alterations) {
                if (alteration.first->type() ==
                        model_component::VariableType::Selection &&
                    alteration.second == 1) {
                    alteration.first->select();
                }
            }

            /**
             * Update the state.
             */
            m_state_manager.update(&move,                        //
                                   number_of_performed_moves,    //
                                   IS_FOUND_IMPROVING_SOLUTION,  //
                                   SOLUTION_SCORE);

            /**
             * Store the current feasible solution.
             */
            if (m_option.output.is_enabled_store_feasible_solutions &&
                STATE.current_solution_score.is_feasible) {
                m_model_ptr->updater()
                    .update_dependent_variables_and_disabled_constraints();
                m_feasible_solutions.push_back(
                    m_model_ptr->state_exporter().export_sparse_solution());
            }

            /**
             * Print the optimization progress.
             */
            if ((STATE.iteration % m_option.local_search.log_interval) == 0 ||
                STATE.update_status > 1) {
                this->print_table_body(m_option.output.verbose >=
                                       option::verbose::Inner);
            }

            m_state_manager.next_iteration();
        }

        /**
         * Print the footer of the optimization progress table.
         */
        this->print_table_footer(m_option.output.verbose >=
                                 option::verbose::Inner);

        /**
         * Store the incumbent solution.
         */
        if (STATE.total_update_status &  //
            solution::IncumbentHolderConstant::
                STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE) {
            m_incumbent_solutions.push_back(
                m_global_state_ptr->incumbent_holder
                    .global_augmented_incumbent_sparse_solution());
        }

        /**
         * Postprocess.
         */
        m_state_manager.set_elapsed_time(time_keeper.clock());
        this->postprocess();
    }

    /*************************************************************************/
    inline const std::vector<
        solution::SparseSolution<T_Variable, T_Expression>>&
    feasible_solutions(void) const {
        return m_feasible_solutions;
    }

    /*************************************************************************/
    inline const std::vector<
        solution::SparseSolution<T_Variable, T_Expression>>&
    incumbent_solutions(void) const {
        return m_incumbent_solutions;
    }

    /*************************************************************************/
    inline bool check_interrupt(void) const {
        return m_check_interrupt.has_value() && m_check_interrupt.value()();
    }

    /*************************************************************************/
    inline const LocalSearchCoreResult& result(void) const {
        return m_result;
    }
};
}  // namespace printemps::solver::local_search::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

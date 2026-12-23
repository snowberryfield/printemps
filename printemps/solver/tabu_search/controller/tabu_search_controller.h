/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_TABU_SEARCH_CONTROLLER_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_TABU_SEARCH_CONTROLLER_H__

#include "../../global_state.h"
#include "../../solver_utility.h"
#include "../core/tabu_search_core.h"

#include "component/initial_solution_mode.h"
#include "component/penalty_coefficient_update_mode.h"
#include "component/search_mode.h"
#include "component/observer.h"
#include "component/strategy_selector.h"
#include "component/penalty_adjuster.h"
#include "component/restart_handler.h"
#include "component/option_adjuster.h"
#include "component/neighborhood_handler.h"
#include "component/thread_count_optimizer.h"

#include "tabu_search_controller_state.h"
#include "tabu_search_controller_state_manager.h"
#include "component/logger.h"
#include "tabu_search_controller_result.h"

namespace printemps::solver::tabu_search::controller {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class TabuSearchController {
   private:
    model::Model<T_Variable, T_Expression>*            m_model_ptr;
    GlobalState<T_Variable, T_Expression>*             m_global_state_ptr;
    solution::SparseSolution<T_Variable, T_Expression> m_initial_solution;
    utility::TimeKeeper                                m_time_keeper;
    std::optional<std::function<bool()>>               m_check_interrupt;
    std::function<void(solver::GlobalState<T_Variable, T_Expression>*)>
        m_callback;

    option::Option m_option;

    TabuSearchControllerStateManager<T_Variable, T_Expression> m_state_manager;

    component::Logger<T_Variable, T_Expression>          m_logger;
    TabuSearchControllerResult<T_Variable, T_Expression> m_result;
    std::mt19937                                         m_mt19937;

   public:
    /*************************************************************************/
    TabuSearchController(void) {
        this->initialize();
    }

    /*************************************************************************/
    TabuSearchController(
        model::Model<T_Variable, T_Expression>* a_model_ptr,         //
        GlobalState<T_Variable, T_Expression>*  a_global_state_ptr,  //
        const solution::SparseSolution<T_Variable, T_Expression>&
                                                    a_INITIAL_SOLUTION,  //
        const utility::TimeKeeper&                  a_TIME_KEEPER,       //
        const std::optional<std::function<bool()>>& a_CHECK_INTERRUPT,   //
        const std::function<void(
            solver::GlobalState<T_Variable, T_Expression>*)>& a_CALLBACK,  //
        const option::Option&                                 a_OPTION) {
        this->setup(a_model_ptr,         //
                    a_global_state_ptr,  //
                    a_INITIAL_SOLUTION,  //
                    a_TIME_KEEPER,       //
                    a_CHECK_INTERRUPT,   //
                    a_CALLBACK,          //
                    a_OPTION);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr        = nullptr;
        m_global_state_ptr = nullptr;
        m_initial_solution.initialize();
        m_time_keeper.initialize();
        m_check_interrupt.reset();
        m_callback = [](auto) {};
        m_option.initialize();
        m_result.initialize();
        m_state_manager.initialize();
        m_logger.initialize();
    }

    /*************************************************************************/
    inline void setup(                                               //
        model::Model<T_Variable, T_Expression>* a_model_ptr,         //
        GlobalState<T_Variable, T_Expression>*  a_global_state_ptr,  //
        const solution::SparseSolution<T_Variable, T_Expression>&
                                                    a_INITIAL_SOLUTION,  //
        const utility::TimeKeeper&                  a_TIME_KEEPER,       //
        const std::optional<std::function<bool()>>& a_CHECK_INTERRUPT,   //
        const std::function<void(
            solver::GlobalState<T_Variable, T_Expression>*)>& a_CALLBACK,  //
        const option::Option&                                 a_OPTION) {
        this->initialize();
        m_model_ptr        = a_model_ptr;
        m_global_state_ptr = a_global_state_ptr;
        m_initial_solution = a_INITIAL_SOLUTION;
        m_time_keeper      = a_TIME_KEEPER;
        m_check_interrupt  = a_CHECK_INTERRUPT;
        m_callback         = a_CALLBACK;
        m_option           = a_OPTION;
    }

    /*************************************************************************/
    inline bool check_interrupt(void) const {
        return m_check_interrupt.has_value() && m_check_interrupt.value()();
    }

    /*************************************************************************/
    inline model::Model<T_Variable, T_Expression>* model_ptr(void) {
        return m_model_ptr;
    }

    /*************************************************************************/
    inline GlobalState<T_Variable, T_Expression>* global_state_ptr(void) {
        return m_global_state_ptr;
    }

    /*************************************************************************/
    inline void preprocess(void) {
        m_state_manager.setup(this->m_model_ptr,         //
                              this->m_global_state_ptr,  //
                              this->m_option);

        auto& state = m_state_manager.state();

        m_mt19937.seed(this->m_option.general.seed);

        state.restart.current_solution = this->m_initial_solution;

        if (this->m_option.output.is_enabled_write_trend) {
            const bool IS_APPEND =
                this->m_global_state_ptr->execution_statistics
                    .number_of_tabu_search_runs > 1;
            m_logger.setup("trend.txt", this, &state, IS_APPEND);
            if (!IS_APPEND) {
                m_logger.write_instance_info();
                m_logger.write_header();
            }
        }
    }

    /*************************************************************************/
    inline void postprocess(void) {
        m_result = TabuSearchControllerResult<T_Variable, T_Expression>(
            m_state_manager.state());
        m_logger.initialize();
    }

    /*************************************************************************/
    inline bool satisfy_interrupted_terminate_condition(
        const bool a_IS_ENABLED_PRINT) {
        if (this->check_interrupt()) {
            utility::print_message(  //
                "Outer loop was terminated because of interruption.",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_time_over_terminate_condition(
        const bool a_IS_ENABLED_PRINT) {
        const auto& STATE = m_state_manager.state();

        if (this->m_option.general.time_max >= 0 &&
            STATE.total_elapsed_time > this->m_option.general.time_max) {
            utility::print_message(  //
                "Outer loop was terminated because of time-over (" +
                    utility::to_string(STATE.total_elapsed_time, "%.3f") +
                    "sec).",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_outer_time_over_terminate_condition(
        const bool a_IS_ENABLED_PRINT) {
        const auto&  STATE = m_state_manager.state();
        const double TABU_SEARCH_ELAPSED_TIME =
            STATE.total_elapsed_time - STATE.tabu_search_start_time;

        if (this->m_option.tabu_search.outer_time_max >= 0 &&
            TABU_SEARCH_ELAPSED_TIME >
                this->m_option.tabu_search.outer_time_max) {
            utility::print_message(  //
                "Outer loop was terminated because of tabu search outer "
                "time-over (" +
                    utility::to_string(TABU_SEARCH_ELAPSED_TIME, "%.3f") +
                    "sec).",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_iteration_over_terminate_condition(
        const bool a_IS_ENABLED_PRINT) {
        const auto& STATE = m_state_manager.state();
        if (this->m_option.tabu_search.outer_iteration_max >= 0 &&
            STATE.iteration >= this->m_option.tabu_search.outer_iteration_max) {
            utility::print_message(  //
                "Outer loop was terminated because of iteration limit (" +
                    utility::to_string(STATE.iteration, "%d") + " iterations).",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_reach_target_terminate_condition(
        const bool a_IS_ENABLED_PRINT) {
        const auto& STATE = m_state_manager.state();
        if (this->m_global_state_ptr->incumbent_holder.is_reached_target(
                this->m_option.general.target_objective_value)) {
            utility::print_message(  //
                "Outer loop was terminated because of feasible objective "
                "reaches the target limit (" +
                    utility::to_string(STATE.iteration, "%d") + " iterations).",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_optimal_terminate_condition(
        const bool a_IS_ENABLED_PRINT) {
        const auto& STATE = m_state_manager.state();
        if (this->m_global_state_ptr->incumbent_holder.is_proven_optimal() ||
            (STATE.iteration > 0 &&
             STATE.observation.tabu_search_result.termination_status ==
                 tabu_search::core::TabuSearchCoreTerminationStatus::OPTIMAL)) {
            utility::print_message(  //
                "Outer loop was terminated because an optimal solution was "
                "found.",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline void print_basic_summary(const bool a_IS_ENABLED_PRINT) {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }
        this->print_outer_loop_iteration(a_IS_ENABLED_PRINT);

        /**
         * Print the incumbent summary.
         */
        utility::print_dot_line(a_IS_ENABLED_PRINT);
        utility::print(  //
            "# Incumbent summary", a_IS_ENABLED_PRINT);

        this->print_update_status(a_IS_ENABLED_PRINT);
        solver::print_total_elapsed_time(
            m_time_keeper, m_option.general.time_max, a_IS_ENABLED_PRINT);
        solver::print_memory_usage(a_IS_ENABLED_PRINT);
        m_global_state_ptr->print_incumbent_summary(a_IS_ENABLED_PRINT);
        m_global_state_ptr->print_dual_bound(a_IS_ENABLED_PRINT);
        this->print_cache_hit_rate(a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_optional_summary(const bool a_IS_ENABLED_PRINT) {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }
        if (this->m_option.output.is_enabled_print_search_behavior_summary) {
            /**
             * Print the search behavior summary.
             */
            utility::print_dot_line(a_IS_ENABLED_PRINT);
            utility::print(  //
                "# Search behavior summary", a_IS_ENABLED_PRINT);
            this->print_intensity(a_IS_ENABLED_PRINT);
            this->print_performance(a_IS_ENABLED_PRINT);
            this->print_distance(a_IS_ENABLED_PRINT);
            this->print_speed(a_IS_ENABLED_PRINT);
            this->print_number_of_feasible_solutions(a_IS_ENABLED_PRINT);
        }

        if (this->m_option.output.is_enabled_print_tree_summary) {
            /**
             * Print the search tree summary (frontier solutions).
             */

            utility::print_dot_line(a_IS_ENABLED_PRINT);
            utility::print(  //
                "# Search tree summary (frontier solutions)",
                a_IS_ENABLED_PRINT);
            this->print_frontier_solutions(a_IS_ENABLED_PRINT);

            /**
             * Print the search tree summary (locally optimal solutions).
             */
            utility::print_dot_line(a_IS_ENABLED_PRINT);
            utility::print(  //
                "# Search tree summary (locally optimal solutions)",
                a_IS_ENABLED_PRINT);
            this->print_locally_optimal_solutions(a_IS_ENABLED_PRINT);
        }

        if (this->m_option.output
                .is_enabled_print_thread_count_optimizer_summary) {
            /**
             * Print the state of the thread count optimizer summary.
             */
#ifdef _OPENMP
            if (this->m_option.parallel
                    .is_enabled_move_evaluation_parallelization &&
                this->m_option.parallel.is_enabled_thread_count_optimization) {
                utility::print_dot_line(a_IS_ENABLED_PRINT);
                utility::print(  //
                    "# Thread count optimization summary", a_IS_ENABLED_PRINT);
                this->print_thread_count_optimizer(a_IS_ENABLED_PRINT);
            }
#endif
        }

        if (this->m_option.output.is_enabled_print_variable_update_summary) {
            /**
             * Print the variable update summary.
             */
            utility::print_dot_line(a_IS_ENABLED_PRINT);
            utility::print(  //
                "# Variable update summary", a_IS_ENABLED_PRINT);
            this->print_variable_update_frequency(a_IS_ENABLED_PRINT);
        }

        if (this->m_option.output
                .is_enabled_print_constraint_violation_summary) {
            /**
             * Print the constraint violation summary.
             */
            utility::print_dot_line(a_IS_ENABLED_PRINT);
            utility::print(  //
                "# Constraint violation summary", a_IS_ENABLED_PRINT);
            this->print_constraint_violation_frequency(a_IS_ENABLED_PRINT);
        }

        if (this->m_option.output
                .is_enabled_print_violation_and_penalty_summary) {
            /**
             * Print the violation and penalty summary.
             */
            utility::print_dot_line(a_IS_ENABLED_PRINT);
            utility::print(  //
                "# Violation and penalty summary", a_IS_ENABLED_PRINT);
            this->print_violative_constraints(a_IS_ENABLED_PRINT);
            this->print_penalty_coefficient(a_IS_ENABLED_PRINT);
        }

        if (this->m_option.output.is_enabled_print_tabu_search_parameter) {
            /**
             * Print the tabu search parameters for the Next loop.
             */
            utility::print_dot_line(a_IS_ENABLED_PRINT);
            utility::print(  //
                "# Tabu search parameters for the next loop",
                a_IS_ENABLED_PRINT);

            this->print_initial_tabu_tenure(a_IS_ENABLED_PRINT);
            this->print_improvability_screening_mode(a_IS_ENABLED_PRINT);
            this->print_initial_solution(a_IS_ENABLED_PRINT);
            this->print_number_of_initial_modification(a_IS_ENABLED_PRINT);
            this->print_inner_iteration_max(a_IS_ENABLED_PRINT);
            this->print_is_enabled_special_neighborhood_move(
                a_IS_ENABLED_PRINT);
            this->print_number_of_stored_chain_moves(a_IS_ENABLED_PRINT);
        }
    }

    /*************************************************************************/
    inline void print_outer_loop_iteration(
        const bool a_IS_ENABLED_PRINT) const {
        const auto& STATE = m_state_manager.state();

        const std::string OUTER_LIMIT_STRING =
            this->m_option.tabu_search.outer_iteration_max < 0
                ? "-"
                : std::to_string(
                      this->m_option.tabu_search.outer_iteration_max);

        utility::print_message(  //
            "Tabu search loop finished (" +
                std::to_string(STATE.iteration + 1) + "/" + OUTER_LIMIT_STRING +
                ", Reason: " +
                core::TabuSearchCoreTerminationStatusInverseMap.at(
                    STATE.observation.tabu_search_result.termination_status) +
                ").",
            a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_update_status(const bool a_IS_ENABLED_PRINT) const {
        const auto& STATE = m_state_manager.state();
        const auto  UPDATE_STATUS =
            STATE.observation.tabu_search_result.total_update_status;

        if (UPDATE_STATUS & solution::IncumbentHolderConstant::
                                STATUS_FEASIBLE_INCUMBENT_UPDATE) {
            utility::print_info(  //
                " -- Status: Feasible incumbent objective was updated.",
                a_IS_ENABLED_PRINT);

        } else if (UPDATE_STATUS &
                   solution::IncumbentHolderConstant::
                       STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE) {
            utility::print_info(  //
                " -- Status: Global incumbent objective was updated.",
                a_IS_ENABLED_PRINT);
        } else {
            utility::print_info(  //
                " -- Status: Incumbent objective was not updated.",
                a_IS_ENABLED_PRINT);
        }
    }

    /*************************************************************************/
    inline void print_cache_hit_rate(const bool a_IS_ENABLED_PRINT) const {
        if (this->m_model_ptr->neighborhood().is_cache_enabled()) {
            const auto& CACHE =
                this->m_model_ptr->neighborhood().evaluation_cache();
            const double HIT_RATE = CACHE.cache_hit_rate() * 100.0;
            utility::print_info(" -- Evaluation cache hit rate: " +
                                    utility::to_string(HIT_RATE, "%.2f%%"),
                                a_IS_ENABLED_PRINT);
        }
    }

    /*************************************************************************/
    inline void print_intensity(const bool a_IS_ENABLED_PRINT) const {
        const auto& STATE = m_state_manager.state();
        utility::print_info(  //
            " -- Primal search intensity: " +
                utility::to_string(STATE.observation.current_primal_intensity,
                                   "%.3e"),
            a_IS_ENABLED_PRINT);

        utility::print_info(  //
            " -- Dual search intensity: " +
                utility::to_string(STATE.observation.current_dual_intensity,
                                   "%.3e"),
            a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_performance(const bool a_IS_ENABLED_PRINT) const {
        const auto& STATE = m_state_manager.state();
        utility::print_info(  //
            " -- Search performance in the previous loop: " +
                utility::to_string(
                    STATE.observation.tabu_search_result.performance, "%.5e"),
            a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_distance(const bool a_IS_ENABLED_PRINT) const {
        const auto& STATE = m_state_manager.state();
        utility::print_info(  //
            " -- L1-distance from the previous initial solution: " +
                utility::to_string(
                    STATE.observation.distance_from_current_solution, "%d"),
            a_IS_ENABLED_PRINT);
        utility::print_info(  //
            " -- L1-distance from the global incumbent solution: " +
                utility::to_string(
                    STATE.observation.distance_from_global_solution, "%d"),
            a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_speed(const bool a_IS_ENABLED_PRINT) const {
        const auto& STATE = m_state_manager.state();
        utility::print_info(  //
            " -- Averaged inner iteration speed: " +
                utility::to_string(
                    STATE.observation.averaged_inner_iteration_speed, "%.5e") +
                " iterations/sec",
            a_IS_ENABLED_PRINT);
        utility::print_info(  //
            " -- Averaged move evaluation speed: " +
                utility::to_string(
                    STATE.observation.averaged_move_evaluation_speed, "%.5e") +
                " moves/sec",
            a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_number_of_feasible_solutions(
        const bool a_IS_ENABLED_PRINT) const {
        if (this->m_option.output.is_enabled_store_feasible_solutions) {
            utility::print_info(  //
                " -- Number of feasible solutions found: " +
                    std::to_string(
                        this->m_global_state_ptr->feasible_solution_archive
                            .solutions()
                            .size()),
                a_IS_ENABLED_PRINT);
        }
    }

    /*************************************************************************/
    inline void print_frontier_solutions(const bool a_IS_ENABLED_PRINT) const {
        const auto& FRONTIER_SOLUTIONS =
            this->m_global_state_ptr->search_tree.frontier_solutions();
        if (FRONTIER_SOLUTIONS.size() == 0) {
            utility::print_message(  //
                "There are no frontier solution nodes in the search tree.",
                a_IS_ENABLED_PRINT);
            return;
        }

        utility::print_message(  //
            "There are " + std::to_string(FRONTIER_SOLUTIONS.size()) +
                " frontier solution nodes in the search tree:",
            a_IS_ENABLED_PRINT);
        for (const auto& solution : FRONTIER_SOLUTIONS) {
            utility::print_info(  //
                " -- Obj.: " +
                    utility::to_string(solution.first.objective, "%.3e,") +
                    " Viol.: " +
                    utility::to_string(solution.first.total_violation,
                                       "%.3e,") +
                    " L1-dist.: " + utility::to_string(solution.second, "%d"),
                a_IS_ENABLED_PRINT);
        }
    }

    /*************************************************************************/
    inline void print_locally_optimal_solutions(
        const bool a_IS_ENABLED_PRINT) const {
        const auto& LOCALLY_OPTIMAL_SOLUTIONS =
            this->m_global_state_ptr->search_tree.locally_optimal_solutions();

        if (LOCALLY_OPTIMAL_SOLUTIONS.size() == 0) {
            utility::print_message(  //
                "There are no locally optimal solutions nodes in the search "
                "tree.",
                a_IS_ENABLED_PRINT);
            return;
        }

        utility::print_message(  //
            "There are " + std::to_string(LOCALLY_OPTIMAL_SOLUTIONS.size()) +
                " locally optimal solution nodes in the search tree:",
            a_IS_ENABLED_PRINT);
        for (const auto& solution : LOCALLY_OPTIMAL_SOLUTIONS) {
            utility::print_info(  //
                " -- Obj.: " +
                    utility::to_string(solution.first.objective, "%.3e,") +
                    " Viol.: " +
                    utility::to_string(solution.first.total_violation,
                                       "%.3e,") +
                    " L1-dist.: " + utility::to_string(solution.second, "%d"),
                a_IS_ENABLED_PRINT);
        }
    }

    /*************************************************************************/
    inline void print_thread_count_optimizer(
        const bool a_IS_ENABLED_PRINT) const {
        const auto& STATE = m_state_manager.state();
        const auto& CONTROLLER =
            m_state_manager.thread_count_optimizer().learner();

        utility::print_message(  //
            "The state of the thread count optimization ('*': Selected thread "
            "count for the next loop):",
            a_IS_ENABLED_PRINT);

        for (const auto& action : CONTROLLER.actions()) {
            char flag =
                CONTROLLER.best_action().body == action.body ? '*' : ' ';
            utility::print_info(
                utility::to_string(flag, " -- %cThreads") +
                    utility::to_string(action.body, "%3d, ") +
                    "Mean / Conf.: " +
                    utility::to_string(action.mean, "%.1e / ") +
                    utility::to_string(action.confidence, "%.1e, ") +
                    utility::to_string(action.number_of_samples, "N: %d") +
                    utility::to_string(
                        action.number_of_samples /
                            static_cast<double>(
                                CONTROLLER.total_number_of_samples()),
                        "(%.3f)"),
                a_IS_ENABLED_PRINT);
        }
        utility::print_info(  //
            " -- Averaged number of threads for move evaluation: " +
                utility::to_string(
                    STATE.thread_count
                        .averaged_number_of_threads_move_evaluation,
                    "%.3e"),
            a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    struct SummaryTableItem {
        std::string name;
        std::string type;
        double      frequency;
        double      density;
    };

    /*************************************************************************/
    inline void print_summary_table(
        const std::vector<SummaryTableItem>& a_LOW_ITEMS,
        const std::vector<SummaryTableItem>& a_HIGH_ITEMS,
        const bool                           a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }
        if (a_LOW_ITEMS.empty() && a_HIGH_ITEMS.empty()) {
            return;
        }

        const std::string BORDER_OUTER =
            "---------------------------------------+--------------------------"
            "-------------";
        const std::string HEADER_1 =
            "             Low-Frequent              |             "
            "High-Frequent             ";
        const std::string BORDER_INNER =
            "----------+--------+---------+---------+----------+--------+------"
            "---+---------";
        const std::string HEADER_2 =
            " Name     | Type   |Frequency| Density | Name     | Type   |"
            "Frequency| Density ";
        const std::string EMPTY_BLOCK =
            "          |        |         |         ";

        auto format_cell = [](const SummaryTableItem& a_ITEM) -> std::string {
            std::string name =
                a_ITEM.name.size() > 8 ? a_ITEM.name.substr(0, 8) : a_ITEM.name;
            if (name.size() < 8) {
                name.append(8 - name.size(), ' ');
            }

            std::string type =
                a_ITEM.type.size() > 6 ? a_ITEM.type.substr(0, 6) : a_ITEM.type;
            if (type.size() < 6) {
                type.append(6 - type.size(), ' ');
            }

            std::string frequency =
                utility::to_string(a_ITEM.frequency, "%.1e");
            if (frequency.size() > 7) {
                frequency = frequency.substr(0, 7);
            } else if (frequency.size() < 7) {
                frequency.append(7 - frequency.size(), ' ');
            }

            std::string density = utility::to_string(a_ITEM.density, "%.1e");
            if (density.size() > 7) {
                density = density.substr(0, 7);
            } else if (density.size() < 7) {
                density.append(7 - density.size(), ' ');
            }

            return " " + name + " | " + type + " | " + frequency + " | " +
                   density + " ";
        };

        utility::print(BORDER_OUTER, a_IS_ENABLED_PRINT);
        utility::print(HEADER_1, a_IS_ENABLED_PRINT);
        utility::print(BORDER_INNER, a_IS_ENABLED_PRINT);
        utility::print(HEADER_2, a_IS_ENABLED_PRINT);
        utility::print(BORDER_INNER, a_IS_ENABLED_PRINT);

        const int ROW_COUNT = std::max(a_LOW_ITEMS.size(), a_HIGH_ITEMS.size());
        for (int i = 0; i < ROW_COUNT; i++) {
            std::string left_block = (i < static_cast<int>(a_LOW_ITEMS.size()))
                                         ? format_cell(a_LOW_ITEMS[i])
                                         : EMPTY_BLOCK;
            std::string right_block =
                (i < static_cast<int>(a_HIGH_ITEMS.size()))
                    ? format_cell(a_HIGH_ITEMS[i])
                    : EMPTY_BLOCK;
            utility::print(left_block + "|" + right_block, a_IS_ENABLED_PRINT);
        }
        utility::print(BORDER_INNER, a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_variable_update_frequency(
        const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }
        auto variable_ptrs = this->m_model_ptr->reference()
                                 .variable.mutable_independent_variable_ptrs;
        if (variable_ptrs.size() == 0) {
            return;
        }

        constexpr int MAX_NUMBER_OF_PRINT_ITEMS = 5;
        const double  TOTAL_UPDATE_COUNT        = std::max(
            1.0, static_cast<double>(
                     this->m_global_state_ptr->memory.total_update_count()));

        const int VARIABLES_SIZE = variable_ptrs.size();

        std::stable_sort(
            variable_ptrs.begin(), variable_ptrs.end(),
            [this](const auto& a_FIRST, const auto& a_SECOND) {
                return this->m_global_state_ptr->memory.update_count(a_FIRST) <
                       this->m_global_state_ptr->memory.update_count(a_SECOND);
            });

        std::vector<SummaryTableItem> low_items;
        for (int i = 0; i < VARIABLES_SIZE; i++) {
            if (static_cast<int>(low_items.size()) >=
                MAX_NUMBER_OF_PRINT_ITEMS) {
                break;
            }
            double update_rate = this->m_global_state_ptr->memory.update_count(
                                     variable_ptrs[i]) /
                                 TOTAL_UPDATE_COUNT;
            update_rate = std::max(0.0, std::min(1.0, update_rate));
            double density =
                variable_ptrs[i]->related_constraint_ptrs().size() /
                static_cast<double>(std::max(
                    1, this->m_model_ptr->reference().number_of_constraints()));

            low_items.push_back({variable_ptrs[i]->name(),
                                 variable_ptrs[i]->short_type_label(),
                                 update_rate, density});
        }

        std::vector<SummaryTableItem> high_items;
        for (int i = VARIABLES_SIZE - 1; i >= 0; i--) {
            if (static_cast<int>(high_items.size()) >=
                MAX_NUMBER_OF_PRINT_ITEMS) {
                break;
            }
            double update_rate = this->m_global_state_ptr->memory.update_count(
                                     variable_ptrs[i]) /
                                 TOTAL_UPDATE_COUNT;
            update_rate = std::max(0.0, std::min(1.0, update_rate));
            double density =
                variable_ptrs[i]->related_constraint_ptrs().size() /
                static_cast<double>(std::max(
                    1, this->m_model_ptr->reference().number_of_constraints()));

            if (update_rate < constant::EPSILON_10) {
                break;
            }

            high_items.push_back({variable_ptrs[i]->name(),
                                  variable_ptrs[i]->short_type_label(),
                                  update_rate, density});
        }

        this->print_summary_table(low_items, high_items, a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_constraint_violation_frequency(
        const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }
        auto enabled_constraint_ptrs =
            this->m_model_ptr->reference().constraint.enabled_constraint_ptrs;
        if (enabled_constraint_ptrs.size() == 0) {
            return;
        }

        constexpr int MAX_NUMBER_OF_PRINT_ITEMS = 5;
        const double  TOTAL_UPDATE_COUNT        = std::max(
            1.0, static_cast<double>(
                     this->m_global_state_ptr->memory.total_update_count()));

        const int ENABLED_CONSTRAINTS_SIZE = enabled_constraint_ptrs.size();

        std::stable_sort(
            enabled_constraint_ptrs.begin(), enabled_constraint_ptrs.end(),
            [this](const auto& a_FIRST, const auto& a_SECOND) {
                return this->m_global_state_ptr->memory.violation_count(
                           a_FIRST) >
                       this->m_global_state_ptr->memory.violation_count(
                           a_SECOND);
            });

        std::vector<SummaryTableItem> low_items;
        for (int i = 0; i < ENABLED_CONSTRAINTS_SIZE; i++) {
            if (static_cast<int>(low_items.size()) >=
                MAX_NUMBER_OF_PRINT_ITEMS) {
                break;
            }
            double satisfaction_rate =
                1.0 - this->m_global_state_ptr->memory.violation_count(
                          enabled_constraint_ptrs[i]) /
                          TOTAL_UPDATE_COUNT;
            satisfaction_rate = std::max(0.0, std::min(1.0, satisfaction_rate));

            double density =
                enabled_constraint_ptrs[i]
                    ->expression()
                    .sensitivities()
                    .size() /
                static_cast<double>(std::max(
                    1, this->m_model_ptr->reference().number_of_variables()));

            if (std::fabs(1.0 - satisfaction_rate) < constant::EPSILON_10) {
                break;
            }

            low_items.push_back({enabled_constraint_ptrs[i]->name(),
                                 enabled_constraint_ptrs[i]->short_type_label(),
                                 satisfaction_rate, density});
        }

        std::vector<SummaryTableItem> high_items;
        for (int i = ENABLED_CONSTRAINTS_SIZE - 1; i >= 0; i--) {
            if (static_cast<int>(high_items.size()) >=
                MAX_NUMBER_OF_PRINT_ITEMS) {
                break;
            }
            double satisfaction_rate =
                1.0 - this->m_global_state_ptr->memory.violation_count(
                          enabled_constraint_ptrs[i]) /
                          TOTAL_UPDATE_COUNT;
            satisfaction_rate = std::max(0.0, std::min(1.0, satisfaction_rate));

            double density =
                enabled_constraint_ptrs[i]
                    ->expression()
                    .sensitivities()
                    .size() /
                static_cast<double>(std::max(
                    1, this->m_model_ptr->reference().number_of_variables()));

            if (satisfaction_rate < constant::EPSILON_10) {
                break;
            }

            high_items.push_back(
                {enabled_constraint_ptrs[i]->name(),
                 enabled_constraint_ptrs[i]->short_type_label(),
                 satisfaction_rate, density});
        }

        this->print_summary_table(low_items, high_items, a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_violative_constraints(
        const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }
        const auto& SCORE = this->m_global_state_ptr->incumbent_holder
                                .local_augmented_incumbent_score();

        if (!SCORE.is_feasible) {
            this->m_global_state_ptr->incumbent_holder
                .restore_local_augmented_incumbent_to_model();

            int number_of_violative_constraints = 0;
            /**
             * Due to the slow speed of standard output in the Windows DOS,
             * printing all violations will affect performance. To avoid
             * this problem, the maximum number of violations to be printed
             * is 10.
             */
            constexpr int MAX_NUMBER_OF_PRINT_ITEMS = 10;

            utility::print_message(  //
                "The current solution does not satisfy the following "
                "constraints:",
                a_IS_ENABLED_PRINT);

            for (auto&& proxy : this->m_model_ptr->constraint_proxies()) {
                for (auto&& constraint : proxy.flat_indexed_constraints()) {
                    const double VIOLATION = constraint.violation_value();

                    if (VIOLATION > 0) {
                        number_of_violative_constraints++;
                        if (number_of_violative_constraints <=
                            MAX_NUMBER_OF_PRINT_ITEMS) {
                            utility::print_info(
                                " -- " + constraint.name()  //
                                    + " (" + constraint.type_label() +
                                    ", Viol.: " + std::to_string(VIOLATION) +
                                    ")",
                                a_IS_ENABLED_PRINT);
                        }
                    }
                }
            }

            if (number_of_violative_constraints > MAX_NUMBER_OF_PRINT_ITEMS) {
                utility::print_info("and much more...", a_IS_ENABLED_PRINT);
            }

            utility::print_message(  //
                "There are " + std::to_string(number_of_violative_constraints) +
                    " violative constraints.",
                a_IS_ENABLED_PRINT);
        }
    }

    /*************************************************************************/
    inline void print_penalty_coefficient(const bool a_IS_ENABLED_PRINT) const {
        const auto& STATE = m_state_manager.state();
        const auto  MODE_STR =
            component::PenaltyCoefficientUpdateModeInverseMap.at(
                STATE.strategy.penalty_coefficient_update_mode);

        switch (STATE.strategy.penalty_coefficient_update_mode) {
            case component::PenaltyCoefficientUpdateMode::Keep: {
                utility::print_info(  //
                    " -- Penalty coefficients update mode: " + MODE_STR,
                    a_IS_ENABLED_PRINT);
                break;
            }
            case component::PenaltyCoefficientUpdateMode::Relax: {
                utility::print_info(  //
                    " -- Penalty coefficients update mode: " + MODE_STR,
                    a_IS_ENABLED_PRINT);
                break;
            }
            case component::PenaltyCoefficientUpdateMode::Tighten: {
                utility::print_info(  //
                    " -- Penalty coefficients update mode: " + MODE_STR,
                    a_IS_ENABLED_PRINT);
                break;
            }
            case component::PenaltyCoefficientUpdateMode::Reset: {
                utility::print_info(  //
                    " -- Penalty coefficients update mode: " + MODE_STR,
                    a_IS_ENABLED_PRINT);
                break;
            }
            default: {
                throw std::logic_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "The specified penalty coefficient update mode is "
                    "invalid."));
            }
        }

        utility::print_info(  //
            " -- Penalty coefficients relaxing rate: " +
                std::to_string(
                    STATE.penalty.penalty_coefficient_relaxing_rate),
            a_IS_ENABLED_PRINT);

        utility::print_info(  //
            " -- Penalty coefficients tightening rate: " +
                std::to_string(
                    STATE.penalty.penalty_coefficient_tightening_rate),
            a_IS_ENABLED_PRINT);

        utility::print_info(  //
            " -- Current penalty coefficients (min / max): " +
                utility::to_string(
                    STATE.penalty.local_penalty_coefficient_range.min(),
                    "%.3e") +
                " / " +
                utility::to_string(
                    STATE.penalty.local_penalty_coefficient_range.max(),
                    "%.3e"),
            a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_initial_tabu_tenure(const bool a_IS_ENABLED_PRINT) const {
        const auto& STATE = m_state_manager.state();

        utility::print_info(  //
            " -- Tabu tenure: " +
                std::to_string(STATE.option.initial_tabu_tenure),
            a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_improvability_screening_mode(
        bool a_IS_ENABLED_PRINT) const {
        const auto& STATE    = m_state_manager.state();
        const auto  MODE_STR = option::improvability_screening_mode::
                                  ImprovabilityScreeningModeInverseMap.at(
                                      STATE.option.improvability_screening_mode);

        switch (STATE.option.improvability_screening_mode) {
            case option::improvability_screening_mode::Off: {
                utility::print_info(  //
                    " -- Improvability screening mode: " + MODE_STR,
                    a_IS_ENABLED_PRINT);
                break;
            }
            case option::improvability_screening_mode::Soft: {
                utility::print_info(  //
                    " -- Improvability screening mode: " + MODE_STR,
                    a_IS_ENABLED_PRINT);
                break;
            }
            case option::improvability_screening_mode::Aggressive: {
                utility::print_info(  //
                    " -- Improvability screening mode: " + MODE_STR,
                    a_IS_ENABLED_PRINT);
                break;
            }
            case option::improvability_screening_mode::Intensive: {
                utility::print_info(  //
                    " -- Improvability screening mode: " + MODE_STR,
                    a_IS_ENABLED_PRINT);
                break;
            }
            default: {
                throw std::logic_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "The specified improvability screening mode is invalid."));
            }
        }
    }

    /*************************************************************************/
    inline void print_initial_solution(const bool a_IS_ENABLED_PRINT) const {
        const auto& STATE = m_state_manager.state();
        const auto  MODE_STR =
            component::InitialSolutionModeInverseMap.at(
                STATE.strategy.initial_solution_mode);
        switch (STATE.strategy.initial_solution_mode) {
            case component::InitialSolutionMode::Global: {
                utility::print_info(  //
                    " -- Initial solution: " + MODE_STR, a_IS_ENABLED_PRINT);
                break;
            }
            case component::InitialSolutionMode::Local: {
                utility::print_info(  //
                    " -- Initial solution: " + MODE_STR, a_IS_ENABLED_PRINT);
                break;
            }
            case component::InitialSolutionMode::Previous: {
                utility::print_info(  //
                    " -- Initial solution: " + MODE_STR, a_IS_ENABLED_PRINT);
                break;
            }
            case component::InitialSolutionMode::Pending: {
                utility::print_info(  //
                    " -- Initial solution: " + MODE_STR, a_IS_ENABLED_PRINT);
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
    inline void print_number_of_initial_modification(
        const bool a_IS_ENABLED_PRINT) const {
        const auto& STATE = m_state_manager.state();

        utility::print_info(  //
            " -- Initial modifications: " +
                std::to_string(STATE.option.number_of_initial_modification),
            a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_inner_iteration_max(const bool a_IS_ENABLED_PRINT) const {
        const auto& STATE = m_state_manager.state();

        utility::print_info(  //
            " -- Maximum number of iterations: " +
                std::to_string(STATE.option.iteration_max),
            a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_is_enabled_special_neighborhood_move(
        const bool a_IS_ENABLED_PRINT) const {
        const auto& STATE = m_state_manager.state();

        if (STATE.neighborhood.is_enabled_special_neighborhood_move) {
            utility::print_info(" -- Special neighborhood moves: enabled",
                                a_IS_ENABLED_PRINT);
        } else {
            utility::print_info(" -- Special neighborhood moves: disabled",
                                a_IS_ENABLED_PRINT);
        }
    }

    /*************************************************************************/
    inline void print_number_of_stored_chain_moves(
        const bool a_IS_ENABLED_PRINT) const {
        const auto NUMBER_OF_STORED_CHAIN_MOVES =
            this->m_model_ptr->neighborhood().chain().moves().size();

        if (NUMBER_OF_STORED_CHAIN_MOVES > 0) {
            utility::print_info(  //
                " -- Number of stored chain moves: " +
                    std::to_string(NUMBER_OF_STORED_CHAIN_MOVES),
                a_IS_ENABLED_PRINT);
        }
    }

    /*************************************************************************/
    inline void run(void) {
        PROFILE("preprocess") {
            this->preprocess();
        }

        auto& state = m_state_manager.state();

        m_state_manager.set_tabu_search_start_time(this->m_time_keeper.clock());
        m_state_manager.reset_iteration();

        PROFILE("iterations") {
            core::TabuSearchCore<T_Variable, T_Expression> tabu_search(
                this->m_model_ptr,         //
                this->m_global_state_ptr,  //
                this->m_check_interrupt);
            while (true) {
                m_state_manager.set_total_elapsed_time(
                    this->m_time_keeper.clock());

                /**
                 * Terminate the loop if interrupted.
                 */
                if (this->satisfy_interrupted_terminate_condition(
                        this->m_option.output.verbose >=
                        option::verbose::Outer)) {
                    this->m_global_state_ptr->termination_status =
                        TerminationStatus::INTERRUPTION;
                    break;
                }

                /**
                 * Terminate the loop if the time is over.
                 */
                if (this->satisfy_time_over_terminate_condition(  //
                        this->m_option.output.verbose >=
                        option::verbose::Outer)) {
                    this->m_global_state_ptr->termination_status =
                        TerminationStatus::TIME_OVER;
                    break;
                }

                /**
                 * Terminate the loop if the tabu search outer time is over.
                 */
                if (this->satisfy_outer_time_over_terminate_condition(  //
                        this->m_option.output.verbose >=
                        option::verbose::Outer)) {
                    break;
                }

                /**
                 * Terminate the loop if the iteration is over.
                 */
                if (this->satisfy_iteration_over_terminate_condition(  //
                        this->m_option.output.verbose >=
                        option::verbose::Outer)) {
                    break;
                }

                /**
                 * Terminate the loop if the objective value of the feasible
                 * incumbent reaches the target value.
                 */
                if (this->satisfy_reach_target_terminate_condition(  //
                        this->m_option.output.verbose >=
                        option::verbose::Outer)) {
                    this->m_global_state_ptr->termination_status =
                        TerminationStatus::REACH_TARGET;
                    break;
                }

                /**
                 * Terminate the loop if the optimal solution is found.
                 */
                if (this->satisfy_optimal_terminate_condition(  //
                        this->m_option.output.verbose >=
                        option::verbose::Outer)) {
                    this->m_global_state_ptr->termination_status =
                        TerminationStatus::OPTIMAL;
                    break;
                }

                /**
                 * Prepare an option object for tabu search.
                 */
                option::Option option;
                PROFILE("create_option") {
                    option = m_state_manager.create_option();
                }

                /**
                 * Run the tabu search.
                 */
                tabu_search.reset(state.restart.current_solution, option);

                PROFILE("core") {
                    tabu_search.run(state.total_elapsed_time);
                }

                /**
                 * Update variable bounds.
                 */
                PROFILE("update_bounds") {
                    if (state.observation.current_is_feasible_incumbent_updated &&
                        !state.observation
                             .previous_is_feasible_incumbent_updated) {
                        this->m_global_state_ptr->try_online_bounding(
                            this->m_option);
                    }
                }

                /**
                 * Update the feasible solutions archive.
                 */
                PROFILE("update_archives") {
                    if (m_option.output.is_enabled_store_feasible_solutions) {
                        m_global_state_ptr->update_feasible_solution_archive(
                            tabu_search.feasible_solutions());
                    }

                    /**
                     * Update the incumbent solutions archive.
                     */
                    m_global_state_ptr
                        ->update_incumbent_solution_archive_and_search_tree(
                            tabu_search.incumbent_solutions());
                }

                /**
                 * Update the elapsed time.
                 */
                m_state_manager.set_total_elapsed_time(
                    this->m_time_keeper.clock());

                /**
                 * Update the state by tabu search result.
                 */
                PROFILE("update_state") {
                    m_state_manager.update(tabu_search.result(), &m_mt19937);
                }

                /**
                 * Print basic summary.
                 */
                PROFILE("print_and_log") {
                    this->m_global_state_ptr->minimal_progress_tracker
                        .check_and_print("TabuSearch", this->m_model_ptr,
                                         this->m_global_state_ptr,
                                         this->m_time_keeper,
                                         this->m_option.output.verbose ==
                                             option::verbose::Minimal);

                    this->print_basic_summary(this->m_option.output.verbose >=
                                              option::verbose::Outer);

                    /**
                     * Print optional summary.
                     */
                    this->print_optional_summary(
                        this->m_option.output.verbose >= option::verbose::Full);

                    /**
                     * Logging.
                     */
                    if (this->m_option.output.is_enabled_write_trend) {
                        m_logger.write_log();
                    }
                }

                const std::string ITERATION_STRING =
                    std::to_string(state.iteration) + "/" +
                    (this->m_option.tabu_search.outer_iteration_max >= 0
                         ? std::to_string(
                               this->m_option.tabu_search.outer_iteration_max)
                         : "-");
                this->m_global_state_ptr->minimal_progress_tracker
                    .update_running_status(
                        "TabuSearch", "Running (" + ITERATION_STRING + ")...",
                        this->m_time_keeper,
                        this->m_option.output.verbose ==
                            option::verbose::Minimal);

                /**
                 * Run the call-back function if specified.
                 */
                this->m_callback(this->m_global_state_ptr);

                m_state_manager.next_iteration();
            }
        }

        PROFILE("postprocess") {
            this->postprocess();
        }
    }

    /*************************************************************************/
    inline const TabuSearchControllerResult<T_Variable, T_Expression>& result(
        void) const {
        return m_result;
    }
};
}  // namespace printemps::solver::tabu_search::controller
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
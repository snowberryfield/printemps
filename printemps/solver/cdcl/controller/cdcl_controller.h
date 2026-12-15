/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
// CDCLController class definition
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CONTROLLER_CDCL_CONTROLLER_H__
#define PRINTEMPS_SOLVER_CDCL_CONTROLLER_CDCL_CONTROLLER_H__

#include "../../global_state.h"
#include "../../solver_utility.h"
#include "../core/cdcl_core.h"
#include "../core/cdcl_static_model_builder.h"
#include "cdcl_controller_result.h"

namespace printemps::solver::cdcl::controller {

template <class T_Variable, class T_Expression>
class CDCLController {
   private:
    struct alignas(64) AlignedAtomicInt {
        std::atomic<int> value{0};
    };

    model::Model<T_Variable, T_Expression>* m_model_ptr;
    GlobalState<T_Variable, T_Expression>*  m_global_state_ptr;
    /// Reserved for future use (e.g., phase saving / warm-start from an initial
    /// solution).
    [[maybe_unused]] solution::SparseSolution<T_Variable, T_Expression>
                                         m_initial_solution;
    utility::TimeKeeper                  m_time_keeper;
    std::optional<std::function<bool()>> m_check_interrupt;
    std::function<void(solver::GlobalState<T_Variable, T_Expression>*)>
        m_callback;

    option::Option m_option;

    CDCLControllerResult m_result;

   public:
    /*************************************************************************/
    CDCLController(void) {
        this->initialize();
    }

    /*************************************************************************/
    CDCLController(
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
    inline bool satisfy_solved_skip_condition(const bool a_IS_ENABLED_PRINT) {
        if (this->m_model_ptr->reference()
                .variable.mutable_variable_ptrs.size() == 0) {
            utility::print_warning(
                "CDCL was skipped because the problem has already been solved.",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_not_applicable_skip_condition(
        const bool a_IS_ENABLED_PRINT) {
        const bool CAN_RUN_CDCL =
            this->m_model_ptr->is_all_binary_variables() ||
            (this->m_option.cdcl.is_enabled_pure_slack_variable_relaxation &&
             this->m_model_ptr->is_all_binary_or_pure_slack_variables());

        if (!CAN_RUN_CDCL) {
            utility::print_message(
                "CDCL was skipped because it is not applicable (problem must "
                "be 0-1 integer programming).",
                a_IS_ENABLED_PRINT);
            return true;
        }

        if (this->m_model_ptr->is_monotone()) {
            utility::print_message(
                "CDCL was skipped because a feasible solution may be found "
                "by naive search.",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_feasible_solution_found_skip_condition(
        const bool a_IS_ENABLED_PRINT) {
        if (this->m_global_state_ptr->incumbent_holder
                .is_found_feasible_solution()) {
            utility::print_message(
                "CDCL was skipped because a feasible solution has already been "
                "found.",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_interrupted_skip_condition(
        const bool a_IS_ENABLED_PRINT) {
        if (this->check_interrupt()) {
            utility::print_message("CDCL was skipped because of interruption.",
                                   a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_time_over_skip_condition(
        const double a_TOTAL_ELAPSED_TIME, const bool a_IS_ENABLED_PRINT) {
        if (this->m_option.general.time_max >= 0 &&
            a_TOTAL_ELAPSED_TIME > this->m_option.general.time_max) {
            utility::print_message(
                "CDCL was skipped because of time-over (" +
                    utility::to_string(a_TOTAL_ELAPSED_TIME, "%.3f") + "sec).",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_reach_target_skip_condition(
        const bool a_IS_ENABLED_PRINT) {
        if (this->m_global_state_ptr->incumbent_holder.is_reached_target(
                this->m_option.general.target_objective_value)) {
            utility::print_message(
                "CDCL was skipped because the objective value of the "
                "feasible incumbent reached the target value.",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline double compute_portfolio_feedback_rate(
        const int    a_THREAD_INDEX,
        const double a_MAX_FEEDBACK_RATE = 0.90) const {
        if (a_THREAD_INDEX <= 0) {
            return 0.0;
        }
        if (a_THREAD_INDEX == 1) {
            return a_MAX_FEEDBACK_RATE;
        }
        // Van der Corput sequence (base 2) inverted for high-value
        // prioritization
        uint64_t thread_number      = static_cast<uint64_t>(a_THREAD_INDEX - 1);
        double   quasi_random_value = 0.0;
        double   base_weight        = 0.5;
        while (thread_number > 0) {
            if (thread_number & 1) {
                quasi_random_value += base_weight;
            }
            base_weight *= 0.5;
            thread_number >>= 1;
        }
        return a_MAX_FEEDBACK_RATE * (1.0 - quasi_random_value);
    }

    /*************************************************************************/
    inline std::vector<option::Option> generate_portfolio_options(
        const option::Option& a_BASE_OPTION,
        const int             a_NUMBER_OF_THREADS) const {
        std::vector<option::Option> portfolio(a_NUMBER_OF_THREADS,
                                              a_BASE_OPTION);

        for (int i = 0; i < a_NUMBER_OF_THREADS; i++) {
            portfolio[i].output.verbose = (a_NUMBER_OF_THREADS == 1)
                                              ? a_BASE_OPTION.output.verbose
                                              : option::verbose::Off;
            portfolio[i].general.seed   = a_BASE_OPTION.general.seed + i;

            if (a_NUMBER_OF_THREADS == 1) {
                // Use baseline value for single-thread execution
                portfolio[i].cdcl.variable_activity_feedback_rate =
                    a_BASE_OPTION.cdcl.variable_activity_feedback_rate;
            } else {
                portfolio[i].cdcl.variable_activity_feedback_rate =
                    this->compute_portfolio_feedback_rate(i);
                if (i % 2 == 1) {
                    portfolio[i].cdcl.restart_mode =
                        option::cdcl_restart_mode::CDCLRestartMode::Adaptive;
                    portfolio[i].cdcl.variable_activity_decay_rate = 0.95;
                }
            }
        }
        return portfolio;
    }

    /*************************************************************************/
    inline std::string format_intensity(const double a_VALUE) const {
        char buffer[32];
        std::snprintf(buffer, sizeof(buffer), "%.1e", a_VALUE);
        std::string result(buffer);
        auto        position = result.find("e+0");
        if (position != std::string::npos) {
            result.erase(position + 2, 1);
        } else {
            position = result.find("e-0");
            if (position != std::string::npos) {
                result.erase(position + 2, 1);
            }
        }
        if (result.size() < 6) {
            result = std::string(6 - result.size(), ' ') + result;
        } else if (result.size() > 6) {
            result = result.substr(0, 6);
        }
        return result;
    }

    /*************************************************************************/
    inline void monitor_search_progress(
        const std::atomic<bool>& a_IS_MONITORING,
        const std::vector<AlignedAtomicInt>&
                  a_THREAD_HISTORICAL_MAX_NUMBER_OF_ASSIGNED_VARIABLES,
        const int a_TOTAL_VARIABLES, const int a_NUMBER_OF_THREADS) const {
        utility::TimeKeeper time_keeper;
        time_keeper.set_start_time();

        int last_sec                                           = 0;
        int global_historical_max_number_of_assigned_variables = 0;
        int best_thread_id                                     = 0;

        while (a_IS_MONITORING.load(std::memory_order_relaxed)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            if (!a_IS_MONITORING.load(std::memory_order_relaxed)) {
                break;
            }

            const double ELAPSED_TIME = time_keeper.clock();
            const int    CURRENT_SEC  = static_cast<int>(ELAPSED_TIME);
            if (CURRENT_SEC > last_sec) {
                last_sec = CURRENT_SEC;

                for (int t = 0; t < a_NUMBER_OF_THREADS; t++) {
                    const int NUMBER_OF_ASSIGNED_VARIABLES =
                        a_THREAD_HISTORICAL_MAX_NUMBER_OF_ASSIGNED_VARIABLES[t]
                            .value.load(std::memory_order_relaxed);
                    if (NUMBER_OF_ASSIGNED_VARIABLES >
                        global_historical_max_number_of_assigned_variables) {
                        global_historical_max_number_of_assigned_variables =
                            NUMBER_OF_ASSIGNED_VARIABLES;
                        best_thread_id = t;
                    }
                }

                const double ASSIGNED_PERCENTAGE =
                    (a_TOTAL_VARIABLES > 0)
                        ? (global_historical_max_number_of_assigned_variables *
                           100.0 / a_TOTAL_VARIABLES)
                        : 0.0;

                const std::string ELAPSED_TIME_STRING =
                    solver::MinimalProgressTracker::format_elapsed_time(
                        ELAPSED_TIME);

                char buffer[256];
                std::snprintf(
                    buffer, sizeof(buffer),
                    "[%s] Max assigned: %8d/%8d (%5.1f%%, Thread %d)",
                    ELAPSED_TIME_STRING.c_str(),
                    global_historical_max_number_of_assigned_variables,
                    a_TOTAL_VARIABLES, ASSIGNED_PERCENTAGE, best_thread_id);
                utility::print_info(buffer, true);
            }
        }
    }

    /*************************************************************************/
    inline void run(void) {
        const double TOTAL_ELAPSED_TIME = this->m_time_keeper.clock();
        const bool   IS_ENABLED_PRINT =
            this->m_option.output.verbose >= option::verbose::Outer;

        /**
         * Skip CDCL if already solved.
         */
        if (this->satisfy_solved_skip_condition(IS_ENABLED_PRINT)) {
            m_result.initialize();
            return;
        }

        /**
         * Skip CDCL if the problem is not a 0-1 integer programming.
         */
        if (this->satisfy_not_applicable_skip_condition(IS_ENABLED_PRINT)) {
            m_result.initialize();
            return;
        }

        /**
         * Skip CDCL if a feasible solution has already been found.
         */
        if (this->satisfy_feasible_solution_found_skip_condition(
                IS_ENABLED_PRINT)) {
            m_result.initialize();
            return;
        }

        /**
         * Skip CDCL if interrupted.
         */
        if (this->satisfy_interrupted_skip_condition(IS_ENABLED_PRINT)) {
            m_result.initialize();
            return;
        }

        /**
         * Skip CDCL if the time is over.
         */
        if (this->satisfy_time_over_skip_condition(TOTAL_ELAPSED_TIME,
                                                   IS_ENABLED_PRINT)) {
            m_result.initialize();
            return;
        }

        /**
         * Skip CDCL if the objective value of the feasible
         * incumbent reaches the target value.
         */
        if (this->satisfy_reach_target_skip_condition(IS_ENABLED_PRINT)) {
            m_result.initialize();
            return;
        }

        utility::print_single_line(IS_ENABLED_PRINT);
        utility::print_message("CDCL starts.", IS_ENABLED_PRINT);

        const bool RELAX_SLACKS =
            this->m_option.cdcl.is_enabled_pure_slack_variable_relaxation &&
            !this->m_model_ptr->pure_slack_variables().empty();

        if (RELAX_SLACKS) {
            utility::print_message(
                "Pure slack variables relaxed into matrix bounds (" +
                    std::to_string(
                        this->m_model_ptr->pure_slack_variables().size()) +
                    " variables).",
                IS_ENABLED_PRINT);
        }

        /**
         * Prepare an option object for CDCL.
         */
        auto matrix_model =
            this->m_model_ptr->matrix_model_handler().export_matrix_model(
                RELAX_SLACKS, false);
        core::CDCLStaticModel static_model =
            core::CDCLStaticModelBuilder::build(&matrix_model);
        if (this->m_option.cdcl.is_enabled_dual_bound_constraint) {
            const double DUAL_BOUND =
                this->m_global_state_ptr->incumbent_holder.dual_bound();
            if (core::CDCLStaticModelBuilder::add_dual_bound_constraint(
                    &static_model, DUAL_BOUND)) {
                utility::print_message(
                    "Added dual bound constraint to CDCL (" +
                        utility::to_string(DUAL_BOUND, "%.0f") + ").",
                    IS_ENABLED_PRINT);
            }
        }
        if (this->m_option.preprocess.is_enabled_partial_feasible_enumeration) {
            const auto& PARTIAL_FEASIBLE_ENUMERATOR =
                this->m_model_ptr->partial_feasible_enumerator();
            const int ADDED_BINARY_CLAUSES_COUNT =
                core::CDCLStaticModelBuilder::add_initial_binary_clauses(
                    &static_model,
                    PARTIAL_FEASIBLE_ENUMERATOR.small_constraint_groups());
            if (ADDED_BINARY_CLAUSES_COUNT > 0) {
                utility::print_message(
                    "Added " + std::to_string(ADDED_BINARY_CLAUSES_COUNT) +
                        " initial binary clauses from partial feasible "
                        "enumeration.",
                    IS_ENABLED_PRINT);
            }
        }
        option::Option base_option = this->m_option;

        const int NUMBER_OF_THREADS = [&]() -> int {
#ifdef _OPENMP
            if (!this->m_option.parallel.is_enabled_cdcl_parallelization) {
                return 1;
            }
            const int MAX_THREADS = omp_get_max_threads();
            if (this->m_option.parallel.number_of_threads_cdcl > 0) {
                return std::min(this->m_option.parallel.number_of_threads_cdcl,
                                MAX_THREADS);
            }
            return MAX_THREADS;
#else
            return 1;
#endif
        }();

        const auto PORTFOLIO_OPTIONS =
            this->generate_portfolio_options(base_option, NUMBER_OF_THREADS);

        core::CDCLCoreResult              cdcl_result;
        int                               winning_thread_id = -1;
        std::vector<core::CDCLCoreResult> thread_results;

        if (NUMBER_OF_THREADS <= 1) {
            core::CDCLCore cdcl_core(&static_model, this->m_check_interrupt,
                                     PORTFOLIO_OPTIONS[0]);
            cdcl_core.run(TOTAL_ELAPSED_TIME);
            cdcl_result       = cdcl_core.result();
            thread_results    = {cdcl_result};
            winning_thread_id = 0;
#ifdef _OPENMP
        } else {
            utility::print_message("Running CDCL with OpenMP portfolio (" +
                                       std::to_string(NUMBER_OF_THREADS) +
                                       " threads).",
                                   IS_ENABLED_PRINT);

            /**
             * Cacheline-aligned atomic buffer for each thread to report
             * the maximum number of assigned variables without false sharing.
             */
            std::vector<AlignedAtomicInt>
                thread_historical_max_number_of_assigned_variables(
                    NUMBER_OF_THREADS);

            std::atomic<bool> is_interrupted_by_solution{false};
            std::atomic<bool> is_monitoring{true};
            std::mutex        result_mutex;
            bool              has_solution = false;
            thread_results.resize(NUMBER_OF_THREADS);
            core::CDCLClauseSharer clause_sharer;

            const int  TOTAL_VARIABLES    = static_model.number_of_variables();
            const bool IS_ENABLED_MONITOR = IS_ENABLED_PRINT;

            /**
             * Launch the background monitor thread for search progress.
             */
            std::thread monitor_thread;
            if (IS_ENABLED_MONITOR) {
                monitor_thread = std::thread(
                    &CDCLController::monitor_search_progress, this,
                    std::ref(is_monitoring),
                    std::cref(
                        thread_historical_max_number_of_assigned_variables),
                    TOTAL_VARIABLES, NUMBER_OF_THREADS);
            }

#pragma omp parallel num_threads(NUMBER_OF_THREADS)
            {
                const int THREAD_ID = omp_get_thread_num();

                auto thread_check_interrupt = [&]() -> bool {
                    if (is_interrupted_by_solution.load(
                            std::memory_order_relaxed)) {
                        return true;
                    }
                    return this->check_interrupt();
                };

                core::CDCLCore cdcl_core(
                    &static_model, thread_check_interrupt,
                    PORTFOLIO_OPTIONS[THREAD_ID],
                    &thread_historical_max_number_of_assigned_variables
                         [THREAD_ID]
                             .value,
                    &clause_sharer, THREAD_ID);
                cdcl_core.run(TOTAL_ELAPSED_TIME);

                auto result               = cdcl_core.result();
                thread_results[THREAD_ID] = result;

                if (result.termination_status ==
                        core::CDCLCoreTerminationStatus::FEASIBLE ||
                    result.termination_status ==
                        core::CDCLCoreTerminationStatus::INFEASIBLE) {
                    is_interrupted_by_solution.store(true,
                                                     std::memory_order_relaxed);
                    std::lock_guard<std::mutex> lock(result_mutex);
                    if (!has_solution ||
                        result.termination_status ==
                            core::CDCLCoreTerminationStatus::FEASIBLE) {
                        cdcl_result       = result;
                        has_solution      = true;
                        winning_thread_id = THREAD_ID;
                    }
                }
            }

            if (IS_ENABLED_MONITOR && monitor_thread.joinable()) {
                is_monitoring.store(false, std::memory_order_relaxed);
                monitor_thread.join();
            }

            if (!has_solution) {
                cdcl_result       = thread_results[0];
                winning_thread_id = 0;
                if (this->m_option.cdcl.is_enabled_evaluate_full_solutions) {
                    for (int i = 1; i < NUMBER_OF_THREADS; i++) {
                        if (thread_results[i].best_total_violation <
                            cdcl_result.best_total_violation) {
                            cdcl_result       = thread_results[i];
                            winning_thread_id = i;
                        }
                    }
                } else {
                    for (int i = 1; i < NUMBER_OF_THREADS; i++) {
                        if (thread_results[i].number_of_conflicts >
                            cdcl_result.number_of_conflicts) {
                            cdcl_result       = thread_results[i];
                            winning_thread_id = i;
                        }
                    }
                }
            }
#endif
        }

        /**
         * Update the incumbent and solution archives:
         * - If a feasible solution was found, import and evaluate it.
         * - If evaluate_full_solutions is enabled, import the best full
         *   solution (smallest constraint violation).
         */
        const bool HAS_FEASIBLE_SOLUTION =
            (cdcl_result.termination_status ==
             core::CDCLCoreTerminationStatus::FEASIBLE);

        const auto& CANDIDATE_SOLUTION =
            HAS_FEASIBLE_SOLUTION
                ? cdcl_result.solution
                : (this->m_option.cdcl.is_enabled_evaluate_full_solutions
                       ? cdcl_result.best_solution
                       : std::vector<int>{});

        if (!CANDIDATE_SOLUTION.empty()) {
            this->m_model_ptr->matrix_model_handler().import_solution(
                CANDIDATE_SOLUTION);

            for (auto&& selection : this->m_model_ptr->selections()) {
                for (auto* variable_ptr : selection.variable_ptrs) {
                    if (variable_ptr->value() == 1) {
                        variable_ptr->select();
                        break;
                    }
                }
            }

            this->m_model_ptr->updater()
                .update_dependent_variables_and_disabled_constraints();

            if (RELAX_SLACKS) {
                this->m_model_ptr->pure_slack_variable_extractor().tighten(
                    this->m_option.output.verbose >= option::verbose::Outer);
            }

            this->m_model_ptr->updater().update();

            const auto SCORE = this->m_model_ptr->evaluator().evaluate({});

            this->m_global_state_ptr->incumbent_holder.try_update_incumbent(
                this->m_model_ptr, SCORE);

            const auto SPARSE_SOLUTION =
                this->m_model_ptr->state_exporter().export_sparse_solution();

            if (SCORE.is_feasible) {
                if (m_option.output.is_enabled_store_feasible_solutions) {
                    m_global_state_ptr->update_feasible_solution_archive(
                        {SPARSE_SOLUTION});
                }
            }
            m_global_state_ptr
                ->update_incumbent_solution_archive_and_search_tree(
                    {SPARSE_SOLUTION});
        }

        /**
         * If CDCL proved the problem infeasible at level 0, propagate this
         * information to GlobalState so that subsequent solver phases can
         * be skipped.
         */
        if (cdcl_result.termination_status ==
            core::CDCLCoreTerminationStatus::INFEASIBLE) {
            this->m_global_state_ptr->termination_status =
                TerminationStatus::INFEASIBLE;
        }

        /**
         * Store the result.
         */
        m_result = CDCLControllerResult(cdcl_result);

        /**
         * Print the search summary.
         */
        utility::print_message("CDCL finished (Reason: " +
                                   core::CDCLCoreTerminationStatusInverseMap.at(
                                       cdcl_result.termination_status) +
                                   ").",
                               IS_ENABLED_PRINT);

        if (NUMBER_OF_THREADS > 1) {
            utility::print(
                "------+-------+----------------+-------+-------+-------+-----"
                "--------+----------",
                IS_ENABLED_PRINT);
            utility::print(
                "Thread|  Act. |     Status     | Confl.| Decis.|Restart|  "
                "Intensity  |Best Viol.",
                IS_ENABLED_PRINT);
            utility::print(
                "      |Feedbk.|                |       |       |       | "
                "Var./Constr.|          ",
                IS_ENABLED_PRINT);
            utility::print(
                "------+-------+----------------+-------+-------+-------+-----"
                "--------+----------",
                IS_ENABLED_PRINT);

            for (int t = 0; t < NUMBER_OF_THREADS; t++) {
                const auto& THREAD_RESULT = thread_results[t];
                std::string status_string =
                    core::CDCLCoreTerminationStatusInverseMap.at(
                        THREAD_RESULT.termination_status);

                std::string violation_string = "-";
                if (THREAD_RESULT.termination_status ==
                    core::CDCLCoreTerminationStatus::FEASIBLE) {
                    violation_string = "0.00e+00";
                } else if (this->m_option.cdcl
                               .is_enabled_evaluate_full_solutions &&
                           !std::isinf(THREAD_RESULT.best_total_violation)) {
                    violation_string = utility::to_string(
                        THREAD_RESULT.best_total_violation, "%.2e");
                }

                std::string decision_intensity_string =
                    (THREAD_RESULT.number_of_decisions > 0)
                        ? this->format_intensity(
                              THREAD_RESULT.decision_intensity)
                        : "  -   ";
                std::string conflict_intensity_string =
                    (THREAD_RESULT.number_of_conflicts > 0)
                        ? this->format_intensity(
                              THREAD_RESULT.conflict_intensity)
                        : "  -   ";
                std::string intensity_string =
                    decision_intensity_string + "/" + conflict_intensity_string;

                const std::string CONFLICT_STRING =
                    utility::int_format(THREAD_RESULT.number_of_conflicts, 5);
                const std::string DECISION_STRING =
                    utility::int_format(THREAD_RESULT.number_of_decisions, 5);
                const std::string RESTART_STRING =
                    utility::int_format(THREAD_RESULT.number_of_restarts, 5);

                char row[160];
                std::snprintf(row, sizeof(row),
                              "%2s%4d| %5.3f | %-14s | %s | %s | %s |%s|%9s ",
                              (t == winning_thread_id ? "* " : "  "),  //
                              t,                                       //
                              PORTFOLIO_OPTIONS[t]
                                  .cdcl.variable_activity_feedback_rate,  //
                              status_string.c_str(),                      //
                              CONFLICT_STRING.c_str(),                    //
                              DECISION_STRING.c_str(),                    //
                              RESTART_STRING.c_str(),                     //
                              intensity_string.c_str(),                   //
                              violation_string.c_str());
                utility::print(std::string(row), IS_ENABLED_PRINT);
            }

            utility::print(
                "------+-------+----------------+-------+-------+-------+-----"
                "--------+----------",
                IS_ENABLED_PRINT);
        }

        if (NUMBER_OF_THREADS > 1 && winning_thread_id >= 0) {
            if (cdcl_result.termination_status ==
                    core::CDCLCoreTerminationStatus::FEASIBLE ||
                cdcl_result.termination_status ==
                    core::CDCLCoreTerminationStatus::INFEASIBLE) {
                utility::print_info(
                    " -- Solved by thread " +
                        std::to_string(winning_thread_id) + " (" +
                        std::to_string(cdcl_result.number_of_conflicts) +
                        " conflicts, " +
                        std::to_string(cdcl_result.number_of_decisions) +
                        " decisions).",
                    IS_ENABLED_PRINT);
            } else if (this->m_option.cdcl.is_enabled_evaluate_full_solutions &&
                       !std::isinf(cdcl_result.best_total_violation)) {
                utility::print_info(
                    " -- Best full solution from thread " +
                        std::to_string(winning_thread_id) + " (Violation: " +
                        utility::to_string(cdcl_result.best_total_violation,
                                           "%.5e") +
                        ", " + std::to_string(cdcl_result.number_of_conflicts) +
                        " conflicts).",
                    IS_ENABLED_PRINT);
            }
        }

        m_time_keeper.clock();
        solver::print_total_elapsed_time(
            m_time_keeper, m_option.general.time_max, IS_ENABLED_PRINT);
        solver::print_memory_usage(IS_ENABLED_PRINT);
        m_global_state_ptr->print_incumbent_summary(IS_ENABLED_PRINT);
        m_global_state_ptr->print_dual_bound(IS_ENABLED_PRINT);

        /**
         * Run the call-back function if specified.
         */
        this->m_callback(this->m_global_state_ptr);
    }

    /*************************************************************************/
    inline const CDCLControllerResult& result(void) const {
        return m_result;
    }
};
}  // namespace printemps::solver::cdcl::controller
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

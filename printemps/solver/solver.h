/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_SOLVER_H__
#define PRINTEMPS_SOLVER_SOLVER_H__

#include "global_state.h"
#include "solver_utility.h"
#include "status.h"
#include "result.h"

#include "pdlp/controller/pdlp_controller.h"
#include "lagrange_dual/controller/lagrange_dual_controller.h"
#include "local_search/controller/local_search_controller.h"
#include "tabu_search/controller/tabu_search_controller.h"
#include "cdcl/controller/cdcl_controller.h"

namespace printemps::solver {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Solver {
   public:
    using Scheduler =
        std::function<std::optional<option::algorithm_type::AlgorithmType>(
            const GlobalState<T_Variable, T_Expression>&,
            const option::Option&)>;

   private:
    model::Model<T_Variable, T_Expression>* m_model_ptr;
    GlobalState<T_Variable, T_Expression>   m_global_state;

    solution::SparseSolution<T_Variable, T_Expression> m_current_solution;
    utility::TimeKeeper                                m_time_keeper;
    utility::profiler::Profiler                        m_profiler;
    std::optional<std::function<bool()>>               m_check_interrupt;

    std::function<void(solver::GlobalState<T_Variable, T_Expression>*)>
                             m_callback;
    std::optional<Scheduler> m_scheduler;

    option::Option m_option_original;
    option::Option m_option;

    std::string m_start_date_time;
    std::string m_finish_date_time;

    pdlp::controller::PDLPController<T_Variable, T_Expression>
        m_pdlp_controller;
    lagrange_dual::controller::LagrangeDualController<T_Variable, T_Expression>
        m_lagrange_dual_controller;
    local_search::controller::LocalSearchController<T_Variable, T_Expression>
        m_local_search_controller;
    tabu_search::controller::TabuSearchController<T_Variable, T_Expression>
        m_tabu_search_controller;
    cdcl::controller::CDCLController<T_Variable, T_Expression>
        m_cdcl_controller;

    /*************************************************************************/
    inline void print_program_info(const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print("PRINTEMPS " + constant::VERSION + " (" +
                           constant::PROJECT_URL + ")",
                       a_IS_ENABLED_PRINT);
        utility::print("Running from " + m_start_date_time, a_IS_ENABLED_PRINT);
        utility::print("Instance name: " + (m_model_ptr->name().empty()
                                                ? "(unnamed)"
                                                : m_model_ptr->name()),
                       a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void setup_target_objective(void) {
        /**
         * Set default target objective value if it is not defined by the user.
         * For minimization problems, the default target value is set as -1E100.
         * For maximization problems, the default target value is set as 1E100.
         * If there is no objective function definition, the default target
         * value is set as 0 and the algorithm will be terminated if a feasible
         * solution is found.
         */
        auto target_objective_changed_rate =
            m_option.general.target_objective_value /
                option::GeneralOption::DEFAULT_TARGET_OBJECTIVE_VALUE -
            1.0;

        if (std::fabs(target_objective_changed_rate) > constant::EPSILON) {
            m_option.general.target_objective_value *= m_model_ptr->sign();
        }

        if (std::fabs(target_objective_changed_rate) < constant::EPSILON) {
            if (!m_model_ptr->is_defined_objective()) {
                m_option.general.target_objective_value = 0.0;
            }
        }
    }

    /*************************************************************************/
    inline Result<T_Variable, T_Expression> postprocess(void) {
        /**
         * Clear running status in minimal mode.
         */
        m_global_state.minimal_progress_tracker.stop_spinner();
        m_global_state.minimal_progress_tracker.clear_running_status(
            m_option.output.verbose == option::verbose::Minimal);

        /**
         * Get the finish time.
         */
        m_finish_date_time = utility::date_time();

        /**
         * If a feasible solution is found in optimization, the incumbent
         * solution is defined by the solution with the best objective function
         * value among the feasible solutions. If no feasible solution is found,
         * the incumbent solution is substituted by solution with the best
         * augmented solution which has smallest sum of the objective function
         * value and the penalty value.
         */
        auto incumbent =
            m_global_state.incumbent_holder.is_found_feasible_solution()
                ? m_global_state.incumbent_holder.feasible_incumbent_solution()
                : m_global_state.incumbent_holder
                      .global_augmented_incumbent_solution();

        /**
         * All value of the expressions and the constraints are updated forcibly
         * to take into account the cases they are disabled.
         */
        if (!incumbent.variable_value_proxies.empty()) {
            m_model_ptr->initial_solution_handler().import_solution(incumbent,
                                                                    true);
            m_model_ptr->updater().update();
            m_model_ptr->updater()
                .update_dependent_variables_and_disabled_constraints();
        }

        auto named_solution =
            m_model_ptr->state_exporter().export_named_solution();

        /**
         * Prepare the result object to return.
         */
        m_time_keeper.clock();
        Status<T_Variable, T_Expression> status(this);
        named_solution.set_termination_status(status.termination_status);
        named_solution.set_is_proven_infeasible(status.is_proven_infeasible());
        Result<T_Variable, T_Expression> result(  //
            named_solution, status, m_global_state.feasible_solution_archive);

        const bool IS_ENABLED_SUMMARY =
            m_option.output.verbose >= option::verbose::Minimal;
        if (IS_ENABLED_SUMMARY) {
            utility::print_single_line(true);

            if (status.is_proven_infeasible()) {
                utility::print_info(
                    " -- Status: INFEASIBLE (No feasible solution exists)",
                    true);
            } else {
                const std::string FEASIBILITY_SUFFIX =
                    named_solution.is_feasible()
                        ? " (Feasible solution found)"
                        : " (No feasible solution found)";
                utility::print_info(
                    " -- Status: " +
                        TerminationStatusInverseMap.at(
                            named_solution.termination_status()) +
                        FEASIBILITY_SUFFIX,
                    true);

                const double OBJECTIVE = named_solution.objective() == 0.0
                                             ? 0.0
                                             : named_solution.objective();
                const double VIOLATION = named_solution.total_violation() == 0.0
                                             ? 0.0
                                             : named_solution.total_violation();

                utility::print_info(
                    " -- Objective: " + std::to_string(OBJECTIVE), true);
                utility::print_info(
                    " -- Total violation: " + std::to_string(VIOLATION), true);
            }

            utility::print_info(
                " -- Elapsed time: " +
                    utility::to_string(status.elapsed_time, "%.3fsec"),
                true);
            utility::print_info(
                " -- Tabu search loops: " +
                    std::to_string(status.number_of_tabu_search_loops),
                true);

            if (!status.is_proven_infeasible() &&
                m_model_ptr->neighborhood().is_cache_enabled()) {
                const auto& CACHE =
                    m_model_ptr->neighborhood().evaluation_cache();
                const double HIT_RATE = CACHE.cache_hit_rate() * 100.0;
                utility::print_info(" -- Evaluation cache hit rate: " +
                                        utility::to_string(HIT_RATE, "%.2f%%"),
                                    true);
            }
        }

        return result;
    }

    /*************************************************************************/
    inline bool run_pdlp(void) {
        const double START_TIME = m_time_keeper.clock();
        m_pdlp_controller.setup(m_model_ptr,         //
                                &m_global_state,     //
                                m_current_solution,  //
                                m_time_keeper,       //
                                m_check_interrupt,   //
                                m_callback,          //
                                m_option);
        if (!m_pdlp_controller.run()) {
            return false;
        }
        const double ELAPSED_TIME = m_time_keeper.clock() - START_TIME;
        m_global_state.execution_statistics.record_pdlp_run(
            m_pdlp_controller.result().core.number_of_iterations, ELAPSED_TIME);
        return true;
    }

    /*************************************************************************/
    inline bool run_cdcl(void) {
        const double START_TIME = m_time_keeper.clock();
        m_cdcl_controller.setup(m_model_ptr,         //
                                &m_global_state,     //
                                m_current_solution,  //
                                m_time_keeper,       //
                                m_check_interrupt,   //
                                m_callback,          //
                                m_option);
        if (!m_cdcl_controller.run()) {
            return false;
        }
        const double ELAPSED_TIME = m_time_keeper.clock() - START_TIME;
        m_current_solution        = m_global_state.incumbent_holder
                                 .global_augmented_incumbent_sparse_solution();
        m_global_state.execution_statistics.record_cdcl_run(
            m_cdcl_controller.result().core.number_of_iterations, ELAPSED_TIME);
        return true;
    }

    /*************************************************************************/
    inline bool run_lagrange_dual(void) {
        const double START_TIME = m_time_keeper.clock();
        m_lagrange_dual_controller.setup(m_model_ptr,         //
                                         &m_global_state,     //
                                         m_current_solution,  //
                                         m_time_keeper,       //
                                         m_check_interrupt,   //
                                         m_callback,          //
                                         m_option);
        if (!m_lagrange_dual_controller.run()) {
            return false;
        }
        const double ELAPSED_TIME = m_time_keeper.clock() - START_TIME;
        m_current_solution        = m_global_state.incumbent_holder
                                 .global_augmented_incumbent_sparse_solution();
        m_global_state.execution_statistics.record_lagrange_dual_run(
            m_lagrange_dual_controller.result().core.number_of_iterations,
            ELAPSED_TIME);
        return true;
    }

    /*************************************************************************/
    inline bool run_local_search(void) {
        const double START_TIME = m_time_keeper.clock();
        m_local_search_controller.setup(m_model_ptr,         //
                                        &m_global_state,     //
                                        m_current_solution,  //
                                        m_time_keeper,       //
                                        m_check_interrupt,   //
                                        m_callback,          //
                                        m_option);
        if (!m_local_search_controller.run()) {
            return false;
        }
        const double ELAPSED_TIME = m_time_keeper.clock() - START_TIME;
        m_current_solution        = m_global_state.incumbent_holder
                                 .global_augmented_incumbent_sparse_solution();
        m_global_state.execution_statistics.record_local_search_run(
            m_local_search_controller.result().core.number_of_iterations,
            ELAPSED_TIME);
        return true;
    }

    /*************************************************************************/
    inline void run_tabu_search(void) {
        const double START_TIME = m_time_keeper.clock();
        m_global_state.execution_statistics.record_tabu_search_run_start();
        m_tabu_search_controller.setup(m_model_ptr,         //
                                       &m_global_state,     //
                                       m_current_solution,  //
                                       m_time_keeper,       //
                                       m_check_interrupt,   //
                                       m_callback,          //
                                       m_option);
        m_tabu_search_controller.run();
        const double ELAPSED_TIME = m_time_keeper.clock() - START_TIME;
        m_current_solution        = m_global_state.incumbent_holder
                                 .global_augmented_incumbent_sparse_solution();
        const auto& STATE = m_tabu_search_controller.result().state;
        m_global_state.execution_statistics.record_tabu_search_run_finish(
            STATE.iteration, STATE.observation.total_number_of_inner_iterations,
            STATE.observation.total_number_of_evaluated_moves, ELAPSED_TIME,
            STATE.observation.averaged_inner_iteration_speed,
            STATE.observation.averaged_move_evaluation_speed,
            STATE.thread_count.averaged_number_of_threads_move_evaluation);
    }

    /*************************************************************************/
    inline void update_termination_status(void) noexcept {
        if (m_global_state.termination_status != TerminationStatus::UNKNOWN) {
            return;
        }
        if (m_global_state.incumbent_holder.is_reached_target(
                m_option.general.target_objective_value)) {
            m_global_state.termination_status = TerminationStatus::REACH_TARGET;
        } else if (m_global_state.incumbent_holder.is_proven_optimal()) {
            m_global_state.termination_status = TerminationStatus::OPTIMAL;
        }
    }

    /*************************************************************************/
    inline bool should_terminate_early(void) const noexcept {
        return m_global_state.is_proven_infeasible() ||
               m_global_state.termination_status != TerminationStatus::UNKNOWN;
    }

   public:
    /*************************************************************************/
    Solver(void) {
        this->initialize();
    }

    /*************************************************************************/
    Solver(model::Model<T_Variable, T_Expression>* a_model_ptr,  //
           const option::Option&                   a_OPTION) {
        this->setup(a_model_ptr, a_OPTION);
    }

    /*************************************************************************/
    Solver(model::Model<T_Variable, T_Expression>* a_model_ptr,  //
           const option::Option&                   a_OPTION,     //
           const utility::TimeKeeper&              a_TIME_KEEPER) {
        this->setup(a_model_ptr, a_OPTION, a_TIME_KEEPER);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr = nullptr;
        m_global_state.initialize();
        m_current_solution.initialize();
        m_time_keeper.initialize();
        m_check_interrupt = std::nullopt;
        m_callback        = [](auto) {};
        m_scheduler.reset();

        m_option_original.initialize();
        m_option.initialize();

        m_start_date_time.clear();
        m_finish_date_time.clear();

        m_pdlp_controller.initialize();
        m_lagrange_dual_controller.initialize();
        m_local_search_controller.initialize();
        m_tabu_search_controller.initialize();
        m_cdcl_controller.initialize();
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression>* a_model_ptr,  //
                      const option::Option&                   a_OPTION,     //
                      const utility::TimeKeeper&              a_TIME_KEEPER) {
        this->initialize();
        m_model_ptr       = a_model_ptr;
        m_option_original = a_OPTION;
        m_option          = a_OPTION;
        m_time_keeper     = a_TIME_KEEPER;
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression>* a_model_ptr,  //
                      const option::Option&                   a_OPTION) {
        this->initialize();
        m_model_ptr       = a_model_ptr;
        m_option_original = a_OPTION;
        m_option          = a_OPTION;
    }

    /*************************************************************************/
    inline Solver& set_check_interrupt(
        const std::optional<std::function<bool(void)>>& a_CHECK_INTERRUPT) {
        m_check_interrupt = a_CHECK_INTERRUPT;
        return *this;
    }

    /*************************************************************************/
    inline Solver& clear_check_interrupt(void) {
        m_check_interrupt.reset();
        return *this;
    }

    /*************************************************************************/
    inline Solver& set_callback(
        const std::function<
            void(solver::GlobalState<T_Variable, T_Expression>*)>& a_CALLBACK) {
        m_callback = a_CALLBACK;
        return *this;
    }

    /*************************************************************************/
    inline Solver& clear_callback(void) {
        m_callback = [](auto) {};
        return *this;
    }

    /*************************************************************************/
    inline Solver& set_scheduler(const Scheduler& a_SCHEDULER) {
        m_scheduler = a_SCHEDULER;
        return *this;
    }

    /*************************************************************************/
    inline Solver& clear_scheduler(void) {
        m_scheduler.reset();
        return *this;
    }

    /*************************************************************************/
    inline bool is_algorithm_enabled(const option::algorithm_type::AlgorithmType
                                         a_ALGORITHM) const noexcept {
        switch (a_ALGORITHM) {
            case option::algorithm_type::AlgorithmType::PDLP:
                return m_option.pdlp.is_enabled;
            case option::algorithm_type::AlgorithmType::CDCL:
                return m_option.cdcl.is_enabled;
            case option::algorithm_type::AlgorithmType::LagrangeDual:
                return m_option.lagrange_dual.is_enabled;
            case option::algorithm_type::AlgorithmType::LocalSearch:
                return m_option.local_search.is_enabled;
            case option::algorithm_type::AlgorithmType::TabuSearch:
                return m_option.tabu_search.is_enabled;
            default:
                return false;
        }
    }

    /*************************************************************************/
    inline bool run_algorithm(
        const option::algorithm_type::AlgorithmType a_ALGORITHM) {
        if (!this->is_algorithm_enabled(a_ALGORITHM)) {
            return false;
        }

        const std::string ALGORITHM_NAME =
            option::algorithm_type::AlgorithmTypeInverseMap.at(a_ALGORITHM);

        m_global_state.minimal_progress_tracker.update_running_status(
            ALGORITHM_NAME, m_time_keeper,
            m_option.output.verbose == option::verbose::Minimal);

        bool executed = false;
        switch (a_ALGORITHM) {
            case option::algorithm_type::AlgorithmType::PDLP: {
                PROFILE("pdlp") {
                    executed = this->run_pdlp();
                }
                break;
            }
            case option::algorithm_type::AlgorithmType::CDCL: {
                PROFILE("cdcl") {
                    executed = this->run_cdcl();
                }
                break;
            }
            case option::algorithm_type::AlgorithmType::LagrangeDual: {
                PROFILE("lagrange_dual") {
                    executed = this->run_lagrange_dual();
                }
                break;
            }
            case option::algorithm_type::AlgorithmType::LocalSearch: {
                PROFILE("local_search") {
                    executed = this->run_local_search();
                }
                break;
            }
            case option::algorithm_type::AlgorithmType::TabuSearch: {
                PROFILE("tabu_search") {
                    this->run_tabu_search();
                    executed = true;
                }
                break;
            }
            default: {
                return false;
            }
        }

        if (!executed) {
            m_global_state.minimal_progress_tracker.clear_running_status(
                m_option.output.verbose == option::verbose::Minimal);
            return false;
        }

        if (a_ALGORITHM != option::algorithm_type::AlgorithmType::TabuSearch) {
            m_global_state.minimal_progress_tracker.check_and_print(
                ALGORITHM_NAME, m_model_ptr, &m_global_state, m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal, true);
        }

        /**
         * Check if the incumbent solution reached the target objective or is
         * proven optimal against the dual bound.
         */
        this->update_termination_status();

        /**
         * Run online bounding if the feasible incumbent objective improved.
         */
        if (!this->should_terminate_early()) {
            PROFILE("update_bounds") {
                m_global_state.try_online_bounding(m_option);
            }
        }

        return true;
    }

    /*************************************************************************/
    inline void preprocess(void) {
        /**
         * Start to measure computational time and get the starting time.
         */
        if (!m_time_keeper.is_started()) {
            m_time_keeper.set_start_time();
        }

        m_start_date_time = utility::date_time();

        /**
         * Print the program name, the project url, and the starting time.
         */
        this->print_program_info(  //
            m_option.output.verbose >= option::verbose::Minimal);

        /**
         * The model can be solved only once.
         */
        if (m_model_ptr->is_solved()) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "This model has already been solved."));
        } else {
            m_model_ptr->set_is_solved(true);
        }

        this->setup_target_objective();

#ifdef _OPENMP
        int max_number_of_threads = 1;
#pragma omp parallel
        {
#pragma omp single
            max_number_of_threads = omp_get_max_threads();
        }

        if (m_option.parallel.number_of_threads_preprocess <= 0) {
            m_option.parallel.number_of_threads_preprocess =
                max_number_of_threads;
        } else {
            m_option.parallel.number_of_threads_preprocess =
                std::min(m_option.parallel.number_of_threads_preprocess.value(),
                         max_number_of_threads);
        }

        if (m_option.parallel.number_of_threads_move_evaluation <= 0) {
            m_option.parallel.number_of_threads_move_evaluation =
                max_number_of_threads;
        } else {
            m_option.parallel.number_of_threads_move_evaluation = std::min(
                m_option.parallel.number_of_threads_move_evaluation.value(),
                max_number_of_threads);
        }

        if (m_option.parallel.number_of_threads_cdcl <= 0) {
            m_option.parallel.number_of_threads_cdcl = max_number_of_threads;
        } else {
            m_option.parallel.number_of_threads_cdcl =
                std::min(m_option.parallel.number_of_threads_cdcl.value(),
                         max_number_of_threads);
        }
#else
        m_option.parallel.number_of_threads_preprocess      = 1;
        m_option.parallel.number_of_threads_move_evaluation = 1;
        m_option.parallel.number_of_threads_cdcl            = 1;
#endif

        /**
         * Print the option value.
         */
        if (m_option.output.verbose >= option::verbose::Outer) {
            m_option.print();
        }

        /**
         * Update running status for minimal mode.
         * In Outer or higher modes, m_option.print() prints a leading
         * separator line right after print_program_info(). In Minimal mode,
         * m_option.print() is skipped, so print the separator line here before
         * starting the Preprocess spinner and omit the leading line in
         * print_size_summary() after build().
         */
        if (m_option.output.verbose == option::verbose::Minimal) {
            utility::print_single_line(true);
            m_global_state.minimal_progress_tracker.update_running_status(
                "Preprocess", m_time_keeper, true);
        }

        /**
         * Build the model.
         */
        try {
            m_model_ptr->build(
                m_option, m_option.output.verbose >= option::verbose::Outer);
        } catch (const error_handler::InfeasibleError& e) {
            m_global_state.minimal_progress_tracker.clear_running_status(
                m_option.output.verbose == option::verbose::Minimal);
            m_global_state.termination_status = TerminationStatus::INFEASIBLE;
            m_global_state.model_ptr          = m_model_ptr;
            m_global_state.solver_ptr         = this;
            m_model_ptr->set_global_penalty_coefficient(
                m_option.penalty.initial_penalty_coefficient);
            for (auto&& proxy : m_model_ptr->constraint_proxies()) {
                for (auto&& constraint : proxy.flat_indexed_constraints()) {
                    constraint.global_penalty_coefficient() =
                        m_model_ptr->global_penalty_coefficient();
                    constraint.reset_local_penalty_coefficient();
                }
            }
            m_global_state.memory.setup(m_model_ptr);
            m_global_state.feasible_solution_archive.setup(
                m_option.output.feasible_solutions_capacity,  //
                m_model_ptr->is_minimization()
                    ? solution::SortMode::Ascending
                    : solution::SortMode::Descending,            //
                m_model_ptr->name(),                             //
                m_model_ptr->reference().number_of_variables(),  //
                m_model_ptr->reference().number_of_constraints());
            m_global_state.incumbent_solution_archive.setup(
                -1,  //
                solution::SortMode::Off,
                m_model_ptr->name(),                             //
                m_model_ptr->reference().number_of_variables(),  //
                m_model_ptr->reference().number_of_constraints());
            return;
        }

        /**
         * Print the problem size.
         */
        if (m_option.output.verbose == option::verbose::Minimal) {
            m_global_state.minimal_progress_tracker.clear_running_status(true);
            /**
             * The leading separator line was already printed before build()
             * so that the Preprocess spinner is displayed beneath it.
             */
            m_model_ptr->printer().print_size_summary(false);
            utility::print_single_line(true);
            m_global_state.minimal_progress_tracker.update_running_status(
                "Preprocess", m_time_keeper, true);
        } else if (m_option.output.verbose >= option::verbose::Outer) {
            m_model_ptr->printer().print_number_of_variables();
            m_model_ptr->printer().print_number_of_constraints();
        }

        /**
         * Enables the default neighborhood moves. Special neighborhood moves
         * will be enabled when optimization stagnates.
         */
        m_model_ptr->neighborhood().enable_default_moves(m_option.neighborhood);

        /**
         * Set local and global penalty coefficient for each constraint.
         */
        for (auto&& proxy : m_model_ptr->constraint_proxies()) {
            for (auto&& constraint : proxy.flat_indexed_constraints()) {
                constraint.reset_local_penalty_coefficient();
            }
        }

        /**
         * Set up the incumbent holder and compute the initial dual bound by
         * naive method.
         */
        m_global_state.incumbent_holder.setup(m_model_ptr);
        m_global_state.incumbent_holder.update_dual_bound(
            m_model_ptr->evaluator().compute_naive_dual_bound());

        /**
         * Create memory which stores update count for each variable.
         */
        m_global_state.memory.setup(m_model_ptr);

        /**
         * Prepare feasible solutions archive.
         */
        m_global_state.feasible_solution_archive.setup(
            m_option.output.feasible_solutions_capacity,  //
            m_model_ptr->is_minimization() ? solution::SortMode::Ascending
                                           : solution::SortMode::Descending,  //
            m_model_ptr->name(),                                              //
            m_model_ptr->reference().number_of_variables(),                   //
            m_model_ptr->reference().number_of_constraints());

        /**
         * Prepare incumbent solutions archive.
         */
        m_global_state.incumbent_solution_archive.setup(
            -1,  //
            solution::SortMode::Off,
            m_model_ptr->name(),                             //
            m_model_ptr->reference().number_of_variables(),  //
            m_model_ptr->reference().number_of_constraints());

        /**
         * Set the references of the model and solver itself to the global
         * state.
         */
        m_global_state.model_ptr  = m_model_ptr;
        m_global_state.solver_ptr = this;

        /**
         * Compute the values of expressions, constraints, and the objective
         * function according to the initial solution.
         */
        m_model_ptr->updater().update();
        m_model_ptr->updater()
            .update_dependent_variables_and_disabled_constraints();

        /**
         * Update the state.
         */
        auto initial_solution =
            m_model_ptr->state_exporter().export_dense_solution();
        m_global_state.incumbent_holder.try_update_incumbent(
            m_model_ptr, m_model_ptr->evaluator().evaluate({}));
        m_current_solution = initial_solution.to_sparse();

        m_global_state.incumbent_solution_archive.push(
            m_model_ptr->state_exporter().export_sparse_solution());

        /**
         * Disable evaluation cache option in advance if problem structure is
         * not suitable for caching.
         */
        m_model_ptr->neighborhood().setup_cache_parameters(
            m_option.evaluation_cache.is_enabled,
            m_option.evaluation_cache.max_edge_count,
            m_option.evaluation_cache.survival_rate_threshold,
            m_option.evaluation_cache.screening_rate_threshold,
            m_option.evaluation_cache.dense_variable_rate_threshold,
            m_option.parallel.is_enabled_preprocess_parallelization,
            m_option.parallel.number_of_threads_preprocess);

        const bool IS_CACHE_ENABLED =
            m_model_ptr->neighborhood().is_cache_enabled();

        if (m_option.evaluation_cache.is_enabled && !IS_CACHE_ENABLED) {
            m_option.evaluation_cache.is_enabled = false;
        }

        m_global_state.minimal_progress_tracker.check_and_print(
            "Preprocess", m_model_ptr, &m_global_state, m_time_keeper,
            m_option.output.verbose == option::verbose::Minimal, true);
    }

    /*************************************************************************/
    inline Result<T_Variable, T_Expression> solve(void) {
        /**
         * Preprocessing; setup the model and the solver.
         */
        PROFILE("preprocess") {
            this->preprocess();
        }

        /**
         * If preprocessing proved the problem infeasible, or the initial
         * solution already satisfies the target / optimality condition, skip
         * optimization.
         */
        this->update_termination_status();
        if (this->should_terminate_early()) {
            if (m_global_state.is_proven_infeasible()) {
                utility::print_message(
                    "Preprocessing proved infeasibility. Skipping remaining "
                    "phases.",
                    m_option.output.verbose >= option::verbose::Outer);
            } else {
                utility::print_message(
                    "Preprocessing terminated early (" +
                        TerminationStatusInverseMap.at(
                            m_global_state.termination_status) +
                        "). Skipping remaining phases.",
                    m_option.output.verbose >= option::verbose::Outer);
            }
            return this->postprocess();
        }

        /**
         * Start optimization.
         */
        utility::print_single_line(  //
            m_option.output.verbose >= option::verbose::Outer);

        utility::print_message(  //
            "Optimization starts.",
            m_option.output.verbose >= option::verbose::Outer);

        /**
         * Execute algorithms according to the custom scheduler or configured
         * algorithm sequence.
         */
        if (m_scheduler.has_value()) {
            while (true) {
                const auto NEXT_ALGORITHM =
                    (*m_scheduler)(m_global_state, m_option);
                if (!NEXT_ALGORITHM.has_value()) {
                    break;
                }
                this->run_algorithm(*NEXT_ALGORITHM);
                if (this->should_terminate_early()) {
                    const std::string ALGORITHM_NAME =
                        option::algorithm_type::AlgorithmTypeInverseMap.at(
                            *NEXT_ALGORITHM);
                    utility::print_message(
                        ALGORITHM_NAME +
                            " terminated early. Skipping remaining phases.",
                        m_option.output.verbose >= option::verbose::Outer);
                    return this->postprocess();
                }
            }
        } else {
            const auto& SEQUENCE = m_option.general.algorithm_sequence;
            for (std::size_t i = 0; i < SEQUENCE.size(); i++) {
                const auto ALGORITHM = SEQUENCE[i];
                this->run_algorithm(ALGORITHM);
                if (this->should_terminate_early()) {
                    const std::string ALGORITHM_NAME =
                        option::algorithm_type::AlgorithmTypeInverseMap.at(
                            ALGORITHM);
                    const bool HAS_REMAINING = (i + 1 < SEQUENCE.size());
                    utility::print_message(
                        ALGORITHM_NAME +
                            (HAS_REMAINING
                                 ? " terminated early. Skipping remaining "
                                   "phases."
                                 : " terminated early."),
                        m_option.output.verbose >= option::verbose::Outer);
                    return this->postprocess();
                }
            }
        }

        /**
         * Postprocessing; create the result object.
         */
        return this->postprocess();
    }

    /*************************************************************************/
    inline model::Model<T_Variable, T_Expression>* model_ptr(void) {
        return m_model_ptr;
    }

    /*************************************************************************/
    inline const GlobalState<T_Variable, T_Expression>& global_state(
        void) const {
        return m_global_state;
    }

    /*************************************************************************/
    inline const option::Option& option_original(void) const {
        return m_option_original;
    }

    /*************************************************************************/
    inline const option::Option& option(void) const {
        return m_option;
    }

    /*************************************************************************/
    inline const solution::SparseSolution<T_Variable, T_Expression>&
    current_solution(void) const {
        return m_current_solution;
    }

    /*************************************************************************/
    inline const utility::TimeKeeper& time_keeper(void) const {
        return m_time_keeper;
    }

    /*************************************************************************/
    inline const utility::profiler::Profiler& profiler(void) const {
        return m_profiler;
    }

    /*************************************************************************/
    inline utility::profiler::Profiler& profiler(void) {
        return m_profiler;
    }

    /*************************************************************************/
    inline const std::string& start_date_time(void) const {
        return m_start_date_time;
    }

    /*************************************************************************/
    inline const std::string& finish_date_time(void) const {
        return m_finish_date_time;
    }

    /*************************************************************************/
    inline const pdlp::controller::PDLPController<T_Variable, T_Expression>&
    pdlp_controller(void) const {
        return m_pdlp_controller;
    }

    /*************************************************************************/
    inline const lagrange_dual::controller::LagrangeDualController<
        T_Variable, T_Expression>&
    lagrange_dual_controller(void) const {
        return m_lagrange_dual_controller;
    }

    /*************************************************************************/
    inline const local_search::controller::LocalSearchController<T_Variable,
                                                                 T_Expression>&
    local_search_controller(void) const {
        return m_local_search_controller;
    }

    /*************************************************************************/
    inline const tabu_search::controller::TabuSearchController<T_Variable,
                                                               T_Expression>&
    tabu_search_controller(void) const {
        return m_tabu_search_controller;
    }

    /*************************************************************************/
    inline const cdcl::controller::CDCLController<T_Variable, T_Expression>&
    cdcl_controller(void) const {
        return m_cdcl_controller;
    }
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline Result<T_Variable, T_Expression> solve(
    model::Model<T_Variable, T_Expression>* a_model_ptr,  //
    const option::Option&                   a_OPTION) {
    Solver<T_Variable, T_Expression> solver(a_model_ptr, a_OPTION);
    return solver.solve();
}

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline Result<T_Variable, T_Expression> solve(
    model::Model<T_Variable, T_Expression>* a_model_ptr) {
    option::Option option;
    return solve(a_model_ptr, option);
}
using IPSolver = Solver<int, double>;
}  // namespace printemps::solver

namespace printemps::model {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline solver::Result<T_Variable, T_Expression>
Model<T_Variable, T_Expression>::solve(const option::Option& a_OPTION) {
    return solver::solve(this, a_OPTION);
}

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline solver::Result<T_Variable, T_Expression>
Model<T_Variable, T_Expression>::solve(void) {
    return solver::solve(this);
}

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline solver::Solver<T_Variable, T_Expression>
Model<T_Variable, T_Expression>::solver(const option::Option& a_OPTION) {
    return solver::Solver<T_Variable, T_Expression>(this, a_OPTION);
}

/*****************************************************************************/
template <class T_Variable, class T_Expression>
inline solver::Solver<T_Variable, T_Expression>
Model<T_Variable, T_Expression>::solver(void) {
    option::Option option;
    return solver::Solver<T_Variable, T_Expression>(this, option);
}
}  // namespace printemps::model

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_H__
#define PRINTEMPS_SOLVER_H__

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
   private:
    model::Model<T_Variable, T_Expression>* m_model_ptr;
    GlobalState<T_Variable, T_Expression>   m_global_state;

    solution::SparseSolution<T_Variable, T_Expression> m_current_solution;
    utility::TimeKeeper                                m_time_keeper;
    utility::profiler::Profiler                        m_profiler;
    std::optional<std::function<bool()>>               m_check_interrupt;

    std::function<void(solver::GlobalState<T_Variable, T_Expression>*)>
        m_callback;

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
        if (m_model_ptr->neighborhood().is_cache_enabled()) {
            const auto&  CACHE = m_model_ptr->neighborhood().evaluation_cache();
            const double HIT_RATE = CACHE.cache_hit_rate() * 100.0;
            utility::print_info(
                " -- Evaluation cache hit rate: " +
                    utility::to_string(HIT_RATE, "%.2f%%") +
                    " (Hits: " + std::to_string(CACHE.cache_hits()) +
                    " / Accesses: " + std::to_string(CACHE.cache_accesses()) +
                    ")",
                m_option.output.verbose >= option::verbose::Outer);
        }
        Status<T_Variable, T_Expression> status(this);
        named_solution.set_termination_status(
            TerminationStatusInverseMap.at(status.termination_status));
        named_solution.set_is_proven_infeasible(status.is_proven_infeasible());
        Result<T_Variable, T_Expression> result(  //
            named_solution, status, m_global_state.feasible_solution_archive);

        return result;
    }

    /*************************************************************************/
    inline void run_pdlp(void) {
        m_pdlp_controller.setup(m_model_ptr,         //
                                &m_global_state,     //
                                m_current_solution,  //
                                m_time_keeper,       //
                                m_check_interrupt,   //
                                m_callback,          //
                                m_option);
        m_pdlp_controller.run();
    }

    /*************************************************************************/
    inline void run_cdcl(void) {
        m_cdcl_controller.setup(m_model_ptr,         //
                                &m_global_state,     //
                                m_current_solution,  //
                                m_time_keeper,       //
                                m_check_interrupt,   //
                                m_callback,          //
                                m_option);
        m_cdcl_controller.run();
        m_current_solution = m_global_state.incumbent_holder
                                 .global_augmented_incumbent_sparse_solution();
    }

    /*************************************************************************/
    inline void run_lagrange_dual(void) {
        m_lagrange_dual_controller.setup(m_model_ptr,         //
                                         &m_global_state,     //
                                         m_current_solution,  //
                                         m_time_keeper,       //
                                         m_check_interrupt,   //
                                         m_callback,          //
                                         m_option);
        m_lagrange_dual_controller.run();
        m_current_solution = m_global_state.incumbent_holder
                                 .global_augmented_incumbent_sparse_solution();
    }

    /*************************************************************************/
    inline void run_local_search(void) {
        m_local_search_controller.setup(m_model_ptr,         //
                                        &m_global_state,     //
                                        m_current_solution,  //
                                        m_time_keeper,       //
                                        m_check_interrupt,   //
                                        m_callback,          //
                                        m_option);
        m_local_search_controller.run();
        m_current_solution = m_global_state.incumbent_holder
                                 .global_augmented_incumbent_sparse_solution();
    }

    /*************************************************************************/
    inline void run_tabu_search(void) {
        m_tabu_search_controller.setup(m_model_ptr,         //
                                       &m_global_state,     //
                                       m_current_solution,  //
                                       m_time_keeper,       //
                                       m_check_interrupt,   //
                                       m_callback,          //
                                       m_option);
        m_tabu_search_controller.run();
        m_current_solution = m_global_state.incumbent_holder
                                 .global_augmented_incumbent_sparse_solution();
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
    inline void set_check_interrupt(
        const std::optional<std::function<bool(void)>>& a_CHECK_INTERRUPT) {
        m_check_interrupt = a_CHECK_INTERRUPT;
    }

    /*************************************************************************/
    inline void clear_check_interrupt(void) {
        m_check_interrupt.reset();
    }

    /*************************************************************************/
    inline void set_callback(
        const std::function<
            void(solver::GlobalState<T_Variable, T_Expression>*)>& a_CALLBACK) {
        m_callback = a_CALLBACK;
    }

    /*************************************************************************/
    inline void clear_callback(void) {
        m_callback = [](auto) {};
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
                std::min(m_option.parallel.number_of_threads_preprocess,
                         max_number_of_threads);
        }

        if (m_option.parallel.number_of_threads_move_evaluation <= 0) {
            m_option.parallel.number_of_threads_move_evaluation =
                max_number_of_threads;
        } else {
            m_option.parallel.number_of_threads_move_evaluation =
                std::min(m_option.parallel.number_of_threads_move_evaluation,
                         max_number_of_threads);
        }

        if (m_option.parallel.number_of_threads_cdcl <= 0) {
            m_option.parallel.number_of_threads_cdcl = max_number_of_threads;
        } else {
            m_option.parallel.number_of_threads_cdcl =
                std::min(m_option.parallel.number_of_threads_cdcl,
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
         */
        m_global_state.minimal_progress_tracker.update_running_status(
            "Preprocess", m_time_keeper,
            m_option.output.verbose == option::verbose::Minimal);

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
            m_model_ptr->printer().print_size_summary();
            utility::print_single_line(true);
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
         * Compute the initial dual bound by naive method.
         */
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
         * If preprocessing proved the problem infeasible, skip optimization.
         */
        if (m_global_state.is_proven_infeasible()) {
            utility::print_message(
                "Preprocessing proved infeasibility. Skipping remaining "
                "phases.",
                m_option.output.verbose >= option::verbose::Outer);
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
         * Solve relaxed LP to obtain a dual bound (Optional).
         */
        if (m_option.pdlp.is_enabled) {
            m_global_state.minimal_progress_tracker.update_running_status(
                "PDLP", m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal);
            PROFILE("pdlp") {
                this->run_pdlp();
            }
            m_global_state.minimal_progress_tracker.check_and_print(
                "PDLP", m_model_ptr, &m_global_state, m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal, true);
        }

        /**
         * If PDLP proved the LP relaxation infeasible or terminated early, skip
         * remaining phases.
         */
        if (m_global_state.is_proven_infeasible() ||
            m_global_state.termination_status != TerminationStatus::UNKNOWN) {
            utility::print_message(
                "PDLP terminated early. Skipping remaining phases.",
                m_option.output.verbose >= option::verbose::Outer);
            return this->postprocess();
        }

        /**
         * Solve using CDCL to find a feasible solution (Optional).
         */
        if (m_option.cdcl.is_enabled) {
            m_global_state.minimal_progress_tracker.update_running_status(
                "CDCL", m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal);
            PROFILE("cdcl") {
                this->run_cdcl();
            }
            m_global_state.minimal_progress_tracker.check_and_print(
                "CDCL", m_model_ptr, &m_global_state, m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal, true);
        }

        /**
         * If CDCL proved the problem infeasible or terminated early, skip
         * remaining phases.
         */
        if (m_global_state.is_proven_infeasible() ||
            m_global_state.termination_status != TerminationStatus::UNKNOWN) {
            utility::print_message(
                "CDCL terminated early. Skipping remaining phases.",
                m_option.output.verbose >= option::verbose::Outer);
            return this->postprocess();
        }

        /**
         * Solve Lagrange dual to obtain a better initial solution (Optional).
         */
        if (m_option.lagrange_dual.is_enabled) {
            m_global_state.minimal_progress_tracker.update_running_status(
                "LagrangeDual", m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal);
            PROFILE("lagrange_dual") {
                this->run_lagrange_dual();
            }
            m_global_state.minimal_progress_tracker.check_and_print(
                "LagrangeDual", m_model_ptr, &m_global_state, m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal, true);
        }

        /**
         * If Lagrange dual terminated early, skip remaining phases.
         */
        if (m_global_state.termination_status != TerminationStatus::UNKNOWN) {
            utility::print_message(
                "Lagrange dual terminated early. Skipping remaining phases.",
                m_option.output.verbose >= option::verbose::Outer);
            auto result = this->postprocess();
            utility::profiler::set_active_profiler(nullptr);
            return result;
        }

        /**
         * Run a local search to improve the initial solution (optional).
         */
        if (m_option.local_search.is_enabled) {
            m_global_state.minimal_progress_tracker.update_running_status(
                "LocalSearch", m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal);
            PROFILE("local_search") {
                this->run_local_search();
            }
            m_global_state.minimal_progress_tracker.check_and_print(
                "LocalSearch", m_model_ptr, &m_global_state, m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal, true);
        }

        /**
         * If local search terminated early, skip remaining phases.
         */
        if (m_global_state.termination_status != TerminationStatus::UNKNOWN) {
            utility::print_message(
                "Local search terminated early. Skipping remaining phases.",
                m_option.output.verbose >= option::verbose::Outer);
            auto result = this->postprocess();
            utility::profiler::set_active_profiler(nullptr);
            return result;
        }

        /**
         * Run tabu searches to find better solutions.
         */
        m_global_state.minimal_progress_tracker.update_running_status(
            "TabuSearch", m_time_keeper,
            m_option.output.verbose == option::verbose::Minimal);
        PROFILE("tabu_search") {
            this->run_tabu_search();
        }

        /**
         * Postprocessing; create the result object.
         */
        return this->postprocess();
    }

    /*************************************************************************/
    inline void solve_without_postprocess(void) {
        /**
         * Preprocessing; setup the model and the solver.
         */
        PROFILE("preprocess") {
            this->preprocess();
        }

        /**
         * If preprocessing proved the problem infeasible, skip optimization.
         */
        if (m_global_state.is_proven_infeasible()) {
            utility::print_message(
                "Preprocessing proved infeasibility. Skipping remaining "
                "phases.",
                m_option.output.verbose >= option::verbose::Outer);
            return;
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
         * Solve relaxed LP to obtain a dual bound (Optional).
         */
        if (m_option.pdlp.is_enabled) {
            m_global_state.minimal_progress_tracker.update_running_status(
                "PDLP", m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal);
            PROFILE("pdlp") {
                this->run_pdlp();
            }
            m_global_state.minimal_progress_tracker.check_and_print(
                "PDLP", m_model_ptr, &m_global_state, m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal, true);
        }

        /**
         * If PDLP proved the LP relaxation infeasible, skip remaining phases.
         */
        if (m_global_state.is_proven_infeasible()) {
            m_global_state.minimal_progress_tracker.clear_running_status(
                m_option.output.verbose == option::verbose::Minimal);
            utility::print_message(
                "PDLP proved infeasibility. Skipping remaining phases.",
                m_option.output.verbose >= option::verbose::Outer);
            return;
        }

        /**
         * Solve using CDCL to find a feasible solution (Optional).
         */
        if (m_option.cdcl.is_enabled) {
            m_global_state.minimal_progress_tracker.update_running_status(
                "CDCL", m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal);
            PROFILE("cdcl") {
                this->run_cdcl();
            }
            m_global_state.minimal_progress_tracker.check_and_print(
                "CDCL", m_model_ptr, &m_global_state, m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal, true);
        }

        /**
         * If CDCL proved the problem infeasible, skip remaining phases.
         */
        if (m_global_state.is_proven_infeasible()) {
            m_global_state.minimal_progress_tracker.clear_running_status(
                m_option.output.verbose == option::verbose::Minimal);
            utility::print_message(
                "CDCL proved infeasibility. Skipping remaining phases.",
                m_option.output.verbose >= option::verbose::Outer);
            return;
        }

        /**
         * Solve Lagrange dual to obtain a better initial solution (Optional).
         */
        if (m_option.lagrange_dual.is_enabled) {
            m_global_state.minimal_progress_tracker.update_running_status(
                "LagrangeDual", m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal);
            PROFILE("lagrange_dual") {
                this->run_lagrange_dual();
            }
            m_global_state.minimal_progress_tracker.check_and_print(
                "LagrangeDual", m_model_ptr, &m_global_state, m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal, true);
        }

        /**
         * If Lagrange dual terminated early, skip remaining phases.
         */
        if (m_global_state.termination_status != TerminationStatus::UNKNOWN) {
            m_global_state.minimal_progress_tracker.clear_running_status(
                m_option.output.verbose == option::verbose::Minimal);
            utility::print_message(
                "Lagrange dual terminated early. Skipping remaining phases.",
                m_option.output.verbose >= option::verbose::Outer);
            return;
        }

        /**
         * Run a local search to improve the initial solution (optional).
         */
        if (m_option.local_search.is_enabled) {
            m_global_state.minimal_progress_tracker.update_running_status(
                "LocalSearch", m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal);
            PROFILE("local_search") {
                this->run_local_search();
            }
            m_global_state.minimal_progress_tracker.check_and_print(
                "LocalSearch", m_model_ptr, &m_global_state, m_time_keeper,
                m_option.output.verbose == option::verbose::Minimal, true);
        }

        /**
         * If local search terminated early, skip remaining phases.
         */
        if (m_global_state.termination_status != TerminationStatus::UNKNOWN) {
            m_global_state.minimal_progress_tracker.clear_running_status(
                m_option.output.verbose == option::verbose::Minimal);
            utility::print_message(
                "Local search terminated early. Skipping remaining phases.",
                m_option.output.verbose >= option::verbose::Outer);
            return;
        }

        /**
         * Run tabu searches to find better solutions.
         */
        m_global_state.minimal_progress_tracker.update_running_status(
            "TabuSearch", m_time_keeper,
            m_option.output.verbose == option::verbose::Minimal);
        PROFILE("tabu_search") {
            this->run_tabu_search();
        }

        m_global_state.minimal_progress_tracker.stop_spinner();
        m_global_state.minimal_progress_tracker.clear_running_status(
            m_option.output.verbose == option::verbose::Minimal);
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
    inline const solution::DenseSolution<T_Variable, T_Expression>&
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

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
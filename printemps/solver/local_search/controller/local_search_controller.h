/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_LOCAL_SEARCH_CONTROLLER_LOCAL_SEARCH_CONTROLLER_H__
#define PRINTEMPS_SOLVER_LOCAL_SEARCH_CONTROLLER_LOCAL_SEARCH_CONTROLLER_H__

#include "../../global_state.h"
#include "../../solver_utility.h"
#include "../core/local_search_core.h"
#include "local_search_controller_result.h"

namespace printemps::solver::local_search::controller {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class LocalSearchController {
   private:
    model::Model<T_Variable, T_Expression>*            m_model_ptr;
    GlobalState<T_Variable, T_Expression>*             m_global_state_ptr;
    solution::SparseSolution<T_Variable, T_Expression> m_initial_solution;
    utility::TimeKeeper                                m_time_keeper;
    std::optional<std::function<bool()>>               m_check_interrupt;
    std::function<void(solver::GlobalState<T_Variable, T_Expression>*)>
        m_callback;

    option::Option m_option;

    LocalSearchControllerResult m_result;

   public:
    /*************************************************************************/
    LocalSearchController(void) {
        this->initialize();
    }

    /*************************************************************************/
    LocalSearchController(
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
                "Local search was skipped because the problem has already "
                "been solved.",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_interrupted_skip_condition(
        const bool a_IS_ENABLED_PRINT) {
        if (this->check_interrupt()) {
            utility::print_message(  //
                "Local search was skipped because of interruption.",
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
                "Local search was skipped because of time-over (" +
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
                "Local search was skipped because of feasible objective "
                "reaches the target limit.",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool run(void) {
        const double TOTAL_ELAPSED_TIME = this->m_time_keeper.clock();

        /**
         * Skip local search if already solved.
         */
        if (this->satisfy_solved_skip_condition(this->m_option.output.verbose >=
                                                option::verbose::Outer)) {
            m_result.initialize();
            return false;
        }

        /**
         * Skip local search if interrupted.
         */
        if (this->satisfy_interrupted_skip_condition(
                this->m_option.output.verbose >= option::verbose::Outer)) {
            m_result.initialize();
            return false;
        }

        /**
         * Skip local search if the time is over.
         */
        if (this->satisfy_time_over_skip_condition(
                TOTAL_ELAPSED_TIME,
                this->m_option.output.verbose >= option::verbose::Outer)) {
            m_result.initialize();
            return false;
        }

        /**
         * Skip local search if the objective value of the feasible
         * incumbent reaches the target value.
         */
        if (this->satisfy_reach_target_skip_condition(  //
                this->m_option.output.verbose >= option::verbose::Outer)) {
            m_result.initialize();
            return false;
        }

        /**
         * Prepare an option object for local search.
         */
        option::Option option = this->m_option;

        /**
         * Run the local search.
         */
        core::LocalSearchCore<T_Variable, T_Expression> local_search(
            this->m_model_ptr,         //
            this->m_global_state_ptr,  //
            this->m_initial_solution,  //
            this->m_check_interrupt,   //
            option);

        local_search.run(TOTAL_ELAPSED_TIME);

        auto local_search_result = local_search.result();

        /**
         * Update the feasible solutions archive.
         */
        if (m_option.output.is_enabled_store_feasible_solutions) {
            m_global_state_ptr->update_feasible_solution_archive(
                local_search.feasible_solutions());
        }

        /**
         * Update the incumbent solutions archive.
         */
        m_global_state_ptr->update_incumbent_solution_archive_and_search_tree(
            local_search.incumbent_solutions());

        /**
         * Store the result.
         */
        m_result = LocalSearchControllerResult(local_search_result);

        /**
         * Propagate termination status to GlobalState.
         */
        if (local_search_result.termination_status ==
            core::LocalSearchCoreTerminationStatus::INTERRUPTION) {
            this->m_global_state_ptr->termination_status =
                TerminationStatus::INTERRUPTION;
        } else if (local_search_result.termination_status ==
                   core::LocalSearchCoreTerminationStatus::OPTIMAL) {
            this->m_global_state_ptr->termination_status =
                TerminationStatus::OPTIMAL;
        } else if (local_search_result.termination_status ==
                   core::LocalSearchCoreTerminationStatus::REACH_TARGET) {
            this->m_global_state_ptr->termination_status =
                TerminationStatus::REACH_TARGET;
        } else if (local_search_result.termination_status ==
                       core::LocalSearchCoreTerminationStatus::TIME_OVER &&
                   this->m_option.general.time_max >= 0 &&
                   this->m_time_keeper.clock() >
                       this->m_option.general.time_max) {
            this->m_global_state_ptr->termination_status =
                TerminationStatus::TIME_OVER;
        }

        /**
         * Print the search summary.
         */
        utility::print_message(
            "Local search finished (Reason: " +
                core::LocalSearchCoreTerminationStatusInverseMap.at(
                    local_search_result.termination_status) +
                ").",
            this->m_option.output.verbose >= option::verbose::Outer);

        m_time_keeper.clock();
        solver::print_total_elapsed_time(
            m_time_keeper, m_option.general.time_max,
            m_option.output.verbose >= option::verbose::Outer);

        solver::print_memory_usage(m_option.output.verbose >=
                                   option::verbose::Outer);

        m_global_state_ptr->print_incumbent_summary(m_option.output.verbose >=
                                                    option::verbose::Outer);

        m_global_state_ptr->print_dual_bound(m_option.output.verbose >=
                                             option::verbose::Outer);

        /**
         * Run the call-back function if specified.
         */
        this->m_callback(this->m_global_state_ptr);
        return true;
    }

    /*************************************************************************/
    inline const LocalSearchControllerResult& result(void) const {
        return m_result;
    }
};
}  // namespace printemps::solver::local_search::controller

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_PDLP_CONTROLLER_PDLP_CONTROLLER_H__
#define PRINTEMPS_SOLVER_PDLP_CONTROLLER_PDLP_CONTROLLER_H__

#include "../../global_state.h"
#include "../../solver_utility.h"
#include "../core/pdlp_core.h"
#include "pdlp_controller_result.h"

namespace printemps::solver::pdlp::controller {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class PDLPController {
   private:
    model::Model<T_Variable, T_Expression>*            m_model_ptr;
    GlobalState<T_Variable, T_Expression>*             m_global_state_ptr;
    solution::SparseSolution<T_Variable, T_Expression> m_initial_solution;
    utility::TimeKeeper                                m_time_keeper;
    std::optional<std::function<bool()>>               m_check_interrupt;
    std::function<void(solver::GlobalState<T_Variable, T_Expression>*)>
        m_callback;

    option::Option m_option;

    PDLPControllerResult m_result;

   public:
    /*************************************************************************/
    PDLPController(void) {
        this->initialize();
    }

    /*************************************************************************/
    PDLPController(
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
                "PDLP was skipped because the problem has already been solved.",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool has_mutable_integer_variable(void) const {
        for (const auto* variable_ptr :
             this->m_model_ptr->reference()
                 .variable_type.integer_variable_ptrs) {
            if (!variable_ptr->is_fixed()) {
                return true;
            }
        }
        for (const auto* variable_ptr :
             this->m_model_ptr->reference()
                 .variable_type.dependent_integer_variable_ptrs) {
            if (!variable_ptr->is_fixed()) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_target_skip_condition(const bool a_IS_ENABLED_PRINT) {
        if (this->m_option.pdlp.target == option::pdlp_target::Binary &&
            this->has_mutable_integer_variable()) {
            utility::print_warning(
                "PDLP was skipped because pdlp.target is Binary and the "
                "problem includes integer variables.",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_not_applicable_skip_condition(
        const matrix_model::MatrixModel& a_LP_INSTANCE,
        const bool                       a_IS_ENABLED_PRINT) {
        if (this->satisfy_target_skip_condition(a_IS_ENABLED_PRINT)) {
            return true;
        }
        if (a_LP_INSTANCE.number_of_variables <= 1 ||
            a_LP_INSTANCE.number_of_constraints <= 1) {
            utility::print_warning(
                "PDLP was skipped because the problem does not make sense.",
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
                "PDLP was skipped because of interruption.",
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
                "PDLP was skipped because of time-over (" +
                    utility::to_string(a_TOTAL_ELAPSED_TIME, "%.3f") + "sec).",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool run(void) {
        const double TOTAL_ELAPSED_TIME = this->m_time_keeper.clock();
        /**
         * Skip PDLP if the problem has already been solved.
         */
        if (this->satisfy_solved_skip_condition(  //
                this->m_option.output.verbose >= option::verbose::Outer)) {
            m_result.initialize();
            return false;
        }

        /**
         * Skip PDLP if interrupted.
         */
        if (this->satisfy_interrupted_skip_condition(
                this->m_option.output.verbose >= option::verbose::Outer)) {
            m_result.initialize();
            return false;
        }

        /**
         * Skip PDLP if the time is over.
         */
        if (this->satisfy_time_over_skip_condition(
                TOTAL_ELAPSED_TIME,
                this->m_option.output.verbose >= option::verbose::Outer)) {
            m_result.initialize();
            return false;
        }

        /**
         * Skip PDLP if the problem does not match pdlp.target.
         */
        if (this->satisfy_target_skip_condition(this->m_option.output.verbose >=
                                                option::verbose::Outer)) {
            m_result.initialize();
            return false;
        }

        /**
         * Prepare an option object for PDLP.
         */
        option::Option option = this->m_option;

        /**
         * Run the PDLP
         */
        m_model_ptr->initial_solution_handler().import_solution(
            m_initial_solution, true);
        m_model_ptr->updater().update();
        auto instance = m_model_ptr->matrix_model_handler().export_matrix_model(
            false, false);

        /**
         * Skip PDLP if the problem does not make sense.
         */
        if (this->satisfy_not_applicable_skip_condition(
                instance,
                this->m_option.output.verbose >= option::verbose::Outer)) {
            m_result.initialize();
            return false;
        }

        instance.scaling(m_option.pdlp.number_of_ruiz_scaling,
                         m_option.pdlp.is_enabled_pock_chambolle_scaling);

        pdlp::core::PDLPCore pdlp_core(&instance, m_check_interrupt, option);
        pdlp_core.run(TOTAL_ELAPSED_TIME);

        auto pdlp_result = pdlp_core.result();
        pdlp_result.scaling(instance.constraint_coefficients.row_scaler,
                            instance.constraint_coefficients.column_scaler);

        /**
         * Store the result.
         */
        m_result = PDLPControllerResult(pdlp_result);

        /**
         * If the LP relaxation is proven infeasible, the original integer
         * problem is also mathematically infeasible.
         */
        if (pdlp_result.termination_status ==
            core::PDLPCoreTerminationStatus::INFEASIBLE) {
            this->m_global_state_ptr->termination_status =
                TerminationStatus::INFEASIBLE;
        }

        /**
         * Update the dual bound.
         */
        if (m_result.core.dual.relative_violation_norm <
            m_option.pdlp.tolerance) {
            const auto DUAL_BOUND = m_model_ptr->is_minimization()
                                        ? m_result.core.dual.objective
                                        : -m_result.core.dual.objective;
            m_global_state_ptr->incumbent_holder.try_update_dual_bound(
                DUAL_BOUND);
        }

        /**
         * Print the search summary.
         */
        utility::print_message(
            "PDLP finished (Reason: " +
                core::PDLPCoreTerminationStatusInverseMap.at(
                    pdlp_result.termination_status) +
                ").",
            this->m_option.output.verbose >= option::verbose::Outer);

        m_time_keeper.clock();
        solver::print_total_elapsed_time(
            m_time_keeper, m_option.general.time_max,
            m_option.output.verbose >= option::verbose::Outer);

        solver::print_memory_usage(m_option.output.verbose >=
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
    inline const PDLPControllerResult& result(void) const {
        return m_result;
    }
};
}  // namespace printemps::solver::pdlp::controller

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

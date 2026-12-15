/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_LAGRANGE_DUAL_CONTROLLER_LAGRANGE_DUAL_CONTROLLER_H__
#define PRINTEMPS_SOLVER_LAGRANGE_DUAL_CONTROLLER_LAGRANGE_DUAL_CONTROLLER_H__

#include "../../global_state.h"
#include "../../solver_utility.h"
#include "../core/lagrange_dual_core.h"
#include "lagrange_dual_controller_result.h"

namespace printemps::solver::lagrange_dual::controller {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class LagrangeDualController {
   private:
    model::Model<T_Variable, T_Expression>*            m_model_ptr;
    GlobalState<T_Variable, T_Expression>*             m_global_state_ptr;
    solution::SparseSolution<T_Variable, T_Expression> m_initial_solution;
    utility::TimeKeeper                                m_time_keeper;
    std::optional<std::function<bool()>>               m_check_interrupt;
    std::function<void(solver::GlobalState<T_Variable, T_Expression>*)>
        m_callback;

    option::Option m_option;

    LagrangeDualControllerResult m_result;

    /*************************************************************************/
    inline void import_and_update_model(const std::vector<int>& a_PRIMAL) {
        this->m_model_ptr->matrix_model_handler().import_solution(a_PRIMAL);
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
        this->m_model_ptr->updater().update();
    }

   public:
    /*************************************************************************/
    LagrangeDualController(void) {
        this->initialize();
    }

    /*************************************************************************/
    LagrangeDualController(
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
                "Lagrange dual was skipped because the problem has already "
                "been solved.",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_not_applicable_skip_condition(
        const bool a_IS_ENABLED_PRINT) {
        bool has_integer_variable = false;
        for (const auto* variable_ptr :
             this->m_model_ptr->reference()
                 .variable_type.integer_variable_ptrs) {
            if (!variable_ptr->is_fixed()) {
                has_integer_variable = true;
                break;
            }
        }
        if (!has_integer_variable) {
            for (const auto* variable_ptr :
                 this->m_model_ptr->reference()
                     .variable_type.dependent_integer_variable_ptrs) {
                if (!variable_ptr->is_fixed()) {
                    has_integer_variable = true;
                    break;
                }
            }
        }

        if (has_integer_variable) {
            utility::print_warning(
                "Lagrange dual was skipped because it is not applicable to "
                "problems which include integer variables.",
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
                "Lagrange dual was skipped because of interruption.",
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
                "Lagrange dual was skipped because of time-over (" +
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
                "Lagrange dual was skipped because of feasible objective "
                "reaches the target limit.",
                a_IS_ENABLED_PRINT);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool run(void) {
        const double TOTAL_ELAPSED_TIME = this->m_time_keeper.clock();
        const bool   IS_ENABLED_PRINT =
            this->m_option.output.verbose >= option::verbose::Outer;

        /**
         * Skip Lagrange dual if the problem has already been solved.
         */
        if (this->satisfy_solved_skip_condition(IS_ENABLED_PRINT)) {
            m_result.initialize();
            return false;
        }

        /**
         * Skip Lagrange dual if it is not applicable.
         */
        if (this->satisfy_not_applicable_skip_condition(IS_ENABLED_PRINT)) {
            m_result.initialize();
            return false;
        }

        /**
         * Skip Lagrange dual if interrupted.
         */
        if (this->satisfy_interrupted_skip_condition(IS_ENABLED_PRINT)) {
            m_result.initialize();
            return false;
        }

        /**
         * Skip Lagrange dual if the time is over.
         */
        if (this->satisfy_time_over_skip_condition(TOTAL_ELAPSED_TIME,
                                                   IS_ENABLED_PRINT)) {
            m_result.initialize();
            return false;
        }

        /**
         * Skip Lagrange dual if the objective value of the feasible
         * incumbent reaches the target value.
         */
        if (this->satisfy_reach_target_skip_condition(IS_ENABLED_PRINT)) {
            m_result.initialize();
            return false;
        }

        /**
         * Reset local state and import initial solution.
         */
        m_global_state_ptr->incumbent_holder.reset_local_augmented_incumbent();
        m_global_state_ptr->memory.reset_local_last_update_iterations();

        m_model_ptr->initial_solution_handler().import_solution(
            m_initial_solution, true);
        m_model_ptr->updater()
            .update_dependent_variables_and_disabled_constraints();
        m_model_ptr->updater().update();

        const auto INITIAL_SCORE = m_model_ptr->evaluator().evaluate({});
        m_global_state_ptr->incumbent_holder.try_update_incumbent(
            m_model_ptr, INITIAL_SCORE);

        /**
         * Export flat MatrixModel keeping Selection constraints in the primal
         * subproblem (a_INCLUDE_SELECTION_CONSTRAINTS = false).
         */
        matrix_model::MatrixModel instance;
        PROFILE("export_matrix_model") {
            instance = m_model_ptr->matrix_model_handler().export_matrix_model(
                false, true, false);
        }

        /**
         * Prepare an option object for lagrange dual search.
         */
        option::Option option = this->m_option;

        /**
         * Run the lagrange dual search.
         */
        core::LagrangeDualCore lagrange_dual(&instance, this->m_check_interrupt,
                                             option);
        lagrange_dual.set_initial_step_size(
            1.0 / std::max(1, m_model_ptr->reference().number_of_variables()));
        lagrange_dual.set_global_penalty_coefficient(
            m_model_ptr->global_penalty_coefficient());
        lagrange_dual.set_initial_incumbent_state(
            INITIAL_SCORE,
            m_global_state_ptr->incumbent_holder
                .global_augmented_incumbent_score(),
            m_global_state_ptr->incumbent_holder
                .local_augmented_incumbent_objective(),
            m_global_state_ptr->incumbent_holder
                .global_augmented_incumbent_objective(),
            m_global_state_ptr->incumbent_holder
                .feasible_incumbent_objective());
        lagrange_dual.set_objective_integrality(
            m_model_ptr->is_all_integer_objective_coefficients(),
            m_model_ptr->objective().constant_offset() * m_model_ptr->sign());
        PROFILE("core") {
            lagrange_dual.run(TOTAL_ELAPSED_TIME);
        }

        const auto& LAGRANGE_DUAL_RESULT = lagrange_dual.result();

        /**
         * Update the feasible solutions archive if requested.
         */
        if (m_option.output.is_enabled_store_feasible_solutions &&
            !lagrange_dual.feasible_primals().empty()) {
            std::vector<solution::SparseSolution<T_Variable, T_Expression>>
                feasible_solutions;
            feasible_solutions.reserve(lagrange_dual.feasible_primals().size());
            for (const auto& primal : lagrange_dual.feasible_primals()) {
                this->import_and_update_model(primal);
                feasible_solutions.push_back(
                    m_model_ptr->state_exporter().export_sparse_solution());
            }
            m_global_state_ptr->update_feasible_solution_archive(
                feasible_solutions);
        }

        /**
         * Materialize updated incumbents back to Model and IncumbentHolder.
         */
        if (LAGRANGE_DUAL_RESULT.has_updated_local_augmented_incumbent) {
            this->import_and_update_model(
                LAGRANGE_DUAL_RESULT.best_local_augmented_primal);
            m_global_state_ptr->incumbent_holder.try_update_incumbent(
                m_model_ptr, m_model_ptr->evaluator().evaluate({}));
        }

        if (LAGRANGE_DUAL_RESULT.has_updated_global_augmented_incumbent &&
            (!LAGRANGE_DUAL_RESULT.has_updated_local_augmented_incumbent ||
             LAGRANGE_DUAL_RESULT.best_global_augmented_primal !=
                 LAGRANGE_DUAL_RESULT.best_local_augmented_primal)) {
            this->import_and_update_model(
                LAGRANGE_DUAL_RESULT.best_global_augmented_primal);
            m_global_state_ptr->incumbent_holder.try_update_incumbent(
                m_model_ptr, m_model_ptr->evaluator().evaluate({}));
        }

        if (LAGRANGE_DUAL_RESULT.has_updated_feasible_incumbent &&
            (!LAGRANGE_DUAL_RESULT.has_updated_global_augmented_incumbent ||
             LAGRANGE_DUAL_RESULT.best_feasible_primal !=
                 LAGRANGE_DUAL_RESULT.best_global_augmented_primal)) {
            this->import_and_update_model(
                LAGRANGE_DUAL_RESULT.best_feasible_primal);
            m_global_state_ptr->incumbent_holder.try_update_incumbent(
                m_model_ptr, m_model_ptr->evaluator().evaluate({}));
        }

        if (LAGRANGE_DUAL_RESULT.total_update_status &  //
            solution::IncumbentHolderConstant::
                STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE) {
            m_global_state_ptr
                ->update_incumbent_solution_archive_and_search_tree(
                    {m_global_state_ptr->incumbent_holder
                         .global_augmented_incumbent_sparse_solution()});
        }

        /**
         * Write back the best Lagrangian reduced costs to Model variables for
         * downstream Tabu Search guidance.
         */
        for (auto* variable_ptr :
             m_model_ptr->reference().variable.variable_ptrs) {
            variable_ptr->set_lagrangian_coefficient(0.0);
        }
        if (LAGRANGE_DUAL_RESULT.number_of_iterations > 0 &&
            static_cast<int>(LAGRANGE_DUAL_RESULT.reduced_costs.size()) ==
                instance.number_of_variables) {
            for (int variable_index = 0;
                 variable_index < instance.number_of_variables;
                 variable_index++) {
                instance.variable_index_map.reverse_at(variable_index)
                    ->set_lagrangian_coefficient(
                        LAGRANGE_DUAL_RESULT.reduced_costs[variable_index]);
            }
        }

        /**
         * Store the result.
         */
        m_result = LagrangeDualControllerResult(LAGRANGE_DUAL_RESULT);

        /**
         * Update the dual bound using the best Lagrangian value found.
         */
        const auto DUAL_BOUND = m_result.core.lagrangian;
        if (DUAL_BOUND > -HUGE_VALF) {
            this->m_global_state_ptr->incumbent_holder.try_update_dual_bound(
                this->m_model_ptr->is_minimization() ? DUAL_BOUND
                                                     : -DUAL_BOUND);
        }

        /**
         * Propagate termination status to GlobalState.
         */
        if (LAGRANGE_DUAL_RESULT.termination_status ==
            core::LagrangeDualCoreTerminationStatus::INTERRUPTION) {
            this->m_global_state_ptr->termination_status =
                TerminationStatus::INTERRUPTION;
        } else if (LAGRANGE_DUAL_RESULT.termination_status ==
                   core::LagrangeDualCoreTerminationStatus::OPTIMAL) {
            this->m_global_state_ptr->termination_status =
                TerminationStatus::OPTIMAL;
        } else if (LAGRANGE_DUAL_RESULT.termination_status ==
                   core::LagrangeDualCoreTerminationStatus::REACH_TARGET) {
            this->m_global_state_ptr->termination_status =
                TerminationStatus::REACH_TARGET;
        } else if (LAGRANGE_DUAL_RESULT.termination_status ==
                       core::LagrangeDualCoreTerminationStatus::TIME_OVER &&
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
            "Lagrange dual finished (Reason: " +
                core::LagrangeDualCoreTerminationStatusInverseMap.at(
                    LAGRANGE_DUAL_RESULT.termination_status) +
                ").",
            IS_ENABLED_PRINT);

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
        return true;
    }

    /*************************************************************************/
    inline const LagrangeDualControllerResult& result(void) const {
        return m_result;
    }
};
}  // namespace printemps::solver::lagrange_dual::controller

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MODEL_HANDLER_UPDATER_H__
#define PRINTEMPS_MODEL_HANDLER_UPDATER_H__

namespace printemps::model_handler {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Updater {
   private:
    model::Model<T_Variable, T_Expression>* m_model_ptr;

   public:
    /*************************************************************************/
    Updater(void) {
        this->initialize();
    }

    /*************************************************************************/
    Updater(model::Model<T_Variable, T_Expression>* a_model_ptr) {
        this->setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) noexcept {
        m_model_ptr = nullptr;
    }

    /*************************************************************************/
    inline void setup(
        model::Model<T_Variable, T_Expression>* a_model_ptr) noexcept {
        this->initialize();
        m_model_ptr = a_model_ptr;
    }

    /*************************************************************************/
    inline void update(void) {
        /**
         * Update in order of expressions -> dependent variables -> objective,
         * constraints.
         */
        auto& model = *m_model_ptr;
        for (auto&& proxy : model.expression_proxies()) {
            for (auto&& expression : proxy.flat_indexed_expressions()) {
                expression.update();
            }
        }

        for (auto&& variable_ptr :
             model.reference().variable_type.dependent_integer_variable_ptrs) {
            variable_ptr->update();
        }

        for (auto&& variable_ptr :
             model.reference().variable_type.dependent_binary_variable_ptrs) {
            variable_ptr->update();
        }

        if (!model.reference().constraint.enabled_constraint_ptrs.empty() ||
            !model.reference().constraint.disabled_constraint_ptrs.empty()) {
            for (auto&& constraint_ptr :
                 model.reference().constraint.enabled_constraint_ptrs) {
                constraint_ptr->update();
            }
        } else {
            for (auto&& proxy : model.constraint_proxies()) {
                for (auto&& constraint : proxy.flat_indexed_constraints()) {
                    constraint.update();
                }
            }
        }

        if (model.is_defined_objective()) {
            model.objective().update();
        }

        this->update_violative_constraint_ptrs_and_feasibility();
        model.neighborhood().refresh_all_moves();
    }

    /*************************************************************************/
    inline void update(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE) {
        /**
         * Update in order of objective, constraints, and variables.
         * Note that this method DOES NOT update disabled constraints and
         * dependent variables/expressions. If the consistent solution is
         * required, update_dependent_variables_and_disabled_constraints()
         * is called before obtaining solution (e.g. incumbent update).
         */
        auto& model = *m_model_ptr;
        if (model.is_defined_objective()) {
            model.objective().update(a_MOVE);
        }

        for (const auto& alteration : a_MOVE.general.alterations) {
            const auto* VARIABLE_PTR = alteration.first;
            const auto  VALUE_DIFFERENCE =
                alteration.second - VARIABLE_PTR->value();
            if (VALUE_DIFFERENCE == 0) {
                continue;
            }
            if (VARIABLE_PTR->is_all_one_constraint_coefficients()) {
                for (const auto& sensitivity :
                     VARIABLE_PTR->constraint_sensitivities()) {
                    sensitivity.first->update_by_difference(VALUE_DIFFERENCE);
                }
            } else {
                for (const auto& sensitivity :
                     VARIABLE_PTR->constraint_sensitivities()) {
                    sensitivity.first->update_by_difference(sensitivity.second *
                                                            VALUE_DIFFERENCE);
                }
            }
        }

        for (auto* expression_ptr : model.enabled_expression_ptrs()) {
            expression_ptr->update(a_MOVE);
        }

        for (auto&& alteration : a_MOVE.general.alterations) {
            alteration.first->set_value_if_mutable(alteration.second);
        }

        if (a_MOVE.type == neighborhood::MoveType::Selection) {
            a_MOVE.general.alterations[1].first->select();
        }

        this->update_violative_constraint_ptrs_and_feasibility(a_MOVE);
        model.neighborhood().notify_move_applied(a_MOVE);
    }

    /*************************************************************************/
    inline void update_fast(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE,
        const double a_OBJECTIVE, const bool a_IS_FEASIBLE,
        const bool a_IS_OFF_SCREENING) {
        auto& model = *m_model_ptr;
        if (model.is_defined_objective()) {
            model.objective().set_value(a_OBJECTIVE * model.sign());
        }

        for (const auto& alteration : a_MOVE.general.alterations) {
            const auto* VARIABLE_PTR = alteration.first;
            const auto  VALUE_DIFFERENCE =
                alteration.second - VARIABLE_PTR->value();
            if (VALUE_DIFFERENCE == 0) {
                continue;
            }
            if (VARIABLE_PTR->is_all_one_constraint_coefficients()) {
                for (const auto& sensitivity :
                     VARIABLE_PTR->constraint_sensitivities()) {
                    sensitivity.first->update_by_difference(VALUE_DIFFERENCE);
                }
            } else {
                for (const auto& sensitivity :
                     VARIABLE_PTR->constraint_sensitivities()) {
                    sensitivity.first->update_by_difference(sensitivity.second *
                                                            VALUE_DIFFERENCE);
                }
            }
        }

        for (auto&& alteration : a_MOVE.general.alterations) {
            alteration.first->set_value_if_mutable(alteration.second);
        }

        if (a_MOVE.type == neighborhood::MoveType::Selection) {
            a_MOVE.general.alterations[1].first->select();
        }

        if (a_IS_OFF_SCREENING) {
            model.m_previous_is_feasible = model.m_current_is_feasible;
            model.m_current_is_feasible  = a_IS_FEASIBLE;
        } else {
            this->update_violative_constraint_ptrs_and_feasibility(a_MOVE);
        }

        model.neighborhood().notify_move_applied(a_MOVE);
    }

    /*************************************************************************/
    inline void update_dependent_variables_and_disabled_constraints(void) {
        /**
         * Update in order of expressions -> dependent variables, and
         * constraints.
         */
        auto& model = *m_model_ptr;
        for (auto&& proxy : model.expression_proxies()) {
            for (auto&& expression : proxy.flat_indexed_expressions()) {
                expression.update();
            }
        }

        for (auto&& variable_ptr :
             model.reference().variable_type.dependent_integer_variable_ptrs) {
            variable_ptr->update();
        }

        for (auto&& variable_ptr :
             model.reference().variable_type.dependent_binary_variable_ptrs) {
            variable_ptr->update();
        }

        for (auto&& constraint_ptr :
             model.reference().constraint.disabled_constraint_ptrs) {
            constraint_ptr->update();
        }
    }

    /*************************************************************************/
    inline void update_variable_bounds(const double a_OBJECTIVE,
                                       const bool   a_IS_PRIMAL,
                                       const bool   a_IS_ENABLED_PRINT) {
        auto& model = *m_model_ptr;

        model_component::Constraint<T_Variable, T_Expression> constraint;
        if (model.is_minimization() == a_IS_PRIMAL) {
            constraint = model.objective().expression() <= a_OBJECTIVE;
        } else {
            constraint = model.objective().expression() >= a_OBJECTIVE;
        }

        {
            const auto RESULT =
                model.problem_size_reducer()
                    .basic()
                    .remove_redundant_constraint_with_tightening_variable_bound(
                        &constraint, a_IS_ENABLED_PRINT);

            if (RESULT.number_of_updated_variable_bounds == 0) {
                return;
            }
        }

        {
            model.problem_size_reducer()
                .basic()
                .remove_implicit_fixed_variables(a_IS_ENABLED_PRINT, false, 1);

            /**
             * If there is new fixed variable or updated variable bounds,
             * setup the variable category and the binary/integer neighborhood
             * again.
             */
            model.reference().update_variable_reference();
            auto&       neighborhood  = model.neighborhood();
            const auto& VARIABLE_TYPE = model.reference().variable_type;

            const bool IS_ENABLED_BINARY  = neighborhood.binary().is_enabled();
            const bool IS_ENABLED_INTEGER = neighborhood.integer().is_enabled();
            const bool IS_ENABLED_SELECTION =
                neighborhood.selection().is_enabled();

            neighborhood.binary().setup(VARIABLE_TYPE.binary_variable_ptrs,
                                        m_model_ptr);
            neighborhood.integer().setup(
                VARIABLE_TYPE.integer_variable_ptrs, m_model_ptr,
                static_cast<int>(neighborhood.binary().moves().size()));
            neighborhood.selection().setup(
                VARIABLE_TYPE.selection_variable_ptrs, m_model_ptr);
            neighborhood.remove_moves_on_fixed_variables();

            if (IS_ENABLED_BINARY && neighborhood.binary().moves().size() > 0) {
                neighborhood.binary().enable();
            }
            if (IS_ENABLED_INTEGER &&
                neighborhood.integer().moves().size() > 0) {
                neighborhood.integer().enable();
            }
            if (IS_ENABLED_SELECTION &&
                neighborhood.selection().moves().size() > 0) {
                neighborhood.selection().enable();
            }

            model.builder()
                .setup_positive_and_negative_coefficient_mutable_variable_ptrs(
                    false, 1);
        }
    }

    /*************************************************************************/
    inline void update_violative_constraint_ptrs_and_feasibility(void) {
        auto& model = *m_model_ptr;

        model.m_previous_is_feasible = model.m_current_is_feasible;

        const int NUMBER_OF_CONSTRAINTS =
            model.reference().constraint.constraint_ptrs.size();
        if (static_cast<int>(model.m_violative_constraint_positions.size()) !=
            NUMBER_OF_CONSTRAINTS) {
            model.m_violative_constraint_positions.assign(NUMBER_OF_CONSTRAINTS,
                                                          -1);
        } else {
            std::fill(model.m_violative_constraint_positions.begin(),
                      model.m_violative_constraint_positions.end(), -1);
        }
        model.m_number_of_violative_constraints = 0;

        model.m_current_violative_constraint_ptrs.clear();
        for (auto&& constraint_ptr :
             model.reference().constraint.enabled_constraint_ptrs) {
            if (!constraint_ptr->is_feasible()) {
                if (constraint_ptr->has_global_index()) {
                    model.m_violative_constraint_positions
                        [constraint_ptr->global_index()] =
                        model.m_current_violative_constraint_ptrs.size();
                }
                model.m_number_of_violative_constraints++;
                model.m_current_violative_constraint_ptrs.push_back(
                    constraint_ptr);
            }
        }
        model.m_current_is_feasible =
            (model.m_number_of_violative_constraints == 0);
    }

    /*************************************************************************/
    inline void update_violative_constraint_ptrs_and_feasibility(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE) {
        auto& model = *m_model_ptr;

        model.m_previous_is_feasible = model.m_current_is_feasible;

        const int NUMBER_OF_CONSTRAINTS =
            model.m_violative_constraint_positions.size();
        for (auto&& constraint_ptr : a_MOVE.general.related_constraint_ptrs) {
            if (!constraint_ptr->has_global_index()) {
                continue;
            }
            const int GLOBAL_INDEX = constraint_ptr->global_index();
            if (GLOBAL_INDEX >= NUMBER_OF_CONSTRAINTS) {
                continue;
            }
            const bool IS_FEASIBLE = constraint_ptr->is_feasible();
            const int  POSITION =
                model.m_violative_constraint_positions[GLOBAL_INDEX];

            if (IS_FEASIBLE) {
                if (POSITION >= 0) {
                    auto* const BACK_CONSTRAINT_PTR =
                        model.m_current_violative_constraint_ptrs.back();
                    model.m_current_violative_constraint_ptrs[POSITION] =
                        BACK_CONSTRAINT_PTR;
                    model.m_violative_constraint_positions
                        [BACK_CONSTRAINT_PTR->global_index()] = POSITION;
                    model.m_current_violative_constraint_ptrs.pop_back();

                    model.m_violative_constraint_positions[GLOBAL_INDEX] = -1;
                    model.m_number_of_violative_constraints--;
                }
            } else {
                if (POSITION < 0) {
                    model.m_violative_constraint_positions[GLOBAL_INDEX] =
                        model.m_current_violative_constraint_ptrs.size();
                    model.m_number_of_violative_constraints++;
                    model.m_current_violative_constraint_ptrs.push_back(
                        constraint_ptr);
                }
            }
        }
        model.m_current_is_feasible =
            (model.m_number_of_violative_constraints == 0);
    }

    /*************************************************************************/
    inline void update_variable_objective_improvabilities(void) {
        auto& model = *m_model_ptr;
        this->update_variable_objective_improvabilities(
            model.reference().variable.mutable_variable_ptrs);
    }

    /*************************************************************************/
    inline void update_variable_objective_improvabilities(
        const std::vector<model_component::Variable<T_Variable, T_Expression>*>&
            a_VARIABLE_PTRS) noexcept {
        auto& model = *m_model_ptr;

        const double SIGN = model.sign();
        for (const auto& VARIABLE_PTR : a_VARIABLE_PTRS) {
            const double COEFFICIENT =
                VARIABLE_PTR->objective_sensitivity() * SIGN;
            const bool IS_OBJECTIVE_IMPROVABLE =
                (COEFFICIENT > constant::EPSILON &&
                 VARIABLE_PTR->has_lower_bound_margin()) ||
                (COEFFICIENT < -constant::EPSILON &&
                 VARIABLE_PTR->has_upper_bound_margin());

            const bool WAS_OBJECTIVE_IMPROVABLE =
                VARIABLE_PTR->is_objective_improvable();

            if (IS_OBJECTIVE_IMPROVABLE == WAS_OBJECTIVE_IMPROVABLE) {
                continue;
            }

            VARIABLE_PTR->set_is_objective_improvable(IS_OBJECTIVE_IMPROVABLE);
            if (IS_OBJECTIVE_IMPROVABLE) {
                VARIABLE_PTR->set_objective_improvable_variable_position(
                    model.m_objective_improvable_variable_ptrs.size());
                model.m_objective_improvable_variable_ptrs.push_back(
                    VARIABLE_PTR);
            } else {
                const int POSITION =
                    VARIABLE_PTR->objective_improvable_variable_position();
                auto* const LAST_VARIABLE_PTR =
                    model.m_objective_improvable_variable_ptrs.back();
                model.m_objective_improvable_variable_ptrs[POSITION] =
                    LAST_VARIABLE_PTR;
                LAST_VARIABLE_PTR->set_objective_improvable_variable_position(
                    POSITION);
                model.m_objective_improvable_variable_ptrs.pop_back();
                VARIABLE_PTR->set_objective_improvable_variable_position(-1);
            }
        }
    }

    /*************************************************************************/
    inline void reset_variable_objective_improvabilities(void) {
        auto& model = *m_model_ptr;
        for (auto&& variable_ptr : model.m_objective_improvable_variable_ptrs) {
            variable_ptr->set_is_objective_improvable(false);
            variable_ptr->set_objective_improvable_variable_position(-1);
        }
        model.m_objective_improvable_variable_ptrs.clear();
    }

    /*************************************************************************/
    inline void register_if_feasibility_improvable_by_lower_bound(
        model_component::Variable<T_Variable, T_Expression>* a_variable_ptr) {
        if (a_variable_ptr
                ->set_is_feasibility_improvable_if_has_lower_bound_margin()) {
            m_model_ptr->m_feasibility_improvable_variable_ptrs.push_back(
                a_variable_ptr);
        }
    }

    /*************************************************************************/
    inline void register_if_feasibility_improvable_by_upper_bound(
        model_component::Variable<T_Variable, T_Expression>* a_variable_ptr) {
        if (a_variable_ptr
                ->set_is_feasibility_improvable_if_has_upper_bound_margin()) {
            m_model_ptr->m_feasibility_improvable_variable_ptrs.push_back(
                a_variable_ptr);
        }
    }

    /*************************************************************************/
    inline void update_variable_feasibility_improvabilities(void) {
        auto& model = *m_model_ptr;
        this->update_variable_feasibility_improvabilities(
            model.reference().constraint.enabled_constraint_ptrs);
    }

    /*************************************************************************/
    inline void update_variable_feasibility_improvabilities(
        const std::vector<
            model_component::Constraint<T_Variable, T_Expression>*>&
            a_CONSTRAINT_PTRS) {
        for (const auto& constraint_ptr : a_CONSTRAINT_PTRS) {
            if (constraint_ptr->is_feasible()) {
                continue;
            }

            if (!constraint_ptr->is_enabled()) {
                continue;
            }

            auto& expression = constraint_ptr->expression();

            if (constraint_ptr->constraint_value() > 0) {
                for (const auto& variable_ptr :
                     expression.positive_coefficient_mutable_variable_ptrs()) {
                    this->register_if_feasibility_improvable_by_lower_bound(
                        variable_ptr);
                }

                for (const auto& variable_ptr :
                     expression.negative_coefficient_mutable_variable_ptrs()) {
                    this->register_if_feasibility_improvable_by_upper_bound(
                        variable_ptr);
                }
            } else {
                for (const auto& variable_ptr :
                     expression.negative_coefficient_mutable_variable_ptrs()) {
                    this->register_if_feasibility_improvable_by_lower_bound(
                        variable_ptr);
                }

                for (const auto& variable_ptr :
                     expression.positive_coefficient_mutable_variable_ptrs()) {
                    this->register_if_feasibility_improvable_by_upper_bound(
                        variable_ptr);
                }
            }
        }
    }

    /*************************************************************************/
    /**
     * Note on Sparse Reset of Feasibility Improvabilities:
     * In non-feasible iterations, only a small subset of variables (typically
     * tens out of hundreds of thousands) become feasibility-improvable based on
     * the currently violated constraints. All other variables remain false.
     * Variable bound margins (m_has_lower/upper_bound_margin) are intrinsic to
     * each variable and are immediately updated whenever a variable's value
     * changes (via set_value). Thus, margins of untouched variables never
     * change during moves.
     * When a move changes constraint violations, the subsequent call to
     * update_variable_feasibility_improvabilities() scans the fresh set of
     * violated constraints and reliably tags any affected variables (including
     * those not directly touched by the move), adding them to
     * model.m_feasibility_improvable_variable_ptrs.
     * Therefore, resetting only the variables tracked in this list is strictly
     * equivalent to resetting all variables in the model, reducing the reset
     * complexity from O(V) to O(V_true) without missing any state transitions.
     */
    inline void reset_variable_feasibility_improvabilities(void) {
        auto& model = *m_model_ptr;
        for (auto&& variable_ptr :
             model.m_feasibility_improvable_variable_ptrs) {
            variable_ptr->set_is_feasibility_improvable(false);
        }
        model.m_feasibility_improvable_variable_ptrs.clear();
    }
};
}  // namespace printemps::model_handler
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

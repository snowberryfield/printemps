/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_SIZE_REDUCER_SPECIAL_PRECEDENCE_FIXED_VARIABLE_REMOVER_H__
#define PRINTEMPS_PREPROCESS_SIZE_REDUCER_SPECIAL_PRECEDENCE_FIXED_VARIABLE_REMOVER_H__

#include "../abstract_problem_size_reducer_result.h"
#include "../problem_reduction_action.h"
#include "../problem_reduction_message.h"

namespace printemps::preprocess {

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct PrecedenceFixedVariableRemoverResult
    : public AbstractProblemSizeReducerResult {
    std::vector<ProblemReductionAction<T_Variable, T_Expression>> actions;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class PrecedenceFixedVariableRemover {
   public:
    inline static const std::string LABEL = "Precedence Fixed Variable Remover";

   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

   public:
    /*************************************************************************/
    PrecedenceFixedVariableRemover(void) {
        this->initialize();
    }

    /*************************************************************************/
    PrecedenceFixedVariableRemover(
        model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->initialize();
        this->m_model_ptr = a_model_ptr;
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr = nullptr;
    }

    /*************************************************************************/
    inline std::vector<ProblemReductionAction<T_Variable, T_Expression>>
    extract(void) {
        std::vector<ProblemReductionAction<T_Variable, T_Expression>> actions;

        auto &reference = m_model_ptr->reference().constraint_type;
        if (reference.precedence_ptrs.empty() ||
            (reference.set_partitioning_ptrs.empty() &&
             reference.set_packing_ptrs.empty())) {
            return actions;
        }

        std::unordered_set<
            model_component::Constraint<T_Variable, T_Expression> *>
            disabled_precedence_ptrs;
        std::unordered_set<
            model_component::Variable<T_Variable, T_Expression> *>
            fixed_variables;

        for (auto &&precedence_ptr : reference.precedence_ptrs) {
            if (!precedence_ptr->is_enabled() ||
                disabled_precedence_ptrs.find(precedence_ptr) !=
                    disabled_precedence_ptrs.end()) {
                continue;
            }
            const auto &SENSITIVITIES_PRECEDENCE =
                precedence_ptr->expression().sensitivities();

            model_component::Variable<T_Variable, T_Expression>
                *pivot_variable_ptr = nullptr;
            for (const auto &sensitivity : SENSITIVITIES_PRECEDENCE) {
                if (sensitivity.first->is_fixed() ||
                    fixed_variables.find(sensitivity.first) !=
                        fixed_variables.end()) {
                    continue;
                }
                if (pivot_variable_ptr == nullptr ||
                    sensitivity.first->related_constraint_ptrs().size() <
                        pivot_variable_ptr->related_constraint_ptrs().size()) {
                    pivot_variable_ptr = sensitivity.first;
                }
            }

            if (pivot_variable_ptr == nullptr) {
                continue;
            }

            for (auto *set_partitioning_packing_ptr :
                 pivot_variable_ptr->related_constraint_ptrs()) {
                if (!set_partitioning_packing_ptr->is_enabled()) {
                    continue;
                }
                if (set_partitioning_packing_ptr->type() !=
                        model_component::ConstraintType::SetPartitioning &&
                    set_partitioning_packing_ptr->type() !=
                        model_component::ConstraintType::SetPacking) {
                    continue;
                }

                const auto &SENSITIVITIES_SET_PARTITIONING_PACKING =
                    set_partitioning_packing_ptr->expression().sensitivities();

                bool is_all_included = true;
                for (const auto &sensitivity : SENSITIVITIES_PRECEDENCE) {
                    if (sensitivity.first->is_fixed() ||
                        fixed_variables.find(sensitivity.first) !=
                            fixed_variables.end() ||
                        sensitivity.first == pivot_variable_ptr) {
                        continue;
                    }

                    if (SENSITIVITIES_SET_PARTITIONING_PACKING.find(
                            sensitivity.first) ==
                        SENSITIVITIES_SET_PARTITIONING_PACKING.end()) {
                        is_all_included = false;
                        break;
                    }
                }
                if (is_all_included) {
                    bool precedence_disabled = false;
                    for (const auto &sensitivity : SENSITIVITIES_PRECEDENCE) {
                        if (sensitivity.first->is_fixed() ||
                            fixed_variables.find(sensitivity.first) !=
                                fixed_variables.end()) {
                            continue;
                        }

                        const bool FIX_FLAG =
                            (sensitivity.second > 0 &&
                             precedence_ptr->sense() ==
                                 model_component::ConstraintSense::Less) ||
                            (sensitivity.second < 0 &&
                             precedence_ptr->sense() ==
                                 model_component::ConstraintSense::Greater);

                        if (FIX_FLAG) {
                            fixed_variables.insert(sensitivity.first);
                            actions.push_back(
                                ProblemReductionAction<T_Variable,
                                                       T_Expression>::
                                    fix_variable(sensitivity.first, 0,
                                                 ProblemReductionReason::
                                                     PrecedenceFixedVariable));

                            if (!precedence_disabled) {
                                disabled_precedence_ptrs.insert(precedence_ptr);
                                actions.push_back(
                                    ProblemReductionAction<T_Variable,
                                                           T_Expression>::
                                        disable_constraint(
                                            precedence_ptr,
                                            ProblemReductionReason::
                                                RedundantConstraint));
                                precedence_disabled = true;
                            }
                        }
                    }
                    if (precedence_disabled) {
                        break;
                    }
                }
            }
        }

        return actions;
    }

    /*************************************************************************/
    inline PrecedenceFixedVariableRemoverResult<T_Variable, T_Expression> apply(
        const std::vector<ProblemReductionAction<T_Variable, T_Expression>>
            &a_ACTIONS) {
        PrecedenceFixedVariableRemoverResult<T_Variable, T_Expression> result;
        result.actions = a_ACTIONS;
        for (const auto &action : a_ACTIONS) {
            if (action.type == ProblemReductionActionType::FixVariable) {
                if (action.variable_ptr != nullptr &&
                    !action.variable_ptr->is_fixed()) {
                    action.variable_ptr->fix_by(action.value);
                    result.number_of_fixed_variables++;
                }
            } else if (action.type ==
                       ProblemReductionActionType::DisableConstraint) {
                if (action.constraint_ptr != nullptr &&
                    action.constraint_ptr->is_enabled()) {
                    action.constraint_ptr->disable();
                    result.number_of_disabled_constraints++;
                }
            }
        }
        return result;
    }

    /*************************************************************************/
    inline void print(
        const PrecedenceFixedVariableRemoverResult<T_Variable, T_Expression>
            &a_RESULT) const {
        for (const auto &action : a_RESULT.actions) {
            if (action.type == ProblemReductionActionType::FixVariable &&
                action.variable_ptr != nullptr) {
                const auto MESSAGE = problem_reduction_message::variable_fixed(
                    action.variable_ptr->name(), action.value, LABEL);
                utility::print_message(MESSAGE, true);
            } else if (action.type ==
                           ProblemReductionActionType::DisableConstraint &&
                       action.constraint_ptr != nullptr) {
                const auto MESSAGE =
                    problem_reduction_message::constraint_removed(
                        action.constraint_ptr->name(), LABEL);
                utility::print_message(MESSAGE, true);
            }
        }
    }

    /*************************************************************************/
    inline PrecedenceFixedVariableRemoverResult<T_Variable, T_Expression> run(
        const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message(
            "Removing implicit fixed variables from precedence and set "
            "partitioning/packing constraints...",
            a_IS_ENABLED_PRINT);

        const auto ACTIONS = this->extract();
        const auto RESULT  = this->apply(ACTIONS);
        if (a_IS_ENABLED_PRINT) {
            this->print(RESULT);
        }

        utility::print_message("Done.", a_IS_ENABLED_PRINT);
        return RESULT;
    }
};

}  // namespace printemps::preprocess
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

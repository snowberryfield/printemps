/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_SIZE_REDUCER_SPECIAL_REDUNDANT_SET_CONSTRAINT_REMOVER_H__
#define PRINTEMPS_PREPROCESS_SIZE_REDUCER_SPECIAL_REDUNDANT_SET_CONSTRAINT_REMOVER_H__

#include "../abstract_problem_size_reducer_result.h"
#include "../problem_reduction_action.h"
#include "../problem_reduction_message.h"

namespace printemps::preprocess {

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct RedundantSetConstraintRemoverResult
    : public AbstractProblemSizeReducerResult {
    std::vector<ProblemReductionAction<T_Variable, T_Expression>> actions;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class RedundantSetConstraintRemover {
   public:
    inline static const std::string LABEL = "Redundant Set Constraint Remover";

   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

   public:
    /*************************************************************************/
    RedundantSetConstraintRemover(void) {
        this->initialize();
    }

    /*************************************************************************/
    RedundantSetConstraintRemover(
        model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr = nullptr;
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->initialize();
        this->m_model_ptr = a_model_ptr;
    }

    /*************************************************************************/
    inline std::vector<ProblemReductionAction<T_Variable, T_Expression>>
    extract(void) {
        std::vector<ProblemReductionAction<T_Variable, T_Expression>> actions;

        std::vector<model_component::Constraint<T_Variable, T_Expression> *>
            constraint_ptrs;

        auto &exclusive_or_ptrs =
            m_model_ptr->reference().constraint_type.exclusive_or_ptrs;
        auto &set_partitioning_constraint_ptrs =
            m_model_ptr->reference().constraint_type.set_partitioning_ptrs;

        constraint_ptrs.reserve(exclusive_or_ptrs.size() +
                                set_partitioning_constraint_ptrs.size());
        for (auto &&constraint_ptr : exclusive_or_ptrs) {
            if (constraint_ptr->is_enabled()) {
                constraint_ptrs.push_back(constraint_ptr);
            }
        }
        for (auto &&constraint_ptr : set_partitioning_constraint_ptrs) {
            if (constraint_ptr->is_enabled()) {
                constraint_ptrs.push_back(constraint_ptr);
            }
        }

        if (constraint_ptrs.size() <= 1) {
            return actions;
        }

        const int CONSTRAINTS_SIZE = constraint_ptrs.size();

        std::stable_sort(constraint_ptrs.begin(), constraint_ptrs.end(),
                         [](const auto *a_LHS, const auto *a_RHS) {
                             return a_LHS->expression().sensitivities().size() >
                                    a_RHS->expression().sensitivities().size();
                         });

        std::vector<std::uint64_t> bitmasks(CONSTRAINTS_SIZE, 0);

        for (int i = 0; i < CONSTRAINTS_SIZE; i++) {
            std::uint64_t mask = 0;
            for (const auto &sensitivity :
                 constraint_ptrs[i]->expression().sensitivities()) {
                const auto KEY = static_cast<std::uint64_t>(
                    sensitivity.first->has_global_index()
                        ? (sensitivity.first->global_index() + 1)
                        : reinterpret_cast<std::uintptr_t>(sensitivity.first));
                const auto HASH = (KEY * 0x9E3779B97F4A7C15ULL) >> 58;
                mask |= (std::uint64_t{1} << (HASH & 63));
            }
            bitmasks[i] = mask;
        }

        std::vector<bool> is_disabled(CONSTRAINTS_SIZE, false);

        for (int i = 0; i < CONSTRAINTS_SIZE - 1; i++) {
            if (is_disabled[i]) {
                continue;
            }
            const auto &SENSITIVITIES_FIRST =
                constraint_ptrs[i]->expression().sensitivities();
            for (int j = i + 1; j < CONSTRAINTS_SIZE; j++) {
                if (is_disabled[j]) {
                    continue;
                }
                if ((bitmasks[i] & bitmasks[j]) != bitmasks[j]) {
                    continue;
                }

                const auto &SENSITIVITIES_SECOND =
                    constraint_ptrs[j]->expression().sensitivities();

                bool is_included = true;
                for (const auto &sensitivity : SENSITIVITIES_SECOND) {
                    if (SENSITIVITIES_FIRST.find(sensitivity.first) ==
                        SENSITIVITIES_FIRST.end()) {
                        is_included = false;
                        break;
                    }
                }

                if (is_included) {
                    is_disabled[i] = true;
                    actions.push_back(
                        ProblemReductionAction<T_Variable, T_Expression>::
                            disable_constraint(constraint_ptrs[i],
                                               ProblemReductionReason::
                                                   RedundantSetConstraint));

                    for (const auto &sensitivity : SENSITIVITIES_FIRST) {
                        auto *variable_ptr = sensitivity.first;
                        if (SENSITIVITIES_SECOND.find(variable_ptr) ==
                            SENSITIVITIES_SECOND.end()) {
                            if (!variable_ptr->is_fixed()) {
                                actions.push_back(
                                    ProblemReductionAction<T_Variable,
                                                           T_Expression>::
                                        fix_variable(variable_ptr, 0,
                                                     ProblemReductionReason::
                                                         RedundantSetVariable,
                                                     constraint_ptrs[i]));
                            }
                        }
                    }
                    break;
                }
            }
        }
        return actions;
    }

    /*************************************************************************/
    inline RedundantSetConstraintRemoverResult<T_Variable, T_Expression> apply(
        const std::vector<ProblemReductionAction<T_Variable, T_Expression>>
            &a_ACTIONS) {
        RedundantSetConstraintRemoverResult<T_Variable, T_Expression> result;
        result.actions = a_ACTIONS;
        for (const auto &action : a_ACTIONS) {
            if (action.type == ProblemReductionActionType::DisableConstraint) {
                if (action.constraint_ptr != nullptr &&
                    action.constraint_ptr->is_enabled()) {
                    action.constraint_ptr->disable();
                    result.number_of_disabled_constraints++;
                }
            } else if (action.type == ProblemReductionActionType::FixVariable) {
                if (action.variable_ptr != nullptr &&
                    !action.variable_ptr->is_fixed()) {
                    action.variable_ptr->fix_by(action.value);
                    result.number_of_fixed_variables++;
                }
            }
        }
        return result;
    }

    /*************************************************************************/
    inline void print(
        const RedundantSetConstraintRemoverResult<T_Variable, T_Expression>
            &a_RESULT) const {
        for (const auto &action : a_RESULT.actions) {
            if (action.type == ProblemReductionActionType::DisableConstraint &&
                action.constraint_ptr != nullptr) {
                const auto MESSAGE =
                    problem_reduction_message::constraint_removed(
                        action.constraint_ptr->name(), LABEL);
                utility::print_message(MESSAGE, true);
            } else if (action.type == ProblemReductionActionType::FixVariable &&
                       action.variable_ptr != nullptr) {
                const auto MESSAGE = problem_reduction_message::variable_fixed(
                    action.variable_ptr->name(), action.value, LABEL);
                utility::print_message(MESSAGE, true);
            }
        }
    }

    /*************************************************************************/
    inline RedundantSetConstraintRemoverResult<T_Variable, T_Expression> run(
        const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message(
            "Removing redundant exclusive OR and set partitioning constraints "
            "and included variables... ",
            a_IS_ENABLED_PRINT);

        const auto ACTIONS = this->extract();
        const auto RESULT  = this->apply(ACTIONS);
        if (a_IS_ENABLED_PRINT) {
            this->print(RESULT);
            utility::print_message("Done.", true);
        }
        return RESULT;
    }
};

}  // namespace printemps::preprocess
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

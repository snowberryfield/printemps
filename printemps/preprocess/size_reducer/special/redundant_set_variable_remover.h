/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_SIZE_REDUCER_SPECIAL_REDUNDANT_SET_VARIABLE_REMOVER_H__
#define PRINTEMPS_PREPROCESS_SIZE_REDUCER_SPECIAL_REDUNDANT_SET_VARIABLE_REMOVER_H__

#include "../abstract_problem_size_reducer_result.h"
#include "../problem_reduction_action.h"
#include "../problem_reduction_message.h"

namespace printemps::preprocess {

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct RedundantSetVariableRemoverResult
    : public AbstractProblemSizeReducerResult {
    std::vector<ProblemReductionAction<T_Variable, T_Expression>> actions;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class RedundantSetVariableRemover {
   public:
    inline static const std::string LABEL = "Redundant Set Variable Remover";

   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

   public:
    /*************************************************************************/
    RedundantSetVariableRemover(void) {
        this->initialize();
    }

    /*************************************************************************/
    RedundantSetVariableRemover(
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

        auto &set_partitioning_ptrs =
            m_model_ptr->reference().constraint_type.set_partitioning_ptrs;
        auto &set_covering_ptrs =
            m_model_ptr->reference().constraint_type.set_covering_ptrs;
        auto &set_packing_ptrs =
            m_model_ptr->reference().constraint_type.set_packing_ptrs;

        if (m_model_ptr->reference()
                .constraint.enabled_constraint_ptrs.size() == 0) {
            return actions;
        }

        if (m_model_ptr->reference()
                .constraint.enabled_constraint_ptrs.size() !=
            (set_covering_ptrs.size() + set_partitioning_ptrs.size() +
             set_packing_ptrs.size())) {
            return actions;
        }

        auto &variable_ptrs =
            m_model_ptr->reference().variable.mutable_independent_variable_ptrs;
        const int VARIABLES_SIZE = variable_ptrs.size();

        for (auto &&variable_ptr : variable_ptrs) {
            variable_ptr->setup_hash();
        }

        if (m_model_ptr->is_minimization()) {
            std::stable_sort(variable_ptrs.begin(), variable_ptrs.end(),
                             [](const auto *a_LHS, const auto *a_RHS) {
                                 if (a_LHS->hash() != a_RHS->hash()) {
                                     return a_LHS->hash() < a_RHS->hash();
                                 }

                                 if (a_LHS->objective_sensitivity() !=
                                     a_RHS->objective_sensitivity()) {
                                     return a_LHS->objective_sensitivity() <
                                            a_RHS->objective_sensitivity();
                                 }

                                 if (a_LHS->value() != a_RHS->value()) {
                                     return a_LHS->value() > a_RHS->value();
                                 }
                                 return a_LHS->global_index() <
                                        a_RHS->global_index();
                             });
        } else {
            std::stable_sort(variable_ptrs.begin(), variable_ptrs.end(),
                             [](const auto *a_LHS, const auto *a_RHS) {
                                 if (a_LHS->hash() != a_RHS->hash()) {
                                     return a_LHS->hash() < a_RHS->hash();
                                 }

                                 if (a_LHS->objective_sensitivity() !=
                                     a_RHS->objective_sensitivity()) {
                                     return a_LHS->objective_sensitivity() >
                                            a_RHS->objective_sensitivity();
                                 }

                                 if (a_LHS->value() != a_RHS->value()) {
                                     return a_LHS->value() > a_RHS->value();
                                 }
                                 return a_LHS->global_index() <
                                        a_RHS->global_index();
                             });
        }

        std::vector<bool> is_fixed(VARIABLES_SIZE, false);

        int range_start = 0;
        while (range_start < VARIABLES_SIZE) {
            const auto TARGET_HASH = variable_ptrs[range_start]->hash();
            int        range_end   = range_start + 1;
            while (range_end < VARIABLES_SIZE &&
                   variable_ptrs[range_end]->hash() == TARGET_HASH) {
                range_end++;
            }

            for (int i = range_start; i < range_end; i++) {
                if (variable_ptrs[i]->is_fixed() || is_fixed[i]) {
                    continue;
                }

                for (int j = i + 1; j < range_end; j++) {
                    if (variable_ptrs[j]->is_fixed() || is_fixed[j]) {
                        continue;
                    }

                    if (variable_ptrs[i]->related_constraint_ptrs().size() !=
                        variable_ptrs[j]->related_constraint_ptrs().size()) {
                        continue;
                    }

                    const int CONSTRAINT_SIZE =
                        variable_ptrs[i]->related_constraint_ptrs().size();

                    bool is_same_constraint_pattern = true;
                    for (int k = 0; k < CONSTRAINT_SIZE; k++) {
                        if (variable_ptrs[i]->related_constraint_ptrs()[k] !=
                            variable_ptrs[j]->related_constraint_ptrs()[k]) {
                            is_same_constraint_pattern = false;
                            break;
                        }
                    }

                    if (is_same_constraint_pattern) {
                        is_fixed[j] = true;
                        actions.push_back(
                            ProblemReductionAction<T_Variable, T_Expression>::
                                fix_variable(variable_ptrs[j], 0,
                                             ProblemReductionReason::
                                                 RedundantSetVariable));
                    }
                }
            }
            range_start = range_end;
        }

        return actions;
    }

    /*************************************************************************/
    inline RedundantSetVariableRemoverResult<T_Variable, T_Expression> apply(
        const std::vector<ProblemReductionAction<T_Variable, T_Expression>>
            &a_ACTIONS) {
        RedundantSetVariableRemoverResult<T_Variable, T_Expression> result;
        result.actions = a_ACTIONS;
        for (const auto &action : a_ACTIONS) {
            if (action.type == ProblemReductionActionType::FixVariable) {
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
        const RedundantSetVariableRemoverResult<T_Variable, T_Expression>
            &a_RESULT) const {
        for (const auto &action : a_RESULT.actions) {
            if (action.type == ProblemReductionActionType::FixVariable &&
                action.variable_ptr != nullptr) {
                const auto MESSAGE = problem_reduction_message::variable_fixed(
                    action.variable_ptr->name(), action.value, LABEL);
                utility::print_message(MESSAGE, true);
            }
        }
    }

    /*************************************************************************/
    inline RedundantSetVariableRemoverResult<T_Variable, T_Expression> run(
        const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message(
            "Removing redundant variables which compose set "
            "partitioning/covering/packing constraints...",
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

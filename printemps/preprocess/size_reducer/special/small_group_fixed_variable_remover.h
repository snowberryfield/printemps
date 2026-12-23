/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_SIZE_REDUCER_SPECIAL_SMALL_GROUP_FIXED_VARIABLE_REMOVER_H__
#define PRINTEMPS_PREPROCESS_SIZE_REDUCER_SPECIAL_SMALL_GROUP_FIXED_VARIABLE_REMOVER_H__

#include "../abstract_problem_size_reducer_result.h"
#include "../problem_reduction_action.h"
#include "../problem_reduction_message.h"

namespace printemps::preprocess {

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct SmallGroupFixedVariableRemoverResult
    : public AbstractProblemSizeReducerResult {
    std::vector<ProblemReductionAction<T_Variable, T_Expression>> actions;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class SmallGroupFixedVariableRemover {
   public:
    inline static const std::string LABEL =
        "Small Group Fixed Variable Remover";

   private:
    model::Model<T_Variable, T_Expression>* m_model_ptr;

   public:
    /*************************************************************************/
    SmallGroupFixedVariableRemover(void) {
        this->initialize();
    }

    /*************************************************************************/
    SmallGroupFixedVariableRemover(
        model::Model<T_Variable, T_Expression>* a_model_ptr) {
        this->setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr = nullptr;
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression>* a_model_ptr) {
        this->initialize();
        this->m_model_ptr = a_model_ptr;
    }

    /*************************************************************************/
    inline std::vector<ProblemReductionAction<T_Variable, T_Expression>>
    extract(const std::vector<model_component::ConstraintGroup<
                T_Variable, T_Expression>>& a_SMALL_CONSTRAINT_GROUPS) {
        std::vector<ProblemReductionAction<T_Variable, T_Expression>> actions;

        for (auto& constraint_group : a_SMALL_CONSTRAINT_GROUPS) {
            if (!constraint_group.fixed_variables.empty()) {
                for (const auto& fixed_variable_pair :
                     constraint_group.fixed_variables) {
                    auto*     variable_ptr = fixed_variable_pair.first;
                    const int VALUE        = fixed_variable_pair.second;
                    if (variable_ptr != nullptr && !variable_ptr->is_fixed()) {
                        actions.push_back(
                            ProblemReductionAction<T_Variable, T_Expression>::
                                fix_variable(variable_ptr, VALUE,
                                             ProblemReductionReason::
                                                 SmallGroupFixedVariable));
                    }
                }
                continue;
            }

            if (constraint_group.number_of_solutions > 0 ||
                constraint_group.solutions.empty()) {
                continue;
            }

            const auto& FIRST_SOLUTION = constraint_group.solutions.front();
            const int   VARIABLES_SIZE = FIRST_SOLUTION.size();

            for (int i = 0; i < VARIABLES_SIZE; i++) {
                auto*     variable_ptr = FIRST_SOLUTION[i].first;
                const int VALUE        = FIRST_SOLUTION[i].second;

                bool is_same_for_all = true;

                for (const auto& solution : constraint_group.solutions) {
                    if (solution[i].second != VALUE) {
                        is_same_for_all = false;
                        break;
                    }
                }

                if (is_same_for_all && !variable_ptr->is_fixed()) {
                    actions.push_back(
                        ProblemReductionAction<T_Variable, T_Expression>::
                            fix_variable(variable_ptr, VALUE,
                                         ProblemReductionReason::
                                             SmallGroupFixedVariable));
                }
            }
        }
        return actions;
    }

    /*************************************************************************/
    inline SmallGroupFixedVariableRemoverResult<T_Variable, T_Expression> apply(
        const std::vector<ProblemReductionAction<T_Variable, T_Expression>>&
            a_ACTIONS) {
        SmallGroupFixedVariableRemoverResult<T_Variable, T_Expression> result;
        result.actions = a_ACTIONS;
        for (const auto& action : a_ACTIONS) {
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
        const SmallGroupFixedVariableRemoverResult<T_Variable, T_Expression>&
            a_RESULT) const {
        for (const auto& action : a_RESULT.actions) {
            if (action.type == ProblemReductionActionType::FixVariable &&
                action.variable_ptr != nullptr) {
                const auto MESSAGE = problem_reduction_message::variable_fixed(
                    action.variable_ptr->name(), action.value, LABEL);
                utility::print_message(MESSAGE, true);
            }
        }
    }

    /*************************************************************************/
    inline SmallGroupFixedVariableRemoverResult<T_Variable, T_Expression> run(
        const std::vector<model_component::ConstraintGroup<
            T_Variable, T_Expression>>& a_SMALL_CONSTRAINT_GROUPS,
        const bool                      a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message(
            "Removing implicit fixed variables from small constraint groups...",
            a_IS_ENABLED_PRINT);

        const auto ACTIONS = this->extract(a_SMALL_CONSTRAINT_GROUPS);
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

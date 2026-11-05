/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_SIZE_REDUCER_SPECIAL_DUPLICATED_CONSTRAINT_REMOVER_H__
#define PRINTEMPS_PREPROCESS_SIZE_REDUCER_SPECIAL_DUPLICATED_CONSTRAINT_REMOVER_H__

#include "../abstract_problem_size_reducer_result.h"
#include "../problem_reduction_action.h"
#include "../problem_reduction_message.h"

namespace printemps::preprocess {

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct DuplicatedConstraintRemoverResult
    : public AbstractProblemSizeReducerResult {
    std::vector<ProblemReductionAction<T_Variable, T_Expression>> actions;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class DuplicatedConstraintRemover {
   public:
    inline static const std::string LABEL = "Duplicated Constraint Remover";

   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

   public:
    /*************************************************************************/
    DuplicatedConstraintRemover(void) {
        this->initialize();
    }

    /*************************************************************************/
    DuplicatedConstraintRemover(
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

        const auto CONSTRAINT_PTRS_PTRS = {
            &reference.singleton_ptrs,
            &reference.exclusive_or_ptrs,
            &reference.exclusive_nor_ptrs,
            &reference.inverted_integers_ptrs,
            &reference.balanced_integers_ptrs,
            &reference.constant_sum_integers_ptrs,
            &reference.constant_difference_integers_ptrs,
            &reference.constant_ratio_integers_ptrs,
            &reference.aggregation_ptrs,
            &reference.precedence_ptrs,
            &reference.variable_bound_ptrs,
            &reference.trinomial_exclusive_nor_ptrs,
            &reference.set_partitioning_ptrs,
            &reference.set_packing_ptrs,
            &reference.set_covering_ptrs,
            &reference.cardinality_ptrs,
            &reference.invariant_knapsack_ptrs,
            &reference.multiple_covering_ptrs,
            &reference.binary_flow_ptrs,
            &reference.integer_flow_ptrs,
            &reference.soft_selection_ptrs,
            &reference.min_max_ptrs,
            &reference.max_min_ptrs,
            &reference.intermediate_ptrs,
            &reference.equation_knapsack_ptrs,
            &reference.bin_packing_ptrs,
            &reference.knapsack_ptrs,
            &reference.integer_knapsack_ptrs,
            &reference.gf2_ptrs,
            &reference.general_linear_ptrs};

        for (const auto *constraint_ptrs_ptr : CONSTRAINT_PTRS_PTRS) {
            auto constraint_ptrs = *constraint_ptrs_ptr;
            if (constraint_ptrs.size() <= 1) {
                continue;
            }

            for (auto *constraint_ptr : constraint_ptrs) {
                constraint_ptr->expression().setup_hash();
            }

            const int CONSTRAINTS_SIZE = constraint_ptrs.size();

            std::stable_sort(constraint_ptrs.begin(), constraint_ptrs.end(),
                             [](const auto *a_FIRST, const auto *a_SECOND) {
                                 return a_FIRST->expression().hash() <
                                        a_SECOND->expression().hash();
                             });

            int range_start = 0;
            while (range_start < CONSTRAINTS_SIZE) {
                const auto TARGET_HASH =
                    constraint_ptrs[range_start]->expression().hash();
                int range_end = range_start + 1;
                while (range_end < CONSTRAINTS_SIZE &&
                       constraint_ptrs[range_end]->expression().hash() ==
                           TARGET_HASH) {
                    range_end++;
                }

                for (int i = range_start; i < range_end; i++) {
                    if (!constraint_ptrs[i]->is_enabled()) {
                        continue;
                    }
                    for (int j = i + 1; j < range_end; j++) {
                        if (!constraint_ptrs[j]->is_enabled()) {
                            continue;
                        }

                        if (constraint_ptrs[i]->sense() !=
                            constraint_ptrs[j]->sense()) {
                            continue;
                        }

                        if (constraint_ptrs[i]->expression().equal(
                                constraint_ptrs[j]->expression())) {
                            actions.push_back(
                                ProblemReductionAction<T_Variable,
                                                       T_Expression>::
                                    disable_constraint(
                                        constraint_ptrs[j],
                                        ProblemReductionReason::
                                            DuplicatedConstraint));
                        }
                    }
                }
                range_start = range_end;
            }
        }
        return actions;
    }

    /*************************************************************************/
    inline DuplicatedConstraintRemoverResult<T_Variable, T_Expression> apply(
        const std::vector<ProblemReductionAction<T_Variable, T_Expression>>
            &a_ACTIONS) {
        DuplicatedConstraintRemoverResult<T_Variable, T_Expression> result;
        result.actions = a_ACTIONS;
        for (const auto &action : a_ACTIONS) {
            if (action.type == ProblemReductionActionType::DisableConstraint) {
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
        const DuplicatedConstraintRemoverResult<T_Variable, T_Expression>
            &a_RESULT) const {
        for (const auto &action : a_RESULT.actions) {
            if (action.type == ProblemReductionActionType::DisableConstraint &&
                action.constraint_ptr != nullptr) {
                const auto MESSAGE =
                    problem_reduction_message::constraint_removed(
                        action.constraint_ptr->name(), LABEL);
                utility::print_message(MESSAGE, true);
            }
        }
    }

    /*************************************************************************/
    inline DuplicatedConstraintRemoverResult<T_Variable, T_Expression> run(
        const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Removing duplicated constraints...",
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

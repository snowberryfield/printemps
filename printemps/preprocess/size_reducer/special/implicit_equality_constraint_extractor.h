/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_SIZE_REDUCER_SPECIAL_IMPLICIT_EQUALITY_CONSTRAINT_EXTRACTOR_H__
#define PRINTEMPS_PREPROCESS_SIZE_REDUCER_SPECIAL_IMPLICIT_EQUALITY_CONSTRAINT_EXTRACTOR_H__

#include "../abstract_problem_size_reducer_result.h"
#include "../problem_reduction_message.h"

namespace printemps::preprocess {

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct ImplicitEqualityConstraintAction {
    model_component::Constraint<T_Variable, T_Expression>
        *first_constraint_ptr = nullptr;
    model_component::Constraint<T_Variable, T_Expression>
               *second_constraint_ptr = nullptr;
    std::string new_constraint_name   = "";
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct ImplicitEqualityConstraintExtractorResult
    : public AbstractProblemSizeReducerResult {
    std::vector<ImplicitEqualityConstraintAction<T_Variable, T_Expression>>
        actions;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class ImplicitEqualityConstraintExtractor {
   public:
    inline static const std::string LABEL =
        "Implicit Equality Constraint Extractor";

   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

   public:
    /*************************************************************************/
    ImplicitEqualityConstraintExtractor(void) {
        this->initialize();
    }

    /*************************************************************************/
    ImplicitEqualityConstraintExtractor(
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
    inline std::vector<
        ImplicitEqualityConstraintAction<T_Variable, T_Expression>>
    extract(void) {
        std::vector<ImplicitEqualityConstraintAction<T_Variable, T_Expression>>
            actions;

        auto &reference = m_model_ptr->reference().constraint_type;

        std::vector<model_component::Constraint<T_Variable, T_Expression> *>
                   constraint_ptrs;
        const auto CONSTRAINT_PTRS_PTRS = {&reference.precedence_ptrs,
                                           &reference.variable_bound_ptrs,
                                           &reference.set_packing_ptrs,
                                           &reference.set_covering_ptrs,
                                           &reference.invariant_knapsack_ptrs,
                                           &reference.multiple_covering_ptrs,
                                           &reference.min_max_ptrs,
                                           &reference.max_min_ptrs,
                                           &reference.bin_packing_ptrs,
                                           &reference.knapsack_ptrs};

        for (const auto *constraint_ptrs_ptr : CONSTRAINT_PTRS_PTRS) {
            constraint_ptrs.insert(constraint_ptrs.end(),
                                   constraint_ptrs_ptr->begin(),
                                   constraint_ptrs_ptr->end());
        }

        for (auto &&constraint_ptr : reference.general_linear_ptrs) {
            if (constraint_ptr->sense() !=
                model_component::ConstraintSense::Equal) {
                constraint_ptrs.push_back(constraint_ptr);
            }
        }

        if (constraint_ptrs.size() <= 1) {
            return actions;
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

        std::vector<bool> is_disabled(CONSTRAINTS_SIZE, false);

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
                if (!constraint_ptrs[i]->is_enabled() || is_disabled[i]) {
                    continue;
                }
                if (constraint_ptrs[i]->sense() ==
                    model_component::ConstraintSense::Equal) {
                    continue;
                }
                for (int j = i + 1; j < range_end; j++) {
                    if (!constraint_ptrs[j]->is_enabled() || is_disabled[j]) {
                        continue;
                    }

                    if (constraint_ptrs[i]->sense() !=
                            constraint_ptrs[j]->sense() &&
                        constraint_ptrs[i]->expression().equal(
                            constraint_ptrs[j]->expression())) {
                        is_disabled[i] = true;
                        is_disabled[j] = true;

                        ImplicitEqualityConstraintAction<T_Variable,
                                                         T_Expression>
                            action;
                        action.first_constraint_ptr  = constraint_ptrs[i];
                        action.second_constraint_ptr = constraint_ptrs[j];
                        action.new_constraint_name =
                            constraint_ptrs[i]->name() + "_implicit_equality";
                        actions.push_back(action);
                        break;
                    }

                    if (constraint_ptrs[i]->sense() ==
                        constraint_ptrs[j]->sense()) {
                        const auto &EXPRESSION_FIRST =
                            constraint_ptrs[i]->expression();
                        const auto &EXPRESSION_SECOND =
                            constraint_ptrs[j]->expression();
                        const auto &SENSITIVITIES_FIRST =
                            EXPRESSION_FIRST.sensitivities();
                        const auto &SENSITIVITIES_SECOND =
                            EXPRESSION_SECOND.sensitivities();
                        bool is_sign_inverted_equal =
                            (SENSITIVITIES_FIRST.size() ==
                             SENSITIVITIES_SECOND.size()) &&
                            (EXPRESSION_FIRST.constant_value() ==
                             -EXPRESSION_SECOND.constant_value());
                        if (is_sign_inverted_equal) {
                            for (const auto &sensitivity :
                                 SENSITIVITIES_FIRST) {
                                const auto IT = SENSITIVITIES_SECOND.find(
                                    sensitivity.first);
                                if (IT == SENSITIVITIES_SECOND.end() ||
                                    sensitivity.second != -IT->second) {
                                    is_sign_inverted_equal = false;
                                    break;
                                }
                            }
                        }

                        if (is_sign_inverted_equal) {
                            is_disabled[i] = true;
                            is_disabled[j] = true;

                            ImplicitEqualityConstraintAction<T_Variable,
                                                             T_Expression>
                                action;
                            action.first_constraint_ptr  = constraint_ptrs[i];
                            action.second_constraint_ptr = constraint_ptrs[j];
                            action.new_constraint_name =
                                constraint_ptrs[i]->name() +
                                "_implicit_equality";
                            actions.push_back(action);
                            break;
                        }
                    }
                }
            }
            range_start = range_end;
        }
        return actions;
    }

    /*************************************************************************/
    inline ImplicitEqualityConstraintExtractorResult<T_Variable, T_Expression>
    apply(const std::vector<ImplicitEqualityConstraintAction<
              T_Variable, T_Expression>> &a_ACTIONS) {
        ImplicitEqualityConstraintExtractorResult<T_Variable, T_Expression>
            result;
        result.actions = a_ACTIONS;

        int number_of_disabled_constraints = 0;
        std::vector<model_component::Constraint<T_Variable, T_Expression>>
            additional_constraints;

        for (const auto &action : a_ACTIONS) {
            if (action.first_constraint_ptr->is_enabled()) {
                action.first_constraint_ptr->disable();
            }
            if (action.second_constraint_ptr->is_enabled()) {
                action.second_constraint_ptr->disable();
            }
            additional_constraints.emplace_back(
                action.first_constraint_ptr->expression() == 0);
            additional_constraints.back().set_name(action.new_constraint_name);
            number_of_disabled_constraints++;
        }

        const int NUMBER_OF_ADDITIONAL_CONSTRAINTS =
            additional_constraints.size();
        if (NUMBER_OF_ADDITIONAL_CONSTRAINTS > 0) {
            auto &additional_constraint_proxy =
                m_model_ptr->component_creator().create_constraints(
                    m_model_ptr->component_creator()
                        .make_unique_constraint_name("additional"),
                    NUMBER_OF_ADDITIONAL_CONSTRAINTS);
            for (int i = 0; i < NUMBER_OF_ADDITIONAL_CONSTRAINTS; i++) {
                additional_constraint_proxy(i) = additional_constraints[i];
                additional_constraint_proxy(i).set_name(
                    additional_constraints[i].name());
                additional_constraint_proxy(i).set_flat_index(i);
            }
        }

        result.number_of_disabled_constraints = number_of_disabled_constraints;
        return result;
    }

    /*************************************************************************/
    inline void print(const ImplicitEqualityConstraintExtractorResult<
                      T_Variable, T_Expression> &a_RESULT) const {
        for (const auto &action : a_RESULT.actions) {
            const auto MESSAGE = problem_reduction_message::constraints_removed(
                action.first_constraint_ptr->name(),
                action.second_constraint_ptr->name(), LABEL);
            utility::print_message(MESSAGE, true);
        }
    }

    /*************************************************************************/
    inline ImplicitEqualityConstraintExtractorResult<T_Variable, T_Expression>
    run(const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Extracting implicit equality constraints...",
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

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_EXTRACTOR_DEPENDENT_INTEGER_VARIABLE_EXTRACTOR_H__
#define PRINTEMPS_PREPROCESS_EXTRACTOR_DEPENDENT_INTEGER_VARIABLE_EXTRACTOR_H__

namespace printemps::preprocess {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct DependentIntegerVariableAction {
    model_component::Variable<T_Variable, T_Expression>*   variable_ptr;
    model_component::Constraint<T_Variable, T_Expression>* constraint_ptr;

    /*************************************************************************/
    DependentIntegerVariableAction(void)
        : variable_ptr(nullptr), constraint_ptr(nullptr) {
    }

    /*************************************************************************/
    DependentIntegerVariableAction(
        model_component::Variable<T_Variable, T_Expression>*   a_variable_ptr,
        model_component::Constraint<T_Variable, T_Expression>* a_constraint_ptr)
        : variable_ptr(a_variable_ptr), constraint_ptr(a_constraint_ptr) {
    }
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct DependentIntegerVariableExtractorResult {
    std::vector<model_component::Constraint<T_Variable, T_Expression>*>
        target_constraint_ptrs;
    std::vector<model_component::Variable<T_Variable, T_Expression>*>
        dependent_variable_ptrs;
    std::vector<model_component::Expression<T_Variable, T_Expression>>
        additional_expressions;
    std::vector<model_component::Constraint<T_Variable, T_Expression>>
        additional_constraints;
    std::vector<DependentIntegerVariableAction<T_Variable, T_Expression>>
        actions;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class DependentIntegerVariableExtractor {
   public:
    inline static const std::string LABEL =
        "Dependent Integer Variable Extractor";

   private:
    model::Model<T_Variable, T_Expression>* m_model_ptr;

   public:
    /*************************************************************************/
    DependentIntegerVariableExtractor(void) {
        this->initialize();
    }

    /*************************************************************************/
    DependentIntegerVariableExtractor(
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
    inline static std::unordered_map<model_component::ConstraintType, bool>
    create_enable_map(const option::Option& a_OPTION) {
        std::unordered_map<model_component::ConstraintType, bool> enable_map;
        using namespace model_component;
        auto& option = a_OPTION.preprocess;

        enable_map[ConstraintType::InvertedIntegers] =
            option.is_enabled_extract_dependent_inverted_integers;
        enable_map[ConstraintType::BalancedIntegers] =
            option.is_enabled_extract_dependent_balanced_integers;
        enable_map[ConstraintType::ConstantSumIntegers] =
            option.is_enabled_extract_dependent_constant_sum_integers;
        enable_map[ConstraintType::ConstantDifferenceIntegers] =
            option.is_enabled_extract_dependent_constant_difference_integers;
        enable_map[ConstraintType::ConstantRatioIntegers] =
            option.is_enabled_extract_dependent_constant_ratio_integers;
        enable_map[ConstraintType::Intermediate] =
            option.is_enabled_extract_dependent_intermediate;

        return enable_map;
    }

    /*************************************************************************/
    inline DependentIntegerVariableExtractorResult<T_Variable, T_Expression>
    extract(const option::Option& a_OPTION) {
        auto& reference = m_model_ptr->reference().constraint_type;

        std::vector<std::vector<
            model_component::Constraint<T_Variable, T_Expression>*>*>
            constraint_ptrs_ptrs;

        constraint_ptrs_ptrs.push_back(&reference.inverted_integers_ptrs);
        constraint_ptrs_ptrs.push_back(&reference.balanced_integers_ptrs);
        constraint_ptrs_ptrs.push_back(&reference.constant_sum_integers_ptrs);
        constraint_ptrs_ptrs.push_back(
            &reference.constant_difference_integers_ptrs);
        constraint_ptrs_ptrs.push_back(&reference.constant_ratio_integers_ptrs);
        constraint_ptrs_ptrs.push_back(&reference.intermediate_ptrs);

        std::vector<model_component::Constraint<T_Variable, T_Expression>*>
            candidate_constraint_ptrs;

        for (const auto& constraint_ptrs : constraint_ptrs_ptrs) {
            for (const auto& constraint_ptr : *constraint_ptrs) {
                if (!constraint_ptr->is_enabled() ||
                    constraint_ptr->is_defining_dependent_variable()) {
                    continue;
                }
                candidate_constraint_ptrs.push_back(constraint_ptr);
            }
        }

        std::unordered_map<model_component::Variable<T_Variable, T_Expression>*,
                           int>
            candidate_dependent_variable_ptr_counts;
        for (const auto& constraint_ptr : candidate_constraint_ptrs) {
            auto key_variable_ptr = constraint_ptr->key_variable_ptr();
            candidate_dependent_variable_ptr_counts[key_variable_ptr]++;
        }

        const int SIZE = candidate_constraint_ptrs.size();
        utility::graph::DirectedGraph<int> constraint_graph;

        std::unordered_map<model_component::Variable<T_Variable, T_Expression>*,
                           std::vector<int>>
            variable_to_constraints;

        for (int i = 0; i < SIZE; i++) {
            auto* constraint_ptr = candidate_constraint_ptrs[i];
            for (const auto& sensitivity :
                 constraint_ptr->expression().sensitivities()) {
                if (sensitivity.first != constraint_ptr->key_variable_ptr()) {
                    variable_to_constraints[sensitivity.first].push_back(i);
                }
            }
        }

        for (int i = 0; i < SIZE; i++) {
            auto* key_variable_ptr =
                candidate_constraint_ptrs[i]->key_variable_ptr();
            auto it = variable_to_constraints.find(key_variable_ptr);
            if (it != variable_to_constraints.end()) {
                for (int j : it->second) {
                    if (i != j) {
                        constraint_graph.add_edge(i, j);
                    }
                }
            }
        }

        std::vector<bool> extractable_flags(SIZE, false);
        for (int i = 0; i < SIZE; i++) {
            auto* constraint_ptr = candidate_constraint_ptrs[i];
            if (candidate_dependent_variable_ptr_counts
                    [constraint_ptr->key_variable_ptr()] == 1) {
                extractable_flags[i] = true;
            }
        }

        const auto COMPONENTS =
            constraint_graph.strongly_connected_components();
        for (const auto& component : COMPONENTS) {
            if (component.size() > 1) {
                for (const int CONSTRAINT_INDEX : component) {
                    extractable_flags[CONSTRAINT_INDEX] = false;
                }
            }
        }

        const auto ENABLE_MAP = this->create_enable_map(a_OPTION);

        DependentIntegerVariableExtractorResult<T_Variable, T_Expression>
            result;

        for (int i = 0; i < SIZE; i++) {
            if (!extractable_flags[i]) {
                continue;
            }

            auto constraint_ptr   = candidate_constraint_ptrs[i];
            auto key_variable_ptr = constraint_ptr->key_variable_ptr();

            if (!ENABLE_MAP.at(constraint_ptr->type())) {
                continue;
            }

            if (key_variable_ptr->type() ==
                model_component::VariableType::DependentInteger) {
                continue;
            }

            result.target_constraint_ptrs.push_back(constraint_ptr);
            result.dependent_variable_ptrs.push_back(key_variable_ptr);
            result.additional_expressions.emplace_back(
                constraint_ptr->expression().solve(key_variable_ptr));

            auto& expression = result.additional_expressions.back();
            if (key_variable_ptr->lower_bound() > constant::INT_HALF_MIN / 2 &&
                key_variable_ptr->lower_bound() > expression.lower_bound()) {
                result.additional_constraints.emplace_back(
                    expression >= key_variable_ptr->lower_bound());
                result.additional_constraints.back().set_name(
                    constraint_ptr->name() + "_greater");
            }

            if (key_variable_ptr->upper_bound() < constant::INT_HALF_MAX / 2 &&
                key_variable_ptr->upper_bound() < expression.upper_bound()) {
                result.additional_constraints.emplace_back(
                    expression <= key_variable_ptr->upper_bound());
                result.additional_constraints.back().set_name(
                    constraint_ptr->name() + "_less");
            }

            result.actions.emplace_back(key_variable_ptr, constraint_ptr);
        }
        return result;
    }

    /*************************************************************************/
    inline void apply(
        DependentIntegerVariableExtractorResult<T_Variable, T_Expression>&
            a_result) {
        for (auto& constraint_ptr : a_result.target_constraint_ptrs) {
            constraint_ptr->disable();
            constraint_ptr->set_is_defining_dependent_variable(true);
        }

        const int EXTRACTED_DEPENDENT_VARIABLES_SIZE =
            a_result.dependent_variable_ptrs.size();

        if (EXTRACTED_DEPENDENT_VARIABLES_SIZE == 0) {
            return;
        }

        auto& proxy = m_model_ptr->component_creator().create_expressions(
            m_model_ptr->component_creator().make_unique_expression_name(
                "additional"),
            EXTRACTED_DEPENDENT_VARIABLES_SIZE);

        for (int i = 0; i < EXTRACTED_DEPENDENT_VARIABLES_SIZE; i++) {
            proxy(i) = a_result.additional_expressions[i];
            proxy(i).set_name(a_result.additional_expressions[i].name());
            proxy(i).set_flat_index(i);
            proxy(i).disable();
            a_result.dependent_variable_ptrs[i]->set_dependent_expression_ptr(
                &proxy(i));
        }

        if (!a_result.additional_constraints.empty()) {
            const int ADDITIONAL_CONSTRAINTS_SIZE =
                a_result.additional_constraints.size();

            auto& proxy = m_model_ptr->component_creator().create_constraints(
                m_model_ptr->component_creator().make_unique_constraint_name(
                    "additional"),
                ADDITIONAL_CONSTRAINTS_SIZE);

            for (int i = 0; i < ADDITIONAL_CONSTRAINTS_SIZE; i++) {
                proxy(i) = a_result.additional_constraints[i];
                proxy(i).set_name(a_result.additional_constraints[i].name());
                proxy(i).set_flat_index(i);
            }
        }
    }

    /*************************************************************************/
    inline std::string format_message(
        const DependentIntegerVariableAction<T_Variable, T_Expression>&
            a_ACTION) const {
        if (a_ACTION.variable_ptr == nullptr ||
            a_ACTION.constraint_ptr == nullptr) {
            return "";
        }
        return "Extract dependent variable: " + a_ACTION.variable_ptr->name() +
               " (constraint: " + a_ACTION.constraint_ptr->name() + ")";
    }

    /*************************************************************************/
    inline std::string format_constraint_message(
        const std::string& a_CONSTRAINT_NAME) const {
        return "Add constraint: " + a_CONSTRAINT_NAME;
    }

    /*************************************************************************/
    inline std::string format_constraint_message(
        const model_component::Constraint<T_Variable, T_Expression>*
            a_CONSTRAINT_PTR) const {
        if (a_CONSTRAINT_PTR == nullptr) {
            return "";
        }
        return this->format_constraint_message(a_CONSTRAINT_PTR->name());
    }

    /*************************************************************************/
    inline void print(
        const DependentIntegerVariableExtractorResult<T_Variable, T_Expression>&
            a_RESULT) const {
        const int ACTIONS_SIZE = a_RESULT.actions.size();
        for (int i = 0; i < ACTIONS_SIZE; i++) {
            const auto MESSAGE = this->format_message(a_RESULT.actions[i]);
            if (!MESSAGE.empty()) {
                utility::print_message(MESSAGE, true);
            }
        }
        for (const auto& constraint : a_RESULT.additional_constraints) {
            const auto MESSAGE =
                this->format_constraint_message(constraint.name());
            utility::print_message(MESSAGE, true);
        }
    }

    /*************************************************************************/
    inline DependentIntegerVariableExtractorResult<T_Variable, T_Expression>
    run(const option::Option& a_OPTION, const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Extracting dependent integer variables...",
                               a_IS_ENABLED_PRINT);

        auto result = this->extract(a_OPTION);
        this->apply(result);

        if (a_IS_ENABLED_PRINT) {
            this->print(result);
            utility::print_message("Done.", true);
        }
        return result;
    }
};
}  // namespace printemps::preprocess
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

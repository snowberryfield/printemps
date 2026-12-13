/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_EXTRACTOR_PARTIAL_FEASIBLE_ENUMERATOR_H__
#define PRINTEMPS_PREPROCESS_EXTRACTOR_PARTIAL_FEASIBLE_ENUMERATOR_H__

namespace printemps::preprocess {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct PartialFeasibleEnumeratorResult {
    std::vector<model_component::ConstraintGroup<T_Variable, T_Expression>>
        small_constraint_groups;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class PartialFeasibleEnumerator {
   public:
    inline static const std::string LABEL = "Partial Feasible Enumerator";

   private:
    model::Model<T_Variable, T_Expression>* m_model_ptr;
    std::vector<model_component::ConstraintGroup<T_Variable, T_Expression>>
         m_small_constraint_groups;
    bool m_is_up_to_date;

   public:
    /*************************************************************************/
    PartialFeasibleEnumerator(void) {
        this->initialize();
    }

    /*************************************************************************/
    PartialFeasibleEnumerator(
        model::Model<T_Variable, T_Expression>* a_model_ptr) {
        this->setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr = nullptr;
        m_small_constraint_groups.clear();
        m_is_up_to_date = false;
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression>* a_model_ptr) {
        this->initialize();
        m_model_ptr = a_model_ptr;
    }

    /*************************************************************************/
    inline void invalidate(void) noexcept {
        m_is_up_to_date = false;
    }

    /*************************************************************************/
    inline bool is_up_to_date(void) const noexcept {
        return m_is_up_to_date;
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::ConstraintGroup<T_Variable, T_Expression>>&
    small_constraint_groups(void) const {
        return m_small_constraint_groups;
    }

   private:
    /*************************************************************************/
    inline void build_small_constraint_groups(void) {
        std::map<
            std::vector<model_component::Variable<T_Variable, T_Expression>*>,
            std::vector<model_component::Constraint<T_Variable, T_Expression>*>>
            grouped_constraints_map;

        for (auto* constraint_ptr :
             m_model_ptr->reference().constraint.enabled_constraint_ptrs) {
            if (!constraint_ptr->structure()
                     .has_only_binary_or_selection_variable) {
                continue;
            }

            const auto& SENSITIVITIES =
                constraint_ptr->expression().sensitivities();

            std::vector<model_component::Variable<T_Variable, T_Expression>*>
                 variable_ptrs;
            bool has_selection_variable = false;

            for (const auto& sensitivity : SENSITIVITIES) {
                if (!sensitivity.first->is_fixed()) {
                    if (sensitivity.first->type() ==
                        model_component::VariableType::Selection) {
                        has_selection_variable = true;
                        break;
                    }
                    variable_ptrs.push_back(sensitivity.first);
                }
            }

            if (has_selection_variable) {
                continue;
            }

            const int NUMBER_OF_MUTABLE_VARIABLES =
                static_cast<int>(variable_ptrs.size());

            if (NUMBER_OF_MUTABLE_VARIABLES <= 2 ||
                NUMBER_OF_MUTABLE_VARIABLES > 8) {
                continue;
            }

            std::stable_sort(variable_ptrs.begin(), variable_ptrs.end(),
                             [](const auto& a_FIRST, const auto& a_SECOND) {
                                 return a_FIRST->global_index() <
                                        a_SECOND->global_index();
                             });
            grouped_constraints_map[variable_ptrs].push_back(constraint_ptr);
        }

        m_small_constraint_groups.clear();
        m_small_constraint_groups.reserve(grouped_constraints_map.size());

        for (const auto& grouped_constraints_pair : grouped_constraints_map) {
            if (grouped_constraints_pair.second.size() < 2) {
                continue;
            }
            model_component::ConstraintGroup<T_Variable, T_Expression>
                constraint_group;

            constraint_group.variable_ptrs   = grouped_constraints_pair.first;
            constraint_group.constraint_ptrs = grouped_constraints_pair.second;
            constraint_group.solutions.clear();

            m_small_constraint_groups.push_back(constraint_group);
        }
    }

    /*************************************************************************/
    inline void enumerate_feasible_solutions(
        [[maybe_unused]] const bool a_IS_ENABLED_PARALLEL,
        [[maybe_unused]] const int  a_NUMBER_OF_THREADS) {
        struct PrecomputedConstraint {
            T_Expression                     constant_value;
            T_Expression                     fixed_value;
            std::array<T_Expression, 8>      coefficients;
            model_component::ConstraintSense sense;
        };

        const int GROUPS_SIZE =
            static_cast<int>(m_small_constraint_groups.size());

#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(dynamic) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
        for (int g = 0; g < GROUPS_SIZE; g++) {
            auto&       constraint_group = m_small_constraint_groups[g];
            const auto& VARIABLE_PTRS    = constraint_group.variable_ptrs;
            const auto& CONSTRAINT_PTRS  = constraint_group.constraint_ptrs;

            const int NUMBER_OF_MUTABLE_VARIABLES =
                static_cast<int>(VARIABLE_PTRS.size());

            std::vector<PrecomputedConstraint> precomputed_constraints;
            precomputed_constraints.reserve(CONSTRAINT_PTRS.size());

            for (auto* constraint_ptr : CONSTRAINT_PTRS) {
                const auto& EXPRESSION    = constraint_ptr->expression();
                const auto& SENSITIVITIES = EXPRESSION.sensitivities();

                PrecomputedConstraint precomputed;
                precomputed.constant_value = EXPRESSION.constant_value();
                precomputed.fixed_value    = static_cast<T_Expression>(0);
                precomputed.coefficients.fill(static_cast<T_Expression>(0));
                precomputed.sense = constraint_ptr->sense();

                for (int i = 0; i < NUMBER_OF_MUTABLE_VARIABLES; i++) {
                    precomputed.coefficients[i] =
                        SENSITIVITIES.at(VARIABLE_PTRS[i]);
                }

                for (const auto& sensitivity : SENSITIVITIES) {
                    if (sensitivity.first->is_fixed()) {
                        precomputed.fixed_value +=
                            sensitivity.first->value() * sensitivity.second;
                    }
                }

                precomputed_constraints.push_back(precomputed);
            }

            const int TOTAL_PATTERNS = 1 << NUMBER_OF_MUTABLE_VARIABLES;
            constraint_group.solutions.clear();

            for (int mask = 0; mask < TOTAL_PATTERNS; mask++) {
                bool is_feasible = true;
                for (const auto& precomputed : precomputed_constraints) {
                    T_Expression value = precomputed.constant_value;
                    for (int i = 0; i < NUMBER_OF_MUTABLE_VARIABLES; i++) {
                        value +=
                            precomputed.coefficients[i] * ((mask >> i) & 1);
                    }
                    value += precomputed.fixed_value;

                    T_Expression violation = static_cast<T_Expression>(0);
                    switch (precomputed.sense) {
                        case model_component::ConstraintSense::Less:
                            violation =
                                std::max(value, static_cast<T_Expression>(0));
                            break;
                        case model_component::ConstraintSense::Equal:
                            violation = std::abs(value);
                            break;
                        case model_component::ConstraintSense::Greater:
                            violation =
                                std::max(-value, static_cast<T_Expression>(0));
                            break;
                    }

                    if (!(violation < constant::EPSILON)) {
                        is_feasible = false;
                        break;
                    }
                }

                if (!is_feasible) {
                    continue;
                }

                std::vector<std::pair<
                    model_component::Variable<T_Variable, T_Expression>*, int>>
                    solution;
                solution.reserve(NUMBER_OF_MUTABLE_VARIABLES);
                for (int i = 0; i < NUMBER_OF_MUTABLE_VARIABLES; i++) {
                    solution.push_back({VARIABLE_PTRS[i], (mask >> i) & 1});
                }

                constraint_group.solutions.push_back(std::move(solution));
            }
        }
    }

    /*************************************************************************/
    inline void filter_target_small_constraint_groups(void) {
        for (const auto& constraint_group : m_small_constraint_groups) {
            if (constraint_group.solutions.empty()) {
                throw error_handler::InfeasibleError(
                    utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Infeasibility was detected while enumerating "
                        "partial feasible solutions for small constraint "
                        "groups."));
            }
        }

        std::vector<model_component::ConstraintGroup<T_Variable, T_Expression>>
            new_small_constraint_groups;
        new_small_constraint_groups.reserve(m_small_constraint_groups.size());

        for (auto& constraint_group : m_small_constraint_groups) {
            if (constraint_group.solutions.size() <
                constraint_group.variable_ptrs.size()) {
                new_small_constraint_groups.push_back(constraint_group);
            }
        }
        m_small_constraint_groups = new_small_constraint_groups;
    }

    /*************************************************************************/
    inline void extract_variable_relationships(
        [[maybe_unused]] const bool a_IS_ENABLED_PARALLEL,
        [[maybe_unused]] const int  a_NUMBER_OF_THREADS) {
        const int GROUPS_SIZE =
            static_cast<int>(m_small_constraint_groups.size());

#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(dynamic) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
        for (int g = 0; g < GROUPS_SIZE; g++) {
            auto&       constraint_group = m_small_constraint_groups[g];
            const auto& VARIABLE_PTRS    = constraint_group.variable_ptrs;
            const auto& SOLUTIONS        = constraint_group.solutions;
            const int   VARIABLES_SIZE   = VARIABLE_PTRS.size();

            constraint_group.equal_variable_pairs.clear();
            constraint_group.not_equal_variable_pairs.clear();

            if (SOLUTIONS.empty()) {
                continue;
            }

            for (int i = 0; i < VARIABLES_SIZE; i++) {
                for (int j = i + 1; j < VARIABLES_SIZE; j++) {
                    bool is_always_equal     = true;
                    bool is_always_not_equal = true;

                    for (const auto& solution : SOLUTIONS) {
                        const int VALUE_FIRST  = solution[i].second;
                        const int VALUE_SECOND = solution[j].second;

                        if (VALUE_FIRST != VALUE_SECOND) {
                            is_always_equal = false;
                        }
                        if (VALUE_FIRST == VALUE_SECOND) {
                            is_always_not_equal = false;
                        }

                        if (!is_always_equal && !is_always_not_equal)
                            break;
                    }

                    if (is_always_equal) {
                        if (VARIABLE_PTRS[i]->global_index() <
                            VARIABLE_PTRS[j]->global_index()) {
                            constraint_group.equal_variable_pairs.emplace_back(
                                VARIABLE_PTRS[i], VARIABLE_PTRS[j]);
                        } else {
                            constraint_group.equal_variable_pairs.emplace_back(
                                VARIABLE_PTRS[j], VARIABLE_PTRS[i]);
                        }
                    } else if (is_always_not_equal) {
                        if (VARIABLE_PTRS[i]->global_index() <
                            VARIABLE_PTRS[j]->global_index()) {
                            constraint_group.not_equal_variable_pairs
                                .emplace_back(VARIABLE_PTRS[i],
                                              VARIABLE_PTRS[j]);
                        } else {
                            constraint_group.not_equal_variable_pairs
                                .emplace_back(VARIABLE_PTRS[j],
                                              VARIABLE_PTRS[i]);
                        }
                    }
                }
            }
        }
    }

   public:
    /*************************************************************************/
    inline void print(
        const PartialFeasibleEnumeratorResult<T_Variable, T_Expression>&
            a_RESULT) const {
        const int SMALL_CONSTRAINT_GROUPS_SIZE =
            a_RESULT.small_constraint_groups.size();
        if (SMALL_CONSTRAINT_GROUPS_SIZE > 0) {
            utility::print_message(
                "Following constraint groups and partial feasible solutions "
                "are found:",
                true);

            for (int i = 0; i < SMALL_CONSTRAINT_GROUPS_SIZE; i++) {
                const auto& CONSTRAINT_GROUP =
                    a_RESULT.small_constraint_groups[i];
                utility::print_info(
                    " -- Group " + utility::to_string(i, "%d") + " : #Vars = " +
                        utility::to_string(
                            CONSTRAINT_GROUP.variable_ptrs.size(), "%d") +
                        ", #Cons = " +
                        utility::to_string(
                            CONSTRAINT_GROUP.constraint_ptrs.size(), "%d") +
                        ", #Partial feas. sol = " +
                        utility::to_string(CONSTRAINT_GROUP.solutions.size(),
                                           "%d"),
                    true);
            }
        }
    }

    /*************************************************************************/
    inline PartialFeasibleEnumeratorResult<T_Variable, T_Expression> run(
        const bool a_IS_ENABLED_PRINT, const bool a_IS_ENABLED_PARALLEL,
        const int a_NUMBER_OF_THREADS) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message(
            "Enumerating partial feasible solutions for small constraint "
            "groups...",
            a_IS_ENABLED_PRINT);

        this->build_small_constraint_groups();
        this->enumerate_feasible_solutions(a_IS_ENABLED_PARALLEL,
                                           a_NUMBER_OF_THREADS);
        this->filter_target_small_constraint_groups();
        this->extract_variable_relationships(a_IS_ENABLED_PARALLEL,
                                             a_NUMBER_OF_THREADS);
        m_is_up_to_date = true;

        const PartialFeasibleEnumeratorResult<T_Variable, T_Expression> RESULT{
            m_small_constraint_groups};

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

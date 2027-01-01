/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_SELECTION_EXTRACTOR_H__
#define PRINTEMPS_PREPROCESS_SELECTION_EXTRACTOR_H__

namespace printemps::preprocess {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class SelectionExtractor {
   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;
    std::vector<model_component::Selection<T_Variable, T_Expression>>
        m_selections;

    /*************************************************************************/
    inline std::vector<model_component::Selection<T_Variable, T_Expression>>
    extract_raw_selections(void) {
        auto &set_patritioning_ptrs =
            m_model_ptr->reference().constraint_type.set_partitioning_ptrs;

        std::vector<model_component::Selection<T_Variable, T_Expression>>
            raw_selections;
        for (auto &&constraint_ptr : set_patritioning_ptrs) {
            if (!constraint_ptr->is_enabled()) {
                continue;
            }
            /**
             * NOTE: "Selection" applies only to set-partitioning constraints
             * whose original form is exactly Σ x_i = 1. For example, a
             * constraint Σ x_i = y with y fixed to 1 is mathematically a
             * set-partitioning constraint, but it is NOT treated as
             * "Selection".
             */
            if (constraint_ptr->expression().constant_value() != -1) {
                continue;
            }

            /**
             * The constant alone does not establish that form: eliminating
             * dependent variables can leave -x_1 - x_2 + 2y - 1 = 0 with y
             * fixed to 1. As a "Selection" y would pass for its selected
             * variable, so the search would never get one among the x_i and
             * dereference a null pointer. In x_1 + x_2 + y + z - 1 = 0 with y
             * fixed to 1 and z to -1, z is not even a binary variable.
             */
            const auto &SENSITIVITIES =
                constraint_ptr->expression().sensitivities();
            if (std::any_of(SENSITIVITIES.begin(), SENSITIVITIES.end(),
                            [](const auto &a_SENSITIVITY) {
                                const auto &VARIABLE = *a_SENSITIVITY.first;
                                return !VARIABLE.is_fixed_at(0) &&
                                       (a_SENSITIVITY.second != 1 ||
                                        VARIABLE.lower_bound() < 0 ||
                                        VARIABLE.upper_bound() > 1);
                            })) {
                continue;
            }

            model_component::Selection<T_Variable, T_Expression> selection(
                constraint_ptr);
            raw_selections.push_back(selection);
        }

        return raw_selections;
    }

   public:
    /*************************************************************************/
    SelectionExtractor(void) {
        this->initialize();
    }

    /*************************************************************************/
    SelectionExtractor(model::Model<T_Variable, T_Expression> *a_model_ptr) {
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
        m_selections.clear();
    }

    /*************************************************************************/
    inline void run(
        const option::selection_mode::SelectionMode &a_SELECTION_MODE,
        const bool                                   a_IS_ENABLED_PRINT) {
        switch (a_SELECTION_MODE) {
            case option::selection_mode::Off: {
                break;
            }
            case option::selection_mode::Defined: {
                extract_by_defined_order(a_IS_ENABLED_PRINT);
                break;
            }
            case option::selection_mode::Smaller: {
                extract_by_number_of_variables_order(true, a_IS_ENABLED_PRINT);
                break;
            }
            case option::selection_mode::Larger: {
                extract_by_number_of_variables_order(false, a_IS_ENABLED_PRINT);
                break;
            }
            case option::selection_mode::Independent: {
                extract_by_independent(a_IS_ENABLED_PRINT);
                break;
            }
            case option::selection_mode::UserDefined: {
                extract_by_user_defined(a_IS_ENABLED_PRINT);
                break;
            }
            default: {
                throw std::logic_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "The specified selection mode is invalid."));
            }
        }
    }

    /*************************************************************************/
    inline void extract_by_defined_order(const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Extracting selection by defined order...",
                               a_IS_ENABLED_PRINT);

        std::vector<model_component::Selection<T_Variable, T_Expression>>
             selections;
        auto raw_selections = this->extract_raw_selections();

        std::vector<model_component::Variable<T_Variable, T_Expression> *>
            extracted_variable_ptrs;

        for (auto &&selection : raw_selections) {
            bool has_overlap = false;
            for (auto &&variable_ptr : selection.variable_ptrs) {
                if (variable_ptr->is_fixed_at(0)) {
                    continue;
                }
                if (std::find(extracted_variable_ptrs.begin(),
                              extracted_variable_ptrs.end(),
                              variable_ptr) != extracted_variable_ptrs.end()) {
                    has_overlap = true;
                    break;
                }
            }

            if (has_overlap) {
                continue;
            }

            utility::print_message(  //
                "The constraint " + selection.constraint_ptr->name() +
                    " was detected as selection constraint.",
                a_IS_ENABLED_PRINT);
            selections.push_back(selection);
            extracted_variable_ptrs.insert(extracted_variable_ptrs.end(),
                                           selection.variable_ptrs.begin(),
                                           selection.variable_ptrs.end());
        }

        for (auto &&selection : selections) {
            selection.constraint_ptr->disable();
            selection.setup_related_constraint_ptrs();
        }

        m_selections = selections;
        m_model_ptr->builder().setup_selections(selections);

        utility::print_message("Done.", a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void extract_by_number_of_variables_order(
        const bool a_IS_SMALLER_ORDER, const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        if (a_IS_SMALLER_ORDER) {
            utility::print_message(
                "Extracting selection by order of smaller number of "
                "variables...",
                a_IS_ENABLED_PRINT);
        } else {
            utility::print_message(
                "Extracting selection by order of larger number of "
                "variables... ",
                a_IS_ENABLED_PRINT);
        }

        std::vector<model_component::Selection<T_Variable, T_Expression>>
             selections;
        auto raw_selections = this->extract_raw_selections();

        if (a_IS_SMALLER_ORDER) {
            std::stable_sort(raw_selections.begin(), raw_selections.end(),
                             [](const auto &a_LHS, const auto &a_RHS) {
                                 return a_LHS.variable_ptrs.size() <
                                        a_RHS.variable_ptrs.size();
                             });
        } else {
            std::stable_sort(raw_selections.begin(), raw_selections.end(),
                             [](const auto &a_LHS, const auto &a_RHS) {
                                 return a_LHS.variable_ptrs.size() >
                                        a_RHS.variable_ptrs.size();
                             });
        }

        std::vector<model_component::Variable<T_Variable, T_Expression> *>
            extracted_variable_ptrs;

        for (auto &&selection : raw_selections) {
            bool has_overlap = false;
            for (auto &&variable_ptr : selection.variable_ptrs) {
                if (variable_ptr->is_fixed_at(0)) {
                    continue;
                }
                if (std::find(extracted_variable_ptrs.begin(),
                              extracted_variable_ptrs.end(),
                              variable_ptr) != extracted_variable_ptrs.end()) {
                    has_overlap = true;
                    break;
                }
            }

            if (has_overlap) {
                continue;
            }

            utility::print_message(  //
                "The constraint " + selection.constraint_ptr->name() +
                    " was detected as selection constraint.",
                a_IS_ENABLED_PRINT);
            selections.push_back(selection);
            extracted_variable_ptrs.insert(extracted_variable_ptrs.end(),
                                           selection.variable_ptrs.begin(),
                                           selection.variable_ptrs.end());
        }

        for (auto &&selection : selections) {
            selection.constraint_ptr->disable();
            selection.setup_related_constraint_ptrs();
        }

        m_selections = selections;
        m_model_ptr->builder().setup_selections(selections);

        utility::print_message("Done.", a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void extract_by_independent(const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Extracting independent selection variables...",
                               a_IS_ENABLED_PRINT);

        auto      raw_selections      = this->extract_raw_selections();
        const int RAW_SELECTIONS_SIZE = raw_selections.size();

        std::unordered_map<
            model_component::Variable<T_Variable, T_Expression> *, int>
            variable_count;
        variable_count.reserve(64 * RAW_SELECTIONS_SIZE);

        for (auto &&selection : raw_selections) {
            for (auto &&variable_ptr : selection.variable_ptrs) {
                if (!variable_ptr->is_fixed_at(0)) {
                    variable_count[variable_ptr]++;
                }
            }
        }

        std::vector<model_component::Selection<T_Variable, T_Expression>>
            selections;
        std::vector<model_component::Variable<T_Variable, T_Expression> *>
            extracted_variable_ptrs;

        for (int i = 0; i < RAW_SELECTIONS_SIZE; i++) {
            bool has_overlap = false;
            for (auto &&variable_ptr : raw_selections[i].variable_ptrs) {
                if (variable_ptr->is_fixed_at(0)) {
                    continue;
                }

                if (variable_count[variable_ptr] > 1) {
                    has_overlap = true;
                    break;
                }
            }

            if (has_overlap) {
                continue;
            }

            utility::print_message(
                "The constraint " + raw_selections[i].constraint_ptr->name() +
                    " was detected as selection constraint.",
                a_IS_ENABLED_PRINT);
            selections.push_back(raw_selections[i]);
            extracted_variable_ptrs.insert(
                extracted_variable_ptrs.end(),
                raw_selections[i].variable_ptrs.begin(),
                raw_selections[i].variable_ptrs.end());
        }

        for (auto &&selection : selections) {
            selection.constraint_ptr->disable();
            selection.setup_related_constraint_ptrs();
        }

        m_selections = selections;
        m_model_ptr->builder().setup_selections(selections);

        utility::print_message("Done.", a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void extract_by_user_defined(const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Extracting user-defined selection variables...",
                               a_IS_ENABLED_PRINT);

        std::vector<model_component::Selection<T_Variable, T_Expression>>
            selections;

        auto raw_selections = this->extract_raw_selections();

        std::vector<model_component::Variable<T_Variable, T_Expression> *>
            extracted_variable_ptrs;

        for (auto &&selection : raw_selections) {
            if (!selection.constraint_ptr->is_user_defined_selection()) {
                continue;
            }

            bool has_overlap = false;
            for (auto &&variable_ptr : selection.variable_ptrs) {
                if (variable_ptr->is_fixed_at(0)) {
                    continue;
                }
                if (std::find(extracted_variable_ptrs.begin(),
                              extracted_variable_ptrs.end(),
                              variable_ptr) != extracted_variable_ptrs.end()) {
                    has_overlap = true;
                    break;
                }
            }

            if (has_overlap) {
                continue;
            }

            utility::print_message(  //
                "The constraint " + selection.constraint_ptr->name() +
                    " was detected as selection constraint.",
                a_IS_ENABLED_PRINT);
            selections.push_back(selection);
            extracted_variable_ptrs.insert(extracted_variable_ptrs.end(),
                                           selection.variable_ptrs.begin(),
                                           selection.variable_ptrs.end());
        }

        for (auto &&selection : selections) {
            selection.constraint_ptr->disable();
            selection.setup_related_constraint_ptrs();
        }

        m_selections = selections;
        m_model_ptr->builder().setup_selections(selections);

        utility::print_message("Done.", a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::Selection<T_Variable, T_Expression>> &
    selections(void) const {
        return m_selections;
    }

    /*************************************************************************/
    inline std::vector<model_component::Selection<T_Variable, T_Expression>> &
    selections(void) {
        return m_selections;
    }
};
}  // namespace printemps::preprocess
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_EXTRACTOR_SELECTION_EXTRACTOR_H__
#define PRINTEMPS_PREPROCESS_EXTRACTOR_SELECTION_EXTRACTOR_H__

namespace printemps::preprocess {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct SelectionExtractorResult {
    std::vector<model_component::Selection<T_Variable, T_Expression>>
        selections;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class SelectionExtractor {
   public:
    inline static const std::string LABEL = "Selection Extractor";

   private:
    model::Model<T_Variable, T_Expression>* m_model_ptr;

   public:
    /*************************************************************************/
    SelectionExtractor(void) {
        this->initialize();
    }

    /*************************************************************************/
    SelectionExtractor(model::Model<T_Variable, T_Expression>* a_model_ptr) {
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

   private:
    /*************************************************************************/
    inline std::vector<model_component::Selection<T_Variable, T_Expression>>
    extract_raw_selections(void) {
        auto& set_partitioning_ptrs =
            m_model_ptr->reference().constraint_type.set_partitioning_ptrs;

        std::vector<model_component::Selection<T_Variable, T_Expression>>
            raw_selections;
        for (auto&& constraint_ptr : set_partitioning_ptrs) {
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

            model_component::Selection<T_Variable, T_Expression> selection(
                constraint_ptr);
            raw_selections.push_back(selection);
        }

        return raw_selections;
    }

    /*************************************************************************/
    inline std::vector<model_component::Selection<T_Variable, T_Expression>>
    filter_overlapping_selections(
        const std::vector<model_component::Selection<T_Variable, T_Expression>>&
            a_RAW_SELECTIONS) {
        std::vector<model_component::Selection<T_Variable, T_Expression>>
            selections;
        std::unordered_set<model_component::Variable<T_Variable, T_Expression>*>
            extracted_variable_ptrs;
        extracted_variable_ptrs.reserve(64 * a_RAW_SELECTIONS.size());

        for (auto&& selection : a_RAW_SELECTIONS) {
            bool has_overlap = false;
            for (auto&& variable_ptr : selection.variable_ptrs) {
                if (variable_ptr->is_fixed_at(0)) {
                    continue;
                }
                if (extracted_variable_ptrs.find(variable_ptr) !=
                    extracted_variable_ptrs.end()) {
                    has_overlap = true;
                    break;
                }
            }

            if (has_overlap) {
                continue;
            }

            selections.push_back(selection);
            extracted_variable_ptrs.insert(selection.variable_ptrs.begin(),
                                           selection.variable_ptrs.end());
        }
        return selections;
    }

   public:
    /*************************************************************************/
    inline std::vector<model_component::Selection<T_Variable, T_Expression>>
    extract_by_defined_order(void) {
        return this->filter_overlapping_selections(
            this->extract_raw_selections());
    }

    /*************************************************************************/
    inline std::vector<model_component::Selection<T_Variable, T_Expression>>
    extract_by_number_of_variables_order(const bool a_IS_SMALLER_ORDER) {
        auto raw_selections = this->extract_raw_selections();
        if (a_IS_SMALLER_ORDER) {
            std::stable_sort(raw_selections.begin(), raw_selections.end(),
                             [](const auto& a_LHS, const auto& a_RHS) {
                                 return a_LHS.variable_ptrs.size() <
                                        a_RHS.variable_ptrs.size();
                             });
        } else {
            std::stable_sort(raw_selections.begin(), raw_selections.end(),
                             [](const auto& a_LHS, const auto& a_RHS) {
                                 return a_LHS.variable_ptrs.size() >
                                        a_RHS.variable_ptrs.size();
                             });
        }
        return this->filter_overlapping_selections(raw_selections);
    }

    /*************************************************************************/
    inline std::vector<model_component::Selection<T_Variable, T_Expression>>
    extract_by_independent(void) {
        auto      raw_selections      = this->extract_raw_selections();
        const int RAW_SELECTIONS_SIZE = raw_selections.size();

        std::unordered_map<model_component::Variable<T_Variable, T_Expression>*,
                           int>
            variable_count;
        variable_count.reserve(64 * RAW_SELECTIONS_SIZE);

        for (auto&& selection : raw_selections) {
            for (auto&& variable_ptr : selection.variable_ptrs) {
                if (!variable_ptr->is_fixed_at(0)) {
                    variable_count[variable_ptr]++;
                }
            }
        }

        std::vector<model_component::Selection<T_Variable, T_Expression>>
            selections;
        for (int i = 0; i < RAW_SELECTIONS_SIZE; i++) {
            bool has_overlap = false;
            for (auto&& variable_ptr : raw_selections[i].variable_ptrs) {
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
            selections.push_back(raw_selections[i]);
        }
        return selections;
    }

    /*************************************************************************/
    inline std::vector<model_component::Selection<T_Variable, T_Expression>>
    extract_by_user_defined(void) {
        auto raw_selections = this->extract_raw_selections();
        std::vector<model_component::Selection<T_Variable, T_Expression>>
            user_defined_selections;
        for (auto&& selection : raw_selections) {
            if (selection.constraint_ptr->is_user_defined_selection()) {
                user_defined_selections.push_back(selection);
            }
        }
        return this->filter_overlapping_selections(user_defined_selections);
    }

    /*************************************************************************/
    inline std::vector<model_component::Selection<T_Variable, T_Expression>>
    extract(const option::selection_mode::SelectionMode& a_SELECTION_MODE) {
        switch (a_SELECTION_MODE) {
            case option::selection_mode::Off: {
                return {};
            }
            case option::selection_mode::Defined: {
                return this->extract_by_defined_order();
            }
            case option::selection_mode::Smaller: {
                return this->extract_by_number_of_variables_order(true);
            }
            case option::selection_mode::Larger: {
                return this->extract_by_number_of_variables_order(false);
            }
            case option::selection_mode::Independent: {
                return this->extract_by_independent();
            }
            case option::selection_mode::UserDefined: {
                return this->extract_by_user_defined();
            }
            default: {
                throw std::logic_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "The specified selection mode is invalid."));
            }
        }
    }

    /*************************************************************************/
    inline void apply(
        std::vector<model_component::Selection<T_Variable, T_Expression>>&
                                    a_selections,
        [[maybe_unused]] const bool a_IS_ENABLED_PARALLEL,
        [[maybe_unused]] const int  a_NUMBER_OF_THREADS) {
        const int SELECTIONS_SIZE = static_cast<int>(a_selections.size());
#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(static) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
        for (int i = 0; i < SELECTIONS_SIZE; i++) {
            a_selections[i].constraint_ptr->disable();
            a_selections[i].setup_related_constraint_ptrs();
        }

        m_model_ptr->builder().setup_selections(a_selections);
    }

    /*************************************************************************/
    inline void apply(
        const std::vector<model_component::Selection<T_Variable, T_Expression>>&
                   a_SELECTIONS,
        const bool a_IS_ENABLED_PARALLEL, const int a_NUMBER_OF_THREADS) {
        auto selections = a_SELECTIONS;
        this->apply(selections, a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);
    }

    /*************************************************************************/
    inline std::string format_message(
        const model_component::Selection<T_Variable, T_Expression>& a_SELECTION)
        const {
        if (a_SELECTION.constraint_ptr == nullptr) {
            return "";
        }
        return "Detect selection: " + a_SELECTION.constraint_ptr->name();
    }

    /*************************************************************************/
    inline void print(const SelectionExtractorResult<T_Variable, T_Expression>&
                          a_RESULT) const {
        for (const auto& selection : a_RESULT.selections) {
            const auto MESSAGE = this->format_message(selection);
            if (!MESSAGE.empty()) {
                utility::print_message(MESSAGE, true);
            }
        }
    }

    /*************************************************************************/
    inline SelectionExtractorResult<T_Variable, T_Expression> run(
        const option::selection_mode::SelectionMode& a_SELECTION_MODE,
        const bool a_IS_ENABLED_PRINT, const bool a_IS_ENABLED_PARALLEL,
        const int a_NUMBER_OF_THREADS) {
        if (a_SELECTION_MODE == option::selection_mode::Off) {
            return {};
        }

        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Extracting selection variables...",
                               a_IS_ENABLED_PRINT);

        const auto SELECTIONS = this->extract(a_SELECTION_MODE);
        this->apply(SELECTIONS, a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);

        SelectionExtractorResult<T_Variable, T_Expression> RESULT{SELECTIONS};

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

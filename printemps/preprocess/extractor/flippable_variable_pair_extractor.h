/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_EXTRACTOR_FLIPPABLE_VARIABLE_PAIR_EXTRACTOR_H__
#define PRINTEMPS_PREPROCESS_EXTRACTOR_FLIPPABLE_VARIABLE_PAIR_EXTRACTOR_H__

#include "flippable_variable_pair.h"

namespace printemps::preprocess {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct FlippableVariablePairExtractorResult {
    std::vector<FlippableVariablePair<T_Variable, T_Expression>> pairs;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class FlippableVariablePairExtractor {
   public:
    inline static const std::string LABEL = "Flippable Variable Pair Extractor";

   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

   public:
    /*************************************************************************/
    FlippableVariablePairExtractor(void) {
        this->initialize();
    }

    /*************************************************************************/
    FlippableVariablePairExtractor(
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
    inline std::vector<FlippableVariablePair<T_Variable, T_Expression>> extract(
        const int                   a_MINIMUM_COMMON_ELEMENT,  //
        [[maybe_unused]] const bool a_IS_ENABLED_PARALLEL,     //
        [[maybe_unused]] const int  a_NUMBER_OF_THREADS) {
        if (m_model_ptr == nullptr) {
            return {};
        }

        const auto &CONSTRAINT_PTRS =
            m_model_ptr->reference().constraint.enabled_constraint_ptrs;

        std::unordered_set<
            model_component::Variable<T_Variable, T_Expression> *>
            variable_ptrs_set;
        for (const auto &constraint_ptr : CONSTRAINT_PTRS) {
            for (const auto &sensitivity :
                 constraint_ptr->expression().sensitivities()) {
                auto variable_ptr = sensitivity.first;
                if (!variable_ptr->is_fixed() &&
                    (variable_ptr->type() ==
                         model_component::VariableType::Binary ||
                     variable_ptr->type() ==
                         model_component::VariableType::Selection) &&
                    static_cast<int>(
                        variable_ptr->related_constraint_ptrs().size()) >=
                        a_MINIMUM_COMMON_ELEMENT) {
                    variable_ptrs_set.insert(variable_ptr);
                }
            }
        }
        auto      variable_ptrs  = utility::to_vector(variable_ptrs_set);
        const int VARIABLES_SIZE = variable_ptrs.size();

        std::vector<std::vector<
            model_component::Constraint<T_Variable, T_Expression> *>>
            sorted_constraint_ptrs(VARIABLES_SIZE);
#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(static) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
        for (int i = 0; i < VARIABLES_SIZE; i++) {
            sorted_constraint_ptrs[i] =
                variable_ptrs[i]->related_constraint_ptrs();
        }

        std::vector<
            std::vector<FlippableVariablePair<T_Variable, T_Expression>>>
            pairs_by_variable(VARIABLES_SIZE);

#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(dynamic, 16) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
        for (int i = 0; i < VARIABLES_SIZE; i++) {
            const auto &CONSTRAINT_PTRS_FIRST = sorted_constraint_ptrs[i];
            const int   FIRST_SIZE =
                static_cast<int>(CONSTRAINT_PTRS_FIRST.size());

            for (int j = i + 1; j < VARIABLES_SIZE; j++) {
                const auto &CONSTRAINT_PTRS_SECOND = sorted_constraint_ptrs[j];
                const int   SECOND_SIZE =
                    static_cast<int>(CONSTRAINT_PTRS_SECOND.size());

                if (CONSTRAINT_PTRS_FIRST.back()->global_index() <
                        CONSTRAINT_PTRS_SECOND.front()->global_index() ||
                    CONSTRAINT_PTRS_SECOND.back()->global_index() <
                        CONSTRAINT_PTRS_FIRST.front()->global_index()) {
                    continue;
                }

                int first_index               = 0;
                int second_index              = 0;
                int number_of_common_elements = 0;

                while (first_index < FIRST_SIZE && second_index < SECOND_SIZE) {
                    if (number_of_common_elements +
                            std::min(FIRST_SIZE - first_index,
                                     SECOND_SIZE - second_index) <
                        a_MINIMUM_COMMON_ELEMENT) {
                        break;
                    }
                    const int FIRST_GLOBAL_INDEX =
                        CONSTRAINT_PTRS_FIRST[first_index]->global_index();
                    const int SECOND_GLOBAL_INDEX =
                        CONSTRAINT_PTRS_SECOND[second_index]->global_index();

                    if (FIRST_GLOBAL_INDEX == SECOND_GLOBAL_INDEX) {
                        number_of_common_elements++;
                        first_index++;
                        second_index++;
                    } else if (FIRST_GLOBAL_INDEX < SECOND_GLOBAL_INDEX) {
                        first_index++;
                    } else {
                        second_index++;
                    }
                }

                if (number_of_common_elements >= a_MINIMUM_COMMON_ELEMENT) {
                    const double OVERLAP_RATE =
                        static_cast<double>(number_of_common_elements) /
                        static_cast<double>(FIRST_SIZE + SECOND_SIZE -
                                            number_of_common_elements);
                    pairs_by_variable[i].emplace_back(
                        variable_ptrs[i], variable_ptrs[j],
                        number_of_common_elements, OVERLAP_RATE);
                }
            }
        }

        std::vector<FlippableVariablePair<T_Variable, T_Expression>> pairs;
        int total_pairs = 0;
        for (int i = 0; i < VARIABLES_SIZE; i++) {
            total_pairs += static_cast<int>(pairs_by_variable[i].size());
        }
        pairs.reserve(total_pairs);

        for (int i = 0; i < VARIABLES_SIZE; i++) {
            for (auto &pair : pairs_by_variable[i]) {
                pairs.push_back(std::move(pair));
            }
        }
        std::stable_sort(pairs.begin(), pairs.end(),
                         [](const auto &a_FIRST, const auto &a_SECOND) {
                             return a_FIRST.overlap_rate >
                                    a_SECOND.overlap_rate;
                         });

        return pairs;
    }

    /*************************************************************************/
    inline std::string format_message(
        const FlippableVariablePair<T_Variable, T_Expression> &a_PAIR) const {
        if (a_PAIR.variable_ptr_first == nullptr ||
            a_PAIR.variable_ptr_second == nullptr) {
            return "";
        }
        return "Detect flippable pair: (" + a_PAIR.variable_ptr_first->name() +
               ", " + a_PAIR.variable_ptr_second->name() +
               ") (overlap: " + std::to_string(a_PAIR.overlap_rate) +
               ", common: " + std::to_string(a_PAIR.number_of_common_elements) +
               ")";
    }

    /*************************************************************************/
    inline void print(
        const FlippableVariablePairExtractorResult<T_Variable, T_Expression>
            &a_RESULT) const {
        for (const auto &pair : a_RESULT.pairs) {
            const auto MESSAGE = this->format_message(pair);
            if (!MESSAGE.empty()) {
                utility::print_message(MESSAGE, true);
            }
        }
    }

    /*************************************************************************/
    inline void write_pairs(
        const std::string &a_FILE_NAME,
        const std::vector<FlippableVariablePair<T_Variable, T_Expression>>
            &a_PAIRS) const {
        std::ofstream ofs(a_FILE_NAME);
        for (const auto &pair : a_PAIRS) {
            ofs << pair.variable_ptr_first->name() << " "
                << pair.variable_ptr_second->name() << " "
                << pair.variable_ptr_first->related_constraint_ptrs().size()
                << " "
                << pair.variable_ptr_second->related_constraint_ptrs().size()
                << " " << pair.number_of_common_elements << " "
                << pair.overlap_rate << " \n";
        }
        ofs.close();
    }

    /*************************************************************************/
    inline void write_pairs(
        const std::string &a_FILE_NAME,
        const FlippableVariablePairExtractorResult<T_Variable, T_Expression>
            &a_RESULT) const {
        this->write_pairs(a_FILE_NAME, a_RESULT.pairs);
    }

    /*************************************************************************/
    inline FlippableVariablePairExtractorResult<T_Variable, T_Expression> run(
        const int  a_MINIMUM_COMMON_ELEMENT,  //
        const bool a_IS_ENABLED_PRINT,        //
        const bool a_IS_ENABLED_PARALLEL,     //
        const int  a_NUMBER_OF_THREADS) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Extracting flippable variable pairs...",
                               a_IS_ENABLED_PRINT);

        const auto PAIRS =
            this->extract(a_MINIMUM_COMMON_ELEMENT, a_IS_ENABLED_PARALLEL,
                          a_NUMBER_OF_THREADS);
        const FlippableVariablePairExtractorResult<T_Variable, T_Expression>
            RESULT{PAIRS};

        if (a_IS_ENABLED_PRINT) {
            this->print(RESULT);
            utility::print_message(std::to_string(RESULT.pairs.size()) +
                                       " flippable variable pairs were found.",
                                   true);
            utility::print_message("Done.", true);
        }
        return RESULT;
    }
};
using IPFlippableVariablePairExtractor =
    FlippableVariablePairExtractor<int, double>;
}  // namespace printemps::preprocess
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

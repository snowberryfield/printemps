/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_EXTRACTOR_DEPENDENT_BINARY_VARIABLE_EXTRACTOR_H__
#define PRINTEMPS_PREPROCESS_EXTRACTOR_DEPENDENT_BINARY_VARIABLE_EXTRACTOR_H__

namespace printemps::preprocess {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct DependentBinaryVariableAction {
    model_component::Variable<T_Variable, T_Expression> *variable_ptr;
    model_component::Variable<T_Variable, T_Expression>
        *representative_variable_ptr;
    int  parity;  // 0: x = y, 1: x = 1 - y

    /*************************************************************************/
    DependentBinaryVariableAction(void)
        : variable_ptr(nullptr),
          representative_variable_ptr(nullptr),
          parity(0) {
    }

    /*************************************************************************/
    DependentBinaryVariableAction(
        model_component::Variable<T_Variable, T_Expression> *a_variable_ptr,
        model_component::Variable<T_Variable, T_Expression>
                 *a_representative_variable_ptr,
        const int a_PARITY)
        : variable_ptr(a_variable_ptr),
          representative_variable_ptr(a_representative_variable_ptr),
          parity(a_PARITY) {
    }
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct DependentBinaryVariableExtractorResult {
    std::vector<model_component::Constraint<T_Variable, T_Expression> *>
        target_constraint_ptrs;
    std::vector<DependentBinaryVariableAction<T_Variable, T_Expression>>
        actions;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class DependentBinaryVariableExtractor {
   public:
    inline static const std::string LABEL =
        "Dependent Binary Variable Extractor";

   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

   public:
    /*************************************************************************/
    DependentBinaryVariableExtractor(void) {
        this->initialize();
    }

    /*************************************************************************/
    DependentBinaryVariableExtractor(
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
        m_model_ptr = a_model_ptr;
    }

    /*************************************************************************/
    inline DependentBinaryVariableExtractorResult<T_Variable, T_Expression>
    extract(const option::Option &a_OPTION) {
        auto &reference = m_model_ptr->reference().constraint_type;

        std::vector<std::vector<
            model_component::Constraint<T_Variable, T_Expression> *> *>
            constraint_ptrs_ptrs;

        if (a_OPTION.preprocess.is_enabled_extract_dependent_exclusive_or) {
            constraint_ptrs_ptrs.push_back(&reference.exclusive_or_ptrs);
        }
        if (a_OPTION.preprocess.is_enabled_extract_dependent_exclusive_nor) {
            constraint_ptrs_ptrs.push_back(&reference.exclusive_nor_ptrs);
        }
        if (a_OPTION.preprocess
                .is_enabled_extract_dependent_trinomial_exclusive_nor) {
            constraint_ptrs_ptrs.push_back(
                &reference.trinomial_exclusive_nor_ptrs);
        }
        if (a_OPTION.preprocess.is_enabled_extract_dependent_all_or_nothing) {
            constraint_ptrs_ptrs.push_back(&reference.all_or_nothing_ptrs);
        }

        std::unordered_set<
            model_component::Variable<T_Variable, T_Expression> *>
            variable_ptrs;
        std::vector<model_component::Constraint<T_Variable, T_Expression> *>
            target_constraint_ptrs;

        for (const auto &constraint_ptrs : constraint_ptrs_ptrs) {
            for (const auto &constraint_ptr : *constraint_ptrs) {
                if (!constraint_ptr->is_enabled() ||
                    constraint_ptr->is_defining_dependent_variable()) {
                    continue;
                }
                const auto NOMIAL = constraint_ptr->to_multinomial_constraint();
                for (const auto &variable_ptr : NOMIAL.variable_ptrs) {
                    variable_ptrs.insert(variable_ptr);
                }
                target_constraint_ptrs.push_back(constraint_ptr);
            }
        }

        std::vector<model_component::Variable<T_Variable, T_Expression> *>
            variable_ptr_vector(variable_ptrs.begin(), variable_ptrs.end());
        std::stable_sort(variable_ptr_vector.begin(), variable_ptr_vector.end(),
                         [](const auto &a_FIRST, const auto &a_SECOND) {
                             return a_FIRST->global_index() <
                                    a_SECOND->global_index();
                         });

        utility::graph::UnionFind<
            model_component::Variable<T_Variable, T_Expression> *>
            uf(variable_ptr_vector);

        bool is_consistent = true;
        if (a_OPTION.preprocess.is_enabled_extract_dependent_exclusive_or) {
            for (const auto &constraint_ptr : reference.exclusive_or_ptrs) {
                if (!constraint_ptr->is_enabled() ||
                    constraint_ptr->is_defining_dependent_variable()) {
                    continue;
                }
                const auto NOMIAL = constraint_ptr->to_binomial_constraint();
                is_consistent &= uf.unite(NOMIAL.variable_ptrs[0],
                                          NOMIAL.variable_ptrs[1], 1);
            }
        }

        if (a_OPTION.preprocess.is_enabled_extract_dependent_exclusive_nor) {
            for (const auto &constraint_ptr : reference.exclusive_nor_ptrs) {
                if (!constraint_ptr->is_enabled() ||
                    constraint_ptr->is_defining_dependent_variable()) {
                    continue;
                }
                const auto NOMIAL = constraint_ptr->to_binomial_constraint();
                is_consistent &= uf.unite(NOMIAL.variable_ptrs[0],
                                          NOMIAL.variable_ptrs[1], 0);
            }
        }

        if (a_OPTION.preprocess
                .is_enabled_extract_dependent_trinomial_exclusive_nor) {
            for (const auto &constraint_ptr :
                 reference.trinomial_exclusive_nor_ptrs) {
                if (!constraint_ptr->is_enabled() ||
                    constraint_ptr->is_defining_dependent_variable()) {
                    continue;
                }
                const auto NOMIAL = constraint_ptr->to_trinomial_constraint();
                is_consistent &= uf.unite(NOMIAL.variable_ptrs[0],
                                          NOMIAL.variable_ptrs[1], 0);
                is_consistent &= uf.unite(NOMIAL.variable_ptrs[0],
                                          NOMIAL.variable_ptrs[2], 0);
            }
        }

        if (a_OPTION.preprocess.is_enabled_extract_dependent_all_or_nothing) {
            for (const auto &constraint_ptr : reference.all_or_nothing_ptrs) {
                if (!constraint_ptr->is_enabled() ||
                    constraint_ptr->is_defining_dependent_variable()) {
                    continue;
                }
                const auto NOMIAL = constraint_ptr->to_multinomial_constraint();
                const int  VARIABLES_SIZE = NOMIAL.variable_ptrs.size();
                for (int i = 1; i < VARIABLES_SIZE; i++) {
                    is_consistent &= uf.unite(NOMIAL.variable_ptrs[0],
                                              NOMIAL.variable_ptrs[i], 0);
                }
            }
        }

        if (a_OPTION.preprocess
                .is_enabled_extract_dependent_using_partial_feasible_enumeration) {
            auto &constraint_groups = m_model_ptr->partial_feasible_enumerator()
                                          .small_constraint_groups();
            for (const auto &constraint_group : constraint_groups) {
                const auto &EQUAL_VARIABLE_PAIRS =
                    constraint_group.equal_variable_pairs;
                for (const auto &equal_variable_pair : EQUAL_VARIABLE_PAIRS) {
                    is_consistent &= uf.unite(equal_variable_pair.first,
                                              equal_variable_pair.second, 0);
                }
                const auto &NOT_EQUAL_VARIABLE_PAIRS =
                    constraint_group.not_equal_variable_pairs;
                for (const auto &not_equal_variable_pair :
                     NOT_EQUAL_VARIABLE_PAIRS) {
                    is_consistent &=
                        uf.unite(not_equal_variable_pair.first,
                                 not_equal_variable_pair.second, 1);
                }
            }
        }

        if (!is_consistent) {
            throw error_handler::InfeasibleError(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Infeasibility was detected while extracting dependent binary "
                "variables."));
        }

        DependentBinaryVariableExtractorResult<T_Variable, T_Expression> result;
        result.target_constraint_ptrs = std::move(target_constraint_ptrs);

        const auto GROUPS = uf.groups();
        for (const auto &group : GROUPS) {
            auto      representative_variable_ptr = group.root;
            const int MEMBERS_SIZE                = group.members.size();
            if (MEMBERS_SIZE <= 1) {
                continue;
            }
            for (int i = 0; i < MEMBERS_SIZE; i++) {
                auto variable_ptr = group.members[i].first;
                if (variable_ptr == representative_variable_ptr) {
                    continue;
                }

                const int PARITY = uf.parity_between(
                    variable_ptr, representative_variable_ptr);

                result.actions.emplace_back(
                    variable_ptr, representative_variable_ptr, PARITY);
            }
        }
        return result;
    }

    /*************************************************************************/
    inline void apply(
        const DependentBinaryVariableExtractorResult<T_Variable, T_Expression>
            &a_RESULT) {
        for (auto &constraint_ptr : a_RESULT.target_constraint_ptrs) {
            constraint_ptr->disable();
            constraint_ptr->set_is_defining_dependent_variable(true);
        }

        const int ACTIONS_SIZE = static_cast<int>(a_RESULT.actions.size());
        if (ACTIONS_SIZE == 0) {
            return;
        }

        auto &proxy = m_model_ptr->component_creator().create_expressions(
            m_model_ptr->component_creator().make_unique_expression_name(
                "additional"),
            ACTIONS_SIZE);

        for (int i = 0; i < ACTIONS_SIZE; i++) {
            const auto &ACTION = a_RESULT.actions[i];
            if (ACTION.parity == 0) {
                proxy(i) = ACTION.representative_variable_ptr->to_expression();
            } else {
                proxy(i) = 1 - *ACTION.representative_variable_ptr;
            }
            proxy(i).set_name(ACTION.variable_ptr->name() + "_dependent");
            proxy(i).set_flat_index(i);
            proxy(i).disable();
            ACTION.variable_ptr->set_dependent_expression_ptr(&proxy(i));
        }
    }

    /*************************************************************************/
    inline std::string format_message(
        const DependentBinaryVariableAction<T_Variable, T_Expression> &a_ACTION)
        const {
        if (a_ACTION.variable_ptr == nullptr ||
            a_ACTION.representative_variable_ptr == nullptr) {
            return "";
        }
        if (a_ACTION.parity == 0) {
            return "Extract dependent variable: " +
                   a_ACTION.variable_ptr->name() + " = " +
                   a_ACTION.representative_variable_ptr->name();
        } else {
            return "Extract dependent variable: " +
                   a_ACTION.variable_ptr->name() + " = 1 - " +
                   a_ACTION.representative_variable_ptr->name();
        }
    }

    /*************************************************************************/
    inline void print(
        const DependentBinaryVariableExtractorResult<T_Variable, T_Expression>
            &a_RESULT) const {
        for (const auto &action : a_RESULT.actions) {
            const auto MESSAGE = this->format_message(action);
            if (!MESSAGE.empty()) {
                utility::print_message(MESSAGE, true);
            }
        }
    }

    /*************************************************************************/
    inline DependentBinaryVariableExtractorResult<T_Variable, T_Expression> run(
        const option::Option &a_OPTION, const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Extracting dependent binary variables...",
                               a_IS_ENABLED_PRINT);

        const auto RESULT = this->extract(a_OPTION);
        this->apply(RESULT);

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

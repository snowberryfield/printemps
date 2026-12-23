/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_EXTRACTOR_DEPENDENT_VARIABLE_ELIMINATOR_H__
#define PRINTEMPS_PREPROCESS_EXTRACTOR_DEPENDENT_VARIABLE_ELIMINATOR_H__

namespace printemps::preprocess {
/*****************************************************************************/
enum class DependentVariableEliminationTargetType {
    Objective,
    Constraint,
    Expression,
    DependentExpression
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct DependentVariableEliminationAction {
    model_component::Variable<T_Variable, T_Expression> *variable_ptr;
    DependentVariableEliminationTargetType               target_type;
    std::string                                          target_name;

    /*************************************************************************/
    DependentVariableEliminationAction(void)
        : variable_ptr(nullptr),
          target_type(DependentVariableEliminationTargetType::Objective),
          target_name("") {
    }

    /*************************************************************************/
    DependentVariableEliminationAction(
        model_component::Variable<T_Variable, T_Expression> *a_variable_ptr,
        const DependentVariableEliminationTargetType         a_TARGET_TYPE)
        : variable_ptr(a_variable_ptr),
          target_type(a_TARGET_TYPE),
          target_name("") {
    }

    /*************************************************************************/
    DependentVariableEliminationAction(
        model_component::Variable<T_Variable, T_Expression> *a_variable_ptr,
        const DependentVariableEliminationTargetType         a_TARGET_TYPE,
        const std::string                                   &a_TARGET_NAME)
        : variable_ptr(a_variable_ptr),
          target_type(a_TARGET_TYPE),
          target_name(a_TARGET_NAME) {
    }
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct DependentVariableEliminatorResult {
    std::vector<DependentVariableEliminationAction<T_Variable, T_Expression>>
        actions;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class DependentVariableEliminator {
   public:
    inline static const std::string LABEL = "Dependent Variable Eliminator";

   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

   public:
    /*************************************************************************/
    DependentVariableEliminator(void) {
        this->initialize();
    }

    /*************************************************************************/
    DependentVariableEliminator(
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
    inline std::vector<model_component::Variable<T_Variable, T_Expression> *>
    collect_dependent_variable_ptrs(void) {
        std::vector<model_component::Variable<T_Variable, T_Expression> *>
            dependent_variable_ptrs;

        if (m_model_ptr == nullptr) {
            return dependent_variable_ptrs;
        }

        auto &reference = m_model_ptr->reference();
        auto &dependent_binary_ptrs =
            reference.variable_type.dependent_binary_variable_ptrs;
        auto &dependent_integer_ptrs =
            reference.variable_type.dependent_integer_variable_ptrs;

        dependent_variable_ptrs.insert(dependent_variable_ptrs.end(),
                                       dependent_binary_ptrs.begin(),
                                       dependent_binary_ptrs.end());

        dependent_variable_ptrs.insert(dependent_variable_ptrs.end(),
                                       dependent_integer_ptrs.begin(),
                                       dependent_integer_ptrs.end());

        return dependent_variable_ptrs;
    }

    /*************************************************************************/
    inline void flatten_dependent_expressions(
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            &a_DEPENDENT_VARIABLE_PTRS,
        std::vector<
            DependentVariableEliminationAction<T_Variable, T_Expression>>
            *a_actions_ptr) {
        if (a_DEPENDENT_VARIABLE_PTRS.empty()) {
            return;
        }

        utility::graph::DirectedGraph<
            model_component::Variable<T_Variable, T_Expression> *>
            graph(a_DEPENDENT_VARIABLE_PTRS);

        for (auto *variable_ptr_target : a_DEPENDENT_VARIABLE_PTRS) {
            auto *expression_ptr =
                variable_ptr_target->dependent_expression_ptr();
            if (expression_ptr == nullptr) {
                continue;
            }
            for (auto &&sensitivity : expression_ptr->sensitivities()) {
                auto *variable_ptr_source = sensitivity.first;
                if (graph.has_node(variable_ptr_source)) {
                    graph.add_edge(variable_ptr_source, variable_ptr_target);
                }
            }
        }
        const auto SORTED_VARIABLE_PTRS = graph.topological_sort();
        for (auto *variable_ptr_source : SORTED_VARIABLE_PTRS) {
            auto *expression_ptr =
                variable_ptr_source->dependent_expression_ptr();
            if (expression_ptr == nullptr) {
                continue;
            }

            for (auto *variable_ptr_target :
                 graph.successors(variable_ptr_source)) {
                auto *expression_ptr_target =
                    variable_ptr_target->dependent_expression_ptr();
                if (expression_ptr_target == nullptr) {
                    continue;
                }
                if (expression_ptr_target->sensitivities().find(
                        variable_ptr_source) !=
                    expression_ptr_target->sensitivities().end()) {
                    expression_ptr_target->substitute(variable_ptr_source,
                                                      *expression_ptr);
                    if (a_actions_ptr != nullptr) {
                        a_actions_ptr->emplace_back(
                            variable_ptr_source,
                            DependentVariableEliminationTargetType::
                                DependentExpression,
                            variable_ptr_target->name());
                    }
                }
            }
        }
    }

    /*************************************************************************/
    inline void eliminate_dependent_variables_from_objective(
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            &a_DEPENDENT_VARIABLE_PTRS,
        std::vector<
            DependentVariableEliminationAction<T_Variable, T_Expression>>
            *a_actions_ptr) {
        if (a_DEPENDENT_VARIABLE_PTRS.empty() || m_model_ptr == nullptr) {
            return;
        }

        auto &objective_expression = m_model_ptr->objective().expression();

        for (const auto &variable_ptr : a_DEPENDENT_VARIABLE_PTRS) {
            if (objective_expression.sensitivities().find(variable_ptr) !=
                objective_expression.sensitivities().end()) {
                objective_expression.substitute(
                    variable_ptr, *(variable_ptr->dependent_expression_ptr()));
                if (a_actions_ptr != nullptr) {
                    a_actions_ptr->emplace_back(
                        variable_ptr,
                        DependentVariableEliminationTargetType::Objective);
                }
            }
        }
    }

    /*************************************************************************/
    inline void eliminate_dependent_variables_from_constraints(
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            &a_DEPENDENT_VARIABLE_PTRS,
        std::vector<
            DependentVariableEliminationAction<T_Variable, T_Expression>>
            *a_actions_ptr) {
        if (a_DEPENDENT_VARIABLE_PTRS.empty()) {
            return;
        }

        for (const auto &variable_ptr : a_DEPENDENT_VARIABLE_PTRS) {
            for (auto &&constraint_ptr :
                 variable_ptr->related_constraint_ptrs()) {
                auto &expression = constraint_ptr->expression();
                if (expression.sensitivities().find(variable_ptr) !=
                    expression.sensitivities().end()) {
                    expression.substitute(
                        variable_ptr,
                        *(variable_ptr->dependent_expression_ptr()));
                    if (a_actions_ptr != nullptr) {
                        a_actions_ptr->emplace_back(
                            variable_ptr,
                            DependentVariableEliminationTargetType::Constraint,
                            constraint_ptr->name());
                    }
                }
            }
        }
    }

    /*************************************************************************/
    inline void eliminate_dependent_variables_from_expressions(
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            &a_DEPENDENT_VARIABLE_PTRS,
        std::vector<
            DependentVariableEliminationAction<T_Variable, T_Expression>>
            *a_actions_ptr) {
        if (a_DEPENDENT_VARIABLE_PTRS.empty() || m_model_ptr == nullptr) {
            return;
        }

        std::unordered_map<
            model_component::Variable<T_Variable, T_Expression> *,
            std::vector<
                model_component::Expression<T_Variable, T_Expression> *>>
            variable_to_expression_ptrs;

        std::unordered_set<
            model_component::Variable<T_Variable, T_Expression> *>
            dependent_variable_set(a_DEPENDENT_VARIABLE_PTRS.begin(),
                                   a_DEPENDENT_VARIABLE_PTRS.end());

        for (auto &&proxy : m_model_ptr->expression_proxies()) {
            for (auto &&expression : proxy.flat_indexed_expressions()) {
                for (auto &&sensitivity : expression.sensitivities()) {
                    if (dependent_variable_set.find(sensitivity.first) !=
                        dependent_variable_set.end()) {
                        variable_to_expression_ptrs[sensitivity.first]
                            .push_back(&expression);
                    }
                }
            }
        }

        for (const auto &variable_ptr : a_DEPENDENT_VARIABLE_PTRS) {
            auto it = variable_to_expression_ptrs.find(variable_ptr);
            if (it == variable_to_expression_ptrs.end()) {
                continue;
            }

            for (auto *expression_ptr : it->second) {
                if (expression_ptr->sensitivities().find(variable_ptr) !=
                    expression_ptr->sensitivities().end()) {
                    expression_ptr->substitute(
                        variable_ptr,
                        *(variable_ptr->dependent_expression_ptr()));
                    if (a_actions_ptr != nullptr) {
                        a_actions_ptr->emplace_back(
                            variable_ptr,
                            DependentVariableEliminationTargetType::Expression,
                            expression_ptr->name());
                    }
                }
            }
        }
    }

    /*************************************************************************/
    inline std::vector<
        DependentVariableEliminationAction<T_Variable, T_Expression>>
    eliminate(void) {
        std::vector<
            DependentVariableEliminationAction<T_Variable, T_Expression>>
             actions;
        auto dependent_variable_ptrs = this->collect_dependent_variable_ptrs();

        this->flatten_dependent_expressions(dependent_variable_ptrs, &actions);
        this->eliminate_dependent_variables_from_objective(
            dependent_variable_ptrs, &actions);
        this->eliminate_dependent_variables_from_constraints(
            dependent_variable_ptrs, &actions);
        this->eliminate_dependent_variables_from_expressions(
            dependent_variable_ptrs, &actions);

        return actions;
    }

    /*************************************************************************/
    inline std::string format_message(
        const DependentVariableEliminationAction<T_Variable, T_Expression>
            &a_ACTION) const {
        if (a_ACTION.variable_ptr == nullptr) {
            return "";
        }
        std::string context;
        switch (a_ACTION.target_type) {
            case DependentVariableEliminationTargetType::Objective:
                context = "(objective)";
                break;
            case DependentVariableEliminationTargetType::Constraint:
                context = "(constraint: " + a_ACTION.target_name + ")";
                break;
            case DependentVariableEliminationTargetType::Expression:
                context = "(expression: " + a_ACTION.target_name + ")";
                break;
            case DependentVariableEliminationTargetType::DependentExpression:
                context =
                    "(dependent_expression: " + a_ACTION.target_name + ")";
                break;
        }
        return "Eliminate dependent variable: " +
               a_ACTION.variable_ptr->name() + " " + context;
    }

    /*************************************************************************/
    inline void print(
        const DependentVariableEliminatorResult<T_Variable, T_Expression>
            &a_RESULT) const {
        for (const auto &action : a_RESULT.actions) {
            const auto MESSAGE = this->format_message(action);
            if (!MESSAGE.empty()) {
                utility::print_message(MESSAGE, true);
            }
        }
    }

    /*************************************************************************/
    inline DependentVariableEliminatorResult<T_Variable, T_Expression> run(
        const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Eliminating dependent variables...",
                               a_IS_ENABLED_PRINT);

        const auto ACTIONS = this->eliminate();
        const DependentVariableEliminatorResult<T_Variable, T_Expression>
            RESULT{ACTIONS};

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

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MODEL_COMPONENT_CONSTRAINT_GROUP_H__
#define PRINTEMPS_MODEL_COMPONENT_CONSTRAINT_GROUP_H__

namespace printemps::model_component {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct ImpliedBinaryClause {
    model_component::Variable<T_Variable, T_Expression>* first_variable_ptr;
    bool                                                 first_is_negated;
    model_component::Variable<T_Variable, T_Expression>* second_variable_ptr;
    bool                                                 second_is_negated;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct ConstraintGroup {
    std::vector<model_component::Variable<T_Variable, T_Expression>*>
        variable_ptrs;
    std::vector<model_component::Constraint<T_Variable, T_Expression>*>
        constraint_ptrs;
    std::vector<std::vector<
        std::pair<model_component::Variable<T_Variable, T_Expression>*, int>>>
        solutions;

    int number_of_solutions = 0;

    std::vector<
        std::pair<model_component::Variable<T_Variable, T_Expression>*, int>>
        fixed_variables;

    std::vector<std::pair<model_component::Variable<T_Variable, T_Expression>*,
                          model_component::Variable<T_Variable, T_Expression>*>>
        equal_variable_pairs;

    std::vector<std::pair<model_component::Variable<T_Variable, T_Expression>*,
                          model_component::Variable<T_Variable, T_Expression>*>>
        not_equal_variable_pairs;

    std::vector<ImpliedBinaryClause<T_Variable, T_Expression>>
        implied_binary_clauses;
};
}  // namespace printemps::model_component
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

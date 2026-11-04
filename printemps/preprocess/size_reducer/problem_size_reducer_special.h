/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_SIZE_REDUCER_PROBLEM_SIZE_REDUCER_SPECIAL_H__
#define PRINTEMPS_PREPROCESS_SIZE_REDUCER_PROBLEM_SIZE_REDUCER_SPECIAL_H__

#include "special/duplicated_constraint_remover.h"
#include "special/implicit_equality_constraint_extractor.h"
#include "special/redundant_set_constraint_remover.h"
#include "special/redundant_set_variable_remover.h"
#include "special/precedence_fixed_variable_remover.h"
#include "special/small_group_fixed_variable_remover.h"

namespace printemps::preprocess {

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class ProblemSizeReducerSpecial {
   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

    DuplicatedConstraintRemover<T_Variable, T_Expression>
        m_duplicated_constraint_remover;
    ImplicitEqualityConstraintExtractor<T_Variable, T_Expression>
        m_implicit_equality_constraint_extractor;
    RedundantSetConstraintRemover<T_Variable, T_Expression>
        m_redundant_set_constraint_remover;
    RedundantSetVariableRemover<T_Variable, T_Expression>
        m_redundant_set_variable_remover;
    PrecedenceFixedVariableRemover<T_Variable, T_Expression>
        m_precedence_fixed_variable_remover;
    SmallGroupFixedVariableRemover<T_Variable, T_Expression>
        m_small_group_fixed_variable_remover;

   public:
    /*************************************************************************/
    ProblemSizeReducerSpecial(void) {
        this->initialize();
    }

    /*************************************************************************/
    ProblemSizeReducerSpecial(
        model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->initialize();
        this->m_model_ptr = a_model_ptr;
        m_duplicated_constraint_remover.setup(a_model_ptr);
        m_implicit_equality_constraint_extractor.setup(a_model_ptr);
        m_redundant_set_constraint_remover.setup(a_model_ptr);
        m_redundant_set_variable_remover.setup(a_model_ptr);
        m_precedence_fixed_variable_remover.setup(a_model_ptr);
        m_small_group_fixed_variable_remover.setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr = nullptr;
        m_duplicated_constraint_remover.initialize();
        m_implicit_equality_constraint_extractor.initialize();
        m_redundant_set_constraint_remover.initialize();
        m_redundant_set_variable_remover.initialize();
        m_precedence_fixed_variable_remover.initialize();
        m_small_group_fixed_variable_remover.initialize();
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult remove_redundant_set_variables(
        const bool a_IS_ENABLED_PRINT = false) {
        return m_redundant_set_variable_remover.run(a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult remove_redundant_set_constraints(
        const bool a_IS_ENABLED_PRINT = false) {
        return m_redundant_set_constraint_remover.run(a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult extract_implicit_equality_constraints(
        const bool a_IS_ENABLED_PRINT = false) {
        return m_implicit_equality_constraint_extractor.run(a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult remove_duplicated_constraints(
        const bool a_IS_ENABLED_PRINT = false) {
        return m_duplicated_constraint_remover.run(a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult
    remove_implicit_fixed_variables_from_small_constraint_groups(
        const std::vector<
            model_component::ConstraintGroup<T_Variable, T_Expression>>
                   &a_SMALL_CONSTRAINT_GROUPS,
        const bool  a_IS_ENABLED_PRINT = false) {
        return m_small_group_fixed_variable_remover.run(
            a_SMALL_CONSTRAINT_GROUPS, a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult
    remove_implicit_fixed_variables_from_precedence_constraints(
        const bool a_IS_ENABLED_PRINT = false) {
        return m_precedence_fixed_variable_remover.run(a_IS_ENABLED_PRINT);
    }
};

}  // namespace printemps::preprocess
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

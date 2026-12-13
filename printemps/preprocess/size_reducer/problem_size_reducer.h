/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_SIZE_REDUCER_PROBLEM_SIZE_REDUCER_H__
#define PRINTEMPS_PREPROCESS_SIZE_REDUCER_PROBLEM_SIZE_REDUCER_H__

#include "abstract_problem_size_reducer_result.h"
#include "problem_reduction_action.h"
#include "problem_reduction_message.h"
#include "problem_size_reducer_result.h"
#include "problem_size_reducer_basic.h"
#include "special/duplicated_constraint_remover.h"
#include "special/implicit_equality_constraint_extractor.h"
#include "special/redundant_set_constraint_remover.h"
#include "special/redundant_set_variable_remover.h"
#include "special/precedence_fixed_variable_remover.h"
#include "special/small_group_fixed_variable_remover.h"

namespace printemps::preprocess {

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class ProblemSizeReducer {
   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

    ProblemSizeReducerBasic<T_Variable, T_Expression> m_basic;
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
    ProblemSizeReducer(void) {
        this->initialize();
    }

    /*************************************************************************/
    ProblemSizeReducer(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->m_model_ptr = nullptr;
        this->m_basic.initialize();
        this->m_duplicated_constraint_remover.initialize();
        this->m_implicit_equality_constraint_extractor.initialize();
        this->m_redundant_set_constraint_remover.initialize();
        this->m_redundant_set_variable_remover.initialize();
        this->m_precedence_fixed_variable_remover.initialize();
        this->m_small_group_fixed_variable_remover.initialize();
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->initialize();
        this->m_model_ptr = a_model_ptr;
        this->m_basic.setup(a_model_ptr);
        this->m_duplicated_constraint_remover.setup(a_model_ptr);
        this->m_implicit_equality_constraint_extractor.setup(a_model_ptr);
        this->m_redundant_set_constraint_remover.setup(a_model_ptr);
        this->m_redundant_set_variable_remover.setup(a_model_ptr);
        this->m_precedence_fixed_variable_remover.setup(a_model_ptr);
        this->m_small_group_fixed_variable_remover.setup(a_model_ptr);
    }

    /*************************************************************************/
    inline ProblemSizeReducerBasic<T_Variable, T_Expression> &basic(
        void) noexcept {
        return this->m_basic;
    }

    /*************************************************************************/
    inline const ProblemSizeReducerBasic<T_Variable, T_Expression> &basic(
        void) const noexcept {
        return this->m_basic;
    }

    /*************************************************************************/
    inline DuplicatedConstraintRemover<T_Variable, T_Expression> &
    duplicated_constraint_remover(void) noexcept {
        return this->m_duplicated_constraint_remover;
    }

    /*************************************************************************/
    inline const DuplicatedConstraintRemover<T_Variable, T_Expression> &
    duplicated_constraint_remover(void) const noexcept {
        return this->m_duplicated_constraint_remover;
    }

    /*************************************************************************/
    inline ImplicitEqualityConstraintExtractor<T_Variable, T_Expression> &
    implicit_equality_constraint_extractor(void) noexcept {
        return this->m_implicit_equality_constraint_extractor;
    }

    /*************************************************************************/
    inline const ImplicitEqualityConstraintExtractor<T_Variable, T_Expression> &
    implicit_equality_constraint_extractor(void) const noexcept {
        return this->m_implicit_equality_constraint_extractor;
    }

    /*************************************************************************/
    inline RedundantSetConstraintRemover<T_Variable, T_Expression> &
    redundant_set_constraint_remover(void) noexcept {
        return this->m_redundant_set_constraint_remover;
    }

    /*************************************************************************/
    inline const RedundantSetConstraintRemover<T_Variable, T_Expression> &
    redundant_set_constraint_remover(void) const noexcept {
        return this->m_redundant_set_constraint_remover;
    }

    /*************************************************************************/
    inline RedundantSetVariableRemover<T_Variable, T_Expression> &
    redundant_set_variable_remover(void) noexcept {
        return this->m_redundant_set_variable_remover;
    }

    /*************************************************************************/
    inline const RedundantSetVariableRemover<T_Variable, T_Expression> &
    redundant_set_variable_remover(void) const noexcept {
        return this->m_redundant_set_variable_remover;
    }

    /*************************************************************************/
    inline PrecedenceFixedVariableRemover<T_Variable, T_Expression> &
    precedence_fixed_variable_remover(void) noexcept {
        return this->m_precedence_fixed_variable_remover;
    }

    /*************************************************************************/
    inline const PrecedenceFixedVariableRemover<T_Variable, T_Expression> &
    precedence_fixed_variable_remover(void) const noexcept {
        return this->m_precedence_fixed_variable_remover;
    }

    /*************************************************************************/
    inline SmallGroupFixedVariableRemover<T_Variable, T_Expression> &
    small_group_fixed_variable_remover(void) noexcept {
        return this->m_small_group_fixed_variable_remover;
    }

    /*************************************************************************/
    inline const SmallGroupFixedVariableRemover<T_Variable, T_Expression> &
    small_group_fixed_variable_remover(void) const noexcept {
        return this->m_small_group_fixed_variable_remover;
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult run(const option::Option &a_OPTION,    //
                                        const bool a_IS_ENABLED_PRINT,     //
                                        const bool a_IS_ENABLED_PARALLEL,  //
                                        const int  a_NUMBER_OF_THREADS) {
        ProblemSizeReducerResult total_result;

        /**
         * 1. Basic size reduction (insensitive variables, inactive binary
         * variables, bound tightening, implicit fixed variables).
         */
        const auto BASIC_RESULT = this->m_basic.run(
            a_IS_ENABLED_PRINT, a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);
        if (BASIC_RESULT.is_reduced()) {
            this->m_model_ptr->builder().update_derived_components(
                false, a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);
            total_result += BASIC_RESULT;
        }

        /**
         * 2. Extract implicit equality constraints.
         */
        if (a_OPTION.preprocess
                .is_enabled_extract_implicit_equality_constraints) {
            const auto RESULT =
                this->m_implicit_equality_constraint_extractor.run(
                    a_IS_ENABLED_PRINT);
            if (RESULT.is_reduced()) {
                this->m_model_ptr->builder().update_derived_components(
                    false, a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);
                total_result += RESULT;
            }
        }

        /**
         * 3. Remove redundant set partitioning/covering/packing constraints.
         */
        if (a_OPTION.preprocess.is_enabled_remove_redundant_set_constraints) {
            const auto RESULT =
                this->m_redundant_set_constraint_remover.run(
                    a_IS_ENABLED_PRINT);
            if (RESULT.is_reduced()) {
                this->m_model_ptr->builder().update_derived_components(
                    false, a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);
                total_result += RESULT;
            }
        }

        /**
         * 4. Remove redundant set variables.
         */
        if (a_OPTION.preprocess.is_enabled_remove_redundant_set_variables) {
            const auto RESULT =
                this->m_redundant_set_variable_remover.run(a_IS_ENABLED_PRINT);
            if (RESULT.is_reduced()) {
                this->m_model_ptr->builder().update_derived_components(
                    false, a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);
                total_result += RESULT;
            }
        }

        /**
         * 5. Remove duplicated constraints.
         */
        if (a_OPTION.preprocess.is_enabled_remove_duplicated_constraints) {
            const auto RESULT =
                this->m_duplicated_constraint_remover.run(a_IS_ENABLED_PRINT);
            if (RESULT.is_reduced()) {
                this->m_model_ptr->builder().update_derived_components(
                    false, a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);
                total_result += RESULT;
            }
        }

        /**
         * 6. Remove implicitly fixed variables from precedence constraints.
         */
        if (a_OPTION.preprocess.is_enabled_remove_implicit_fixed_variables) {
            const auto RESULT =
                this->m_precedence_fixed_variable_remover.run(
                    a_IS_ENABLED_PRINT);
            if (RESULT.is_reduced()) {
                this->m_model_ptr->builder().update_derived_components(
                    false, a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);
                total_result += RESULT;
            }
        }

        /**
         * 7. Remove implicitly fixed variables from small constraint groups.
         */
        if (a_OPTION.preprocess.is_enabled_partial_feasible_enumeration &&
            a_OPTION.preprocess.is_enabled_remove_implicit_fixed_variables) {
            if (!this->m_model_ptr->partial_feasible_enumerator()
                     .is_up_to_date()) {
                this->m_model_ptr->partial_feasible_enumerator().run(
                    a_IS_ENABLED_PRINT, a_IS_ENABLED_PARALLEL,
                    a_NUMBER_OF_THREADS);
            }

            const auto RESULT =
                this->m_small_group_fixed_variable_remover.run(
                    this->m_model_ptr->partial_feasible_enumerator()
                        .small_constraint_groups(),
                    a_IS_ENABLED_PRINT);
            if (RESULT.is_reduced()) {
                this->m_model_ptr->builder().update_derived_components(
                    false, a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);
                total_result += RESULT;
            }
        }

        return total_result;
    }
};

using IPProblemSizeReducer = ProblemSizeReducer<int, double>;

}  // namespace printemps::preprocess
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

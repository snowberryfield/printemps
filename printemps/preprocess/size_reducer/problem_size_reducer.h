/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_SIZE_REDUCER_PROBLEM_SIZE_REDUCER_H__
#define PRINTEMPS_PREPROCESS_SIZE_REDUCER_PROBLEM_SIZE_REDUCER_H__

#include "problem_reduction_action.h"
#include "problem_reduction_message.h"
#include "problem_size_reducer_result.h"
#include "problem_size_reducer_basic.h"
#include "problem_size_reducer_special.h"

namespace printemps::preprocess {

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class ProblemSizeReducer {
   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

    ProblemSizeReducerBasic<T_Variable, T_Expression>   m_basic;
    ProblemSizeReducerSpecial<T_Variable, T_Expression> m_special;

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
    inline void setup(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->initialize();
        this->m_model_ptr = a_model_ptr;
        this->m_basic.setup(a_model_ptr);
        this->m_special.setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->m_model_ptr = nullptr;
        this->m_basic.initialize();
        this->m_special.initialize();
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
    inline ProblemSizeReducerSpecial<T_Variable, T_Expression> &special(
        void) noexcept {
        return this->m_special;
    }

    /*************************************************************************/
    inline const ProblemSizeReducerSpecial<T_Variable, T_Expression> &special(
        void) const noexcept {
        return this->m_special;
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult run(
        const option::Option &a_OPTION,               //
        const bool            a_IS_ENABLED_PRINT,     //
        const bool            a_IS_ENABLED_PARALLEL,  //
        const int             a_NUMBER_OF_THREADS) {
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
                this->m_special.extract_implicit_equality_constraints(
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
                this->m_special.remove_redundant_set_constraints(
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
            const auto RESULT = this->m_special.remove_redundant_set_variables(
                a_IS_ENABLED_PRINT);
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
                this->m_special.remove_duplicated_constraints(
                    a_IS_ENABLED_PRINT);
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
                this->m_special
                    .remove_implicit_fixed_variables_from_precedence_constraints(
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
            this->m_model_ptr->partial_feasible_enumerator().run(
                a_IS_ENABLED_PRINT, a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);

            const auto RESULT =
                this->m_special
                    .remove_implicit_fixed_variables_from_small_constraint_groups(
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

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_PSEUDO_BOOLEAN_CONSTRAINT_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_PSEUDO_BOOLEAN_CONSTRAINT_H__

#include "cdcl_literal.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
struct PseudoBooleanConstraint {
    struct Term {
        int     literal;
        int64_t coefficient;
    };

    int                                             index;
    const model_component::Constraint<int, double>* original_constraint_ptr;
    int64_t                                         rhs;
    int64_t                                         unassigned_max_contribution;
    int64_t                                         max_coefficient;

    std::vector<std::pair<int, int64_t>> positive_terms;
    std::vector<std::pair<int, int64_t>> negative_terms;

    std::vector<int> positive_variable_indices;
    std::vector<int> negative_variable_indices;

    std::vector<Term> terms;

    /*************************************************************************/
    PseudoBooleanConstraint(void) {
        this->initialize();
    }

    /*************************************************************************/
    PseudoBooleanConstraint(
        const int a_INDEX, const int64_t a_RHS,
        const int64_t a_UNASSIGNED_MAX_CONTRIBUTION,
        const std::vector<std::pair<int, int64_t>>& a_POSITIVE_TERMS,
        const std::vector<std::pair<int, int64_t>>& a_NEGATIVE_TERMS,
        const model_component::Constraint<int, double>*
            a_ORIGINAL_CONSTRAINT_PTR = nullptr) {
        this->setup(a_INDEX, a_RHS, a_UNASSIGNED_MAX_CONTRIBUTION,
                    a_POSITIVE_TERMS, a_NEGATIVE_TERMS,
                    a_ORIGINAL_CONSTRAINT_PTR);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->index                       = CDCLCoreConstant::NO_CONSTRAINT;
        this->original_constraint_ptr     = nullptr;
        this->rhs                         = 0;
        this->unassigned_max_contribution = 0;
        this->max_coefficient             = 0;
        this->positive_terms.clear();
        this->negative_terms.clear();
        this->positive_variable_indices.clear();
        this->negative_variable_indices.clear();
        this->terms.clear();
    }

    /*************************************************************************/
    inline void setup(
        const int a_INDEX, const int64_t a_RHS,
        const int64_t a_UNASSIGNED_MAX_CONTRIBUTION,
        const std::vector<std::pair<int, int64_t>>& a_POSITIVE_TERMS,
        const std::vector<std::pair<int, int64_t>>& a_NEGATIVE_TERMS,
        const model_component::Constraint<int, double>*
            a_ORIGINAL_CONSTRAINT_PTR = nullptr) {
        this->initialize();
        this->index                       = a_INDEX;
        this->original_constraint_ptr     = a_ORIGINAL_CONSTRAINT_PTR;
        this->rhs                         = a_RHS;
        this->unassigned_max_contribution = a_UNASSIGNED_MAX_CONTRIBUTION;
        this->positive_terms              = a_POSITIVE_TERMS;
        this->negative_terms              = a_NEGATIVE_TERMS;

        this->positive_variable_indices.reserve(this->positive_terms.size());
        this->negative_variable_indices.reserve(this->negative_terms.size());
        this->terms.reserve(this->positive_terms.size() +
                            this->negative_terms.size());

        for (const auto& [variable_index, coefficient] : this->positive_terms) {
            this->positive_variable_indices.push_back(variable_index);
            this->terms.push_back(
                Term{make_literal(variable_index, 0), coefficient});
        }

        for (const auto& [variable_index, coefficient] : this->negative_terms) {
            this->negative_variable_indices.push_back(variable_index);
            this->terms.push_back(
                Term{make_literal(variable_index, 1), coefficient});
        }

        std::sort(this->terms.begin(), this->terms.end(),
                  [](const Term& a_LHS, const Term& a_RHS) {
                      if (a_LHS.coefficient != a_RHS.coefficient) {
                          return a_LHS.coefficient > a_RHS.coefficient;
                      }
                      return a_LHS.literal < a_RHS.literal;
                  });
        this->max_coefficient =
            this->terms.empty() ? 0 : this->terms.front().coefficient;
    }
};

}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

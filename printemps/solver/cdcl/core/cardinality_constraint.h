/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CARDINALITY_CONSTRAINT_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CARDINALITY_CONSTRAINT_H__

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
struct CardinalityConstraint {
    int                                             index;
    const model_component::Constraint<int, double>* original_constraint_ptr;
    int                                             rhs;
    int                                             literal_block_distance;

    std::vector<int> positive_variable_indices;
    std::vector<int> negative_variable_indices;

    /*************************************************************************/
    CardinalityConstraint(void) {
        this->initialize();
    }

    /*************************************************************************/
    CardinalityConstraint(const int a_INDEX, const int a_RHS,
                          const std::vector<int>& a_POSITIVE_VARIABLE_INDICES,
                          const std::vector<int>& a_NEGATIVE_VARIABLE_INDICES,
                          const model_component::Constraint<int, double>*
                              a_ORIGINAL_CONSTRAINT_PTR = nullptr) {
        this->setup(a_INDEX, a_RHS, a_POSITIVE_VARIABLE_INDICES,
                    a_NEGATIVE_VARIABLE_INDICES, a_ORIGINAL_CONSTRAINT_PTR);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->index                   = CDCLCoreConstant::NO_CONSTRAINT;
        this->original_constraint_ptr = nullptr;
        this->rhs                     = 0;
        this->literal_block_distance  = 0;

        this->positive_variable_indices.clear();
        this->negative_variable_indices.clear();
    }

    /*************************************************************************/
    inline void setup(const int a_INDEX, const int a_RHS,
                      const std::vector<int>& a_POSITIVE_VARIABLE_INDICES,
                      const std::vector<int>& a_NEGATIVE_VARIABLE_INDICES,
                      const model_component::Constraint<int, double>*
                          a_ORIGINAL_CONSTRAINT_PTR = nullptr) {
        this->initialize();
        this->index                   = a_INDEX;
        this->original_constraint_ptr = a_ORIGINAL_CONSTRAINT_PTR;
        this->rhs                     = a_RHS;

        this->positive_variable_indices = a_POSITIVE_VARIABLE_INDICES;
        this->negative_variable_indices = a_NEGATIVE_VARIABLE_INDICES;
    }
};
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

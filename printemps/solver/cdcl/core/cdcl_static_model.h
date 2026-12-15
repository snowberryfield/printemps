/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
// CDCLStaticModel class definition
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_STATIC_MODEL_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_STATIC_MODEL_H__

#include "cdcl_core_constants.h"
#include "cdcl_constraint_reference.h"
#include "cdcl_constraint_type.h"
#include "cdcl_literal.h"
#include "cardinality_constraint.h"
#include "pseudo_boolean_constraint.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
class CDCLStaticModelBuilder;

/*****************************************************************************/
/**
 * Immutable static problem representation shared across CDCLCore solver
 * threads: normalized Pseudo-Boolean and Cardinality constraints, CSR
 * adjacency lists, initial clauses, selection groups, and initial heuristic
 * activities/phases. Built by CDCLStaticModelBuilder.
 */
class CDCLStaticModel {
    friend class CDCLStaticModelBuilder;

   public:
    struct PseudoBooleanAdjacencyEntry {
        int     constraint_index;
        int64_t coefficient;
    };

   private:
    matrix_model::MatrixModel* m_instance_ptr;

    int m_number_of_variables;
    int m_number_of_constraints;

    std::vector<PseudoBooleanConstraint> m_pseudo_boolean_constraints;
    std::vector<CardinalityConstraint>   m_cardinality_constraints;

    /**
     * Compressed Sparse Row (CSR) flat adjacency lists for contiguous access
     * during assignment and rollback.
     */
    std::vector<int>                         m_pseudo_boolean_positive_offsets;
    std::vector<PseudoBooleanAdjacencyEntry> m_pseudo_boolean_positive_entries;
    std::vector<int>                         m_pseudo_boolean_negative_offsets;
    std::vector<PseudoBooleanAdjacencyEntry> m_pseudo_boolean_negative_entries;

    std::vector<int> m_cardinality_positive_offsets;
    std::vector<int> m_cardinality_positive_entries;
    std::vector<int> m_cardinality_negative_offsets;
    std::vector<int> m_cardinality_negative_entries;

    std::vector<std::vector<int>>    m_selection_variable_indices;
    std::vector<double>              m_initial_activities;
    std::vector<int8_t>              m_initial_phases;
    std::vector<std::pair<int, int>> m_initial_binary_clauses;
    std::vector<std::vector<int>>    m_initial_clauses;

   public:
    /*************************************************************************/
    CDCLStaticModel(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_instance_ptr          = nullptr;
        m_number_of_variables   = 0;
        m_number_of_constraints = 0;

        m_pseudo_boolean_constraints.clear();
        m_cardinality_constraints.clear();

        m_pseudo_boolean_positive_offsets.clear();
        m_pseudo_boolean_positive_entries.clear();
        m_pseudo_boolean_negative_offsets.clear();
        m_pseudo_boolean_negative_entries.clear();

        m_cardinality_positive_offsets.clear();
        m_cardinality_positive_entries.clear();
        m_cardinality_negative_offsets.clear();
        m_cardinality_negative_entries.clear();

        m_selection_variable_indices.clear();
        m_initial_activities.clear();
        m_initial_phases.clear();
        m_initial_binary_clauses.clear();
        m_initial_clauses.clear();
    }

    /*************************************************************************/
    inline int number_of_variables(void) const noexcept {
        return m_number_of_variables;
    }

    /*************************************************************************/
    inline int number_of_constraints(void) const noexcept {
        return static_cast<int>(m_cardinality_constraints.size() +
                                m_pseudo_boolean_constraints.size() +
                                m_initial_binary_clauses.size() +
                                m_initial_clauses.size());
    }

    /*************************************************************************/
    inline int number_of_cardinality_constraints(void) const noexcept {
        return static_cast<int>(m_cardinality_constraints.size());
    }

    /*************************************************************************/
    inline int number_of_pseudo_boolean_constraints(void) const noexcept {
        return static_cast<int>(m_pseudo_boolean_constraints.size());
    }

    /*************************************************************************/
    inline const std::vector<CardinalityConstraint>& cardinality_constraints(
        void) const noexcept {
        return m_cardinality_constraints;
    }

    /*************************************************************************/
    inline const std::vector<PseudoBooleanConstraint>&
    pseudo_boolean_constraints(void) const noexcept {
        return m_pseudo_boolean_constraints;
    }

    /*************************************************************************/
    inline const std::vector<int>& pseudo_boolean_positive_offsets(
        void) const noexcept {
        return m_pseudo_boolean_positive_offsets;
    }

    /*************************************************************************/
    inline const std::vector<PseudoBooleanAdjacencyEntry>&
    pseudo_boolean_positive_entries(void) const noexcept {
        return m_pseudo_boolean_positive_entries;
    }

    /*************************************************************************/
    inline const std::vector<int>& pseudo_boolean_negative_offsets(
        void) const noexcept {
        return m_pseudo_boolean_negative_offsets;
    }

    /*************************************************************************/
    inline const std::vector<PseudoBooleanAdjacencyEntry>&
    pseudo_boolean_negative_entries(void) const noexcept {
        return m_pseudo_boolean_negative_entries;
    }

    /*************************************************************************/
    inline const std::vector<int>& cardinality_positive_offsets(
        void) const noexcept {
        return m_cardinality_positive_offsets;
    }

    /*************************************************************************/
    inline const std::vector<int>& cardinality_positive_entries(
        void) const noexcept {
        return m_cardinality_positive_entries;
    }

    /*************************************************************************/
    inline const std::vector<int>& cardinality_negative_offsets(
        void) const noexcept {
        return m_cardinality_negative_offsets;
    }

    /*************************************************************************/
    inline const std::vector<int>& cardinality_negative_entries(
        void) const noexcept {
        return m_cardinality_negative_entries;
    }

    /*************************************************************************/
    inline const std::vector<std::vector<int>>& selection_variable_indices(
        void) const noexcept {
        return m_selection_variable_indices;
    }

    /*************************************************************************/
    inline const std::vector<double>& initial_activities(void) const noexcept {
        return m_initial_activities;
    }

    /*************************************************************************/
    inline const std::vector<int8_t>& initial_phases(void) const noexcept {
        return m_initial_phases;
    }

    /*************************************************************************/
    inline const std::vector<std::pair<int, int>>& initial_binary_clauses(
        void) const noexcept {
        return m_initial_binary_clauses;
    }

    /*************************************************************************/
    inline const std::vector<std::vector<int>>& initial_clauses(
        void) const noexcept {
        return m_initial_clauses;
    }

    /*************************************************************************/
    inline matrix_model::MatrixModel* instance_ptr(void) const noexcept {
        return m_instance_ptr;
    }

    /*************************************************************************/
    inline const model_component::Constraint<int, double>*
    original_constraint_ptr(
        const CDCLConstraintReference& a_REFERENCE) const noexcept {
        if (a_REFERENCE.type == CDCLConstraintType::CARDINALITY) {
            if (a_REFERENCE.index >= 0 &&
                a_REFERENCE.index <
                    static_cast<int>(m_cardinality_constraints.size())) {
                return m_cardinality_constraints[a_REFERENCE.index]
                    .original_constraint_ptr;
            }
        } else if (a_REFERENCE.type == CDCLConstraintType::PSEUDO_BOOLEAN) {
            if (a_REFERENCE.index >= 0 &&
                a_REFERENCE.index <
                    static_cast<int>(m_pseudo_boolean_constraints.size())) {
                return m_pseudo_boolean_constraints[a_REFERENCE.index]
                    .original_constraint_ptr;
            }
        }
        return nullptr;
    }
};

}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

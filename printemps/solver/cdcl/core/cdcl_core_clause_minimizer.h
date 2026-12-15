/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_CLAUSE_MINIMIZER_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_CLAUSE_MINIMIZER_H__

#include "cdcl_core_constants.h"
#include "cdcl_core_state_manager.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
/**
 * Performs MiniSat-style recursive clause minimization on a learned clause
 * using a 64-bit abstract decision level bitmask and per-conflict
 * poison/removable memoization across clause, Cardinality, and Pseudo-Boolean
 * antecedents.
 */
class CDCLCoreClauseMinimizer {
   private:
    std::vector<std::pair<int, int64_t>> m_pseudo_boolean_candidates;
    std::vector<int>                     m_cardinality_candidates;

    /*************************************************************************/
    inline bool is_literal_redundant(
        const int a_VARIABLE_INDEX, const uint64_t a_ABSTRACT_LEVELS,
        const int a_CONFLICT_ID, const int a_POISON_ID,
        const int a_REMOVABLE_ID, int* a_steps_ptr, bool* a_is_hit_limit_ptr,
        const CDCLCoreStateManager& a_STATE_MANAGER,
        std::vector<int>*           a_seen_marker_ptr) {
        (*a_steps_ptr)++;
        if (*a_steps_ptr > CDCLCoreConstant::CLAUSE_MINIMIZATION_MAX_STEPS) {
            *a_is_hit_limit_ptr = true;
            return false;
        }

        const auto& MODEL  = a_STATE_MANAGER.model();
        const auto  REASON = MODEL.variable(a_VARIABLE_INDEX).reason_constraint;
        if (REASON.type == CDCLConstraintType::NONE) {
            (*a_seen_marker_ptr)[a_VARIABLE_INDEX] = a_POISON_ID;
            return false;
        }

        const int CURRENT_TRAIL_INDEX =
            a_STATE_MANAGER.trail_index_of(a_VARIABLE_INDEX);

        if (REASON.type == CDCLConstraintType::CLAUSE) {
            return this->is_clause_antecedent_redundant(
                a_VARIABLE_INDEX, REASON.index, CURRENT_TRAIL_INDEX,
                a_ABSTRACT_LEVELS, a_CONFLICT_ID, a_POISON_ID, a_REMOVABLE_ID,
                a_steps_ptr, a_is_hit_limit_ptr, a_STATE_MANAGER,
                a_seen_marker_ptr);
        }

        if (REASON.type == CDCLConstraintType::PSEUDO_BOOLEAN) {
            return this->is_pseudo_boolean_antecedent_redundant(
                a_VARIABLE_INDEX, REASON.index, CURRENT_TRAIL_INDEX,
                a_ABSTRACT_LEVELS, a_CONFLICT_ID, a_POISON_ID, a_REMOVABLE_ID,
                a_steps_ptr, a_is_hit_limit_ptr, a_STATE_MANAGER,
                a_seen_marker_ptr);
        }

        if (REASON.type == CDCLConstraintType::CARDINALITY) {
            return this->is_cardinality_antecedent_redundant(
                a_VARIABLE_INDEX, REASON.index, CURRENT_TRAIL_INDEX,
                a_ABSTRACT_LEVELS, a_CONFLICT_ID, a_POISON_ID, a_REMOVABLE_ID,
                a_steps_ptr, a_is_hit_limit_ptr, a_STATE_MANAGER,
                a_seen_marker_ptr);
        }

        return false;
    }

    /*************************************************************************/
    inline bool is_clause_antecedent_redundant(
        const int a_VARIABLE_INDEX, const int a_CLAUSE_INDEX,
        const int a_CURRENT_TRAIL_INDEX, const uint64_t a_ABSTRACT_LEVELS,
        const int a_CONFLICT_ID, const int a_POISON_ID,
        const int a_REMOVABLE_ID, int* a_steps_ptr, bool* a_is_hit_limit_ptr,
        const CDCLCoreStateManager& a_STATE_MANAGER,
        std::vector<int>*           a_seen_marker_ptr) {
        const auto& MODEL       = a_STATE_MANAGER.model();
        const int*  LITERALS    = MODEL.clause_literals_data(a_CLAUSE_INDEX);
        const int   CLAUSE_SIZE = MODEL.clause_size(a_CLAUSE_INDEX);
        auto&       seen_marker = *a_seen_marker_ptr;

        /**
         * Fast-fail pass: reject immediately on decision, poison, or
         * abstract-level miss before recursing.
         */
        for (int literal_index = 0; literal_index < CLAUSE_SIZE;
             literal_index++) {
            const int LITERAL             = LITERALS[literal_index];
            const int ANTECEDENT_VARIABLE = literal_variable(LITERAL);
            if (ANTECEDENT_VARIABLE == a_VARIABLE_INDEX) {
                continue;
            }
            const auto& ANTECEDENT = MODEL.variable(ANTECEDENT_VARIABLE);
            if (ANTECEDENT.value != literal_sign(LITERAL) ||
                ANTECEDENT.decision_level == 0 ||
                a_STATE_MANAGER.trail_index_of(ANTECEDENT_VARIABLE) >=
                    a_CURRENT_TRAIL_INDEX) {
                continue;
            }
            const int MARKER = seen_marker[ANTECEDENT_VARIABLE];
            if (MARKER == a_CONFLICT_ID || MARKER == a_REMOVABLE_ID) {
                continue;
            }
            if (MARKER == a_POISON_ID ||
                ANTECEDENT.reason_constraint.type == CDCLConstraintType::NONE ||
                ((a_ABSTRACT_LEVELS >> (ANTECEDENT.decision_level & 63)) &
                 uint64_t{1}) == 0) {
                seen_marker[ANTECEDENT_VARIABLE] = a_POISON_ID;
                seen_marker[a_VARIABLE_INDEX]    = a_POISON_ID;
                return false;
            }
        }

        for (int literal_index = 0; literal_index < CLAUSE_SIZE;
             literal_index++) {
            const int LITERAL             = LITERALS[literal_index];
            const int ANTECEDENT_VARIABLE = literal_variable(LITERAL);
            if (ANTECEDENT_VARIABLE == a_VARIABLE_INDEX) {
                continue;
            }
            const auto& ANTECEDENT = MODEL.variable(ANTECEDENT_VARIABLE);
            if (ANTECEDENT.value != literal_sign(LITERAL) ||
                ANTECEDENT.decision_level == 0 ||
                a_STATE_MANAGER.trail_index_of(ANTECEDENT_VARIABLE) >=
                    a_CURRENT_TRAIL_INDEX) {
                continue;
            }
            const int MARKER = seen_marker[ANTECEDENT_VARIABLE];
            if (MARKER == a_CONFLICT_ID || MARKER == a_REMOVABLE_ID) {
                continue;
            }
            if (MARKER == a_POISON_ID ||
                !this->is_literal_redundant(
                    ANTECEDENT_VARIABLE, a_ABSTRACT_LEVELS, a_CONFLICT_ID,
                    a_POISON_ID, a_REMOVABLE_ID, a_steps_ptr,
                    a_is_hit_limit_ptr, a_STATE_MANAGER, a_seen_marker_ptr)) {
                if (!(*a_is_hit_limit_ptr)) {
                    seen_marker[a_VARIABLE_INDEX] = a_POISON_ID;
                }
                return false;
            }
        }

        seen_marker[a_VARIABLE_INDEX] = a_REMOVABLE_ID;
        return true;
    }

    /*************************************************************************/
    inline bool is_pseudo_boolean_antecedent_redundant(
        const int a_VARIABLE_INDEX, const int a_CONSTRAINT_INDEX,
        const int a_CURRENT_TRAIL_INDEX, const uint64_t a_ABSTRACT_LEVELS,
        const int a_CONFLICT_ID, const int a_POISON_ID,
        const int a_REMOVABLE_ID, int* a_steps_ptr, bool* a_is_hit_limit_ptr,
        const CDCLCoreStateManager& a_STATE_MANAGER,
        std::vector<int>*           a_seen_marker_ptr) {
        const auto& MODEL = a_STATE_MANAGER.model();
        const auto& PSEUDO_BOOLEAN_CONSTRAINT =
            MODEL.static_model()
                ->pseudo_boolean_constraints()[a_CONSTRAINT_INDEX];
        auto& seen_marker = *a_seen_marker_ptr;

        int64_t slack = PSEUDO_BOOLEAN_CONSTRAINT.unassigned_max_contribution -
                        PSEUDO_BOOLEAN_CONSTRAINT.rhs;
        bool         is_found_current = false;
        int64_t      eligible_sum     = 0;
        const size_t CANDIDATE_BEGIN  = m_pseudo_boolean_candidates.size();

        for (const auto& term : PSEUDO_BOOLEAN_CONSTRAINT.terms) {
            const int ANTECEDENT_VARIABLE = literal_variable(term.literal);
            if (ANTECEDENT_VARIABLE == a_VARIABLE_INDEX) {
                slack -= term.coefficient;
                is_found_current = true;
                if (slack < 0) {
                    break;
                }
                continue;
            }
            const auto& ANTECEDENT = MODEL.variable(ANTECEDENT_VARIABLE);
            if (ANTECEDENT.value == literal_sign(term.literal) &&
                a_STATE_MANAGER.trail_index_of(ANTECEDENT_VARIABLE) <
                    a_CURRENT_TRAIL_INDEX) {
                if (ANTECEDENT.decision_level == 0) {
                    slack -= term.coefficient;
                    if (slack < 0 && is_found_current) {
                        break;
                    }
                    continue;
                }
                const int MARKER = seen_marker[ANTECEDENT_VARIABLE];
                if (MARKER == a_CONFLICT_ID || MARKER == a_REMOVABLE_ID) {
                    slack -= term.coefficient;
                    if (slack < 0 && is_found_current) {
                        break;
                    }
                } else if (MARKER != a_POISON_ID &&
                           ANTECEDENT.reason_constraint.type !=
                               CDCLConstraintType::NONE &&
                           ((a_ABSTRACT_LEVELS >>
                             (ANTECEDENT.decision_level & 63)) &
                            uint64_t{1}) != 0) {
                    m_pseudo_boolean_candidates.emplace_back(
                        ANTECEDENT_VARIABLE, term.coefficient);
                    eligible_sum += term.coefficient;
                }
            }
        }

        if (slack < 0) {
            m_pseudo_boolean_candidates.resize(CANDIDATE_BEGIN);
            seen_marker[a_VARIABLE_INDEX] = a_REMOVABLE_ID;
            return true;
        }
        if (slack - eligible_sum >= 0) {
            m_pseudo_boolean_candidates.resize(CANDIDATE_BEGIN);
            seen_marker[a_VARIABLE_INDEX] = a_POISON_ID;
            return false;
        }

        const size_t CANDIDATE_END = m_pseudo_boolean_candidates.size();
        for (size_t candidate_index = CANDIDATE_BEGIN;
             candidate_index < CANDIDATE_END; candidate_index++) {
            const int ANTECEDENT_VARIABLE =
                m_pseudo_boolean_candidates[candidate_index].first;
            const int64_t COEFFICIENT =
                m_pseudo_boolean_candidates[candidate_index].second;
            const int MARKER = seen_marker[ANTECEDENT_VARIABLE];
            if (MARKER == a_CONFLICT_ID || MARKER == a_REMOVABLE_ID ||
                (MARKER != a_POISON_ID &&
                 this->is_literal_redundant(
                     ANTECEDENT_VARIABLE, a_ABSTRACT_LEVELS, a_CONFLICT_ID,
                     a_POISON_ID, a_REMOVABLE_ID, a_steps_ptr,
                     a_is_hit_limit_ptr, a_STATE_MANAGER, a_seen_marker_ptr))) {
                slack -= COEFFICIENT;
                if (slack < 0) {
                    m_pseudo_boolean_candidates.resize(CANDIDATE_BEGIN);
                    seen_marker[a_VARIABLE_INDEX] = a_REMOVABLE_ID;
                    return true;
                }
            } else {
                if (*a_is_hit_limit_ptr) {
                    m_pseudo_boolean_candidates.resize(CANDIDATE_BEGIN);
                    return false;
                }
                eligible_sum -= COEFFICIENT;
                if (slack - eligible_sum >= 0) {
                    m_pseudo_boolean_candidates.resize(CANDIDATE_BEGIN);
                    seen_marker[a_VARIABLE_INDEX] = a_POISON_ID;
                    return false;
                }
            }
        }

        m_pseudo_boolean_candidates.resize(CANDIDATE_BEGIN);
        if (!(*a_is_hit_limit_ptr)) {
            seen_marker[a_VARIABLE_INDEX] = a_POISON_ID;
        }
        return false;
    }

    /*************************************************************************/
    inline bool is_cardinality_antecedent_redundant(
        const int a_VARIABLE_INDEX, const int a_CONSTRAINT_INDEX,
        const int a_CURRENT_TRAIL_INDEX, const uint64_t a_ABSTRACT_LEVELS,
        const int a_CONFLICT_ID, const int a_POISON_ID,
        const int a_REMOVABLE_ID, int* a_steps_ptr, bool* a_is_hit_limit_ptr,
        const CDCLCoreStateManager& a_STATE_MANAGER,
        std::vector<int>*           a_seen_marker_ptr) {
        const auto& MODEL = a_STATE_MANAGER.model();
        const auto& CARDINALITY_CONSTRAINT =
            MODEL.static_model()->cardinality_constraints()[a_CONSTRAINT_INDEX];
        auto& seen_marker = *a_seen_marker_ptr;

        int slack =
            static_cast<int>(
                CARDINALITY_CONSTRAINT.positive_variable_indices.size() +
                CARDINALITY_CONSTRAINT.negative_variable_indices.size()) -
            CARDINALITY_CONSTRAINT.rhs - 1;
        const size_t CANDIDATE_BEGIN = m_cardinality_candidates.size();

        auto scan_polarity_list = [&](const std::vector<int>& a_VARIABLES,
                                      const int a_FALSIFIED_VALUE) {
            for (const int antecedent_variable : a_VARIABLES) {
                if (antecedent_variable == a_VARIABLE_INDEX) {
                    continue;
                }
                const auto& ANTECEDENT = MODEL.variable(antecedent_variable);
                if (ANTECEDENT.value == a_FALSIFIED_VALUE &&
                    a_STATE_MANAGER.trail_index_of(antecedent_variable) <
                        a_CURRENT_TRAIL_INDEX) {
                    if (ANTECEDENT.decision_level == 0) {
                        slack--;
                        if (slack < 0) {
                            break;
                        }
                        continue;
                    }
                    const int MARKER = seen_marker[antecedent_variable];
                    if (MARKER == a_CONFLICT_ID || MARKER == a_REMOVABLE_ID) {
                        slack--;
                        if (slack < 0) {
                            break;
                        }
                    } else if (MARKER != a_POISON_ID &&
                               ANTECEDENT.reason_constraint.type !=
                                   CDCLConstraintType::NONE &&
                               ((a_ABSTRACT_LEVELS >>
                                 (ANTECEDENT.decision_level & 63)) &
                                uint64_t{1}) != 0) {
                        m_cardinality_candidates.push_back(antecedent_variable);
                    }
                }
            }
        };

        if (slack >= 0) {
            scan_polarity_list(CARDINALITY_CONSTRAINT.positive_variable_indices,
                               0);
        }
        if (slack >= 0) {
            scan_polarity_list(CARDINALITY_CONSTRAINT.negative_variable_indices,
                               1);
        }

        if (slack < 0) {
            m_cardinality_candidates.resize(CANDIDATE_BEGIN);
            seen_marker[a_VARIABLE_INDEX] = a_REMOVABLE_ID;
            return true;
        }

        const size_t CANDIDATE_END = m_cardinality_candidates.size();
        int          remaining_candidates =
            static_cast<int>(CANDIDATE_END - CANDIDATE_BEGIN);
        if (slack - remaining_candidates >= 0) {
            m_cardinality_candidates.resize(CANDIDATE_BEGIN);
            seen_marker[a_VARIABLE_INDEX] = a_POISON_ID;
            return false;
        }

        for (size_t candidate_index = CANDIDATE_BEGIN;
             candidate_index < CANDIDATE_END; candidate_index++) {
            const int ANTECEDENT_VARIABLE =
                m_cardinality_candidates[candidate_index];
            const int MARKER = seen_marker[ANTECEDENT_VARIABLE];
            if (MARKER == a_CONFLICT_ID || MARKER == a_REMOVABLE_ID ||
                (MARKER != a_POISON_ID &&
                 this->is_literal_redundant(
                     ANTECEDENT_VARIABLE, a_ABSTRACT_LEVELS, a_CONFLICT_ID,
                     a_POISON_ID, a_REMOVABLE_ID, a_steps_ptr,
                     a_is_hit_limit_ptr, a_STATE_MANAGER, a_seen_marker_ptr))) {
                slack--;
                if (slack < 0) {
                    m_cardinality_candidates.resize(CANDIDATE_BEGIN);
                    seen_marker[a_VARIABLE_INDEX] = a_REMOVABLE_ID;
                    return true;
                }
            } else {
                if (*a_is_hit_limit_ptr) {
                    m_cardinality_candidates.resize(CANDIDATE_BEGIN);
                    return false;
                }
                remaining_candidates--;
                if (slack - remaining_candidates >= 0) {
                    m_cardinality_candidates.resize(CANDIDATE_BEGIN);
                    seen_marker[a_VARIABLE_INDEX] = a_POISON_ID;
                    return false;
                }
            }
        }

        m_cardinality_candidates.resize(CANDIDATE_BEGIN);
        if (!(*a_is_hit_limit_ptr)) {
            seen_marker[a_VARIABLE_INDEX] = a_POISON_ID;
        }
        return false;
    }

   public:
    /*************************************************************************/
    CDCLCoreClauseMinimizer(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_pseudo_boolean_candidates.clear();
        m_cardinality_candidates.clear();
    }

    /*************************************************************************/
    /**
     * Minimizes a_learned_literals_ptr in-place, leaving slot 0 (reserved for
     * the 1-UIP literal) untouched.
     */
    inline void minimize(const int a_CONFLICT_ID, const int a_POISON_ID,
                         const int                   a_REMOVABLE_ID,
                         std::vector<int>*           a_learned_literals_ptr,
                         const CDCLCoreStateManager& a_STATE_MANAGER,
                         std::vector<int>*           a_seen_marker_ptr) {
        auto& learned_literals = *a_learned_literals_ptr;
        if (learned_literals.size() <= 1) {
            return;
        }

        const auto& MODEL           = a_STATE_MANAGER.model();
        auto&       seen_marker     = *a_seen_marker_ptr;
        uint64_t    abstract_levels = 0;
        for (size_t literal_index = 1; literal_index < learned_literals.size();
             literal_index++) {
            const int LEVEL =
                MODEL
                    .variable(literal_variable(learned_literals[literal_index]))
                    .decision_level;
            abstract_levels |= (uint64_t{1} << (LEVEL & 63));
        }

        m_pseudo_boolean_candidates.clear();
        m_cardinality_candidates.clear();

        size_t write_index = 1;
        for (size_t read_index = 1; read_index < learned_literals.size();
             read_index++) {
            const int LITERAL        = learned_literals[read_index];
            const int VARIABLE_INDEX = literal_variable(LITERAL);
            if (MODEL.variable(VARIABLE_INDEX).reason_constraint.type ==
                CDCLConstraintType::NONE) {
                learned_literals[write_index++] = LITERAL;
                continue;
            }
            seen_marker[VARIABLE_INDEX] = 0;
            int  steps                  = 0;
            bool is_hit_limit           = false;
            if (!this->is_literal_redundant(
                    VARIABLE_INDEX, abstract_levels, a_CONFLICT_ID, a_POISON_ID,
                    a_REMOVABLE_ID, &steps, &is_hit_limit, a_STATE_MANAGER,
                    a_seen_marker_ptr)) {
                seen_marker[VARIABLE_INDEX]     = a_CONFLICT_ID;
                learned_literals[write_index++] = LITERAL;
            }
        }
        learned_literals.resize(write_index);
    }
};
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_CONFLICT_ANALYZER_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_CONFLICT_ANALYZER_H__

#include "cdcl_core_constants.h"
#include "cdcl_core_state_manager.h"
#include "cdcl_core_brancher.h"
#include "cdcl_core_clause_minimizer.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
struct CDCLCoreConflictAnalysisResult {
    int backjump_level;
    int unique_implication_point_variable_index;
    int unique_implication_point_forced_value;
    int literal_block_distance;
};

/*****************************************************************************/
/**
 * Performs 1-UIP conflict resolution across clause, Cardinality, and
 * Pseudo-Boolean reasons, delegates literal minimization to
 * CDCLCoreClauseMinimizer, and computes backjump level, LBD, and discounted
 * decision-variable activity feedback.
 */
class CDCLCoreConflictAnalyzer {
   private:
    struct PseudoBooleanReasonCandidate {
        int     variable_index;
        int8_t  is_positive;
        int64_t coefficient;
    };

    std::vector<int> m_learned_literals;
    std::vector<PseudoBooleanReasonCandidate>
                            m_pseudo_boolean_reason_candidates;
    std::vector<int>        m_cardinality_reason_candidates;
    std::vector<int>        m_seen_marker;
    int                     m_seen_conflict_id;
    std::vector<int>        m_seen_level_marker;
    int                     m_seen_level_id;
    CDCLCoreClauseMinimizer m_clause_minimizer;

    /*************************************************************************/
    inline int next_seen_conflict_id(const int a_RESERVE_COUNT = 1) {
        if (m_seen_conflict_id >
            std::numeric_limits<int>::max() - a_RESERVE_COUNT) {
            std::fill(m_seen_marker.begin(), m_seen_marker.end(), 0);
            m_seen_conflict_id = 0;
        }
        const int BASE_ID = m_seen_conflict_id + 1;
        m_seen_conflict_id += a_RESERVE_COUNT;
        return BASE_ID;
    }

    /*************************************************************************/
    inline int next_seen_level_id(void) {
        m_seen_level_id++;
        if (m_seen_level_id <= 0) {
            std::fill(m_seen_level_marker.begin(), m_seen_level_marker.end(),
                      0);
            m_seen_level_id = 1;
        }
        return m_seen_level_id;
    }

    /*************************************************************************/
    inline bool is_level_seen(const int a_LEVEL,
                              const int a_LEVEL_ID) const noexcept {
        if (a_LEVEL < 0 ||
            a_LEVEL >= static_cast<int>(m_seen_level_marker.size())) {
            return false;
        }
        return m_seen_level_marker[a_LEVEL] == a_LEVEL_ID;
    }

    /*************************************************************************/
    inline void mark_level_seen(const int a_LEVEL,
                                const int a_LEVEL_ID) noexcept {
        if (a_LEVEL < 0 ||
            a_LEVEL >= static_cast<int>(m_seen_level_marker.size())) {
            return;
        }
        m_seen_level_marker[a_LEVEL] = a_LEVEL_ID;
    }

    /*************************************************************************/
    inline void add_reason_literal(const int  a_VARIABLE_INDEX,
                                   const bool a_IS_POSITIVE,
                                   const int  a_CURRENT_DECISION_LEVEL,
                                   const int  a_CONFLICT_ID,
                                   int*       a_path_count_ptr,
                                   const CDCLCoreStateManager& a_STATE_MANAGER,
                                   CDCLCoreBrancher*           a_brancher_ptr) {
        const auto& VARIABLE =
            a_STATE_MANAGER.model().variable(a_VARIABLE_INDEX);
        if (m_seen_marker[a_VARIABLE_INDEX] != a_CONFLICT_ID) {
            m_seen_marker[a_VARIABLE_INDEX] = a_CONFLICT_ID;
            if (VARIABLE.decision_level == a_CURRENT_DECISION_LEVEL) {
                (*a_path_count_ptr)++;
            } else if (VARIABLE.decision_level > 0) {
                m_learned_literals.push_back(
                    make_literal(a_VARIABLE_INDEX, a_IS_POSITIVE ? 0 : 1));
            }
        }
        a_brancher_ptr->bump_activity(a_VARIABLE_INDEX);
    }

    /*************************************************************************/
    inline void collect_pseudo_boolean_reason(
        const int a_CONSTRAINT_INDEX, const int a_FORCED_VARIABLE_INDEX,
        const int a_CURRENT_PIVOT_TRAIL_INDEX,
        const int a_CURRENT_DECISION_LEVEL, const int a_CONFLICT_ID,
        int* a_path_count_ptr, const CDCLCoreStateManager& a_STATE_MANAGER,
        CDCLCoreBrancher* a_brancher_ptr) {
        const auto& MODEL = a_STATE_MANAGER.model();
        const auto& PSEUDO_BOOLEAN_CONSTRAINT =
            MODEL.static_model()
                ->pseudo_boolean_constraints()[a_CONSTRAINT_INDEX];

        int64_t slack = PSEUDO_BOOLEAN_CONSTRAINT.unassigned_max_contribution -
                        PSEUDO_BOOLEAN_CONSTRAINT.rhs;
        bool is_found_forced =
            (a_FORCED_VARIABLE_INDEX == CDCLCoreConstant::NO_VARIABLE);

        m_pseudo_boolean_reason_candidates.clear();
        for (const auto& term : PSEUDO_BOOLEAN_CONSTRAINT.terms) {
            const int VARIABLE_INDEX = literal_variable(term.literal);
            if (VARIABLE_INDEX == a_FORCED_VARIABLE_INDEX) {
                slack -= term.coefficient;
                is_found_forced = true;
                if (slack < 0) {
                    break;
                }
                continue;
            }
            const auto& VARIABLE = MODEL.variable(VARIABLE_INDEX);
            if (VARIABLE.value == literal_sign(term.literal) &&
                a_STATE_MANAGER.trail_index_of(VARIABLE_INDEX) <
                    a_CURRENT_PIVOT_TRAIL_INDEX) {
                if (VARIABLE.decision_level == 0) {
                    slack -= term.coefficient;
                    if (slack < 0 && is_found_forced) {
                        break;
                    }
                } else if (m_seen_marker[VARIABLE_INDEX] == a_CONFLICT_ID) {
                    slack -= term.coefficient;
                    a_brancher_ptr->bump_activity(VARIABLE_INDEX);
                    if (slack < 0 && is_found_forced) {
                        break;
                    }
                } else {
                    m_pseudo_boolean_reason_candidates.push_back(
                        PseudoBooleanReasonCandidate{
                            VARIABLE_INDEX,
                            static_cast<int8_t>(
                                literal_sign(term.literal) == 0 ? 1 : 0),
                            term.coefficient});
                }
            }
        }

        if (slack >= 0) {
            for (const auto& candidate : m_pseudo_boolean_reason_candidates) {
                this->add_reason_literal(
                    candidate.variable_index, candidate.is_positive != 0,
                    a_CURRENT_DECISION_LEVEL, a_CONFLICT_ID, a_path_count_ptr,
                    a_STATE_MANAGER, a_brancher_ptr);
                slack -= candidate.coefficient;
                if (slack < 0) {
                    break;
                }
            }
        }
    }

    /*************************************************************************/
    inline void collect_cardinality_reason(
        const int a_CONSTRAINT_INDEX, const int a_FORCED_VARIABLE_INDEX,
        const int a_CURRENT_PIVOT_TRAIL_INDEX,
        const int a_CURRENT_DECISION_LEVEL, const int a_CONFLICT_ID,
        int* a_path_count_ptr, const CDCLCoreStateManager& a_STATE_MANAGER,
        CDCLCoreBrancher* a_brancher_ptr) {
        const auto& MODEL = a_STATE_MANAGER.model();
        const auto& CARDINALITY_CONSTRAINT =
            MODEL.static_model()->cardinality_constraints()[a_CONSTRAINT_INDEX];

        int slack =
            static_cast<int>(
                CARDINALITY_CONSTRAINT.positive_variable_indices.size() +
                CARDINALITY_CONSTRAINT.negative_variable_indices.size()) -
            CARDINALITY_CONSTRAINT.rhs;
        if (a_FORCED_VARIABLE_INDEX != CDCLCoreConstant::NO_VARIABLE) {
            slack--;
        }

        m_cardinality_reason_candidates.clear();
        auto scan_polarity_list = [&](const std::vector<int>& a_VARIABLES,
                                      const int               a_FALSIFIED_VALUE,
                                      const int               a_LITERAL_SIGN) {
            for (const int variable_index : a_VARIABLES) {
                if (variable_index == a_FORCED_VARIABLE_INDEX) {
                    continue;
                }
                const auto& VARIABLE = MODEL.variable(variable_index);
                if (VARIABLE.value == a_FALSIFIED_VALUE &&
                    a_STATE_MANAGER.trail_index_of(variable_index) <
                        a_CURRENT_PIVOT_TRAIL_INDEX) {
                    if (VARIABLE.decision_level == 0) {
                        slack--;
                        if (slack < 0) {
                            break;
                        }
                    } else if (m_seen_marker[variable_index] == a_CONFLICT_ID) {
                        slack--;
                        a_brancher_ptr->bump_activity(variable_index);
                        if (slack < 0) {
                            break;
                        }
                    } else {
                        m_cardinality_reason_candidates.push_back(
                            make_literal(variable_index, a_LITERAL_SIGN));
                    }
                }
            }
        };

        if (slack >= 0) {
            scan_polarity_list(CARDINALITY_CONSTRAINT.positive_variable_indices,
                               0, 0);
        }
        if (slack >= 0) {
            scan_polarity_list(CARDINALITY_CONSTRAINT.negative_variable_indices,
                               1, 1);
        }

        if (slack >= 0) {
            for (const int literal : m_cardinality_reason_candidates) {
                this->add_reason_literal(
                    literal_variable(literal), literal_sign(literal) == 0,
                    a_CURRENT_DECISION_LEVEL, a_CONFLICT_ID, a_path_count_ptr,
                    a_STATE_MANAGER, a_brancher_ptr);
                slack--;
                if (slack < 0) {
                    break;
                }
            }
        }
    }

    /*************************************************************************/
    inline void collect_clause_reason(
        const int a_CLAUSE_INDEX, const int a_FORCED_VARIABLE_INDEX,
        const int a_CURRENT_PIVOT_TRAIL_INDEX,
        const int a_CURRENT_DECISION_LEVEL, const int a_CONFLICT_ID,
        int* a_path_count_ptr, const CDCLCoreStateManager& a_STATE_MANAGER,
        CDCLCoreBrancher* a_brancher_ptr) {
        const auto& MODEL       = a_STATE_MANAGER.model();
        const int*  LITERALS    = MODEL.clause_literals_data(a_CLAUSE_INDEX);
        const int   CLAUSE_SIZE = MODEL.clause_size(a_CLAUSE_INDEX);

        for (int literal_index = 0; literal_index < CLAUSE_SIZE;
             literal_index++) {
            const int LITERAL        = LITERALS[literal_index];
            const int VARIABLE_INDEX = literal_variable(LITERAL);
            if (VARIABLE_INDEX == a_FORCED_VARIABLE_INDEX) {
                continue;
            }
            const auto& VARIABLE = MODEL.variable(VARIABLE_INDEX);
            if (VARIABLE.value == literal_sign(LITERAL) &&
                a_STATE_MANAGER.trail_index_of(VARIABLE_INDEX) <
                    a_CURRENT_PIVOT_TRAIL_INDEX) {
                this->add_reason_literal(
                    VARIABLE_INDEX, literal_sign(LITERAL) == 0,
                    a_CURRENT_DECISION_LEVEL, a_CONFLICT_ID, a_path_count_ptr,
                    a_STATE_MANAGER, a_brancher_ptr);
            }
        }
    }

    /*************************************************************************/
    inline int find_first_unique_implication_point(
        const bool                  a_IS_ENABLED_CLAUSE_MINIMIZATION,
        const CDCLCoreStateManager& a_STATE_MANAGER,
        CDCLCoreBrancher*           a_brancher_ptr) {
        m_learned_literals.clear();
        m_learned_literals.push_back(0);  // Reserve slot 0 for 1-UIP literal

        const auto& TRAIL = a_STATE_MANAGER.trail();
        const auto& MODEL = a_STATE_MANAGER.model();
        const int   CURRENT_DECISION_LEVEL =
            a_STATE_MANAGER.current_decision_level();

        int       path_count   = 0;
        const int CONFLICT_ID  = this->next_seen_conflict_id(3);
        const int POISON_ID    = CONFLICT_ID + 1;
        const int REMOVABLE_ID = CONFLICT_ID + 2;

        CDCLConstraintReference current_constraint =
            a_STATE_MANAGER.conflict_constraint();
        int forced_variable_index     = CDCLCoreConstant::NO_VARIABLE;
        int current_pivot_trail_index = static_cast<int>(TRAIL.size());

        int trail_index = static_cast<int>(TRAIL.size()) - 1;
        int unique_implication_point_variable_index =
            CDCLCoreConstant::NO_VARIABLE;

        while (true) {
            if (current_constraint.type == CDCLConstraintType::PSEUDO_BOOLEAN) {
                this->collect_pseudo_boolean_reason(
                    current_constraint.index, forced_variable_index,
                    current_pivot_trail_index, CURRENT_DECISION_LEVEL,
                    CONFLICT_ID, &path_count, a_STATE_MANAGER, a_brancher_ptr);
            } else if (current_constraint.type ==
                       CDCLConstraintType::CARDINALITY) {
                this->collect_cardinality_reason(
                    current_constraint.index, forced_variable_index,
                    current_pivot_trail_index, CURRENT_DECISION_LEVEL,
                    CONFLICT_ID, &path_count, a_STATE_MANAGER, a_brancher_ptr);
            } else {
                this->collect_clause_reason(
                    current_constraint.index, forced_variable_index,
                    current_pivot_trail_index, CURRENT_DECISION_LEVEL,
                    CONFLICT_ID, &path_count, a_STATE_MANAGER, a_brancher_ptr);
            }

            if (path_count == 0) {
                break;
            }

            while (trail_index >= 0 &&
                   m_seen_marker[TRAIL[trail_index]] != CONFLICT_ID) {
                trail_index--;
            }

            if (trail_index < 0) {
                break;
            }

            const int PIVOT_VARIABLE_INDEX      = TRAIL[trail_index];
            m_seen_marker[PIVOT_VARIABLE_INDEX] = 0;
            path_count--;

            if (path_count == 0) {
                unique_implication_point_variable_index = PIVOT_VARIABLE_INDEX;
                break;
            }

            current_constraint =
                MODEL.variable(PIVOT_VARIABLE_INDEX).reason_constraint;
            forced_variable_index     = PIVOT_VARIABLE_INDEX;
            current_pivot_trail_index = trail_index;

            if (current_constraint.type == CDCLConstraintType::NONE) {
                unique_implication_point_variable_index = PIVOT_VARIABLE_INDEX;
                break;
            }

            trail_index--;
        }

        if (unique_implication_point_variable_index ==
            CDCLCoreConstant::NO_VARIABLE) {
            /**
             * Fallback: take the last variable on the trail. Guard against an
             * empty trail to avoid undefined behavior.
             */
            if (!TRAIL.empty()) {
                unique_implication_point_variable_index = TRAIL.back();
            } else {
                m_learned_literals.clear();
                return CDCLCoreConstant::NO_VARIABLE;
            }
        }

        if (a_IS_ENABLED_CLAUSE_MINIMIZATION) {
            m_clause_minimizer.minimize(CONFLICT_ID, POISON_ID, REMOVABLE_ID,
                                        &m_learned_literals, a_STATE_MANAGER,
                                        &m_seen_marker);
        }

        const int UNIQUE_IMPLICATION_POINT_CURRENT_VALUE =
            MODEL.variable(unique_implication_point_variable_index).value;
        m_learned_literals[0] =
            make_literal(unique_implication_point_variable_index,
                         UNIQUE_IMPLICATION_POINT_CURRENT_VALUE == 0 ? 0 : 1);

        return unique_implication_point_variable_index;
    }

   public:
    /*************************************************************************/
    CDCLCoreConflictAnalyzer(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_learned_literals.clear();
        m_pseudo_boolean_reason_candidates.clear();
        m_cardinality_reason_candidates.clear();
        m_seen_marker.clear();
        m_seen_conflict_id = 0;
        m_seen_level_marker.clear();
        m_seen_level_id = 0;
        m_clause_minimizer.initialize();
    }

    /*************************************************************************/
    inline void setup(const int a_NUMBER_OF_VARIABLES) {
        this->initialize();
        m_seen_marker.assign(a_NUMBER_OF_VARIABLES, 0);
        m_seen_level_marker.assign(a_NUMBER_OF_VARIABLES + 1, 0);
    }

    /*************************************************************************/
    inline CDCLCoreConflictAnalysisResult analyze(
        const CDCLCoreStateManager& a_STATE_MANAGER,
        const option::Option& a_OPTION, CDCLCoreBrancher* a_brancher_ptr) {
        const int UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX =
            this->find_first_unique_implication_point(
                a_OPTION.cdcl.is_enabled_clause_minimization, a_STATE_MANAGER,
                a_brancher_ptr);

        if (UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX ==
            CDCLCoreConstant::NO_VARIABLE) {
            return {CDCLCoreConstant::NO_VARIABLE,
                    CDCLCoreConstant::NO_VARIABLE, CDCLCoreConstant::NO_VALUE,
                    0};
        }

        const auto& MODEL = a_STATE_MANAGER.model();
        const int   CURRENT_DECISION_LEVEL =
            a_STATE_MANAGER.current_decision_level();
        const int    LEVEL_ID = this->next_seen_level_id();
        const double FEEDBACK_RATE =
            a_OPTION.cdcl.variable_activity_feedback_rate;
        const bool IS_ENABLED_FEEDBACK =
            (CURRENT_DECISION_LEVEL > 1 && FEEDBACK_RATE > 0.0);
        const auto&  TRAIL          = a_STATE_MANAGER.trail();
        const double BASE_INCREMENT = a_brancher_ptr->activity_increment();

        const int UNIQUE_IMPLICATION_POINT_LEVEL =
            MODEL.variable(UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX)
                .decision_level;
        this->mark_level_seen(UNIQUE_IMPLICATION_POINT_LEVEL, LEVEL_ID);
        int literal_block_distance = 1;

        int       backjump_level     = 0;
        int       second_watch_index = 1;
        const int CLAUSE_SIZE = static_cast<int>(m_learned_literals.size());

        for (int literal_index = 1; literal_index < CLAUSE_SIZE;
             literal_index++) {
            const int VARIABLE_INDEX =
                literal_variable(m_learned_literals[literal_index]);
            const int LEVEL = MODEL.variable(VARIABLE_INDEX).decision_level;
            if (LEVEL > backjump_level) {
                backjump_level     = LEVEL;
                second_watch_index = literal_index;
            }
            if (!this->is_level_seen(LEVEL, LEVEL_ID)) {
                this->mark_level_seen(LEVEL, LEVEL_ID);
                literal_block_distance++;
                if (IS_ENABLED_FEEDBACK && LEVEL > 0 &&
                    LEVEL < CURRENT_DECISION_LEVEL &&
                    LEVEL - 1 < a_STATE_MANAGER.trail_level_offsets_size()) {
                    const int LEVEL_OFFSET =
                        a_STATE_MANAGER.trail_level_offset_at(LEVEL - 1);
                    if (LEVEL_OFFSET >= 0 &&
                        LEVEL_OFFSET < static_cast<int>(TRAIL.size())) {
                        const int DECISION_VARIABLE_INDEX = TRAIL[LEVEL_OFFSET];
                        const int LEVEL_DIFFERENCE =
                            CURRENT_DECISION_LEVEL - LEVEL;
                        const double DISCOUNT =
                            std::pow(FEEDBACK_RATE, LEVEL_DIFFERENCE);
                        a_brancher_ptr->bump_activity(
                            DECISION_VARIABLE_INDEX, BASE_INCREMENT * DISCOUNT);
                    }
                }
            }
        }

        if (CLAUSE_SIZE >= 2 && second_watch_index != 1) {
            std::swap(m_learned_literals[1],
                      m_learned_literals[second_watch_index]);
        }

        const int UNIQUE_IMPLICATION_POINT_CURRENT_VALUE =
            MODEL.variable(UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX).value;
        const int UNIQUE_IMPLICATION_POINT_FORCED_VALUE =
            (UNIQUE_IMPLICATION_POINT_CURRENT_VALUE == 0) ? 1 : 0;

        return {backjump_level, UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX,
                UNIQUE_IMPLICATION_POINT_FORCED_VALUE, literal_block_distance};
    }

    /*************************************************************************/
    inline const std::vector<int>& learned_literals(void) const noexcept {
        return m_learned_literals;
    }
};
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

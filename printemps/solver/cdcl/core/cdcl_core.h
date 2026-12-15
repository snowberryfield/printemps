/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_H__

#include "cdcl_core_constants.h"
#include "cdcl_core_termination_status.h"
#include "cdcl_core_state.h"
#include "cdcl_core_result.h"
#include "cdcl_core_state_manager.h"

#include "cdcl_iteration_event_type.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
class CDCLCore {
   private:
    /*************************************************************************/
    struct ConflictAnalysisResult {
        int backjump_level;
        int unique_implication_point_variable_index;
        int unique_implication_point_forced_value;
        int literal_block_distance;
    };

    /*************************************************************************/
    struct ConflictHandlingResult {
        bool                   is_continuable;
        CDCLIterationEventType event_type;
    };

    const CDCLStaticModel*               m_static_model_ptr;
    std::optional<std::function<bool()>> m_check_interrupt;
    option::Option                       m_option;
    std::mt19937                         m_random_engine;
    std::atomic<int>* m_historical_max_number_of_assigned_variables_ptr;
    int               m_historical_max_number_of_assigned_variables;

    CDCLCoreStateManager m_state_manager;
    CDCLCoreResult       m_result;

    struct PBCandidate {
        int     variable_index;
        int8_t  is_positive;
        int64_t coefficient;
    };

    std::vector<int>         m_analyze_stack;
    std::vector<int>         m_analyze_to_clear;
    std::vector<int>         m_learned_literals;
    std::vector<PBCandidate> m_pb_reason_candidates;
    std::vector<int>         m_card_reason_candidates;
    std::vector<std::pair<int, int64_t>> m_min_pb_candidates;
    std::vector<int>                     m_min_card_candidates;

    struct DecisionIntensityTracker {
        std::vector<int64_t> counts;
        int64_t              total_count_value = 0;
        double               sum_of_squares    = 0.0;

        inline void reset(const int a_SIZE = 0) {
            counts.assign(a_SIZE, 0);
            total_count_value = 0;
            sum_of_squares    = 0.0;
        }

        inline void increment(const int a_VARIABLE_INDEX) noexcept {
            const int64_t PREV = counts[a_VARIABLE_INDEX]++;
            total_count_value++;
            sum_of_squares += 2.0 * static_cast<double>(PREV) + 1.0;
        }

        inline int64_t total_count(void) const noexcept {
            return total_count_value;
        }

        inline double value(void) const noexcept {
            if (total_count_value <= 0) {
                return 0.0;
            }
            const double TOTAL = static_cast<double>(total_count_value);
            return sum_of_squares / (TOTAL * TOTAL);
        }
    };

    struct ConflictIntensityTracker {
        std::vector<int64_t> card_counts;
        std::vector<int64_t> pb_counts;
        std::vector<int64_t> learned_counts;
        int64_t              total_count_value = 0;
        int                  unique_count      = 0;
        double               sum_of_squares    = 0.0;

        inline void reset(const int a_CARD_SIZE = 0, const int a_PB_SIZE = 0) {
            card_counts.assign(a_CARD_SIZE, 0);
            pb_counts.assign(a_PB_SIZE, 0);
            learned_counts.clear();
            total_count_value = 0;
            unique_count      = 0;
            sum_of_squares    = 0.0;
        }

        inline void increment(
            const CDCLConstraintReference& a_REFERENCE) {
            int64_t prev = 0;
            if (a_REFERENCE.type == CDCLConstraintType::CARDINALITY) {
                prev = card_counts[a_REFERENCE.index]++;
            } else if (a_REFERENCE.type ==
                       CDCLConstraintType::PSEUDO_BOOLEAN) {
                prev = pb_counts[a_REFERENCE.index]++;
            } else if (a_REFERENCE.type == CDCLConstraintType::LEARNED) {
                if (a_REFERENCE.index >=
                    static_cast<int>(learned_counts.size())) {
                    learned_counts.resize(
                        static_cast<size_t>(a_REFERENCE.index) + 1, 0);
                }
                prev = learned_counts[a_REFERENCE.index]++;
            } else {
                return;
            }
            if (prev == 0) {
                unique_count++;
            }
            total_count_value++;
            sum_of_squares += 2.0 * static_cast<double>(prev) + 1.0;
        }

        inline int64_t count(
            const CDCLConstraintReference& a_REFERENCE) const noexcept {
            if (a_REFERENCE.type == CDCLConstraintType::CARDINALITY) {
                return (a_REFERENCE.index >= 0 &&
                        a_REFERENCE.index <
                            static_cast<int>(card_counts.size()))
                           ? card_counts[a_REFERENCE.index]
                           : 0;
            } else if (a_REFERENCE.type ==
                       CDCLConstraintType::PSEUDO_BOOLEAN) {
                return (a_REFERENCE.index >= 0 &&
                        a_REFERENCE.index < static_cast<int>(pb_counts.size()))
                           ? pb_counts[a_REFERENCE.index]
                           : 0;
            } else if (a_REFERENCE.type == CDCLConstraintType::LEARNED) {
                return (a_REFERENCE.index >= 0 &&
                        a_REFERENCE.index <
                            static_cast<int>(learned_counts.size()))
                           ? learned_counts[a_REFERENCE.index]
                           : 0;
            }
            return 0;
        }

        inline int64_t total_count(void) const noexcept {
            return total_count_value;
        }

        inline int unique_size(void) const noexcept {
            return unique_count;
        }

        inline double value(void) const noexcept {
            if (total_count_value <= 0) {
                return 0.0;
            }
            const double TOTAL = static_cast<double>(total_count_value);
            return sum_of_squares / (TOTAL * TOTAL);
        }

        inline std::vector<std::pair<CDCLConstraintReference, int64_t>>
        collect_nonzero(void) const {
            std::vector<std::pair<CDCLConstraintReference, int64_t>> result;
            result.reserve(unique_count);
            for (int i = 0; i < static_cast<int>(card_counts.size()); i++) {
                if (card_counts[i] > 0) {
                    result.emplace_back(
                        CDCLConstraintReference{
                            CDCLConstraintType::CARDINALITY, i},
                        card_counts[i]);
                }
            }
            for (int i = 0; i < static_cast<int>(pb_counts.size()); i++) {
                if (pb_counts[i] > 0) {
                    result.emplace_back(
                        CDCLConstraintReference{
                            CDCLConstraintType::PSEUDO_BOOLEAN, i},
                        pb_counts[i]);
                }
            }
            for (int i = 0; i < static_cast<int>(learned_counts.size()); i++) {
                if (learned_counts[i] > 0) {
                    result.emplace_back(
                        CDCLConstraintReference{CDCLConstraintType::LEARNED, i},
                        learned_counts[i]);
                }
            }
            return result;
        }
    };

    ConflictIntensityTracker m_conflict_intensity;
    DecisionIntensityTracker m_decision_intensity;

    /*************************************************************************/
    inline void update_historical_max_number_of_assigned_variables(void) {
        if (m_historical_max_number_of_assigned_variables_ptr != nullptr) {
            const int CURRENT_NUMBER_OF_ASSIGNED_VARIABLES =
                m_state_manager.number_of_assigned_variables();
            if (CURRENT_NUMBER_OF_ASSIGNED_VARIABLES >
                m_historical_max_number_of_assigned_variables) {
                m_historical_max_number_of_assigned_variables =
                    CURRENT_NUMBER_OF_ASSIGNED_VARIABLES;
                m_historical_max_number_of_assigned_variables_ptr->store(
                    CURRENT_NUMBER_OF_ASSIGNED_VARIABLES,
                    std::memory_order_relaxed);
            }
        }
    }

    /*************************************************************************/
    inline void preprocess(void) {
        m_state_manager.reset_iteration();
        m_conflict_intensity.reset(
            m_state_manager.model().number_of_cardinality_constraints(),
            m_state_manager.model().number_of_pseudo_boolean_constraints());
        m_decision_intensity.reset(
            m_state_manager.model().number_of_variables());
        if (m_option.cdcl.is_enabled_evaluate_full_solutions) {
            m_state_manager.check_and_update_best_solution();
        }
        this->update_historical_max_number_of_assigned_variables();
    }

    /*************************************************************************/
    inline void assign(const int a_VARIABLE_INDEX, const int a_VALUE,
                       const CDCLConstraintReference& a_REASON) {
        m_state_manager.mutable_model().assign(
            a_VARIABLE_INDEX, a_VALUE, m_state_manager.current_decision_level(),
            a_REASON);
        m_state_manager.push_trail(a_VARIABLE_INDEX);
        m_state_manager.on_variable_assigned(a_VALUE);
    }

    /*************************************************************************/
    inline void backjump(const int a_BACKJUMP_LEVEL) {
        if (a_BACKJUMP_LEVEL >= m_state_manager.current_decision_level()) {
            return;
        }

        const int BACKTRACK_INDEX =
            (a_BACKJUMP_LEVEL < m_state_manager.trail_level_offsets_size())
                ? m_state_manager.trail_level_offset_at(a_BACKJUMP_LEVEL)
                : static_cast<int>(m_state_manager.trail().size());

        const auto& TRAIL      = m_state_manager.trail();
        const int   TRAIL_SIZE = static_cast<int>(TRAIL.size());
        for (int i = TRAIL_SIZE - 1; i >= BACKTRACK_INDEX; i--) {
            const int VARIABLE_INDEX = TRAIL[i];
            m_state_manager.on_variable_unassigned(VARIABLE_INDEX);
            m_state_manager.mutable_model().rollback(VARIABLE_INDEX);
        }

        m_state_manager.resize_trail(BACKTRACK_INDEX);
        m_state_manager.resize_trail_level_offsets(a_BACKJUMP_LEVEL);
        m_state_manager.set_current_decision_level(a_BACKJUMP_LEVEL);
        m_state_manager.set_propagation_queue_head(BACKTRACK_INDEX);

        m_state_manager.mutable_model().clear_propagation_queue();
    }

    /*************************************************************************/
    inline bool propagate(void) {
        auto assign_callback = [this](const int a_VARIABLE_INDEX,
                                      const int a_VALUE,
                                      const CDCLConstraintReference& a_REASON) {
            this->assign(a_VARIABLE_INDEX, a_VALUE, a_REASON);
            m_state_manager.on_propagation();
        };

        const CDCLConstraintReference CONFLICT_REFERENCE =
            m_state_manager.mutable_model().propagate(
                m_state_manager.trail(),
                m_state_manager.mutable_propagation_queue_head(),
                assign_callback);

        if (CONFLICT_REFERENCE.type != CDCLConstraintType::NONE) {
            m_state_manager.set_conflict_constraint_index(CONFLICT_REFERENCE);
            return false;
        }
        return true;
    }

    /*************************************************************************/
    inline int find_first_unique_implication_point(void) {
        m_learned_literals.clear();
        m_learned_literals.push_back(0);  // Reserve slot 0 for 1-UIP literal

        const auto& TRAIL = m_state_manager.trail();
        const auto& MODEL = m_state_manager.model();
        const int   CURRENT_DECISION_LEVEL =
            m_state_manager.current_decision_level();

        int       path_count   = 0;
        const int CONFLICT_ID  = m_state_manager.next_seen_conflict_id(3);
        const int POISON_ID    = CONFLICT_ID + 1;
        const int REMOVABLE_ID = CONFLICT_ID + 2;

        CDCLConstraintReference current_constraint =
            m_state_manager.conflict_constraint_index();
        int forced_variable_index     = CDCLCoreConstant::NO_VARIABLE;
        int current_pivot_trail_index = static_cast<int>(TRAIL.size());

        int trail_index = static_cast<int>(TRAIL.size()) - 1;
        int unique_implication_point_variable_index =
            CDCLCoreConstant::NO_VARIABLE;

        auto add_reason_literal = [&](const int  a_VARIABLE_INDEX,
                                      const bool a_IS_POSITIVE) {
            const auto& VARIABLE = MODEL.variable(a_VARIABLE_INDEX);
            if (!m_state_manager.is_seen(a_VARIABLE_INDEX, CONFLICT_ID)) {
                m_state_manager.mark_seen(a_VARIABLE_INDEX, CONFLICT_ID);
                if (VARIABLE.decision_level == CURRENT_DECISION_LEVEL) {
                    path_count++;
                } else if (VARIABLE.decision_level > 0) {
                    m_learned_literals.push_back(make_literal(
                        a_VARIABLE_INDEX, a_IS_POSITIVE ? 0 : 1));
                }
            }
            m_state_manager.bump_activity(a_VARIABLE_INDEX);
        };

        while (true) {
            if (current_constraint.type == CDCLConstraintType::PSEUDO_BOOLEAN) {
                const auto& PB_CONSTRAINT =
                    MODEL.static_model()
                        ->pseudo_boolean_constraints()[current_constraint
                                                           .index];
                int64_t slack = PB_CONSTRAINT.unassigned_max_contribution -
                                PB_CONSTRAINT.rhs;
                bool found_forced =
                    (forced_variable_index == CDCLCoreConstant::NO_VARIABLE);

                m_pb_reason_candidates.clear();
                for (const auto& TERM : PB_CONSTRAINT.terms) {
                    const int VARIABLE_INDEX = literal_variable(TERM.literal);
                    if (VARIABLE_INDEX == forced_variable_index) {
                        slack -= TERM.coefficient;
                        found_forced = true;
                        if (slack < 0) {
                            break;
                        }
                        continue;
                    }
                    const auto& VARIABLE = MODEL.variable(VARIABLE_INDEX);
                    if (VARIABLE.value == literal_sign(TERM.literal) &&
                        m_state_manager.trail_index_of(VARIABLE_INDEX) <
                            current_pivot_trail_index) {
                        if (VARIABLE.decision_level == 0) {
                            slack -= TERM.coefficient;
                            if (slack < 0 && found_forced) {
                                break;
                            }
                        } else if (m_state_manager.is_seen(VARIABLE_INDEX,
                                                           CONFLICT_ID)) {
                            slack -= TERM.coefficient;
                            m_state_manager.bump_activity(VARIABLE_INDEX);
                            if (slack < 0 && found_forced) {
                                break;
                            }
                        } else {
                            m_pb_reason_candidates.push_back(PBCandidate{
                                VARIABLE_INDEX,
                                static_cast<int8_t>(
                                    literal_sign(TERM.literal) == 0 ? 1 : 0),
                                TERM.coefficient});
                        }
                    }
                }

                if (slack >= 0) {
                    for (const auto& CAND : m_pb_reason_candidates) {
                        add_reason_literal(CAND.variable_index,
                                           CAND.is_positive != 0);
                        slack -= CAND.coefficient;
                        if (slack < 0) {
                            break;
                        }
                    }
                }
            } else if (current_constraint.type ==
                       CDCLConstraintType::CARDINALITY) {
                const auto& CARD_CONSTRAINT =
                    MODEL.static_model()
                        ->cardinality_constraints()[current_constraint.index];
                int slack =
                    static_cast<int>(
                        CARD_CONSTRAINT.positive_variable_indices.size() +
                        CARD_CONSTRAINT.negative_variable_indices.size()) -
                    CARD_CONSTRAINT.rhs;
                if (forced_variable_index != CDCLCoreConstant::NO_VARIABLE) {
                    slack--;
                }

                m_card_reason_candidates.clear();
                if (slack >= 0) {
                    for (const int VARIABLE_INDEX :
                         CARD_CONSTRAINT.positive_variable_indices) {
                        if (VARIABLE_INDEX == forced_variable_index) {
                            continue;
                        }
                        const auto& VARIABLE = MODEL.variable(VARIABLE_INDEX);
                        if (VARIABLE.value == 0 &&
                            m_state_manager.trail_index_of(VARIABLE_INDEX) <
                                current_pivot_trail_index) {
                            if (VARIABLE.decision_level == 0) {
                                slack--;
                                if (slack < 0) {
                                    break;
                                }
                            } else if (m_state_manager.is_seen(VARIABLE_INDEX,
                                                               CONFLICT_ID)) {
                                slack--;
                                m_state_manager.bump_activity(VARIABLE_INDEX);
                                if (slack < 0) {
                                    break;
                                }
                            } else {
                                m_card_reason_candidates.push_back(
                                    make_literal(VARIABLE_INDEX, 0));
                            }
                        }
                    }
                }
                if (slack >= 0) {
                    for (const int VARIABLE_INDEX :
                         CARD_CONSTRAINT.negative_variable_indices) {
                        if (VARIABLE_INDEX == forced_variable_index) {
                            continue;
                        }
                        const auto& VARIABLE = MODEL.variable(VARIABLE_INDEX);
                        if (VARIABLE.value == 1 &&
                            m_state_manager.trail_index_of(VARIABLE_INDEX) <
                                current_pivot_trail_index) {
                            if (VARIABLE.decision_level == 0) {
                                slack--;
                                if (slack < 0) {
                                    break;
                                }
                            } else if (m_state_manager.is_seen(VARIABLE_INDEX,
                                                               CONFLICT_ID)) {
                                slack--;
                                m_state_manager.bump_activity(VARIABLE_INDEX);
                                if (slack < 0) {
                                    break;
                                }
                            } else {
                                m_card_reason_candidates.push_back(
                                    make_literal(VARIABLE_INDEX, 1));
                            }
                        }
                    }
                }

                if (slack >= 0) {
                    for (const int LIT : m_card_reason_candidates) {
                        add_reason_literal(literal_variable(LIT),
                                           literal_sign(LIT) == 0);
                        slack--;
                        if (slack < 0) {
                            break;
                        }
                    }
                }
            } else {
                const int* LITS =
                    MODEL.clause_literals_data(current_constraint.index);
                const int CLAUSE_SIZE =
                    MODEL.clause_size(current_constraint.index);
                for (int k = 0; k < CLAUSE_SIZE; k++) {
                    const int LIT            = LITS[k];
                    const int VARIABLE_INDEX = literal_variable(LIT);
                    if (VARIABLE_INDEX == forced_variable_index) {
                        continue;
                    }
                    const auto& VARIABLE = MODEL.variable(VARIABLE_INDEX);
                    if (VARIABLE.value == literal_sign(LIT) &&
                        m_state_manager.trail_index_of(VARIABLE_INDEX) <
                            current_pivot_trail_index) {
                        add_reason_literal(VARIABLE_INDEX,
                                           literal_sign(LIT) == 0);
                    }
                }
            }

            if (path_count == 0) {
                break;
            }

            while (trail_index >= 0 &&
                   !m_state_manager.is_seen(TRAIL[trail_index], CONFLICT_ID)) {
                trail_index--;
            }

            if (trail_index < 0) {
                break;
            }

            const int PIVOT_VARIABLE_INDEX = TRAIL[trail_index];
            m_state_manager.mark_seen(PIVOT_VARIABLE_INDEX, 0);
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
             * Fallback: take the last variable on the trail.
             * This can only be reached when the loop above exhausts the trail
             * without finding a proper 1-UIP.  Guard against an empty trail
             * to avoid UB from TRAIL.back() on an empty vector.
             */
            if (!TRAIL.empty()) {
                unique_implication_point_variable_index = TRAIL.back();
            } else {
                // Trail is empty — no variable to use as UIP; return early.
                m_learned_literals.clear();
                return CDCLCoreConstant::NO_VARIABLE;
            }
        }

        // Recursive clause minimization (MiniSat-style with abstract decision
        // level bitmask + per-conflict poison/removable memoization)
        if (m_option.cdcl.is_enabled_clause_minimization &&
            m_learned_literals.size() > 1) {
            uint64_t abstract_levels = 0;
            for (size_t k = 1; k < m_learned_literals.size(); k++) {
                const int LEVEL =
                    MODEL.variable(literal_variable(m_learned_literals[k]))
                        .decision_level;
                abstract_levels |= (uint64_t{1} << (LEVEL & 63));
            }

            m_min_pb_candidates.clear();
            m_min_card_candidates.clear();

            int  steps     = 0;
            bool hit_limit = false;

            auto lit_redundant = [&](auto&& self,
                                     const int a_VARIABLE_INDEX) -> bool {
                steps++;
                if (steps > CDCLCoreConstant::CLAUSE_MINIMIZATION_MAX_STEPS) {
                    hit_limit = true;
                    return false;
                }

                const auto REASON =
                    MODEL.variable(a_VARIABLE_INDEX).reason_constraint;
                if (REASON.type == CDCLConstraintType::NONE) {
                    m_state_manager.mark_seen(a_VARIABLE_INDEX, POISON_ID);
                    return false;
                }

                const int CURRENT_TRAIL_INDEX =
                    m_state_manager.trail_index_of(a_VARIABLE_INDEX);

                if (REASON.type == CDCLConstraintType::LEARNED) {
                    const int* LITS = MODEL.clause_literals_data(REASON.index);
                    const int  CLAUSE_SIZE = MODEL.clause_size(REASON.index);
                    // Fast fail check: reject immediately on decision, poison,
                    // or abstract-level miss before recursing.
                    for (int k = 0; k < CLAUSE_SIZE; k++) {
                        const int LIT                 = LITS[k];
                        const int ANTECEDENT_VARIABLE = literal_variable(LIT);
                        if (ANTECEDENT_VARIABLE == a_VARIABLE_INDEX) {
                            continue;
                        }
                        const auto& ANT_VAR =
                            MODEL.variable(ANTECEDENT_VARIABLE);
                        if (ANT_VAR.value != literal_sign(LIT) ||
                            ANT_VAR.decision_level == 0 ||
                            m_state_manager.trail_index_of(
                                ANTECEDENT_VARIABLE) >= CURRENT_TRAIL_INDEX) {
                            continue;
                        }
                        const int MARK =
                            m_state_manager.seen_marker_of(ANTECEDENT_VARIABLE);
                        if (MARK == CONFLICT_ID || MARK == REMOVABLE_ID) {
                            continue;
                        }
                        if (MARK == POISON_ID ||
                            ANT_VAR.reason_constraint.type ==
                                CDCLConstraintType::NONE ||
                            ((abstract_levels >>
                              (ANT_VAR.decision_level & 63)) &
                             uint64_t{1}) == 0) {
                            m_state_manager.mark_seen(ANTECEDENT_VARIABLE,
                                                      POISON_ID);
                            m_state_manager.mark_seen(a_VARIABLE_INDEX,
                                                      POISON_ID);
                            return false;
                        }
                    }
                    // Recurse on remaining antecedents.
                    for (int k = 0; k < CLAUSE_SIZE; k++) {
                        const int LIT                 = LITS[k];
                        const int ANTECEDENT_VARIABLE = literal_variable(LIT);
                        if (ANTECEDENT_VARIABLE == a_VARIABLE_INDEX) {
                            continue;
                        }
                        const auto& ANT_VAR =
                            MODEL.variable(ANTECEDENT_VARIABLE);
                        if (ANT_VAR.value != literal_sign(LIT) ||
                            ANT_VAR.decision_level == 0 ||
                            m_state_manager.trail_index_of(
                                ANTECEDENT_VARIABLE) >= CURRENT_TRAIL_INDEX) {
                            continue;
                        }
                        const int MARK =
                            m_state_manager.seen_marker_of(ANTECEDENT_VARIABLE);
                        if (MARK == CONFLICT_ID || MARK == REMOVABLE_ID) {
                            continue;
                        }
                        if (MARK == POISON_ID ||
                            !self(self, ANTECEDENT_VARIABLE)) {
                            if (!hit_limit) {
                                m_state_manager.mark_seen(a_VARIABLE_INDEX,
                                                          POISON_ID);
                            }
                            return false;
                        }
                    }
                    m_state_manager.mark_seen(a_VARIABLE_INDEX, REMOVABLE_ID);
                    return true;
                }

                if (REASON.type == CDCLConstraintType::PSEUDO_BOOLEAN) {
                    const auto& PB_CONSTRAINT =
                        MODEL.static_model()
                            ->pseudo_boolean_constraints()[REASON.index];
                    int64_t slack = PB_CONSTRAINT.unassigned_max_contribution -
                                    PB_CONSTRAINT.rhs;
                    bool         found_current = false;
                    int64_t      eligible_sum  = 0;
                    const size_t CAND_BASE     = m_min_pb_candidates.size();

                    for (const auto& TERM : PB_CONSTRAINT.terms) {
                        const int ANTECEDENT_VARIABLE =
                            literal_variable(TERM.literal);
                        if (ANTECEDENT_VARIABLE == a_VARIABLE_INDEX) {
                            slack -= TERM.coefficient;
                            found_current = true;
                            if (slack < 0) {
                                break;
                            }
                            continue;
                        }
                        const auto& ANT_VAR =
                            MODEL.variable(ANTECEDENT_VARIABLE);
                        if (ANT_VAR.value == literal_sign(TERM.literal) &&
                            m_state_manager.trail_index_of(
                                ANTECEDENT_VARIABLE) < CURRENT_TRAIL_INDEX) {
                            if (ANT_VAR.decision_level == 0) {
                                slack -= TERM.coefficient;
                                if (slack < 0 && found_current) {
                                    break;
                                }
                                continue;
                            }
                            const int MARK = m_state_manager.seen_marker_of(
                                ANTECEDENT_VARIABLE);
                            if (MARK == CONFLICT_ID || MARK == REMOVABLE_ID) {
                                slack -= TERM.coefficient;
                                if (slack < 0 && found_current) {
                                    break;
                                }
                            } else if (MARK != POISON_ID &&
                                       ANT_VAR.reason_constraint.type !=
                                           CDCLConstraintType::NONE &&
                                       ((abstract_levels >>
                                         (ANT_VAR.decision_level & 63)) &
                                        uint64_t{1}) != 0) {
                                m_min_pb_candidates.emplace_back(
                                    ANTECEDENT_VARIABLE, TERM.coefficient);
                                eligible_sum += TERM.coefficient;
                            }
                        }
                    }

                    if (slack < 0) {
                        m_min_pb_candidates.resize(CAND_BASE);
                        m_state_manager.mark_seen(a_VARIABLE_INDEX,
                                                  REMOVABLE_ID);
                        return true;
                    }
                    if (slack - eligible_sum >= 0) {
                        m_min_pb_candidates.resize(CAND_BASE);
                        m_state_manager.mark_seen(a_VARIABLE_INDEX, POISON_ID);
                        return false;
                    }

                    const size_t CAND_END = m_min_pb_candidates.size();
                    for (size_t idx = CAND_BASE; idx < CAND_END; idx++) {
                        const int     ANT_VAR_IDX = m_min_pb_candidates[idx].first;
                        const int64_t COEFF       = m_min_pb_candidates[idx].second;
                        const int     MARK =
                            m_state_manager.seen_marker_of(ANT_VAR_IDX);
                        if (MARK == CONFLICT_ID || MARK == REMOVABLE_ID ||
                            (MARK != POISON_ID && self(self, ANT_VAR_IDX))) {
                            slack -= COEFF;
                            if (slack < 0) {
                                m_min_pb_candidates.resize(CAND_BASE);
                                m_state_manager.mark_seen(a_VARIABLE_INDEX,
                                                          REMOVABLE_ID);
                                return true;
                            }
                        } else {
                            if (hit_limit) {
                                m_min_pb_candidates.resize(CAND_BASE);
                                return false;
                            }
                            eligible_sum -= COEFF;
                            if (slack - eligible_sum >= 0) {
                                m_min_pb_candidates.resize(CAND_BASE);
                                m_state_manager.mark_seen(a_VARIABLE_INDEX,
                                                          POISON_ID);
                                return false;
                            }
                        }
                    }

                    m_min_pb_candidates.resize(CAND_BASE);
                    if (!hit_limit) {
                        m_state_manager.mark_seen(a_VARIABLE_INDEX, POISON_ID);
                    }
                    return false;
                }

                if (REASON.type == CDCLConstraintType::CARDINALITY) {
                    const auto& CARD_CONSTRAINT =
                        MODEL.static_model()
                            ->cardinality_constraints()[REASON.index];
                    int slack =
                        static_cast<int>(
                            CARD_CONSTRAINT.positive_variable_indices.size() +
                            CARD_CONSTRAINT.negative_variable_indices.size()) -
                        CARD_CONSTRAINT.rhs - 1;
                    const size_t CAND_BASE = m_min_card_candidates.size();

                    if (slack >= 0) {
                        for (const int ANTECEDENT_VARIABLE :
                             CARD_CONSTRAINT.positive_variable_indices) {
                            if (ANTECEDENT_VARIABLE == a_VARIABLE_INDEX) {
                                continue;
                            }
                            const auto& ANT_VAR =
                                MODEL.variable(ANTECEDENT_VARIABLE);
                            if (ANT_VAR.value == 0 &&
                                m_state_manager.trail_index_of(
                                    ANTECEDENT_VARIABLE) <
                                    CURRENT_TRAIL_INDEX) {
                                if (ANT_VAR.decision_level == 0) {
                                    slack--;
                                    if (slack < 0) {
                                        break;
                                    }
                                    continue;
                                }
                                const int MARK = m_state_manager.seen_marker_of(
                                    ANTECEDENT_VARIABLE);
                                if (MARK == CONFLICT_ID ||
                                    MARK == REMOVABLE_ID) {
                                    slack--;
                                    if (slack < 0) {
                                        break;
                                    }
                                } else if (MARK != POISON_ID &&
                                           ANT_VAR.reason_constraint.type !=
                                               CDCLConstraintType::NONE &&
                                           ((abstract_levels >>
                                             (ANT_VAR.decision_level & 63)) &
                                            uint64_t{1}) != 0) {
                                    m_min_card_candidates.push_back(
                                        ANTECEDENT_VARIABLE);
                                }
                            }
                        }
                    }
                    if (slack >= 0) {
                        for (const int ANTECEDENT_VARIABLE :
                             CARD_CONSTRAINT.negative_variable_indices) {
                            if (ANTECEDENT_VARIABLE == a_VARIABLE_INDEX) {
                                continue;
                            }
                            const auto& ANT_VAR =
                                MODEL.variable(ANTECEDENT_VARIABLE);
                            if (ANT_VAR.value == 1 &&
                                m_state_manager.trail_index_of(
                                    ANTECEDENT_VARIABLE) <
                                    CURRENT_TRAIL_INDEX) {
                                if (ANT_VAR.decision_level == 0) {
                                    slack--;
                                    if (slack < 0) {
                                        break;
                                    }
                                    continue;
                                }
                                const int MARK = m_state_manager.seen_marker_of(
                                    ANTECEDENT_VARIABLE);
                                if (MARK == CONFLICT_ID ||
                                    MARK == REMOVABLE_ID) {
                                    slack--;
                                    if (slack < 0) {
                                        break;
                                    }
                                } else if (MARK != POISON_ID &&
                                           ANT_VAR.reason_constraint.type !=
                                               CDCLConstraintType::NONE &&
                                           ((abstract_levels >>
                                             (ANT_VAR.decision_level & 63)) &
                                            uint64_t{1}) != 0) {
                                    m_min_card_candidates.push_back(
                                        ANTECEDENT_VARIABLE);
                                }
                            }
                        }
                    }

                    if (slack < 0) {
                        m_min_card_candidates.resize(CAND_BASE);
                        m_state_manager.mark_seen(a_VARIABLE_INDEX,
                                                  REMOVABLE_ID);
                        return true;
                    }

                    const size_t CAND_END = m_min_card_candidates.size();
                    int          remaining =
                        static_cast<int>(CAND_END - CAND_BASE);
                    if (slack - remaining >= 0) {
                        m_min_card_candidates.resize(CAND_BASE);
                        m_state_manager.mark_seen(a_VARIABLE_INDEX, POISON_ID);
                        return false;
                    }

                    for (size_t idx = CAND_BASE; idx < CAND_END; idx++) {
                        const int ANT_VAR_IDX = m_min_card_candidates[idx];
                        const int MARK =
                            m_state_manager.seen_marker_of(ANT_VAR_IDX);
                        if (MARK == CONFLICT_ID || MARK == REMOVABLE_ID ||
                            (MARK != POISON_ID && self(self, ANT_VAR_IDX))) {
                            slack--;
                            if (slack < 0) {
                                m_min_card_candidates.resize(CAND_BASE);
                                m_state_manager.mark_seen(a_VARIABLE_INDEX,
                                                          REMOVABLE_ID);
                                return true;
                            }
                        } else {
                            if (hit_limit) {
                                m_min_card_candidates.resize(CAND_BASE);
                                return false;
                            }
                            remaining--;
                            if (slack - remaining >= 0) {
                                m_min_card_candidates.resize(CAND_BASE);
                                m_state_manager.mark_seen(a_VARIABLE_INDEX,
                                                          POISON_ID);
                                return false;
                            }
                        }
                    }

                    m_min_card_candidates.resize(CAND_BASE);
                    if (!hit_limit) {
                        m_state_manager.mark_seen(a_VARIABLE_INDEX, POISON_ID);
                    }
                    return false;
                }

                return false;
            };

            size_t write_index = 1;
            for (size_t read_index = 1; read_index < m_learned_literals.size();
                 read_index++) {
                const int LIT            = m_learned_literals[read_index];
                const int VARIABLE_INDEX = literal_variable(LIT);
                if (MODEL.variable(VARIABLE_INDEX).reason_constraint.type ==
                    CDCLConstraintType::NONE) {
                    m_learned_literals[write_index++] = LIT;
                    continue;
                }
                m_state_manager.mark_seen(VARIABLE_INDEX, 0);
                steps     = 0;
                hit_limit = false;
                if (!lit_redundant(lit_redundant, VARIABLE_INDEX)) {
                    m_state_manager.mark_seen(VARIABLE_INDEX, CONFLICT_ID);
                    m_learned_literals[write_index++] = LIT;
                }
            }
            m_learned_literals.resize(write_index);
        }

        const int UNIQUE_IMPLICATION_POINT_CURRENT_VALUE =
            MODEL.variable(unique_implication_point_variable_index).value;
        m_learned_literals[0] = make_literal(
            unique_implication_point_variable_index,
            UNIQUE_IMPLICATION_POINT_CURRENT_VALUE == 0 ? 0 : 1);

        return unique_implication_point_variable_index;
    }

    /*************************************************************************/
    inline ConflictAnalysisResult analyze_conflict(void) {
        const int UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX =
            this->find_first_unique_implication_point();

        if (UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX ==
            CDCLCoreConstant::NO_VARIABLE) {
            return {CDCLCoreConstant::NO_VARIABLE,
                    CDCLCoreConstant::NO_VARIABLE, CDCLCoreConstant::NO_VALUE,
                    0};
        }

        const auto& MODEL = m_state_manager.model();
        const int   CURRENT_DECISION_LEVEL =
            m_state_manager.current_decision_level();
        const int    LEVEL_ID = m_state_manager.next_seen_level_id();
        const double FEEDBACK_RATE =
            m_option.cdcl.variable_activity_feedback_rate;
        const bool DO_FEEDBACK =
            (CURRENT_DECISION_LEVEL > 1 && FEEDBACK_RATE > 0.0);
        const auto&  TRAIL = m_state_manager.trail();
        const double BASE_INCREMENT =
            m_state_manager.variable_activity_increment();

        const int UIP_LEVEL =
            MODEL.variable(UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX)
                .decision_level;
        m_state_manager.mark_level_seen(UIP_LEVEL, LEVEL_ID);
        int literal_block_distance = 1;

        int       backjump_level     = 0;
        int       second_watch_index = 1;
        const int CLAUSE_SIZE        = static_cast<int>(m_learned_literals.size());

        for (int k = 1; k < CLAUSE_SIZE; k++) {
            const int VARIABLE_INDEX = literal_variable(m_learned_literals[k]);
            const int LEVEL          = MODEL.variable(VARIABLE_INDEX).decision_level;
            if (LEVEL > backjump_level) {
                backjump_level     = LEVEL;
                second_watch_index = k;
            }
            if (!m_state_manager.is_level_seen(LEVEL, LEVEL_ID)) {
                m_state_manager.mark_level_seen(LEVEL, LEVEL_ID);
                literal_block_distance++;
                if (DO_FEEDBACK && LEVEL > 0 &&
                    LEVEL < CURRENT_DECISION_LEVEL &&
                    LEVEL - 1 < m_state_manager.trail_level_offsets_size()) {
                    const int LEVEL_OFFSET =
                        m_state_manager.trail_level_offset_at(LEVEL - 1);
                    if (LEVEL_OFFSET >= 0 &&
                        LEVEL_OFFSET < static_cast<int>(TRAIL.size())) {
                        const int DECISION_VARIABLE_INDEX = TRAIL[LEVEL_OFFSET];
                        const int LEVEL_DIFF = CURRENT_DECISION_LEVEL - LEVEL;
                        const double DISCOUNT =
                            std::pow(FEEDBACK_RATE, LEVEL_DIFF);
                        m_state_manager.bump_activity(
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
    inline int find_branching_variable_index(void) {
        if (m_option.cdcl.random_variable_selection_rate > 0.0) {
            std::uniform_real_distribution<double> dist_real(0.0, 1.0);
            if (dist_real(m_random_engine) <
                m_option.cdcl.random_variable_selection_rate) {
                const int RANDOM_VARIABLE_INDEX =
                    m_state_manager.pop_random_unassigned_variable(
                        m_random_engine);
                if (RANDOM_VARIABLE_INDEX != CDCLCoreConstant::NO_VARIABLE) {
                    return RANDOM_VARIABLE_INDEX;
                }
            }
        }
        return m_state_manager.pop_max_unassigned_variable();
    }

    /*************************************************************************/
    inline bool branch(void) {
        const int BEST_VARIABLE_INDEX = this->find_branching_variable_index();
        if (BEST_VARIABLE_INDEX == CDCLCoreConstant::NO_VARIABLE) {
            return false;
        }

        m_decision_intensity.increment(BEST_VARIABLE_INDEX);
        m_state_manager.on_decision();
        m_state_manager.increment_decision_level();

        /**
         * NOTE: Reuse the previously saved value if available (Phase Saving).
         * Typically, all variables have their initial phases pre-assigned
         * by CDCLModel::setup_initial_phases(). NO_PHASE only occurs
         * in exceptional uninitialized cases, where 0 is used as fallback.
         */
        const auto& MODEL        = m_state_manager.model();
        const int   BRANCH_VALUE = (m_option.cdcl.is_enabled_phase_saving &&
                                  MODEL.variable(BEST_VARIABLE_INDEX).phase !=
                                      CDCLCoreConstant::NO_PHASE)
                                       ? MODEL.variable(BEST_VARIABLE_INDEX).phase
                                       : 0;

        this->assign(BEST_VARIABLE_INDEX, BRANCH_VALUE,
                     CDCLConstraintReference{CDCLConstraintType::NONE,
                                             CDCLCoreConstant::DECISION});

        return true;
    }

    /*************************************************************************/
    inline bool should_restart(void) const {
        if (!m_option.cdcl.is_enabled_restart) {
            return false;
        }

        switch (m_option.cdcl.restart_mode) {
            case option::cdcl_restart_mode::CDCLRestartMode::Geometric:
            case option::cdcl_restart_mode::CDCLRestartMode::Luby:
                return m_state_manager.number_of_conflicts() >=
                       m_state_manager.conflict_limit();

            case option::cdcl_restart_mode::CDCLRestartMode::Adaptive: {
                const auto& QUEUE =
                    m_state_manager.literal_block_distance_queue();
                if (QUEUE.size() < QUEUE.max_size() || QUEUE.max_size() == 0) {
                    return false;
                }
                if (m_state_manager.total_learned_count() <= 0) {
                    return false;
                }
                const double LOCAL_AVG = QUEUE.average();
                const double GLOBAL_AVG =
                    m_state_manager.average_learned_literal_block_distance();
                return LOCAL_AVG >=
                       GLOBAL_AVG *
                           m_option.cdcl
                               .restart_adaptive_literal_block_distance_ratio_threshold;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool should_reduce_learned_constraints(void) const {
        return m_option.cdcl.is_enabled_learned_constraint_reduction &&
               m_state_manager.model().number_of_learned_constraints() >
                   m_option.cdcl.learned_constraint_capacity;
    }

    /*************************************************************************/
    inline void restart(void) {
        if (m_option.cdcl.is_enabled_evaluate_full_solutions) {
            m_state_manager.check_and_update_best_solution();
        }
        m_state_manager.on_restart();
        this->backjump(0);
    }

    /*************************************************************************/
    inline ConflictHandlingResult handle_conflict(void) {
        if (m_state_manager.current_decision_level() == 0) {
            m_state_manager.set_termination_status(
                CDCLCoreTerminationStatus::INFEASIBLE);
            return {false, CDCLIterationEventType::None};
        }

        const CDCLConstraintReference CURRENT_CONFLICT =
            m_state_manager.conflict_constraint_index();
        const bool IS_REPEATED_CONFLICT =
            (CURRENT_CONFLICT == m_state_manager.last_conflict_constraint());
        m_state_manager.set_last_conflict_constraint(CURRENT_CONFLICT);
        m_conflict_intensity.increment(CURRENT_CONFLICT);
        if (IS_REPEATED_CONFLICT) {
            m_state_manager.increment_repeated_conflict_constraints_count();
        }

        const auto [BACKJUMP_LEVEL, UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX,
                    UNIQUE_IMPLICATION_POINT_FORCED_VALUE,
                    LITERAL_BLOCK_DISTANCE] = this->analyze_conflict();

        /**
         * analyze_conflict returns BACKJUMP_LEVEL = NO_VARIABLE (= -1) when
         * the trail was empty (degenerate level-0 conflict detected inside
         * find_first_unique_implication_point).  Treat this as INFEASIBLE.
         */
        if (BACKJUMP_LEVEL == CDCLCoreConstant::NO_VARIABLE) {
            m_state_manager.set_termination_status(
                CDCLCoreTerminationStatus::INFEASIBLE);
            return {false, CDCLIterationEventType::None};
        }

        m_state_manager.on_learned_constraint_added(
            LITERAL_BLOCK_DISTANCE,
            static_cast<int>(m_learned_literals.size()));

        m_state_manager.decay_activity_increment();
        m_state_manager.increment_number_of_conflicts();

        this->backjump(BACKJUMP_LEVEL);

        CDCLConstraintReference new_constraint_reference =
            m_state_manager.mutable_model().add_clause(
                m_learned_literals.data(),
                static_cast<int>(m_learned_literals.size()),
                LITERAL_BLOCK_DISTANCE, true, true);

        if (UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX !=
                CDCLCoreConstant::NO_VARIABLE &&
            !m_state_manager.model()
                 .variable(UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX)
                 .is_assigned()) {
            this->assign(UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX,
                         UNIQUE_IMPLICATION_POINT_FORCED_VALUE,
                         new_constraint_reference);
        }

        if (this->should_restart()) {
            this->restart();
            if (this->should_reduce_learned_constraints()) {
                [[maybe_unused]] const int PURGED_COUNT =
                    m_state_manager.mutable_model().reduce_learned_constraints(
                        m_option.cdcl.learned_constraint_reduction_rate,
                        m_option.cdcl
                            .literal_block_distance_protection_threshold,
                        &m_state_manager.trail());
            }
            return {true, CDCLIterationEventType::Restart};
        }

        if (!m_option.cdcl.is_enabled_restart &&
            this->should_reduce_learned_constraints()) {
            [[maybe_unused]] const int PURGED_COUNT =
                m_state_manager.mutable_model().reduce_learned_constraints(
                    m_option.cdcl.learned_constraint_reduction_rate,
                    m_option.cdcl.literal_block_distance_protection_threshold,
                    &m_state_manager.trail());
        }

        return {true, CDCLIterationEventType::Backjump};
    }

    /*************************************************************************/
    inline bool handle_decision(void) {
        const bool HAS_UNASSIGNED = this->branch();

        if (HAS_UNASSIGNED) {
            return true;
        }

        m_state_manager.set_termination_status(
            CDCLCoreTerminationStatus::FEASIBLE);
        m_state_manager.update_feasible_solution();

        return false;
    }

    /*************************************************************************/
    inline bool check_interrupt(void) const {
        return m_check_interrupt.has_value() && m_check_interrupt.value()();
    }

    /*************************************************************************/
    inline bool satisfy_interrupted_terminate_condition(void) {
        if (this->check_interrupt()) {
            m_state_manager.set_termination_status(
                CDCLCoreTerminationStatus::INTERRUPTION);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_time_over_terminate_condition(
        const double a_TIME_OFFSET) {
        if (m_state_manager.elapsed_time() > m_option.cdcl.time_max) {
            m_state_manager.set_termination_status(
                CDCLCoreTerminationStatus::TIME_OVER);
            return true;
        }
        if (m_option.general.time_max >= 0 &&
            m_state_manager.elapsed_time() + a_TIME_OFFSET >
                m_option.general.time_max) {
            m_state_manager.set_termination_status(
                CDCLCoreTerminationStatus::TIME_OVER);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_iteration_over_terminate_condition(void) {
        if (m_state_manager.iteration() >= m_option.cdcl.iteration_max) {
            m_state_manager.set_termination_status(
                CDCLCoreTerminationStatus::ITERATION_OVER);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_conflict_over_terminate_condition(void) {
        if (m_option.cdcl.conflict_max >= 0 &&
            m_state_manager.number_of_conflicts() >=
                m_option.cdcl.conflict_max) {
            m_state_manager.set_termination_status(
                CDCLCoreTerminationStatus::CONFLICT_OVER);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline std::string format_constraint_reference(
        const CDCLConstraintReference& a_REFERENCE,
        const size_t                   a_MAX_NAME_LENGTH =
            CDCLCoreConstant::DEFAULT_MAX_CONSTRAINT_NAME_LENGTH) const {
        if (a_REFERENCE.type == CDCLConstraintType::NONE ||
            a_REFERENCE.index == CDCLCoreConstant::NO_CONSTRAINT) {
            return "-";
        }

        std::string raw_name = "";
        if (a_REFERENCE.type != CDCLConstraintType::LEARNED &&
            m_static_model_ptr != nullptr) {
            const auto* CONSTRAINT_PTR =
                m_static_model_ptr->original_constraint_ptr(a_REFERENCE);
            if (CONSTRAINT_PTR != nullptr && !CONSTRAINT_PTR->name().empty()) {
                raw_name = CONSTRAINT_PTR->name();
            }
        }

        if (raw_name.empty()) {
            raw_name = CDCLConstraintTypeInverseMap.at(a_REFERENCE.type) + "#" +
                       std::to_string(a_REFERENCE.index);
        }

        if (raw_name.size() > a_MAX_NAME_LENGTH) {
            raw_name = raw_name.substr(0, a_MAX_NAME_LENGTH);
        }

        return raw_name;
    }

    /*************************************************************************/
    inline void print_table_header(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        utility::print(
            "---------+-------+----------------------+-------+-------------+---"
            "-------+------",
            true);
        utility::print(
            "Iteration| Level |       Assigned       | Confl.|  Intensity  | "
            "Conflict |  Hits",
            true);
        utility::print(
            "         |       |     (Total / %)      |       | "
            "Var./Constr.|Constraint|      ",
            true);
        utility::print(
            "---------+-------+----------------------+-------+-------------+---"
            "-------+------",
            true);
    }

    /*************************************************************************/
    inline void print_table_initial(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        this->print_table_body(CDCLIterationEventType::None,
                               a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void print_table_body(const CDCLIterationEventType a_EVENT_TYPE,
                                 const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        const int ASSIGNED_VARIABLES =
            m_state_manager.number_of_assigned_variables();
        const int TOTAL_VARIABLES =
            m_state_manager.model().number_of_variables();
        const double ASSIGNED_PERCENTAGE =
            (TOTAL_VARIABLES > 0)
                ? (ASSIGNED_VARIABLES * 100.0 / TOTAL_VARIABLES)
                : 0.0;

        char suffix = ' ';
        if (a_EVENT_TYPE == CDCLIterationEventType::Restart) {
            suffix = 'r';
        } else if (a_EVENT_TYPE == CDCLIterationEventType::Backjump) {
            suffix = 'b';
        }

        std::string color_feasible_begin = "";
        std::string color_feasible_end   = "";

#ifdef _PRINTEMPS_STYLING
        if (TOTAL_VARIABLES > 0 && ASSIGNED_VARIABLES == TOTAL_VARIABLES) {
            color_feasible_begin = constant::CYAN;
            color_feasible_end   = constant::NO_COLOR;
        }
#endif

        const auto  LAST_CONFLICT = m_state_manager.last_conflict_constraint();
        std::string constraint_name = "-";
        int64_t     hits            = -1;
        if (LAST_CONFLICT.type != CDCLConstraintType::NONE &&
            LAST_CONFLICT.index != CDCLCoreConstant::NO_CONSTRAINT) {
            hits            = m_conflict_intensity.count(LAST_CONFLICT);
            constraint_name = this->format_constraint_reference(
                LAST_CONFLICT, CDCLCoreConstant::TABLE_CONSTRAINT_NAME_LENGTH);
        }

        char assigned_buffer[64];
        std::snprintf(assigned_buffer, sizeof(assigned_buffer),
                      "%6d/%6d (%s%5.1f%%%s)", ASSIGNED_VARIABLES,
                      TOTAL_VARIABLES, color_feasible_begin.c_str(),
                      ASSIGNED_PERCENTAGE, color_feasible_end.c_str());

        char intensity_buffer[32];
        if (m_decision_intensity.total_count() > 0 &&
            m_conflict_intensity.total_count() > 0) {
            std::snprintf(intensity_buffer, sizeof(intensity_buffer),
                          " %5.3f/%-5.3f ", m_decision_intensity.value(),
                          m_conflict_intensity.value());
        } else if (m_decision_intensity.total_count() > 0) {
            std::snprintf(intensity_buffer, sizeof(intensity_buffer),
                          " %5.3f/  -   ", m_decision_intensity.value());
        } else {
            std::snprintf(intensity_buffer, sizeof(intensity_buffer),
                          "   -  /  -   ");
        }

        char conflict_buffer[32];
        std::snprintf(conflict_buffer, sizeof(conflict_buffer), " %-8s ",
                      constraint_name.c_str());

        char hits_buffer[16];
        if (hits >= 0) {
            std::snprintf(hits_buffer, sizeof(hits_buffer), "%6d",
                          static_cast<int>(hits));
        } else {
            std::snprintf(hits_buffer, sizeof(hits_buffer), "     -");
        }

        std::printf(
            "%s%c|%s|%s|%s|%s|%s|%s\n",
            utility::int_format(m_state_manager.iteration(), 8).c_str(),  //
            suffix,                                                       //
            (utility::int_format(m_state_manager.current_decision_level(), 6) +
             " ")
                .c_str(),     //
            assigned_buffer,  //
            (utility::int_format(m_state_manager.number_of_conflicts(), 6) +
             " ")
                .c_str(),      //
            intensity_buffer,  //
            conflict_buffer,   //
            hits_buffer);
    }

    /*************************************************************************/
    inline void print_table_footer(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        utility::print(
            "---------+-------+----------------------+-------+-------------+---"
            "-------+------",
            true);
        utility::print_info(  //
            " -- r: Search was restarted from decision level 0.", true);
        utility::print_info(  //
            " -- b: Non-chronological backjump was performed by conflict "
            "analysis.",
            true);
        utility::print_single_line(true);
    }

    /*************************************************************************/
    inline void print_conflict_constraints_summary(void) const {
        if (m_state_manager.number_of_conflicts() == 0 ||
            m_option.output.verbose < option::verbose::Outer) {
            return;
        }

        auto sorted_counts = m_conflict_intensity.collect_nonzero();
        std::sort(
            sorted_counts.begin(), sorted_counts.end(),
            [](const auto& a, const auto& b) { return a.second > b.second; });

        std::string top_string = "";
        for (size_t i = 0;
             i < std::min<size_t>(
                     CDCLCoreConstant::SUMMARY_TOP_CONFLICT_CONSTRAINTS_COUNT,
                     sorted_counts.size());
             i++) {
            if (i > 0) {
                top_string += ", ";
            }
            top_string +=
                this->format_constraint_reference(sorted_counts[i].first) +
                " (" + std::to_string(sorted_counts[i].second) + " hits)";
        }

        const double REPEATED_RATIO =
            (m_state_manager.number_of_conflicts() > 0)
                ? (100.0 *
                   m_state_manager.repeated_conflict_constraints_count() /
                   m_state_manager.number_of_conflicts())
                : 0.0;

        utility::print_info(
            " -- CDCL conflict constraints: Unique=" +
                std::to_string(m_conflict_intensity.unique_size()) +
                ", Repeated=" +
                std::to_string(
                    m_state_manager.repeated_conflict_constraints_count()) +
                " (" + utility::to_string(REPEATED_RATIO, "%.1f") +
                "%), Top: " + top_string,
            true);
    }

    /*************************************************************************/
    inline void postprocess(void) {
        if (m_option.cdcl.is_enabled_evaluate_full_solutions &&
            m_state_manager.termination_status() !=
                CDCLCoreTerminationStatus::FEASIBLE) {
            m_state_manager.check_and_update_best_solution();
        }
        m_result = CDCLCoreResult(m_state_manager.state(), m_option);
        m_result.unique_conflict_constraints_count =
            m_conflict_intensity.unique_size();
        m_result.repeated_conflict_constraints_count =
            m_state_manager.repeated_conflict_constraints_count();
        m_result.decision_intensity = m_decision_intensity.value();
        m_result.conflict_intensity = m_conflict_intensity.value();

        this->print_conflict_constraints_summary();
    }

   public:
    /*************************************************************************/
    CDCLCore(void) {
        this->initialize();
    }

    /*************************************************************************/
    CDCLCore(const CDCLStaticModel*                      a_static_model_ptr,
             const std::optional<std::function<bool()>>& a_CHECK_INTERRUPT,
             const option::Option&                       a_OPTION,
             std::atomic<int>*
                 a_historical_max_number_of_assigned_variables_ptr = nullptr) {
        this->setup(a_static_model_ptr, a_CHECK_INTERRUPT, a_OPTION,
                    a_historical_max_number_of_assigned_variables_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_static_model_ptr                                = nullptr;
        m_check_interrupt                                 = std::nullopt;
        m_historical_max_number_of_assigned_variables_ptr = nullptr;
        m_historical_max_number_of_assigned_variables     = 0;
        m_option.initialize();
        m_state_manager.initialize();
        m_result.initialize();
        m_conflict_intensity.reset();
        m_decision_intensity.reset();
    }

    /*************************************************************************/
    inline void setup(
        const CDCLStaticModel*                      a_static_model_ptr,
        const std::optional<std::function<bool()>>& a_CHECK_INTERRUPT,
        const option::Option&                       a_OPTION,
        std::atomic<int>* a_historical_max_number_of_assigned_variables_ptr =
            nullptr) {
        this->initialize();
        m_static_model_ptr = a_static_model_ptr;
        m_check_interrupt  = a_CHECK_INTERRUPT;
        m_option           = a_OPTION;
        m_historical_max_number_of_assigned_variables_ptr =
            a_historical_max_number_of_assigned_variables_ptr;
        m_random_engine.seed(static_cast<unsigned int>(m_option.general.seed));
        m_state_manager.setup(m_static_model_ptr, m_option);
    }

   public:
    /*************************************************************************/
    void run(const double a_TIME_OFFSET = 0.0) {
        utility::TimeKeeper time_keeper;
        time_keeper.set_start_time();

        this->preprocess();
        if (m_state_manager.termination_status() !=
            CDCLCoreTerminationStatus::NOT_SOLVED) {
            m_state_manager.set_elapsed_time(time_keeper.clock());
            this->postprocess();
            return;
        }

        const bool IS_ENABLED_PRINT_TABLE =
            m_option.output.verbose >= option::verbose::Inner;

        this->print_table_header(IS_ENABLED_PRINT_TABLE);
        this->print_table_initial(IS_ENABLED_PRINT_TABLE);

        while (true) {
            if ((m_state_manager.iteration() &
                 CDCLCoreConstant::TIME_CHECK_ITERATION_MASK) == 0) {
                m_state_manager.set_elapsed_time(time_keeper.clock());

                /**
                 * Terminate the loop if interrupted
                 */
                if (this->satisfy_interrupted_terminate_condition()) {
                    break;
                }

                /**
                 * Terminate the loop if the time is over.
                 */
                if (this->satisfy_time_over_terminate_condition(
                        a_TIME_OFFSET)) {
                    break;
                }
            }

            /**
             * Terminate the loop if the iteration is over.
             */
            if (this->satisfy_iteration_over_terminate_condition()) {
                break;
            }

            /**
             * Terminate the loop if the conflict limit is reached.
             */
            if (this->satisfy_conflict_over_terminate_condition()) {
                break;
            }

            CDCLIterationEventType event_type = CDCLIterationEventType::None;

            if (!this->propagate()) {
                if (m_option.cdcl.is_enabled_evaluate_full_solutions) {
                    const int CURRENT_TRAIL_SIZE =
                        static_cast<int>(m_state_manager.trail().size());
                    if (CURRENT_TRAIL_SIZE > m_state_manager.max_trail_size()) {
                        m_state_manager.set_max_trail_size(CURRENT_TRAIL_SIZE);
                        m_state_manager.check_and_update_best_solution();
                    }
                }

                const auto [IS_CONTINUABLE, CONFLICT_EVENT_TYPE] =
                    this->handle_conflict();
                if (!IS_CONTINUABLE) {
                    break;
                }
                event_type = CONFLICT_EVENT_TYPE;
            } else {
                if (!this->handle_decision()) {
                    break;
                }
            }

            m_state_manager.next_iteration();
            this->update_historical_max_number_of_assigned_variables();

            const bool IS_LOG_ITERATION =
                (m_option.cdcl.log_interval > 0 &&
                 m_state_manager.iteration() % m_option.cdcl.log_interval == 0);

            if (event_type == CDCLIterationEventType::Restart ||
                IS_LOG_ITERATION) {
                this->print_table_body(event_type, IS_ENABLED_PRINT_TABLE);
            }
        }

        this->print_table_body(CDCLIterationEventType::None,
                               IS_ENABLED_PRINT_TABLE);
        this->print_table_footer(IS_ENABLED_PRINT_TABLE);

        m_state_manager.set_elapsed_time(time_keeper.clock());
        this->postprocess();
    }

    /*************************************************************************/
    inline const CDCLCoreResult& result(void) const {
        return m_result;
    }
};

}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

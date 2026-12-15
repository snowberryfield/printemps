/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
// CDCLModel class definition
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_MODEL_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_MODEL_H__

#include "cdcl_static_model.h"
#include "cdcl_variable.h"
#include "cdcl_clause.h"

namespace printemps::solver::cdcl::core {

/*****************************************************************************/
class CDCLModel {
   public:
    struct CardinalityState {
        int slack = 0;
    };

    struct PseudoBooleanState {
        int64_t slack           = 0;
        int64_t max_coefficient = 0;
    };

    struct ClauseHeader {
        int      offset                 = 0;
        int      size                   = 0;
        int      search_pos             = 2;
        uint16_t literal_block_distance = 0;
        uint8_t  is_deleted             = 0;
        uint8_t  is_learned             = 1;
    };
    static_assert(sizeof(ClauseHeader) == 16,
                  "ClauseHeader must be exactly 16 bytes");

   private:
    const CDCLStaticModel* m_static_model_ptr;

    std::vector<CDCLVariable> m_variables;
    std::vector<int8_t>       m_values;

    std::vector<CardinalityState>   m_cardinality_states;
    std::vector<PseudoBooleanState> m_pseudo_boolean_states;

    std::vector<ClauseHeader>             m_clause_headers;
    std::vector<int>                      m_clause_arena;
    int                                   m_number_of_original_clauses = 0;
    int                                   m_original_clause_arena_size = 0;
    int                                   m_number_of_learned_clauses  = 0;
    int                                   m_learned_binary_count       = 0;
    std::vector<std::vector<CDCLWatcher>> m_binary_watches;
    std::vector<std::vector<CDCLWatcher>> m_watches;

    std::vector<int>     m_pseudo_boolean_propagation_queue;
    std::vector<uint8_t> m_in_pseudo_boolean_propagation_queue;

    std::vector<int>     m_cardinality_propagation_queue;
    std::vector<uint8_t> m_in_cardinality_propagation_queue;

    /*************************************************************************/
    inline bool is_literal_satisfied(const int a_LITERAL) const noexcept {
        return m_values[literal_variable(a_LITERAL)] ==
               (literal_sign(a_LITERAL) ^ 1);
    }

    inline bool is_literal_falsified(const int a_LITERAL) const noexcept {
        return m_values[literal_variable(a_LITERAL)] == literal_sign(a_LITERAL);
    }

   public:
    /*************************************************************************/
    CDCLModel(void) {
        this->initialize();
    }

    /*************************************************************************/
    explicit CDCLModel(const CDCLStaticModel* a_static_model_ptr) {
        this->setup(a_static_model_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_static_model_ptr = nullptr;

        m_variables.clear();
        m_values.clear();

        m_cardinality_states.clear();
        m_pseudo_boolean_states.clear();

        m_clause_headers.clear();
        m_clause_arena.clear();
        m_number_of_original_clauses = 0;
        m_original_clause_arena_size = 0;
        m_number_of_learned_clauses  = 0;
        m_learned_binary_count       = 0;
        m_binary_watches.clear();
        m_watches.clear();

        m_pseudo_boolean_propagation_queue.clear();
        m_in_pseudo_boolean_propagation_queue.clear();
        m_cardinality_propagation_queue.clear();
        m_in_cardinality_propagation_queue.clear();
    }

    /*************************************************************************/
    inline void setup(const CDCLStaticModel* a_static_model_ptr) {
        this->initialize();
        m_static_model_ptr = a_static_model_ptr;
        if (m_static_model_ptr == nullptr) {
            return;
        }

        const int N = m_static_model_ptr->number_of_variables();
        m_variables.resize(N);
        m_values.assign(N, static_cast<int8_t>(CDCLCoreConstant::UNASSIGNED));
        const auto& INITIAL_PHASES = m_static_model_ptr->initial_phases();
        for (int i = 0; i < N; i++) {
            m_variables[i].index = i;
            if (!INITIAL_PHASES.empty()) {
                m_variables[i].phase = INITIAL_PHASES[i];
            }
        }
        m_binary_watches.assign(2 * N, {});
        m_watches.assign(2 * N, {});

        const int CARD_COUNT =
            m_static_model_ptr->number_of_cardinality_constraints();
        m_cardinality_states.resize(CARD_COUNT);
        const auto& CARD_CONSTRAINTS =
            m_static_model_ptr->cardinality_constraints();
        for (int i = 0; i < CARD_COUNT; i++) {
            m_cardinality_states[i].slack =
                static_cast<int>(
                    CARD_CONSTRAINTS[i].positive_variable_indices.size() +
                    CARD_CONSTRAINTS[i].negative_variable_indices.size()) -
                CARD_CONSTRAINTS[i].rhs;
        }

        const int PB_COUNT =
            m_static_model_ptr->number_of_pseudo_boolean_constraints();
        m_pseudo_boolean_states.resize(PB_COUNT);
        const auto& PB_CONSTRAINTS =
            m_static_model_ptr->pseudo_boolean_constraints();
        for (int i = 0; i < PB_COUNT; i++) {
            m_pseudo_boolean_states[i].slack =
                PB_CONSTRAINTS[i].unassigned_max_contribution -
                PB_CONSTRAINTS[i].rhs;
            m_pseudo_boolean_states[i].max_coefficient =
                PB_CONSTRAINTS[i].max_coefficient;
        }

        this->setup_initial_propagation_queue();

        /**
         * Register original and implied 2-literal clauses (inline binary
         * watches) and original >=3-literal clauses (2WL) as non-deletable
         * clauses (is_learned = false).
         */
        for (const auto& [first_literal, second_literal] :
             m_static_model_ptr->initial_binary_clauses()) {
            const int LITS[2] = {first_literal, second_literal};
            this->add_clause(LITS, 2, 0, false, true);
        }
        for (const auto& clause_lits : m_static_model_ptr->initial_clauses()) {
            this->add_clause(clause_lits.data(),
                             static_cast<int>(clause_lits.size()), 0, false,
                             true);
        }
        m_number_of_original_clauses =
            static_cast<int>(m_clause_headers.size());
        m_original_clause_arena_size = static_cast<int>(m_clause_arena.size());
    }

    /*************************************************************************/
    inline void setup_initial_propagation_queue(void) {
        if (m_static_model_ptr == nullptr) {
            return;
        }
        const int PB_COUNT   = this->number_of_pseudo_boolean_constraints();
        const int CARD_COUNT = this->number_of_cardinality_constraints();

        m_in_pseudo_boolean_propagation_queue.assign(PB_COUNT, 0);
        m_pseudo_boolean_propagation_queue.clear();
        for (int i = 0; i < PB_COUNT; i++) {
            const auto& STATE = m_pseudo_boolean_states[i];
            if (STATE.slack < 0 || STATE.slack < STATE.max_coefficient) {
                m_pseudo_boolean_propagation_queue.push_back(i);
                m_in_pseudo_boolean_propagation_queue[i] = 1;
            }
        }

        m_in_cardinality_propagation_queue.assign(CARD_COUNT, 0);
        m_cardinality_propagation_queue.clear();
        for (int i = 0; i < CARD_COUNT; i++) {
            if (m_cardinality_states[i].slack <= 0) {
                m_cardinality_propagation_queue.push_back(i);
                m_in_cardinality_propagation_queue[i] = 1;
            }
        }
    }

    /*************************************************************************/
    inline void assign(const int a_VARIABLE_INDEX, const int a_VALUE,
                       const int                      a_DECISION_LEVEL,
                       const CDCLConstraintReference& a_REASON) {
        auto& variable = m_variables[a_VARIABLE_INDEX];
        variable.assign(a_VALUE, a_DECISION_LEVEL, a_REASON);
        m_values[a_VARIABLE_INDEX] = static_cast<int8_t>(a_VALUE);

        if (a_VALUE == 1) {
            const auto& PB_OFFSETS = m_static_model_ptr->pb_neg_offsets();
            const auto* PB_ENTRIES = m_static_model_ptr->pb_neg_entries().data();
            const int   PB_BEGIN   = PB_OFFSETS[a_VARIABLE_INDEX];
            const int   PB_END     = PB_OFFSETS[a_VARIABLE_INDEX + 1];
            for (int idx = PB_BEGIN; idx < PB_END; idx++) {
                const int     CONSTRAINT_INDEX = PB_ENTRIES[idx].constraint_index;
                const int64_t COEFFICIENT      = PB_ENTRIES[idx].coefficient;
                auto&         state = m_pseudo_boolean_states[CONSTRAINT_INDEX];
                state.slack -= COEFFICIENT;
                if (state.slack < state.max_coefficient &&
                    !m_in_pseudo_boolean_propagation_queue[CONSTRAINT_INDEX]) {
                    m_pseudo_boolean_propagation_queue.push_back(
                        CONSTRAINT_INDEX);
                    m_in_pseudo_boolean_propagation_queue[CONSTRAINT_INDEX] = 1;
                }
            }

            const auto& CARD_OFFSETS = m_static_model_ptr->card_neg_offsets();
            const int*  CARD_ENTRIES =
                m_static_model_ptr->card_neg_entries().data();
            const int CARD_BEGIN = CARD_OFFSETS[a_VARIABLE_INDEX];
            const int CARD_END   = CARD_OFFSETS[a_VARIABLE_INDEX + 1];
            for (int idx = CARD_BEGIN; idx < CARD_END; idx++) {
                const int CONSTRAINT_INDEX = CARD_ENTRIES[idx];
                auto&     state = m_cardinality_states[CONSTRAINT_INDEX];
                state.slack--;
                if (state.slack <= 0 &&
                    !m_in_cardinality_propagation_queue[CONSTRAINT_INDEX]) {
                    m_cardinality_propagation_queue.push_back(CONSTRAINT_INDEX);
                    m_in_cardinality_propagation_queue[CONSTRAINT_INDEX] = 1;
                }
            }
        } else {
            const auto& PB_OFFSETS = m_static_model_ptr->pb_pos_offsets();
            const auto* PB_ENTRIES = m_static_model_ptr->pb_pos_entries().data();
            const int   PB_BEGIN   = PB_OFFSETS[a_VARIABLE_INDEX];
            const int   PB_END     = PB_OFFSETS[a_VARIABLE_INDEX + 1];
            for (int idx = PB_BEGIN; idx < PB_END; idx++) {
                const int     CONSTRAINT_INDEX = PB_ENTRIES[idx].constraint_index;
                const int64_t COEFFICIENT      = PB_ENTRIES[idx].coefficient;
                auto&         state = m_pseudo_boolean_states[CONSTRAINT_INDEX];
                state.slack -= COEFFICIENT;
                if (state.slack < state.max_coefficient &&
                    !m_in_pseudo_boolean_propagation_queue[CONSTRAINT_INDEX]) {
                    m_pseudo_boolean_propagation_queue.push_back(
                        CONSTRAINT_INDEX);
                    m_in_pseudo_boolean_propagation_queue[CONSTRAINT_INDEX] = 1;
                }
            }

            const auto& CARD_OFFSETS = m_static_model_ptr->card_pos_offsets();
            const int*  CARD_ENTRIES =
                m_static_model_ptr->card_pos_entries().data();
            const int CARD_BEGIN = CARD_OFFSETS[a_VARIABLE_INDEX];
            const int CARD_END   = CARD_OFFSETS[a_VARIABLE_INDEX + 1];
            for (int idx = CARD_BEGIN; idx < CARD_END; idx++) {
                const int CONSTRAINT_INDEX = CARD_ENTRIES[idx];
                auto&     state = m_cardinality_states[CONSTRAINT_INDEX];
                state.slack--;
                if (state.slack <= 0 &&
                    !m_in_cardinality_propagation_queue[CONSTRAINT_INDEX]) {
                    m_cardinality_propagation_queue.push_back(CONSTRAINT_INDEX);
                    m_in_cardinality_propagation_queue[CONSTRAINT_INDEX] = 1;
                }
            }
        }
    }

    /*************************************************************************/
    inline void rollback(const int a_VARIABLE_INDEX) {
        auto&     variable = m_variables[a_VARIABLE_INDEX];
        const int VALUE    = m_values[a_VARIABLE_INDEX];

        if (VALUE == 1) {
            const auto& PB_OFFSETS = m_static_model_ptr->pb_neg_offsets();
            const auto* PB_ENTRIES = m_static_model_ptr->pb_neg_entries().data();
            const int   PB_BEGIN   = PB_OFFSETS[a_VARIABLE_INDEX];
            const int   PB_END     = PB_OFFSETS[a_VARIABLE_INDEX + 1];
            for (int idx = PB_BEGIN; idx < PB_END; idx++) {
                m_pseudo_boolean_states[PB_ENTRIES[idx].constraint_index]
                    .slack += PB_ENTRIES[idx].coefficient;
            }

            const auto& CARD_OFFSETS = m_static_model_ptr->card_neg_offsets();
            const int*  CARD_ENTRIES =
                m_static_model_ptr->card_neg_entries().data();
            const int CARD_BEGIN = CARD_OFFSETS[a_VARIABLE_INDEX];
            const int CARD_END   = CARD_OFFSETS[a_VARIABLE_INDEX + 1];
            for (int idx = CARD_BEGIN; idx < CARD_END; idx++) {
                m_cardinality_states[CARD_ENTRIES[idx]].slack++;
            }
        } else {
            const auto& PB_OFFSETS = m_static_model_ptr->pb_pos_offsets();
            const auto* PB_ENTRIES = m_static_model_ptr->pb_pos_entries().data();
            const int   PB_BEGIN   = PB_OFFSETS[a_VARIABLE_INDEX];
            const int   PB_END     = PB_OFFSETS[a_VARIABLE_INDEX + 1];
            for (int idx = PB_BEGIN; idx < PB_END; idx++) {
                m_pseudo_boolean_states[PB_ENTRIES[idx].constraint_index]
                    .slack += PB_ENTRIES[idx].coefficient;
            }

            const auto& CARD_OFFSETS = m_static_model_ptr->card_pos_offsets();
            const int*  CARD_ENTRIES =
                m_static_model_ptr->card_pos_entries().data();
            const int CARD_BEGIN = CARD_OFFSETS[a_VARIABLE_INDEX];
            const int CARD_END   = CARD_OFFSETS[a_VARIABLE_INDEX + 1];
            for (int idx = CARD_BEGIN; idx < CARD_END; idx++) {
                m_cardinality_states[CARD_ENTRIES[idx]].slack++;
            }
        }

        m_values[a_VARIABLE_INDEX] =
            static_cast<int8_t>(CDCLCoreConstant::UNASSIGNED);
        variable.remove();
    }

    /*************************************************************************/
    template <typename T_AssignCallback>
    inline CDCLConstraintReference propagate(
        const std::vector<int>& a_TRAIL, int& a_propagation_queue_head,
        const T_AssignCallback& a_ASSIGN_CALLBACK) {
        CDCLConstraintReference null_reference{CDCLConstraintType::NONE,
                                               CDCLCoreConstant::NO_CONSTRAINT};

        const auto& card_constraints =
            m_static_model_ptr->cardinality_constraints();
        const auto& pb_constraints =
            m_static_model_ptr->pseudo_boolean_constraints();

        int binary_head = a_propagation_queue_head;

        while (true) {
            // Tier 1: Exhaust inline binary clause propagations (zero clause
            // header/arena dereference).
            if (binary_head < static_cast<int>(a_TRAIL.size())) {
                const int VARIABLE_INDEX = a_TRAIL[binary_head++];
                const int VARIABLE_VALUE = m_values[VARIABLE_INDEX];
                const int FALSIFIED_LITERAL =
                    make_literal(VARIABLE_INDEX, VARIABLE_VALUE);
                const auto& BIN_WATCHES = m_binary_watches[FALSIFIED_LITERAL];
                for (const auto& WATCHER : BIN_WATCHES) {
                    const int    OTHER_LITERAL = WATCHER.blocker_literal;
                    const int    OTHER_VAR     = literal_variable(OTHER_LITERAL);
                    const int    OTHER_SIGN    = literal_sign(OTHER_LITERAL);
                    const int8_t OTHER_VAL     = m_values[OTHER_VAR];
                    if (OTHER_VAL == (OTHER_SIGN ^ 1)) {
                        continue;
                    }
                    if (OTHER_VAL == OTHER_SIGN) {
                        return CDCLConstraintReference{
                            CDCLConstraintType::LEARNED,
                            WATCHER.constraint_index};
                    }
                    a_ASSIGN_CALLBACK(
                        OTHER_VAR, OTHER_SIGN ^ 1,
                        CDCLConstraintReference{CDCLConstraintType::LEARNED,
                                                WATCHER.constraint_index});
                }
                continue;
            }

            // Tier 2: Exhaust 2WL clause propagations (size >= 3).
            if (a_propagation_queue_head < static_cast<int>(a_TRAIL.size())) {
                const int VARIABLE_INDEX = a_TRAIL[a_propagation_queue_head++];
                const int VARIABLE_VALUE = m_values[VARIABLE_INDEX];

                // Two-Watched Literals: literal falsified by this assignment
                const int FALSIFIED_LITERAL =
                    make_literal(VARIABLE_INDEX, VARIABLE_VALUE);
                auto&        watch_list = m_watches[FALSIFIED_LITERAL];
                size_t       i          = 0;
                size_t       j          = 0;
                const size_t WATCH_SIZE = watch_list.size();

                while (i < WATCH_SIZE) {
                    const auto WATCHER = watch_list[i];
                    const int  BLOCKER = WATCHER.blocker_literal;
                    if (this->is_literal_satisfied(BLOCKER)) {
                        watch_list[j++] = WATCHER;
                        i++;
                        continue;
                    }

                    const int   CONSTRAINT_INDEX = WATCHER.constraint_index;
                    auto&       header      = m_clause_headers[CONSTRAINT_INDEX];
                    int*        lits        = m_clause_arena.data() + header.offset;
                    const int   CLAUSE_SIZE = header.size;

                    if (lits[0] == FALSIFIED_LITERAL) {
                        std::swap(lits[0], lits[1]);
                    }
                    const int LITERAL_0 = lits[0];
                    const int LITERAL_1 = lits[1];

                    if (this->is_literal_satisfied(LITERAL_0)) {
                        watch_list[j++] =
                            CDCLWatcher{CONSTRAINT_INDEX, LITERAL_0};
                        i++;
                        continue;
                    }

                    const int START_POS =
                        (header.search_pos >= 2 &&
                         header.search_pos < CLAUSE_SIZE)
                            ? header.search_pos
                            : 2;
                    int found_k = -1;
                    for (int k = START_POS; k < CLAUSE_SIZE; k++) {
                        if (!this->is_literal_falsified(lits[k])) {
                            found_k = k;
                            break;
                        }
                    }
                    if (found_k < 0) {
                        for (int k = 2; k < START_POS; k++) {
                            if (!this->is_literal_falsified(lits[k])) {
                                found_k = k;
                                break;
                            }
                        }
                    }

                    if (found_k >= 0) {
                        const int CANDIDATE_LITERAL = lits[found_k];
                        lits[1]                     = CANDIDATE_LITERAL;
                        lits[found_k]               = LITERAL_1;
                        header.search_pos           = found_k + 1;
                        m_watches[CANDIDATE_LITERAL].push_back(
                            CDCLWatcher{CONSTRAINT_INDEX, LITERAL_0});
                        i++;
                        continue;
                    }

                    watch_list[j++] = CDCLWatcher{CONSTRAINT_INDEX, LITERAL_0};
                    i++;

                    if (this->is_literal_falsified(LITERAL_0)) {
                        while (i < WATCH_SIZE) {
                            watch_list[j++] = watch_list[i++];
                        }
                        watch_list.resize(j);
                        return CDCLConstraintReference{
                            CDCLConstraintType::LEARNED, CONSTRAINT_INDEX};
                    } else {
                        const int FORCED_VALUE =
                            (literal_sign(LITERAL_0) == 0 ? 1 : 0);
                        a_ASSIGN_CALLBACK(
                            literal_variable(LITERAL_0), FORCED_VALUE,
                            CDCLConstraintReference{CDCLConstraintType::LEARNED,
                                                    CONSTRAINT_INDEX});
                    }
                }
                watch_list.resize(j);
                continue;
            }

            // Tier 3: Cardinality constraints (rhs >= 2).
            if (!m_cardinality_propagation_queue.empty()) {
                const int CONSTRAINT_INDEX =
                    m_cardinality_propagation_queue.back();
                m_cardinality_propagation_queue.pop_back();
                m_in_cardinality_propagation_queue[CONSTRAINT_INDEX] = 0;

                const int SLACK = m_cardinality_states[CONSTRAINT_INDEX].slack;
                CDCLConstraintReference reference{
                    CDCLConstraintType::CARDINALITY, CONSTRAINT_INDEX};

                if (SLACK < 0) {
                    return reference;
                }
                if (SLACK == 0) {
                    const auto& CARDINALITY_CONSTRAINT =
                        card_constraints[CONSTRAINT_INDEX];
                    for (int variable_index :
                         CARDINALITY_CONSTRAINT.positive_variable_indices) {
                        if (m_values[variable_index] ==
                            CDCLCoreConstant::UNASSIGNED) {
                            a_ASSIGN_CALLBACK(variable_index, 1, reference);
                        }
                    }
                    for (int variable_index :
                         CARDINALITY_CONSTRAINT.negative_variable_indices) {
                        if (m_values[variable_index] ==
                            CDCLCoreConstant::UNASSIGNED) {
                            a_ASSIGN_CALLBACK(variable_index, 0, reference);
                        }
                    }
                }
                continue;
            }

            // Tier 4: Pseudo-Boolean constraints.
            if (!m_pseudo_boolean_propagation_queue.empty()) {
                const int CONSTRAINT_INDEX =
                    m_pseudo_boolean_propagation_queue.back();
                m_pseudo_boolean_propagation_queue.pop_back();
                m_in_pseudo_boolean_propagation_queue[CONSTRAINT_INDEX] = 0;

                const int64_t SLACK =
                    m_pseudo_boolean_states[CONSTRAINT_INDEX].slack;
                CDCLConstraintReference reference{
                    CDCLConstraintType::PSEUDO_BOOLEAN, CONSTRAINT_INDEX};

                if (SLACK < 0) {
                    return reference;
                }
                const auto& PSEUDO_BOOLEAN_CONSTRAINT =
                    pb_constraints[CONSTRAINT_INDEX];

                for (const auto& TERM : PSEUDO_BOOLEAN_CONSTRAINT.terms) {
                    if (SLACK >= TERM.coefficient) {
                        break;
                    }
                    const int VARIABLE_INDEX = literal_variable(TERM.literal);
                    if (m_values[VARIABLE_INDEX] ==
                        CDCLCoreConstant::UNASSIGNED) {
                        const int FORCED_VALUE =
                            (literal_sign(TERM.literal) == 0 ? 1 : 0);
                        a_ASSIGN_CALLBACK(VARIABLE_INDEX, FORCED_VALUE,
                                          reference);
                    }
                }
                continue;
            }

            break;
        }

        return null_reference;
    }

    /*************************************************************************/
    template <typename T_AssignCallback>
    inline CDCLConstraintReference propagate(
        const T_AssignCallback& a_ASSIGN_CALLBACK) {
        static const std::vector<int> EMPTY_TRAIL;
        int                           dummy_propagation_queue_head = 0;
        return this->propagate(EMPTY_TRAIL, dummy_propagation_queue_head,
                               a_ASSIGN_CALLBACK);
    }

    /*************************************************************************/
    inline CDCLConstraintReference add_clause(
        const int* a_LITERALS, const int a_SIZE,
        const int  a_LITERAL_BLOCK_DISTANCE, const bool a_IS_LEARNED,
        const bool a_WATCHES_ORDERED = false) {
        const int CLAUSE_INDEX = static_cast<int>(m_clause_headers.size());
        const int OFFSET       = static_cast<int>(m_clause_arena.size());

        m_clause_arena.insert(m_clause_arena.end(), a_LITERALS,
                              a_LITERALS + a_SIZE);
        int* lits = m_clause_arena.data() + OFFSET;

        if (a_SIZE == 2) {
            m_binary_watches[lits[0]].push_back(
                CDCLWatcher{CLAUSE_INDEX, lits[1]});
            m_binary_watches[lits[1]].push_back(
                CDCLWatcher{CLAUSE_INDEX, lits[0]});
        } else if (a_SIZE >= 3) {
            if (!a_WATCHES_ORDERED) {
                int max_index_0 = 0;
                int max_level_0 = CDCLCoreConstant::UNASSIGNED_LEVEL;
                for (int k = 0; k < a_SIZE; k++) {
                    const auto& variable =
                        m_variables[literal_variable(lits[k])];
                    const int LEVEL = variable.is_assigned()
                                          ? variable.decision_level
                                          : std::numeric_limits<int>::max();
                    if (LEVEL > max_level_0) {
                        max_level_0 = LEVEL;
                        max_index_0 = k;
                    }
                }
                std::swap(lits[0], lits[max_index_0]);

                int max_index_1 = 1;
                int max_level_1 = CDCLCoreConstant::UNASSIGNED_LEVEL;
                for (int k = 1; k < a_SIZE; k++) {
                    const auto& variable =
                        m_variables[literal_variable(lits[k])];
                    const int LEVEL = variable.is_assigned()
                                          ? variable.decision_level
                                          : std::numeric_limits<int>::max();
                    if (LEVEL > max_level_1) {
                        max_level_1 = LEVEL;
                        max_index_1 = k;
                    }
                }
                std::swap(lits[1], lits[max_index_1]);
            }

            m_watches[lits[0]].push_back(CDCLWatcher{CLAUSE_INDEX, lits[1]});
            m_watches[lits[1]].push_back(CDCLWatcher{CLAUSE_INDEX, lits[0]});
        }

        const uint16_t CLAMPED_LBD = static_cast<uint16_t>(std::min<int>(
            std::max<int>(a_LITERAL_BLOCK_DISTANCE, 0),
            std::numeric_limits<uint16_t>::max()));
        m_clause_headers.push_back(ClauseHeader{
            OFFSET, a_SIZE, 2, CLAMPED_LBD, 0,
            static_cast<uint8_t>(a_IS_LEARNED ? 1 : 0)});
        if (a_IS_LEARNED) {
            m_number_of_learned_clauses++;
            if (a_SIZE == 2) {
                m_learned_binary_count++;
            }
        }

        return CDCLConstraintReference{CDCLConstraintType::LEARNED,
                                       CLAUSE_INDEX};
    }

    /*************************************************************************/
    inline CDCLConstraintReference add_learned_constraint(
        CardinalityConstraint&& a_CONSTRAINT) {
        std::vector<int> literals;
        literals.reserve(a_CONSTRAINT.positive_variable_indices.size() +
                         a_CONSTRAINT.negative_variable_indices.size());
        for (const int VARIABLE_INDEX :
             a_CONSTRAINT.positive_variable_indices) {
            literals.push_back(make_literal(VARIABLE_INDEX, 0));
        }
        for (const int VARIABLE_INDEX :
             a_CONSTRAINT.negative_variable_indices) {
            literals.push_back(make_literal(VARIABLE_INDEX, 1));
        }
        return this->add_clause(literals.data(),
                                static_cast<int>(literals.size()),
                                a_CONSTRAINT.literal_block_distance, true,
                                false);
    }

    /*************************************************************************/
    inline int reduce_learned_constraints(
        const double a_REDUCTION_RATE                              = 0.5,
        const int    a_LITERAL_BLOCK_DISTANCE_PROTECTION_THRESHOLD = 2,
        const std::vector<int>* a_trail_ptr                        = nullptr) {
        const int TOTAL_CLAUSES  = static_cast<int>(m_clause_headers.size());
        const int ORIG_COUNT     = m_number_of_original_clauses;
        const int LEARNED_SLOTS  = TOTAL_CLAUSES - ORIG_COUNT;
        if (LEARNED_SLOTS <= 0) {
            return 0;
        }

        std::vector<uint8_t> is_locked(LEARNED_SLOTS, 0);

        if (a_trail_ptr != nullptr) {
            for (const int VAR_INDEX : *a_trail_ptr) {
                const auto& REASON = m_variables[VAR_INDEX].reason_constraint;
                if (REASON.type == CDCLConstraintType::LEARNED &&
                    REASON.index >= ORIG_COUNT &&
                    REASON.index < TOTAL_CLAUSES) {
                    is_locked[REASON.index - ORIG_COUNT] = 1;
                }
            }
        } else {
            for (const auto& variable : m_variables) {
                if (variable.is_assigned() &&
                    variable.reason_constraint.type ==
                        CDCLConstraintType::LEARNED) {
                    const int INDEX = variable.reason_constraint.index;
                    if (INDEX >= ORIG_COUNT && INDEX < TOTAL_CLAUSES) {
                        is_locked[INDEX - ORIG_COUNT] = 1;
                    }
                }
            }
        }

        std::vector<std::pair<int, int>> candidates;
        candidates.reserve(LEARNED_SLOTS);
        for (int i = ORIG_COUNT; i < TOTAL_CLAUSES; i++) {
            const auto& HEADER = m_clause_headers[i];
            if (!is_locked[i - ORIG_COUNT] && HEADER.is_learned &&
                !HEADER.is_deleted &&
                HEADER.literal_block_distance >
                    a_LITERAL_BLOCK_DISTANCE_PROTECTION_THRESHOLD) {
                candidates.emplace_back(HEADER.literal_block_distance, i);
            }
        }

        const int NUMBER_OF_CONSTRAINTS_TO_REMOVE =
            static_cast<int>(candidates.size() * a_REDUCTION_RATE);
        if (NUMBER_OF_CONSTRAINTS_TO_REMOVE <= 0) {
            return 0;
        }

        // O(K) selection of top-K largest LBD clauses via nth_element.
        std::nth_element(
            candidates.begin(),
            candidates.begin() + NUMBER_OF_CONSTRAINTS_TO_REMOVE,
            candidates.end(),
            [](const std::pair<int, int>& a_LHS,
               const std::pair<int, int>& a_RHS) {
                if (a_LHS.first != a_RHS.first) {
                    return a_LHS.first > a_RHS.first;
                }
                return a_LHS.second > a_RHS.second;
            });

        for (int i = 0; i < NUMBER_OF_CONSTRAINTS_TO_REMOVE; i++) {
            m_clause_headers[candidates[i].second].is_deleted = 1;
        }

        // Compact only the learned suffix [ORIG_COUNT .. TOTAL_CLAUSES - 1]
        // in-place, leaving original clauses and their arena prefix untouched.
        std::vector<int> old_to_new(LEARNED_SLOTS,
                                    CDCLCoreConstant::NO_CONSTRAINT);
        int write_header_idx     = ORIG_COUNT;
        int write_arena_idx      = m_original_clause_arena_size;
        int new_learned_count    = 0;
        int new_learned_bin_cnt  = 0;
        const bool HAD_LEARNED_BINARY = (m_learned_binary_count > 0);

        for (int i = ORIG_COUNT; i < TOTAL_CLAUSES; i++) {
            const ClauseHeader HEADER = m_clause_headers[i];
            if (!HEADER.is_deleted) {
                old_to_new[i - ORIG_COUNT] = write_header_idx;
                if (write_arena_idx != HEADER.offset) {
                    std::memmove(m_clause_arena.data() + write_arena_idx,
                                 m_clause_arena.data() + HEADER.offset,
                                 static_cast<size_t>(HEADER.size) *
                                     sizeof(int));
                }
                ClauseHeader new_header = HEADER;
                new_header.offset       = write_arena_idx;
                m_clause_headers[write_header_idx++] = new_header;
                write_arena_idx += HEADER.size;
                if (HEADER.is_learned) {
                    new_learned_count++;
                    if (HEADER.size == 2) {
                        new_learned_bin_cnt++;
                    }
                }
            }
        }
        m_clause_headers.resize(write_header_idx);
        m_clause_arena.resize(write_arena_idx);
        m_number_of_learned_clauses = new_learned_count;
        m_learned_binary_count      = new_learned_bin_cnt;

        auto remap_reason = [&](CDCLVariable& a_var) {
            if (a_var.reason_constraint.type == CDCLConstraintType::LEARNED) {
                const int OLD_INDEX = a_var.reason_constraint.index;
                if (OLD_INDEX >= ORIG_COUNT && OLD_INDEX < TOTAL_CLAUSES) {
                    const int NEW_INDEX = old_to_new[OLD_INDEX - ORIG_COUNT];
                    if (NEW_INDEX >= 0) {
                        a_var.reason_constraint.index = NEW_INDEX;
                    } else {
                        a_var.reason_constraint.type = CDCLConstraintType::NONE;
                        a_var.reason_constraint.index =
                            CDCLCoreConstant::NO_CONSTRAINT;
                    }
                }
            }
        };

        if (a_trail_ptr != nullptr) {
            for (const int VAR_INDEX : *a_trail_ptr) {
                remap_reason(m_variables[VAR_INDEX]);
            }
        } else {
            for (auto& variable : m_variables) {
                remap_reason(variable);
            }
        }

        // In-place filter & remap watch lists (preserves existing valid
        // watches without scanning clause literals or touching original prefix).
        for (auto& watch_list : m_watches) {
            size_t       write_idx = 0;
            const size_t SZ        = watch_list.size();
            for (size_t k = 0; k < SZ; k++) {
                CDCLWatcher w = watch_list[k];
                if (w.constraint_index < ORIG_COUNT) {
                    watch_list[write_idx++] = w;
                } else {
                    const int NEW_IDX =
                        old_to_new[w.constraint_index - ORIG_COUNT];
                    if (NEW_IDX != CDCLCoreConstant::NO_CONSTRAINT) {
                        w.constraint_index      = NEW_IDX;
                        watch_list[write_idx++] = w;
                    }
                }
            }
            watch_list.resize(write_idx);
        }

        if (HAD_LEARNED_BINARY) {
            for (auto& watch_list : m_binary_watches) {
                size_t       write_idx = 0;
                const size_t SZ        = watch_list.size();
                for (size_t k = 0; k < SZ; k++) {
                    CDCLWatcher w = watch_list[k];
                    if (w.constraint_index < ORIG_COUNT) {
                        watch_list[write_idx++] = w;
                    } else {
                        const int NEW_IDX =
                            old_to_new[w.constraint_index - ORIG_COUNT];
                        if (NEW_IDX != CDCLCoreConstant::NO_CONSTRAINT) {
                            w.constraint_index      = NEW_IDX;
                            watch_list[write_idx++] = w;
                        }
                    }
                }
                watch_list.resize(write_idx);
            }
        }

        return NUMBER_OF_CONSTRAINTS_TO_REMOVE;
    }

    /*************************************************************************/
    inline void clear_propagation_queue(void) noexcept {
        for (const int CONSTRAINT_INDEX : m_pseudo_boolean_propagation_queue) {
            m_in_pseudo_boolean_propagation_queue[CONSTRAINT_INDEX] = 0;
        }
        m_pseudo_boolean_propagation_queue.clear();
        for (const int CONSTRAINT_INDEX : m_cardinality_propagation_queue) {
            m_in_cardinality_propagation_queue[CONSTRAINT_INDEX] = 0;
        }
        m_cardinality_propagation_queue.clear();
    }

    /*************************************************************************/
    inline const int* clause_literals_data(const int a_INDEX) const noexcept {
        return m_clause_arena.data() + m_clause_headers[a_INDEX].offset;
    }

    /*************************************************************************/
    inline int clause_size(const int a_INDEX) const noexcept {
        return m_clause_headers[a_INDEX].size;
    }

    /*************************************************************************/
    inline const ClauseHeader& clause_header(const int a_INDEX) const noexcept {
        return m_clause_headers[a_INDEX];
    }

    /*************************************************************************/
    inline const std::vector<int>& positive_variable_indices(
        const CDCLConstraintReference& a_REFERENCE) const noexcept {
        if (a_REFERENCE.type == CDCLConstraintType::PSEUDO_BOOLEAN) {
            return m_static_model_ptr
                ->pseudo_boolean_constraints()[a_REFERENCE.index]
                .positive_variable_indices;
        } else if (a_REFERENCE.type == CDCLConstraintType::CARDINALITY) {
            return m_static_model_ptr
                ->cardinality_constraints()[a_REFERENCE.index]
                .positive_variable_indices;
        }
        static const std::vector<int> EMPTY_INDICES;
        return EMPTY_INDICES;
    }

    /*************************************************************************/
    inline const std::vector<int>& negative_variable_indices(
        const CDCLConstraintReference& a_REFERENCE) const noexcept {
        if (a_REFERENCE.type == CDCLConstraintType::PSEUDO_BOOLEAN) {
            return m_static_model_ptr
                ->pseudo_boolean_constraints()[a_REFERENCE.index]
                .negative_variable_indices;
        } else if (a_REFERENCE.type == CDCLConstraintType::CARDINALITY) {
            return m_static_model_ptr
                ->cardinality_constraints()[a_REFERENCE.index]
                .negative_variable_indices;
        }
        static const std::vector<int> EMPTY_INDICES;
        return EMPTY_INDICES;
    }

    /*************************************************************************/
    inline const std::vector<CDCLVariable>& variables(void) const noexcept {
        return m_variables;
    }

    /*************************************************************************/
    inline const CDCLVariable& variable(const int a_INDEX) const noexcept {
        return m_variables[a_INDEX];
    }

    /*************************************************************************/
    inline int8_t value(const int a_INDEX) const noexcept {
        return m_values[a_INDEX];
    }

    /*************************************************************************/
    inline CDCLVariable& mutable_variable(const int a_INDEX) noexcept {
        return m_variables[a_INDEX];
    }

    /*************************************************************************/
    inline const std::vector<double>& initial_activities(void) const noexcept {
        if (m_static_model_ptr != nullptr) {
            return m_static_model_ptr->initial_activities();
        }
        static const std::vector<double> EMPTY_ACTIVITIES;
        return EMPTY_ACTIVITIES;
    }

    /*************************************************************************/
    inline int number_of_variables(void) const noexcept {
        return m_static_model_ptr != nullptr
                   ? m_static_model_ptr->number_of_variables()
                   : static_cast<int>(m_variables.size());
    }

    /*************************************************************************/
    inline int number_of_pseudo_boolean_constraints(void) const noexcept {
        return m_static_model_ptr != nullptr
                   ? m_static_model_ptr->number_of_pseudo_boolean_constraints()
                   : 0;
    }

    /*************************************************************************/
    inline int number_of_cardinality_constraints(void) const noexcept {
        return m_static_model_ptr != nullptr
                   ? m_static_model_ptr->number_of_cardinality_constraints()
                   : 0;
    }

    /*************************************************************************/
    inline int number_of_learned_constraints(void) const noexcept {
        return m_number_of_learned_clauses;
    }

    /*************************************************************************/
    inline int number_of_clauses(void) const noexcept {
        return static_cast<int>(m_clause_headers.size());
    }

    /*************************************************************************/
    inline int number_of_constraints(void) const noexcept {
        return this->number_of_pseudo_boolean_constraints() +
               this->number_of_cardinality_constraints() +
               this->number_of_learned_constraints();
    }

    /*************************************************************************/
    inline bool is_selection_variable(const int a_INDEX) const noexcept {
        if (m_static_model_ptr == nullptr ||
            m_static_model_ptr->instance_ptr() == nullptr ||
            !m_static_model_ptr->instance_ptr()
                 ->variable_index_map.contains_second(a_INDEX)) {
            return false;
        }
        return (m_static_model_ptr->instance_ptr()
                    ->variable_index_map.reverse_at(a_INDEX)
                    ->selection_ptr() != nullptr);
    }

    /*************************************************************************/
    inline const std::vector<std::vector<int>>& selection_variable_indices(
        void) const noexcept {
        if (m_static_model_ptr != nullptr) {
            return m_static_model_ptr->selection_variable_indices();
        }
        static const std::vector<std::vector<int>> EMPTY_INDICES;
        return EMPTY_INDICES;
    }

    /*************************************************************************/
    inline const CDCLStaticModel* static_model(void) const noexcept {
        return m_static_model_ptr;
    }

    /*************************************************************************/
    inline const std::vector<CardinalityState>& cardinality_states(
        void) const noexcept {
        return m_cardinality_states;
    }

    /*************************************************************************/
    inline const std::vector<PseudoBooleanState>& pseudo_boolean_states(
        void) const noexcept {
        return m_pseudo_boolean_states;
    }

    /*************************************************************************/
    inline std::vector<int> extract_current_solution(void) const {
        const int NUMBER_OF_VARIABLES = static_cast<int>(m_variables.size());
        std::vector<int> solution(NUMBER_OF_VARIABLES);
        for (int i = 0; i < NUMBER_OF_VARIABLES; i++) {
            solution[i] = m_variables[i].is_assigned() ? m_variables[i].value
                                                       : m_variables[i].phase;
        }

        if (m_static_model_ptr == nullptr) {
            return solution;
        }

        const auto& INITIAL_ACTIVITIES =
            m_static_model_ptr->initial_activities();
        const bool HAS_INITIAL_ACTIVITIES = !INITIAL_ACTIVITIES.empty();

        for (const auto& selection_variable_indices :
             m_static_model_ptr->selection_variable_indices()) {
            if (selection_variable_indices.empty()) {
                continue;
            }
            int count = 0;
            for (int variable_index : selection_variable_indices) {
                if (solution[variable_index] == 1) {
                    count++;
                }
            }
            if (count == 1) {
                continue;
            }

            int best_variable_index = CDCLCoreConstant::NO_VARIABLE;
            if (count > 1) {
                for (int variable_index : selection_variable_indices) {
                    if (solution[variable_index] != 1) {
                        continue;
                    }
                    if (best_variable_index == CDCLCoreConstant::NO_VARIABLE) {
                        best_variable_index = variable_index;
                        continue;
                    }
                    const auto& CURRENT_VARIABLE = m_variables[variable_index];
                    const auto& BEST_VARIABLE =
                        m_variables[best_variable_index];
                    if (CURRENT_VARIABLE.is_assigned() &&
                        !BEST_VARIABLE.is_assigned()) {
                        best_variable_index = variable_index;
                    } else if (CURRENT_VARIABLE.is_assigned() &&
                               BEST_VARIABLE.is_assigned()) {
                        if (CURRENT_VARIABLE.decision_level == 0 &&
                            BEST_VARIABLE.decision_level > 0) {
                            best_variable_index = variable_index;
                        } else if (BEST_VARIABLE.decision_level != 0 &&
                                   CURRENT_VARIABLE.decision_level >
                                       BEST_VARIABLE.decision_level) {
                            best_variable_index = variable_index;
                        } else if (CURRENT_VARIABLE.decision_level ==
                                       BEST_VARIABLE.decision_level &&
                                   HAS_INITIAL_ACTIVITIES &&
                                   INITIAL_ACTIVITIES[variable_index] >
                                       INITIAL_ACTIVITIES
                                           [best_variable_index]) {
                            best_variable_index = variable_index;
                        }
                    } else if (!CURRENT_VARIABLE.is_assigned() &&
                               !BEST_VARIABLE.is_assigned()) {
                        if (HAS_INITIAL_ACTIVITIES &&
                            INITIAL_ACTIVITIES[variable_index] >
                                INITIAL_ACTIVITIES[best_variable_index]) {
                            best_variable_index = variable_index;
                        }
                    }
                }
            } else {
                for (int variable_index : selection_variable_indices) {
                    if (best_variable_index == CDCLCoreConstant::NO_VARIABLE) {
                        best_variable_index = variable_index;
                        continue;
                    }
                    if (HAS_INITIAL_ACTIVITIES &&
                        INITIAL_ACTIVITIES[variable_index] >
                            INITIAL_ACTIVITIES[best_variable_index]) {
                        best_variable_index = variable_index;
                    }
                }
            }

            for (int variable_index : selection_variable_indices) {
                solution[variable_index] =
                    (variable_index == best_variable_index) ? 1 : 0;
            }
        }

        return solution;
    }

    /*************************************************************************/
    inline double compute_total_violation(
        const std::vector<int>& a_SOLUTION) const {
        if (m_static_model_ptr == nullptr ||
            m_static_model_ptr->instance_ptr() == nullptr) {
            return 0.0;
        }
        auto*       instance_ptr = m_static_model_ptr->instance_ptr();
        const auto& MATRIX       = instance_ptr->constraint_coefficients;
        const auto& LOWER_BOUNDS = instance_ptr->constraint_lower_bounds.values;
        const auto& UPPER_BOUNDS = instance_ptr->constraint_upper_bounds.values;
        const int   NUMBER_OF_CONSTRAINTS = instance_ptr->number_of_constraints;

        double total_violation = 0.0;
        for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
            const int PTR_BEGIN = MATRIX.row_ptrs[i];
            const int PTR_END   = MATRIX.row_ptrs[i + 1];

            double lhs = 0.0;
            for (int j = PTR_BEGIN; j < PTR_END; j++) {
                if (a_SOLUTION[MATRIX.column_indices[j]]) {
                    lhs += MATRIX.values[j];
                }
            }

            const double LOWER_BOUND = LOWER_BOUNDS[i];
            const double UPPER_BOUND = UPPER_BOUNDS[i];

            if (std::isfinite(LOWER_BOUND) && lhs < LOWER_BOUND) {
                total_violation += (LOWER_BOUND - lhs);
            }
            if (std::isfinite(UPPER_BOUND) && lhs > UPPER_BOUND) {
                total_violation += (lhs - UPPER_BOUND);
            }
        }
        return total_violation;
    }
};

}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

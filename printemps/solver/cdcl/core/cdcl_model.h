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
        int current_lhs_sum  = 0;
        int unassigned_count = 0;
    };

    struct PseudoBooleanState {
        int64_t current_lhs_sum             = 0;
        int64_t unassigned_max_contribution = 0;
    };

   private:
    const CDCLStaticModel* m_static_model_ptr;

    std::vector<CDCLVariable> m_variables;
    std::vector<int8_t>       m_values;

    std::vector<CardinalityState>   m_cardinality_states;
    std::vector<PseudoBooleanState> m_pseudo_boolean_states;

    std::vector<CDCLClause>               m_clauses;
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

        m_clauses.clear();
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
        m_watches.assign(2 * N, {});

        const int CARD_COUNT =
            m_static_model_ptr->number_of_cardinality_constraints();
        m_cardinality_states.resize(CARD_COUNT);
        const auto& CARD_CONSTRAINTS =
            m_static_model_ptr->cardinality_constraints();
        for (int i = 0; i < CARD_COUNT; i++) {
            m_cardinality_states[i].current_lhs_sum  = 0;
            m_cardinality_states[i].unassigned_count = static_cast<int>(
                CARD_CONSTRAINTS[i].positive_variable_indices.size() +
                CARD_CONSTRAINTS[i].negative_variable_indices.size());
        }

        const int PB_COUNT =
            m_static_model_ptr->number_of_pseudo_boolean_constraints();
        m_pseudo_boolean_states.resize(PB_COUNT);
        const auto& PB_CONSTRAINTS =
            m_static_model_ptr->pseudo_boolean_constraints();
        for (int i = 0; i < PB_COUNT; i++) {
            m_pseudo_boolean_states[i].current_lhs_sum = 0;
            m_pseudo_boolean_states[i].unassigned_max_contribution =
                PB_CONSTRAINTS[i].unassigned_max_contribution;
        }

        this->setup_initial_propagation_queue();

        /**
         * Register initial implied 2-literal clauses derived from preprocess
         * (e.g., PartialFeasibleEnumerator) with LBD = 2 so they are protected
         * from learned clause deletion.
         */
        for (const auto& [first_literal, second_literal] :
             m_static_model_ptr->initial_binary_clauses()) {
            std::vector<int> positive_variable_indices;
            std::vector<int> negative_variable_indices;
            if (literal_sign(first_literal) == 0) {
                positive_variable_indices.push_back(
                    literal_variable(first_literal));
            } else {
                negative_variable_indices.push_back(
                    literal_variable(first_literal));
            }
            if (literal_sign(second_literal) == 0) {
                positive_variable_indices.push_back(
                    literal_variable(second_literal));
            } else {
                negative_variable_indices.push_back(
                    literal_variable(second_literal));
            }
            CardinalityConstraint clause(static_cast<int>(m_clauses.size()), 1,
                                         positive_variable_indices,
                                         negative_variable_indices, nullptr);
            clause.literal_block_distance = 2;
            this->add_learned_constraint(std::move(clause));
        }
    }

    /*************************************************************************/
    inline void setup_initial_propagation_queue(void) {
        if (m_static_model_ptr == nullptr) {
            return;
        }
        const int PB_COUNT   = this->number_of_pseudo_boolean_constraints();
        const int CARD_COUNT = this->number_of_cardinality_constraints();

        const auto& PB_CONSTRAINTS =
            m_static_model_ptr->pseudo_boolean_constraints();
        m_in_pseudo_boolean_propagation_queue.assign(PB_COUNT, 0);
        m_pseudo_boolean_propagation_queue.clear();
        for (int i = 0; i < PB_COUNT; i++) {
            const auto&   PB_CONSTRAINT = PB_CONSTRAINTS[i];
            const int64_t SLACK =
                m_pseudo_boolean_states[i].current_lhs_sum +
                m_pseudo_boolean_states[i].unassigned_max_contribution -
                PB_CONSTRAINT.rhs;
            if (m_pseudo_boolean_states[i].current_lhs_sum <
                    PB_CONSTRAINT.rhs &&
                (SLACK < 0 || SLACK < PB_CONSTRAINT.max_coefficient)) {
                m_pseudo_boolean_propagation_queue.push_back(i);
                m_in_pseudo_boolean_propagation_queue[i] = 1;
            }
        }

        const auto& CARD_CONSTRAINTS =
            m_static_model_ptr->cardinality_constraints();
        m_in_cardinality_propagation_queue.assign(CARD_COUNT, 0);
        m_cardinality_propagation_queue.clear();
        for (int i = 0; i < CARD_COUNT; i++) {
            const int RHS = CARD_CONSTRAINTS[i].rhs;
            if (m_cardinality_states[i].current_lhs_sum < RHS &&
                m_cardinality_states[i].current_lhs_sum +
                        m_cardinality_states[i].unassigned_count <=
                    RHS) {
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

        const auto& card_constraints =
            m_static_model_ptr->cardinality_constraints();
        const auto& pb_constraints =
            m_static_model_ptr->pseudo_boolean_constraints();

        if (a_VALUE == 1) {
            for (const auto& [constraint_index, coefficient] :
                 m_static_model_ptr
                     ->variable_to_pseudo_boolean_positive_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_pseudo_boolean_states[constraint_index];
                state.unassigned_max_contribution -= coefficient;
                state.current_lhs_sum += coefficient;
            }
            for (const auto& [constraint_index, coefficient] :
                 m_static_model_ptr
                     ->variable_to_pseudo_boolean_negative_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_pseudo_boolean_states[constraint_index];
                state.unassigned_max_contribution -= coefficient;
                const auto& PB_CONSTRAINT = pb_constraints[constraint_index];
                if (state.current_lhs_sum < PB_CONSTRAINT.rhs &&
                    !m_in_pseudo_boolean_propagation_queue[constraint_index]) {
                    const int64_t SLACK = state.current_lhs_sum +
                                          state.unassigned_max_contribution -
                                          PB_CONSTRAINT.rhs;
                    if (SLACK < PB_CONSTRAINT.max_coefficient) {
                        m_pseudo_boolean_propagation_queue.push_back(
                            constraint_index);
                        m_in_pseudo_boolean_propagation_queue
                            [constraint_index] = 1;
                    }
                }
            }

            for (int constraint_index :
                 m_static_model_ptr
                     ->variable_to_cardinality_positive_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_cardinality_states[constraint_index];
                state.unassigned_count--;
                state.current_lhs_sum++;
            }

            for (int constraint_index :
                 m_static_model_ptr
                     ->variable_to_cardinality_negative_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_cardinality_states[constraint_index];
                state.unassigned_count--;
                const int RHS = card_constraints[constraint_index].rhs;
                if (state.current_lhs_sum < RHS &&
                    state.current_lhs_sum + state.unassigned_count <= RHS &&
                    !m_in_cardinality_propagation_queue[constraint_index]) {
                    m_cardinality_propagation_queue.push_back(constraint_index);
                    m_in_cardinality_propagation_queue[constraint_index] = 1;
                }
            }
        } else {
            for (const auto& [constraint_index, coefficient] :
                 m_static_model_ptr
                     ->variable_to_pseudo_boolean_positive_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_pseudo_boolean_states[constraint_index];
                state.unassigned_max_contribution -= coefficient;
                const auto& PB_CONSTRAINT = pb_constraints[constraint_index];
                if (state.current_lhs_sum < PB_CONSTRAINT.rhs &&
                    !m_in_pseudo_boolean_propagation_queue[constraint_index]) {
                    const int64_t SLACK = state.current_lhs_sum +
                                          state.unassigned_max_contribution -
                                          PB_CONSTRAINT.rhs;
                    if (SLACK < PB_CONSTRAINT.max_coefficient) {
                        m_pseudo_boolean_propagation_queue.push_back(
                            constraint_index);
                        m_in_pseudo_boolean_propagation_queue
                            [constraint_index] = 1;
                    }
                }
            }
            for (const auto& [constraint_index, coefficient] :
                 m_static_model_ptr
                     ->variable_to_pseudo_boolean_negative_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_pseudo_boolean_states[constraint_index];
                state.unassigned_max_contribution -= coefficient;
                state.current_lhs_sum += coefficient;
            }

            for (int constraint_index :
                 m_static_model_ptr
                     ->variable_to_cardinality_positive_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_cardinality_states[constraint_index];
                state.unassigned_count--;
                const int RHS = card_constraints[constraint_index].rhs;
                if (state.current_lhs_sum < RHS &&
                    state.current_lhs_sum + state.unassigned_count <= RHS &&
                    !m_in_cardinality_propagation_queue[constraint_index]) {
                    m_cardinality_propagation_queue.push_back(constraint_index);
                    m_in_cardinality_propagation_queue[constraint_index] = 1;
                }
            }

            for (int constraint_index :
                 m_static_model_ptr
                     ->variable_to_cardinality_negative_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_cardinality_states[constraint_index];
                state.unassigned_count--;
                state.current_lhs_sum++;
            }
        }
    }

    /*************************************************************************/
    inline void rollback(const int a_VARIABLE_INDEX) {
        auto&     variable = m_variables[a_VARIABLE_INDEX];
        const int VALUE    = m_values[a_VARIABLE_INDEX];

        if (VALUE == 1) {
            for (const auto& [constraint_index, coefficient] :
                 m_static_model_ptr
                     ->variable_to_pseudo_boolean_positive_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_pseudo_boolean_states[constraint_index];
                state.unassigned_max_contribution += coefficient;
                state.current_lhs_sum -= coefficient;
            }

            for (const auto& [constraint_index, coefficient] :
                 m_static_model_ptr
                     ->variable_to_pseudo_boolean_negative_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_pseudo_boolean_states[constraint_index];
                state.unassigned_max_contribution += coefficient;
            }

            for (int constraint_index :
                 m_static_model_ptr
                     ->variable_to_cardinality_positive_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_cardinality_states[constraint_index];
                state.unassigned_count++;
                state.current_lhs_sum--;
            }

            for (int constraint_index :
                 m_static_model_ptr
                     ->variable_to_cardinality_negative_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_cardinality_states[constraint_index];
                state.unassigned_count++;
            }
        } else {
            for (const auto& [constraint_index, coefficient] :
                 m_static_model_ptr
                     ->variable_to_pseudo_boolean_positive_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_pseudo_boolean_states[constraint_index];
                state.unassigned_max_contribution += coefficient;
            }

            for (const auto& [constraint_index, coefficient] :
                 m_static_model_ptr
                     ->variable_to_pseudo_boolean_negative_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_pseudo_boolean_states[constraint_index];
                state.unassigned_max_contribution += coefficient;
                state.current_lhs_sum -= coefficient;
            }

            for (int constraint_index :
                 m_static_model_ptr
                     ->variable_to_cardinality_positive_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_cardinality_states[constraint_index];
                state.unassigned_count++;
            }

            for (int constraint_index :
                 m_static_model_ptr
                     ->variable_to_cardinality_negative_constraints()
                         [a_VARIABLE_INDEX]) {
                auto& state = m_cardinality_states[constraint_index];
                state.unassigned_count++;
                state.current_lhs_sum--;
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

        while (a_propagation_queue_head < static_cast<int>(a_TRAIL.size()) ||
               !m_cardinality_propagation_queue.empty() ||
               !m_pseudo_boolean_propagation_queue.empty()) {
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
                    const auto WATCHER          = watch_list[i];
                    const int  CONSTRAINT_INDEX = WATCHER.constraint_index;
                    auto&      clause           = m_clauses[CONSTRAINT_INDEX];
                    if (clause.is_deleted) {
                        i++;
                        continue;
                    }

                    const int BLOCKER = WATCHER.blocker_literal;
                    if (this->is_literal_satisfied(BLOCKER)) {
                        watch_list[j++] = WATCHER;
                        i++;
                        continue;
                    }

                    if (clause.literals[0] == FALSIFIED_LITERAL) {
                        std::swap(clause.literals[0], clause.literals[1]);
                    }
                    const int LITERAL_0 = clause.literals[0];
                    const int LITERAL_1 = clause.literals[1];

                    if (this->is_literal_satisfied(LITERAL_0)) {
                        watch_list[j++] =
                            CDCLWatcher{CONSTRAINT_INDEX, LITERAL_0};
                        i++;
                        continue;
                    }

                    bool      found_new_watch = false;
                    const int CLAUSE_SIZE =
                        static_cast<int>(clause.literals.size());
                    for (int k = 2; k < CLAUSE_SIZE; k++) {
                        const int CANDIDATE_LITERAL = clause.literals[k];
                        if (!this->is_literal_falsified(CANDIDATE_LITERAL)) {
                            clause.literals[1] = CANDIDATE_LITERAL;
                            clause.literals[k] = LITERAL_1;
                            m_watches[CANDIDATE_LITERAL].push_back(
                                CDCLWatcher{CONSTRAINT_INDEX, LITERAL_0});
                            found_new_watch = true;
                            break;
                        }
                    }

                    if (found_new_watch) {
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
            }

            if (!m_cardinality_propagation_queue.empty()) {
                const int CONSTRAINT_INDEX =
                    m_cardinality_propagation_queue.back();
                m_cardinality_propagation_queue.pop_back();
                m_in_cardinality_propagation_queue[CONSTRAINT_INDEX] = 0;

                const auto& CARDINALITY_CONSTRAINT =
                    card_constraints[CONSTRAINT_INDEX];
                const auto& state = m_cardinality_states[CONSTRAINT_INDEX];
                CDCLConstraintReference reference{
                    CDCLConstraintType::CARDINALITY, CONSTRAINT_INDEX};

                const int MAX_SUM =
                    state.current_lhs_sum + state.unassigned_count;
                if (MAX_SUM < CARDINALITY_CONSTRAINT.rhs) {
                    return reference;
                }
                if (MAX_SUM == CARDINALITY_CONSTRAINT.rhs &&
                    state.current_lhs_sum < CARDINALITY_CONSTRAINT.rhs) {
                    for (int variable_index :
                         CARDINALITY_CONSTRAINT.positive_variable_indices) {
                        if (!m_variables[variable_index].is_assigned()) {
                            a_ASSIGN_CALLBACK(variable_index, 1, reference);
                        }
                    }
                    for (int variable_index :
                         CARDINALITY_CONSTRAINT.negative_variable_indices) {
                        if (!m_variables[variable_index].is_assigned()) {
                            a_ASSIGN_CALLBACK(variable_index, 0, reference);
                        }
                    }
                }
                continue;
            }

            if (!m_pseudo_boolean_propagation_queue.empty()) {
                const int CONSTRAINT_INDEX =
                    m_pseudo_boolean_propagation_queue.back();
                m_pseudo_boolean_propagation_queue.pop_back();
                m_in_pseudo_boolean_propagation_queue[CONSTRAINT_INDEX] = 0;

                const auto& PSEUDO_BOOLEAN_CONSTRAINT =
                    pb_constraints[CONSTRAINT_INDEX];
                const auto& state = m_pseudo_boolean_states[CONSTRAINT_INDEX];
                CDCLConstraintReference reference{
                    CDCLConstraintType::PSEUDO_BOOLEAN, CONSTRAINT_INDEX};

                const int64_t MAX_SUM =
                    state.current_lhs_sum + state.unassigned_max_contribution;
                if (MAX_SUM < PSEUDO_BOOLEAN_CONSTRAINT.rhs) {
                    return reference;
                }
                const int64_t SLACK = MAX_SUM - PSEUDO_BOOLEAN_CONSTRAINT.rhs;

                for (const auto& TERM : PSEUDO_BOOLEAN_CONSTRAINT.terms) {
                    if (SLACK >= TERM.coefficient) {
                        break;
                    }
                    const int VARIABLE_INDEX = literal_variable(TERM.literal);
                    if (!m_variables[VARIABLE_INDEX].is_assigned()) {
                        const int FORCED_VALUE =
                            (literal_sign(TERM.literal) == 0 ? 1 : 0);
                        a_ASSIGN_CALLBACK(VARIABLE_INDEX, FORCED_VALUE,
                                          reference);
                    }
                }
            }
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
    inline CDCLConstraintReference add_learned_constraint(
        CardinalityConstraint&& a_CONSTRAINT) {
        const int LEARNED_CONSTRAINT_INDEX = static_cast<int>(m_clauses.size());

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

        const int CLAUSE_LENGTH = static_cast<int>(literals.size());
        if (CLAUSE_LENGTH >= 2) {
            int max_index_0 = 0;
            int max_level_0 = CDCLCoreConstant::UNASSIGNED_LEVEL;
            for (int k = 0; k < CLAUSE_LENGTH; k++) {
                const auto& variable =
                    m_variables[literal_variable(literals[k])];
                const int LEVEL = variable.is_assigned()
                                      ? variable.decision_level
                                      : std::numeric_limits<int>::max();
                if (LEVEL > max_level_0) {
                    max_level_0 = LEVEL;
                    max_index_0 = k;
                }
            }
            std::swap(literals[0], literals[max_index_0]);

            int max_index_1 = 1;
            int max_level_1 = CDCLCoreConstant::UNASSIGNED_LEVEL;
            for (int k = 1; k < CLAUSE_LENGTH; k++) {
                const auto& variable =
                    m_variables[literal_variable(literals[k])];
                const int LEVEL = variable.is_assigned()
                                      ? variable.decision_level
                                      : std::numeric_limits<int>::max();
                if (LEVEL > max_level_1) {
                    max_level_1 = LEVEL;
                    max_index_1 = k;
                }
            }
            std::swap(literals[1], literals[max_index_1]);

            m_watches[literals[0]].push_back(
                CDCLWatcher{LEARNED_CONSTRAINT_INDEX, literals[1]});
            m_watches[literals[1]].push_back(
                CDCLWatcher{LEARNED_CONSTRAINT_INDEX, literals[0]});
        }

        m_clauses.emplace_back(
            LEARNED_CONSTRAINT_INDEX, a_CONSTRAINT.literal_block_distance, true,
            std::move(literals),
            std::move(a_CONSTRAINT.positive_variable_indices),
            std::move(a_CONSTRAINT.negative_variable_indices));

        return CDCLConstraintReference{CDCLConstraintType::LEARNED,
                                       LEARNED_CONSTRAINT_INDEX};
    }

    /*************************************************************************/
    inline int reduce_learned_constraints(
        const double a_REDUCTION_RATE                              = 0.5,
        const int    a_LITERAL_BLOCK_DISTANCE_PROTECTION_THRESHOLD = 2) {
        const int NUMBER_OF_LEARNED_CONSTRAINTS =
            static_cast<int>(m_clauses.size());
        if (NUMBER_OF_LEARNED_CONSTRAINTS == 0) {
            return 0;
        }

        const int TOTAL_CLAUSES = NUMBER_OF_LEARNED_CONSTRAINTS;

        std::vector<uint8_t> is_locked(TOTAL_CLAUSES, 0);

        for (const auto& variable : m_variables) {
            if (variable.is_assigned() && variable.reason_constraint.type ==
                                              CDCLConstraintType::LEARNED) {
                const int INDEX = variable.reason_constraint.index;
                if (INDEX >= 0 && INDEX < TOTAL_CLAUSES) {
                    is_locked[INDEX] = 1;
                }
            }
        }

        std::vector<std::pair<int, int>> candidates;
        for (int i = 0; i < TOTAL_CLAUSES; i++) {
            if (!is_locked[i] && !m_clauses[i].is_deleted &&
                m_clauses[i].literal_block_distance >
                    a_LITERAL_BLOCK_DISTANCE_PROTECTION_THRESHOLD) {
                candidates.push_back({m_clauses[i].literal_block_distance, i});
            }
        }
        std::sort(candidates.rbegin(), candidates.rend());
        const int NUMBER_OF_CONSTRAINTS_TO_REMOVE =
            static_cast<int>(candidates.size() * a_REDUCTION_RATE);

        for (int i = 0; i < NUMBER_OF_CONSTRAINTS_TO_REMOVE; i++) {
            m_clauses[candidates[i].second].is_deleted = true;
        }

        std::vector<CDCLClause> new_clauses;
        std::vector<int>        old_to_new(TOTAL_CLAUSES,
                                           CDCLCoreConstant::NO_CONSTRAINT);
        new_clauses.reserve(TOTAL_CLAUSES - NUMBER_OF_CONSTRAINTS_TO_REMOVE);

        for (int i = 0; i < TOTAL_CLAUSES; i++) {
            if (!m_clauses[i].is_deleted) {
                old_to_new[i] = static_cast<int>(new_clauses.size());
                new_clauses.push_back(std::move(m_clauses[i]));
                new_clauses.back().index = old_to_new[i];
            }
        }
        m_clauses = std::move(new_clauses);

        for (auto& variable : m_variables) {
            if (variable.reason_constraint.type ==
                CDCLConstraintType::LEARNED) {
                const int OLD_INDEX = variable.reason_constraint.index;
                if (OLD_INDEX >= 0 && OLD_INDEX < TOTAL_CLAUSES) {
                    const int NEW_INDEX = old_to_new[OLD_INDEX];
                    if (NEW_INDEX >= 0) {
                        variable.reason_constraint.index = NEW_INDEX;
                    } else {
                        variable.reason_constraint.type =
                            CDCLConstraintType::NONE;
                        variable.reason_constraint.index =
                            CDCLCoreConstant::NO_CONSTRAINT;
                    }
                }
            }
        }

        for (auto& watch_list : m_watches) {
            watch_list.clear();
        }
        const int NEW_COUNT = static_cast<int>(m_clauses.size());
        for (int i = 0; i < NEW_COUNT; i++) {
            auto&     c           = m_clauses[i];
            const int CLAUSE_SIZE = static_cast<int>(c.literals.size());
            if (CLAUSE_SIZE >= 2) {
                if (this->is_literal_falsified(c.literals[0])) {
                    for (int k = 1; k < CLAUSE_SIZE; k++) {
                        if (!this->is_literal_falsified(c.literals[k])) {
                            std::swap(c.literals[0], c.literals[k]);
                            break;
                        }
                    }
                }
                if (this->is_literal_falsified(c.literals[1])) {
                    for (int k = 2; k < CLAUSE_SIZE; k++) {
                        if (!this->is_literal_falsified(c.literals[k])) {
                            std::swap(c.literals[1], c.literals[k]);
                            break;
                        }
                    }
                }
                m_watches[c.literals[0]].push_back(
                    CDCLWatcher{i, c.literals[1]});
                m_watches[c.literals[1]].push_back(
                    CDCLWatcher{i, c.literals[0]});
            }
        }

        return NUMBER_OF_CONSTRAINTS_TO_REMOVE;
    }

    /*************************************************************************/
    inline void clear_propagation_queue(void) {
        m_pseudo_boolean_propagation_queue.clear();
        m_in_pseudo_boolean_propagation_queue.assign(
            this->number_of_pseudo_boolean_constraints(), false);
        m_cardinality_propagation_queue.clear();
        m_in_cardinality_propagation_queue.assign(
            this->number_of_cardinality_constraints(), false);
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
        } else if (a_REFERENCE.type == CDCLConstraintType::LEARNED) {
            return m_clauses[a_REFERENCE.index].positive_variable_indices;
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
        } else if (a_REFERENCE.type == CDCLConstraintType::LEARNED) {
            return m_clauses[a_REFERENCE.index].negative_variable_indices;
        }
        static const std::vector<int> EMPTY_INDICES;
        return EMPTY_INDICES;
    }

    /*************************************************************************/
    inline const CDCLClause& clause(const int a_INDEX) const noexcept {
        return m_clauses[a_INDEX];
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
        return static_cast<int>(m_clauses.size());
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

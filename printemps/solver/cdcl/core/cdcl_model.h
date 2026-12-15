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
#include "cdcl_literal.h"
#include "cdcl_clause_pool.h"
#include "cdcl_watcher.h"
#include "cdcl_clause_reducer.h"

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

   private:
    const CDCLStaticModel* m_static_model_ptr;

    std::vector<CDCLVariable> m_variables;
    std::vector<int8_t>       m_values;

    std::vector<CardinalityState>   m_cardinality_states;
    std::vector<PseudoBooleanState> m_pseudo_boolean_states;

    CDCLClausePool m_clause_pool;
    CDCLWatcher    m_watcher;

    std::vector<int>     m_pseudo_boolean_propagation_queue;
    std::vector<uint8_t> m_in_pseudo_boolean_propagation_queue;

    std::vector<int>     m_cardinality_propagation_queue;
    std::vector<uint8_t> m_in_cardinality_propagation_queue;

    /*************************************************************************/
    inline void update_pseudo_boolean_slacks_on_assign(
        const int a_VARIABLE_INDEX, const std::vector<int>& a_OFFSETS,
        const std::vector<CDCLStaticModel::PseudoBooleanAdjacencyEntry>&
            a_ENTRIES) {
        const auto* ENTRIES_PTR = a_ENTRIES.data();
        const int   BEGIN_INDEX = a_OFFSETS[a_VARIABLE_INDEX];
        const int   END_INDEX   = a_OFFSETS[a_VARIABLE_INDEX + 1];
        for (int entry_index = BEGIN_INDEX; entry_index < END_INDEX;
             entry_index++) {
            const int CONSTRAINT_INDEX =
                ENTRIES_PTR[entry_index].constraint_index;
            const int64_t COEFFICIENT = ENTRIES_PTR[entry_index].coefficient;
            auto&         state = m_pseudo_boolean_states[CONSTRAINT_INDEX];
            state.slack -= COEFFICIENT;
            if (state.slack < state.max_coefficient &&
                !m_in_pseudo_boolean_propagation_queue[CONSTRAINT_INDEX]) {
                m_pseudo_boolean_propagation_queue.push_back(CONSTRAINT_INDEX);
                m_in_pseudo_boolean_propagation_queue[CONSTRAINT_INDEX] = 1;
            }
        }
    }

    /*************************************************************************/
    inline void update_cardinality_slacks_on_assign(
        const int a_VARIABLE_INDEX, const std::vector<int>& a_OFFSETS,
        const std::vector<int>& a_ENTRIES) {
        const int* ENTRIES_PTR = a_ENTRIES.data();
        const int  BEGIN_INDEX = a_OFFSETS[a_VARIABLE_INDEX];
        const int  END_INDEX   = a_OFFSETS[a_VARIABLE_INDEX + 1];
        for (int entry_index = BEGIN_INDEX; entry_index < END_INDEX;
             entry_index++) {
            const int CONSTRAINT_INDEX = ENTRIES_PTR[entry_index];
            auto&     state            = m_cardinality_states[CONSTRAINT_INDEX];
            state.slack--;
            if (state.slack <= 0 &&
                !m_in_cardinality_propagation_queue[CONSTRAINT_INDEX]) {
                m_cardinality_propagation_queue.push_back(CONSTRAINT_INDEX);
                m_in_cardinality_propagation_queue[CONSTRAINT_INDEX] = 1;
            }
        }
    }

    /*************************************************************************/
    inline void restore_pseudo_boolean_slacks_on_rollback(
        const int a_VARIABLE_INDEX, const std::vector<int>& a_OFFSETS,
        const std::vector<CDCLStaticModel::PseudoBooleanAdjacencyEntry>&
            a_ENTRIES) noexcept {
        const auto* ENTRIES_PTR = a_ENTRIES.data();
        const int   BEGIN_INDEX = a_OFFSETS[a_VARIABLE_INDEX];
        const int   END_INDEX   = a_OFFSETS[a_VARIABLE_INDEX + 1];
        for (int entry_index = BEGIN_INDEX; entry_index < END_INDEX;
             entry_index++) {
            m_pseudo_boolean_states[ENTRIES_PTR[entry_index].constraint_index]
                .slack += ENTRIES_PTR[entry_index].coefficient;
        }
    }

    /*************************************************************************/
    inline void restore_cardinality_slacks_on_rollback(
        const int a_VARIABLE_INDEX, const std::vector<int>& a_OFFSETS,
        const std::vector<int>& a_ENTRIES) noexcept {
        const int* ENTRIES_PTR = a_ENTRIES.data();
        const int  BEGIN_INDEX = a_OFFSETS[a_VARIABLE_INDEX];
        const int  END_INDEX   = a_OFFSETS[a_VARIABLE_INDEX + 1];
        for (int entry_index = BEGIN_INDEX; entry_index < END_INDEX;
             entry_index++) {
            m_cardinality_states[ENTRIES_PTR[entry_index]].slack++;
        }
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

        m_clause_pool.initialize();
        m_watcher.initialize();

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

        const int NUMBER_OF_VARIABLES =
            m_static_model_ptr->number_of_variables();
        m_variables.resize(NUMBER_OF_VARIABLES);
        m_values.assign(NUMBER_OF_VARIABLES,
                        static_cast<int8_t>(CDCLCoreConstant::UNASSIGNED));
        const auto& INITIAL_PHASES = m_static_model_ptr->initial_phases();
        for (int variable_index = 0; variable_index < NUMBER_OF_VARIABLES;
             variable_index++) {
            m_variables[variable_index].index = variable_index;
            if (!INITIAL_PHASES.empty()) {
                m_variables[variable_index].phase =
                    INITIAL_PHASES[variable_index];
            }
        }
        m_clause_pool.initialize();
        m_watcher.setup(NUMBER_OF_VARIABLES);

        const int NUMBER_OF_CARDINALITY_CONSTRAINTS =
            m_static_model_ptr->number_of_cardinality_constraints();
        m_cardinality_states.resize(NUMBER_OF_CARDINALITY_CONSTRAINTS);
        const auto& CARDINALITY_CONSTRAINTS =
            m_static_model_ptr->cardinality_constraints();
        for (int constraint_index = 0;
             constraint_index < NUMBER_OF_CARDINALITY_CONSTRAINTS;
             constraint_index++) {
            m_cardinality_states[constraint_index].slack =
                static_cast<int>(CARDINALITY_CONSTRAINTS[constraint_index]
                                     .positive_variable_indices.size() +
                                 CARDINALITY_CONSTRAINTS[constraint_index]
                                     .negative_variable_indices.size()) -
                CARDINALITY_CONSTRAINTS[constraint_index].rhs;
        }

        const int NUMBER_OF_PSEUDO_BOOLEAN_CONSTRAINTS =
            m_static_model_ptr->number_of_pseudo_boolean_constraints();
        m_pseudo_boolean_states.resize(NUMBER_OF_PSEUDO_BOOLEAN_CONSTRAINTS);
        const auto& PSEUDO_BOOLEAN_CONSTRAINTS =
            m_static_model_ptr->pseudo_boolean_constraints();
        for (int constraint_index = 0;
             constraint_index < NUMBER_OF_PSEUDO_BOOLEAN_CONSTRAINTS;
             constraint_index++) {
            m_pseudo_boolean_states[constraint_index].slack =
                PSEUDO_BOOLEAN_CONSTRAINTS[constraint_index]
                    .unassigned_max_contribution -
                PSEUDO_BOOLEAN_CONSTRAINTS[constraint_index].rhs;
            m_pseudo_boolean_states[constraint_index].max_coefficient =
                PSEUDO_BOOLEAN_CONSTRAINTS[constraint_index].max_coefficient;
        }

        this->setup_initial_propagation_queue();

        /**
         * Register original and implied 2-literal clauses (inline binary
         * watches) and original >=3-literal clauses (2WL) as non-deletable
         * clauses (is_learned = false).
         */
        for (const auto& [first_literal, second_literal] :
             m_static_model_ptr->initial_binary_clauses()) {
            const int LITERALS[2] = {first_literal, second_literal};
            this->add_clause(LITERALS, 2, 0, false, true);
        }
        for (const auto& clause_literals :
             m_static_model_ptr->initial_clauses()) {
            this->add_clause(clause_literals.data(),
                             static_cast<int>(clause_literals.size()), 0, false,
                             true);
        }
        m_clause_pool.mark_original_clauses_end();
    }

    /*************************************************************************/
    inline void setup_initial_propagation_queue(void) {
        if (m_static_model_ptr == nullptr) {
            return;
        }
        const int NUMBER_OF_PSEUDO_BOOLEAN_CONSTRAINTS =
            this->number_of_pseudo_boolean_constraints();
        const int NUMBER_OF_CARDINALITY_CONSTRAINTS =
            this->number_of_cardinality_constraints();

        m_in_pseudo_boolean_propagation_queue.assign(
            NUMBER_OF_PSEUDO_BOOLEAN_CONSTRAINTS, 0);
        m_pseudo_boolean_propagation_queue.clear();
        for (int constraint_index = 0;
             constraint_index < NUMBER_OF_PSEUDO_BOOLEAN_CONSTRAINTS;
             constraint_index++) {
            const auto& STATE = m_pseudo_boolean_states[constraint_index];
            if (STATE.slack < 0 || STATE.slack < STATE.max_coefficient) {
                m_pseudo_boolean_propagation_queue.push_back(constraint_index);
                m_in_pseudo_boolean_propagation_queue[constraint_index] = 1;
            }
        }

        m_in_cardinality_propagation_queue.assign(
            NUMBER_OF_CARDINALITY_CONSTRAINTS, 0);
        m_cardinality_propagation_queue.clear();
        for (int constraint_index = 0;
             constraint_index < NUMBER_OF_CARDINALITY_CONSTRAINTS;
             constraint_index++) {
            if (m_cardinality_states[constraint_index].slack <= 0) {
                m_cardinality_propagation_queue.push_back(constraint_index);
                m_in_cardinality_propagation_queue[constraint_index] = 1;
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
            this->update_pseudo_boolean_slacks_on_assign(
                a_VARIABLE_INDEX,
                m_static_model_ptr->pseudo_boolean_negative_offsets(),
                m_static_model_ptr->pseudo_boolean_negative_entries());
            this->update_cardinality_slacks_on_assign(
                a_VARIABLE_INDEX,
                m_static_model_ptr->cardinality_negative_offsets(),
                m_static_model_ptr->cardinality_negative_entries());
        } else {
            this->update_pseudo_boolean_slacks_on_assign(
                a_VARIABLE_INDEX,
                m_static_model_ptr->pseudo_boolean_positive_offsets(),
                m_static_model_ptr->pseudo_boolean_positive_entries());
            this->update_cardinality_slacks_on_assign(
                a_VARIABLE_INDEX,
                m_static_model_ptr->cardinality_positive_offsets(),
                m_static_model_ptr->cardinality_positive_entries());
        }
    }

    /*************************************************************************/
    inline void rollback(const int a_VARIABLE_INDEX) {
        auto&     variable = m_variables[a_VARIABLE_INDEX];
        const int VALUE    = m_values[a_VARIABLE_INDEX];

        if (VALUE == 1) {
            this->restore_pseudo_boolean_slacks_on_rollback(
                a_VARIABLE_INDEX,
                m_static_model_ptr->pseudo_boolean_negative_offsets(),
                m_static_model_ptr->pseudo_boolean_negative_entries());
            this->restore_cardinality_slacks_on_rollback(
                a_VARIABLE_INDEX,
                m_static_model_ptr->cardinality_negative_offsets(),
                m_static_model_ptr->cardinality_negative_entries());
        } else {
            this->restore_pseudo_boolean_slacks_on_rollback(
                a_VARIABLE_INDEX,
                m_static_model_ptr->pseudo_boolean_positive_offsets(),
                m_static_model_ptr->pseudo_boolean_positive_entries());
            this->restore_cardinality_slacks_on_rollback(
                a_VARIABLE_INDEX,
                m_static_model_ptr->cardinality_positive_offsets(),
                m_static_model_ptr->cardinality_positive_entries());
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

        const auto& CARDINALITY_CONSTRAINTS =
            m_static_model_ptr->cardinality_constraints();
        const auto& PSEUDO_BOOLEAN_CONSTRAINTS =
            m_static_model_ptr->pseudo_boolean_constraints();

        int binary_queue_head = a_propagation_queue_head;

        while (true) {
            /**
             * Tier 1: Exhaust inline binary clause propagations.
             */
            if (binary_queue_head < static_cast<int>(a_TRAIL.size())) {
                const int VARIABLE_INDEX = a_TRAIL[binary_queue_head++];
                const int FALSIFIED_LITERAL =
                    make_literal(VARIABLE_INDEX, m_values[VARIABLE_INDEX]);
                const CDCLConstraintReference CONFLICT_REFERENCE =
                    m_watcher.propagate_binary(FALSIFIED_LITERAL, m_values,
                                               a_ASSIGN_CALLBACK);
                if (CONFLICT_REFERENCE.type != CDCLConstraintType::NONE) {
                    return CONFLICT_REFERENCE;
                }
                continue;
            }

            /**
             * Tier 2: Exhaust Two-Watched-Literal clause propagations
             * (size >= 3).
             */
            if (a_propagation_queue_head < static_cast<int>(a_TRAIL.size())) {
                const int VARIABLE_INDEX = a_TRAIL[a_propagation_queue_head++];
                const int FALSIFIED_LITERAL =
                    make_literal(VARIABLE_INDEX, m_values[VARIABLE_INDEX]);
                const CDCLConstraintReference CONFLICT_REFERENCE =
                    m_watcher.propagate_watched(FALSIFIED_LITERAL, m_values,
                                                &m_clause_pool,
                                                a_ASSIGN_CALLBACK);
                if (CONFLICT_REFERENCE.type != CDCLConstraintType::NONE) {
                    return CONFLICT_REFERENCE;
                }
                continue;
            }

            /**
             * Tier 3: Cardinality constraints (rhs >= 2).
             */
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
                        CARDINALITY_CONSTRAINTS[CONSTRAINT_INDEX];
                    for (const int variable_index :
                         CARDINALITY_CONSTRAINT.positive_variable_indices) {
                        if (m_values[variable_index] ==
                            CDCLCoreConstant::UNASSIGNED) {
                            a_ASSIGN_CALLBACK(variable_index, 1, reference);
                        }
                    }
                    for (const int variable_index :
                         CARDINALITY_CONSTRAINT.negative_variable_indices) {
                        if (m_values[variable_index] ==
                            CDCLCoreConstant::UNASSIGNED) {
                            a_ASSIGN_CALLBACK(variable_index, 0, reference);
                        }
                    }
                }
                continue;
            }

            /**
             * Tier 4: Pseudo-Boolean constraints.
             */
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
                    PSEUDO_BOOLEAN_CONSTRAINTS[CONSTRAINT_INDEX];

                for (const auto& term : PSEUDO_BOOLEAN_CONSTRAINT.terms) {
                    if (SLACK >= term.coefficient) {
                        break;
                    }
                    const int VARIABLE_INDEX = literal_variable(term.literal);
                    if (m_values[VARIABLE_INDEX] ==
                        CDCLCoreConstant::UNASSIGNED) {
                        const int FORCED_VALUE =
                            (literal_sign(term.literal) == 0 ? 1 : 0);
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
        const int* a_LITERALS_PTR, const int a_SIZE,
        const int a_LITERAL_BLOCK_DISTANCE, const bool a_IS_LEARNED,
        const bool a_IS_WATCHES_ORDERED = false) {
        const int CLAUSE_INDEX = m_clause_pool.append(
            a_LITERALS_PTR, a_SIZE, a_LITERAL_BLOCK_DISTANCE, a_IS_LEARNED);
        m_watcher.attach(CLAUSE_INDEX,
                         m_clause_pool.mutable_literals_data(CLAUSE_INDEX),
                         a_SIZE, m_variables, a_IS_WATCHES_ORDERED);
        return CDCLConstraintReference{CDCLConstraintType::CLAUSE,
                                       CLAUSE_INDEX};
    }

    /*************************************************************************/
    inline CDCLConstraintReference add_learned_clause(
        CardinalityConstraint&& a_CONSTRAINT) {
        std::vector<int> literals;
        literals.reserve(a_CONSTRAINT.positive_variable_indices.size() +
                         a_CONSTRAINT.negative_variable_indices.size());
        for (const int variable_index :
             a_CONSTRAINT.positive_variable_indices) {
            literals.push_back(make_literal(variable_index, 0));
        }
        for (const int variable_index :
             a_CONSTRAINT.negative_variable_indices) {
            literals.push_back(make_literal(variable_index, 1));
        }
        return this->add_clause(
            literals.data(), static_cast<int>(literals.size()),
            a_CONSTRAINT.literal_block_distance, true, false);
    }

    /*************************************************************************/
    inline int reduce_learned_clauses(
        const double a_REDUCTION_RATE                              = 0.5,
        const int    a_LITERAL_BLOCK_DISTANCE_PROTECTION_THRESHOLD = 2,
        const std::vector<int>* a_trail_ptr                        = nullptr) {
        return CDCLClauseReducer::reduce(
            a_REDUCTION_RATE, a_LITERAL_BLOCK_DISTANCE_PROTECTION_THRESHOLD,
            &m_clause_pool, &m_watcher, &m_variables, a_trail_ptr);
    }

    /*************************************************************************/
    inline void clear_propagation_queue(void) noexcept {
        for (const int constraint_index : m_pseudo_boolean_propagation_queue) {
            m_in_pseudo_boolean_propagation_queue[constraint_index] = 0;
        }
        m_pseudo_boolean_propagation_queue.clear();
        for (const int constraint_index : m_cardinality_propagation_queue) {
            m_in_cardinality_propagation_queue[constraint_index] = 0;
        }
        m_cardinality_propagation_queue.clear();
    }

    /*************************************************************************/
    inline const int* clause_literals_data(
        const int a_CLAUSE_INDEX) const noexcept {
        return m_clause_pool.literals_data(a_CLAUSE_INDEX);
    }

    /*************************************************************************/
    inline int clause_size(const int a_CLAUSE_INDEX) const noexcept {
        return m_clause_pool.size(a_CLAUSE_INDEX);
    }

    /*************************************************************************/
    inline const CDCLClauseHeader& clause_header(
        const int a_CLAUSE_INDEX) const noexcept {
        return m_clause_pool.header(a_CLAUSE_INDEX);
    }

    /*************************************************************************/
    inline const CDCLClausePool& clause_pool(void) const noexcept {
        return m_clause_pool;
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
    inline int number_of_learned_clauses(void) const noexcept {
        return m_clause_pool.number_of_learned_clauses();
    }

    /*************************************************************************/
    inline int number_of_clauses(void) const noexcept {
        return m_clause_pool.number_of_clauses();
    }

    /*************************************************************************/
    inline int number_of_constraints(void) const noexcept {
        return this->number_of_pseudo_boolean_constraints() +
               this->number_of_cardinality_constraints() +
               this->number_of_learned_clauses();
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
};

}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

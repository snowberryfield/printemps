/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_STATE_MANAGER_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_STATE_MANAGER_H__

#include "cdcl_core_constants.h"
#include "cdcl_core_termination_status.h"
#include "cdcl_core_state.h"
#include "cdcl_model.h"
#include "cdcl_core_solution_extractor.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
class CDCLCoreStateManager {
   private:
    CDCLCoreState  m_state;
    CDCLModel      m_model;
    option::Option m_option;

   public:
    /*************************************************************************/
    CDCLCoreStateManager(void) {
        this->initialize();
    }

    /*************************************************************************/
    CDCLCoreStateManager(const CDCLStaticModel* a_static_model_ptr,
                         const option::Option&  a_OPTION) {
        this->setup(a_static_model_ptr, a_OPTION);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_state.initialize();
        m_model.initialize();
        m_option.initialize();
    }

    /*************************************************************************/
    static inline int compute_luby_value(const int a_RESTART_COUNT) noexcept {
        return utility::luby_value(a_RESTART_COUNT);
    }

    /*************************************************************************/
    inline void setup(const CDCLStaticModel* a_static_model_ptr,
                      const option::Option&  a_OPTION) {
        this->initialize();
        m_option = a_OPTION;

        m_model.setup(a_static_model_ptr);

        const int NUMBER_OF_VARIABLES = m_model.number_of_variables();

        if (m_option.cdcl.restart_mode ==
            option::cdcl_restart_mode::CDCLRestartMode::Luby) {
            m_state.restart_luby_count = 1;
            m_state.conflict_limit     = this->compute_luby_value(1) *
                                     m_option.cdcl.initial_conflict_limit;
        } else if (m_option.cdcl.restart_mode ==
                   option::cdcl_restart_mode::CDCLRestartMode::Geometric) {
            m_state.conflict_limit = m_option.cdcl.initial_conflict_limit;
        }

        m_state.trail_indices.assign(NUMBER_OF_VARIABLES,
                                     CDCLCoreConstant::UNASSIGNED_TRAIL_INDEX);

        m_state.decision_counts.assign(NUMBER_OF_VARIABLES, 0);
        m_state.cardinality_conflict_counts.assign(
            m_model.number_of_cardinality_constraints(), 0);
        m_state.pseudo_boolean_conflict_counts.assign(
            m_model.number_of_pseudo_boolean_constraints(), 0);
        m_state.clause_conflict_counts.clear();
        m_state.unique_conflict_constraints_count = 0;
        m_state.decision_intensity.reset();
        m_state.conflict_intensity.reset();
    }

    /*************************************************************************/
    inline void perturb_initial_phases(std::mt19937* a_random_engine_ptr) {
        if (m_option.cdcl.initial_phase_perturbation_rate <= 0.0 ||
            a_random_engine_ptr == nullptr) {
            return;
        }
        const int NUMBER_OF_VARIABLES = m_model.number_of_variables();
        std::uniform_real_distribution<double> distribution_real(0.0, 1.0);
        for (int variable_index = 0; variable_index < NUMBER_OF_VARIABLES;
             variable_index++) {
            if (distribution_real(*a_random_engine_ptr) <
                m_option.cdcl.initial_phase_perturbation_rate) {
                auto& variable = m_model.mutable_variable(variable_index);
                if (variable.phase != CDCLCoreConstant::NO_PHASE) {
                    variable.phase = 1 - variable.phase;
                } else {
                    variable.phase =
                        distribution_real(*a_random_engine_ptr) < 0.5 ? 1 : 0;
                }
            }
        }
    }

    /*************************************************************************/
    inline const CDCLCoreState& state(void) const noexcept {
        return m_state;
    }

    /*************************************************************************/
    inline const CDCLModel& model(void) const noexcept {
        return m_model;
    }

    /*************************************************************************/
    inline CDCLModel& mutable_model(void) noexcept {
        return m_model;
    }

    /*************************************************************************/
    inline const option::Option& option(void) const noexcept {
        return m_option;
    }

    /*************************************************************************/
    inline int current_decision_level(void) const noexcept {
        return m_state.current_decision_level;
    }

    /*************************************************************************/
    inline void set_current_decision_level(const int a_LEVEL) noexcept {
        m_state.current_decision_level = a_LEVEL;
    }

    /*************************************************************************/
    inline void increment_decision_level(void) {
        m_state.trail_level_offsets.push_back(m_state.trail.size());
        m_state.current_decision_level++;
    }

    /*************************************************************************/
    inline void push_trail(const int a_VARIABLE_INDEX) {
        m_state.trail_indices[a_VARIABLE_INDEX] =
            static_cast<int>(m_state.trail.size());
        m_state.trail.push_back(a_VARIABLE_INDEX);
    }

    /*************************************************************************/
    inline void resize_trail(const int a_SIZE) {
        m_state.trail.resize(a_SIZE);
    }

    /*************************************************************************/
    inline void resize_trail_level_offsets(const int a_SIZE) {
        m_state.trail_level_offsets.resize(a_SIZE);
    }

    /*************************************************************************/
    inline int trail_level_offset_at(const int a_LEVEL) const {
        return m_state.trail_level_offsets[a_LEVEL];
    }

    /*************************************************************************/
    inline int trail_level_offsets_size(void) const noexcept {
        return static_cast<int>(m_state.trail_level_offsets.size());
    }

    /*************************************************************************/
    inline const std::vector<int>& trail(void) const noexcept {
        return m_state.trail;
    }

    /*************************************************************************/
    inline int trail_index_of(const int a_VARIABLE_INDEX) const noexcept {
        return m_state.trail_indices[a_VARIABLE_INDEX];
    }

    /*************************************************************************/
    inline int propagation_queue_head(void) const noexcept {
        return m_state.propagation_queue_head;
    }

    /*************************************************************************/
    inline int& mutable_propagation_queue_head(void) noexcept {
        return m_state.propagation_queue_head;
    }

    /*************************************************************************/
    inline void set_propagation_queue_head(
        const int a_PROPAGATION_QUEUE_HEAD) noexcept {
        m_state.propagation_queue_head = a_PROPAGATION_QUEUE_HEAD;
    }

    /*************************************************************************/
    inline CDCLConstraintReference conflict_constraint(void) const noexcept {
        return m_state.conflict_constraint;
    }

    /*************************************************************************/
    inline void set_conflict_constraint(
        const CDCLConstraintReference& a_REFERENCE) noexcept {
        m_state.conflict_constraint = a_REFERENCE;
    }

    /*************************************************************************/
    inline CDCLConstraintReference last_conflict_constraint(
        void) const noexcept {
        return m_state.last_conflict_constraint;
    }

    /*************************************************************************/
    inline void set_last_conflict_constraint(
        const CDCLConstraintReference& a_REFERENCE) noexcept {
        m_state.last_conflict_constraint = a_REFERENCE;
    }

    /*************************************************************************/
    inline int repeated_conflict_constraints_count(void) const noexcept {
        return m_state.repeated_conflict_constraints_count;
    }

    /*************************************************************************/
    inline void increment_repeated_conflict_constraints_count(void) noexcept {
        m_state.repeated_conflict_constraints_count++;
    }

    /*************************************************************************/
    inline void on_variable_assigned(const int a_VALUE) noexcept {
        if (a_VALUE == 1) {
            m_state.number_of_assigned_ones++;
        } else if (a_VALUE == 0) {
            m_state.number_of_assigned_zeros++;
        }
    }

    /*************************************************************************/
    inline void on_variable_unassigned(const int a_VARIABLE_INDEX) noexcept {
        const int VALUE = m_model.value(a_VARIABLE_INDEX);
        if (VALUE == 1) {
            m_state.number_of_assigned_ones--;
        } else if (VALUE == 0) {
            m_state.number_of_assigned_zeros--;
        }
        m_state.trail_indices[a_VARIABLE_INDEX] =
            CDCLCoreConstant::UNASSIGNED_TRAIL_INDEX;
    }

    /*************************************************************************/
    inline void on_learned_clause_added(const int a_LITERAL_BLOCK_DISTANCE,
                                        const int a_LENGTH) noexcept {
        m_state.last_literal_block_distance = a_LITERAL_BLOCK_DISTANCE;
        m_state.last_learned_length         = a_LENGTH;
        m_state.total_learned_literal_block_distance +=
            m_state.last_literal_block_distance;
        m_state.total_learned_length += m_state.last_learned_length;
        m_state.total_learned_count++;
        m_state.conflicts_since_last_restart++;

        if (m_option.cdcl.restart_mode ==
            option::cdcl_restart_mode::CDCLRestartMode::Adaptive) {
            const double VALUE = static_cast<double>(a_LITERAL_BLOCK_DISTANCE);
            if (m_state.total_learned_count == 1) {
                m_state.fast_literal_block_distance_average = VALUE;
                m_state.slow_literal_block_distance_average = VALUE;
            } else {
                const double FAST_ALPHA =
                    2.0 /
                    (static_cast<double>(
                         std::max(1,
                                  m_option.cdcl.restart_adaptive_window
                                      .value())) +
                     1.0);
                m_state.fast_literal_block_distance_average +=
                    FAST_ALPHA *
                    (VALUE - m_state.fast_literal_block_distance_average);
                m_state.slow_literal_block_distance_average +=
                    CDCLCoreConstant::RESTART_ADAPTIVE_SLOW_EMA_ALPHA *
                    (VALUE - m_state.slow_literal_block_distance_average);
            }
        }
    }

    /*************************************************************************/
    inline void on_learned_clause_added(
        const CardinalityConstraint& a_CONSTRAINT) noexcept {
        this->on_learned_clause_added(
            a_CONSTRAINT.literal_block_distance,
            static_cast<int>(a_CONSTRAINT.positive_variable_indices.size() +
                             a_CONSTRAINT.negative_variable_indices.size()));
    }

    /*************************************************************************/
    inline void on_restart(void) noexcept {
        m_state.number_of_restarts++;
        m_state.conflicts_since_last_restart = 0;
        if (m_option.cdcl.restart_mode ==
            option::cdcl_restart_mode::CDCLRestartMode::Luby) {
            m_state.restart_luby_count++;
            m_state.conflict_limit +=
                this->compute_luby_value(m_state.restart_luby_count) *
                m_option.cdcl.initial_conflict_limit;
        } else if (m_option.cdcl.restart_mode ==
                   option::cdcl_restart_mode::CDCLRestartMode::Geometric) {
            m_state.conflict_limit = static_cast<int>(
                m_state.conflict_limit *
                m_option.cdcl.restart_exponential_increase_rate);
        }
    }

    /*************************************************************************/
    inline void on_decision(void) noexcept {
        m_state.number_of_decisions++;
    }

    /*************************************************************************/
    inline void on_decision(const int a_VARIABLE_INDEX) noexcept {
        m_state.number_of_decisions++;
        const int64_t PREVIOUS_COUNT =
            m_state.decision_counts[a_VARIABLE_INDEX]++;
        m_state.decision_intensity.update_with_previous_count(PREVIOUS_COUNT);
    }

    /*************************************************************************/
    inline void record_conflict_constraint(
        const CDCLConstraintReference& a_REFERENCE) {
        if (a_REFERENCE == m_state.last_conflict_constraint) {
            m_state.repeated_conflict_constraints_count++;
        }
        m_state.last_conflict_constraint = a_REFERENCE;

        int64_t previous_count = 0;
        if (a_REFERENCE.type == CDCLConstraintType::CARDINALITY) {
            previous_count =
                m_state.cardinality_conflict_counts[a_REFERENCE.index]++;
        } else if (a_REFERENCE.type == CDCLConstraintType::PSEUDO_BOOLEAN) {
            previous_count =
                m_state.pseudo_boolean_conflict_counts[a_REFERENCE.index]++;
        } else if (a_REFERENCE.type == CDCLConstraintType::CLAUSE) {
            if (a_REFERENCE.index >=
                static_cast<int>(m_state.clause_conflict_counts.size())) {
                m_state.clause_conflict_counts.resize(
                    static_cast<size_t>(a_REFERENCE.index) + 1, 0);
            }
            previous_count =
                m_state.clause_conflict_counts[a_REFERENCE.index]++;
        } else {
            return;
        }

        if (previous_count == 0) {
            m_state.unique_conflict_constraints_count++;
        }
        m_state.conflict_intensity.update_with_previous_count(previous_count);
    }

    /*************************************************************************/
    inline int64_t conflict_count(
        const CDCLConstraintReference& a_REFERENCE) const noexcept {
        if (a_REFERENCE.type == CDCLConstraintType::CARDINALITY) {
            return (a_REFERENCE.index >= 0 &&
                    a_REFERENCE.index <
                        static_cast<int>(
                            m_state.cardinality_conflict_counts.size()))
                       ? m_state.cardinality_conflict_counts[a_REFERENCE.index]
                       : 0;
        } else if (a_REFERENCE.type == CDCLConstraintType::PSEUDO_BOOLEAN) {
            return (a_REFERENCE.index >= 0 &&
                    a_REFERENCE.index <
                        static_cast<int>(
                            m_state.pseudo_boolean_conflict_counts.size()))
                       ? m_state
                             .pseudo_boolean_conflict_counts[a_REFERENCE.index]
                       : 0;
        } else if (a_REFERENCE.type == CDCLConstraintType::CLAUSE) {
            return (a_REFERENCE.index >= 0 &&
                    a_REFERENCE.index <
                        static_cast<int>(m_state.clause_conflict_counts.size()))
                       ? m_state.clause_conflict_counts[a_REFERENCE.index]
                       : 0;
        }
        return 0;
    }

    /*************************************************************************/
    inline const utility::Intensity<int>& decision_intensity(
        void) const noexcept {
        return m_state.decision_intensity;
    }

    /*************************************************************************/
    inline const utility::Intensity<int>& conflict_intensity(
        void) const noexcept {
        return m_state.conflict_intensity;
    }

    /*************************************************************************/
    inline int unique_conflict_constraints_count(void) const noexcept {
        return m_state.unique_conflict_constraints_count;
    }

    /*************************************************************************/
    inline std::vector<std::pair<CDCLConstraintReference, int64_t>>
    collect_nonzero_conflict_counts(void) const {
        std::vector<std::pair<CDCLConstraintReference, int64_t>> result;
        result.reserve(m_state.unique_conflict_constraints_count);
        for (int index = 0;
             index <
             static_cast<int>(m_state.cardinality_conflict_counts.size());
             index++) {
            if (m_state.cardinality_conflict_counts[index] > 0) {
                result.emplace_back(
                    CDCLConstraintReference{CDCLConstraintType::CARDINALITY,
                                            index},
                    m_state.cardinality_conflict_counts[index]);
            }
        }
        for (int index = 0;
             index <
             static_cast<int>(m_state.pseudo_boolean_conflict_counts.size());
             index++) {
            if (m_state.pseudo_boolean_conflict_counts[index] > 0) {
                result.emplace_back(
                    CDCLConstraintReference{CDCLConstraintType::PSEUDO_BOOLEAN,
                                            index},
                    m_state.pseudo_boolean_conflict_counts[index]);
            }
        }
        for (int index = 0;
             index < static_cast<int>(m_state.clause_conflict_counts.size());
             index++) {
            if (m_state.clause_conflict_counts[index] > 0) {
                result.emplace_back(
                    CDCLConstraintReference{CDCLConstraintType::CLAUSE, index},
                    m_state.clause_conflict_counts[index]);
            }
        }
        return result;
    }

    /*************************************************************************/
    inline void reset_intensity_statistics(void) {
        m_state.decision_intensity.reset();
        m_state.conflict_intensity.reset();
        m_state.decision_counts.assign(m_model.number_of_variables(), 0);
        m_state.cardinality_conflict_counts.assign(
            m_model.number_of_cardinality_constraints(), 0);
        m_state.pseudo_boolean_conflict_counts.assign(
            m_model.number_of_pseudo_boolean_constraints(), 0);
        m_state.clause_conflict_counts.clear();
        m_state.unique_conflict_constraints_count = 0;
    }

    /*************************************************************************/
    inline void on_propagation(const int a_COUNT = 1) noexcept {
        m_state.number_of_propagations += a_COUNT;
    }

    /*************************************************************************/
    inline int number_of_conflicts(void) const noexcept {
        return m_state.number_of_conflicts;
    }

    /*************************************************************************/
    inline void increment_number_of_conflicts(void) noexcept {
        m_state.number_of_conflicts++;
    }

    /*************************************************************************/
    inline int conflict_limit(void) const noexcept {
        return m_state.conflict_limit;
    }

    /*************************************************************************/
    inline void set_conflict_limit(const int a_LIMIT) noexcept {
        m_state.conflict_limit = a_LIMIT;
    }

    /*************************************************************************/
    inline double elapsed_time(void) const noexcept {
        return m_state.elapsed_time;
    }

    /*************************************************************************/
    inline void set_elapsed_time(const double a_ELAPSED_TIME) noexcept {
        m_state.elapsed_time = a_ELAPSED_TIME;
    }

    /*************************************************************************/
    inline int iteration(void) const noexcept {
        return m_state.iteration;
    }

    /*************************************************************************/
    inline void reset_iteration(void) noexcept {
        m_state.iteration = 0;
    }

    /*************************************************************************/
    inline void next_iteration(void) noexcept {
        m_state.iteration++;
    }

    /*************************************************************************/
    inline void set_termination_status(
        const CDCLCoreTerminationStatus a_STATUS) noexcept {
        m_state.termination_status = a_STATUS;
    }

    /*************************************************************************/
    inline CDCLCoreTerminationStatus termination_status(void) const noexcept {
        return m_state.termination_status;
    }

    /*************************************************************************/
    inline int last_literal_block_distance(void) const noexcept {
        return m_state.last_literal_block_distance;
    }

    /*************************************************************************/
    inline int last_learned_length(void) const noexcept {
        return m_state.last_learned_length;
    }

    /*************************************************************************/
    inline int number_of_assigned_zeros(void) const noexcept {
        return m_state.number_of_assigned_zeros;
    }

    /*************************************************************************/
    inline int number_of_assigned_ones(void) const noexcept {
        return m_state.number_of_assigned_ones;
    }

    /*************************************************************************/
    inline int number_of_assigned_variables(void) const noexcept {
        return static_cast<int>(m_state.trail.size());
    }

    /*************************************************************************/
    inline int64_t total_learned_literal_block_distance(void) const noexcept {
        return m_state.total_learned_literal_block_distance;
    }

    /*************************************************************************/
    inline int64_t total_learned_length(void) const noexcept {
        return m_state.total_learned_length;
    }

    /*************************************************************************/
    inline int total_learned_count(void) const noexcept {
        return m_state.total_learned_count;
    }

    /*************************************************************************/
    inline double average_learned_literal_block_distance(void) const noexcept {
        return (m_state.total_learned_count > 0)
                   ? (static_cast<double>(
                          m_state.total_learned_literal_block_distance) /
                      m_state.total_learned_count)
                   : 0.0;
    }

    /*************************************************************************/
    inline double average_learned_length(void) const noexcept {
        return (m_state.total_learned_count > 0)
                   ? (static_cast<double>(m_state.total_learned_length) /
                      m_state.total_learned_count)
                   : 0.0;
    }

    /*************************************************************************/
    inline int number_of_restarts(void) const noexcept {
        return m_state.number_of_restarts;
    }

    /*************************************************************************/
    inline int number_of_decisions(void) const noexcept {
        return m_state.number_of_decisions;
    }

    /*************************************************************************/
    inline int number_of_propagations(void) const noexcept {
        return m_state.number_of_propagations;
    }

    /*************************************************************************/
    inline int restart_luby_count(void) const noexcept {
        return m_state.restart_luby_count;
    }

    /*************************************************************************/
    inline int conflicts_since_last_restart(void) const noexcept {
        return m_state.conflicts_since_last_restart;
    }

    /*************************************************************************/
    inline double fast_literal_block_distance_average(void) const noexcept {
        return m_state.fast_literal_block_distance_average;
    }

    /*************************************************************************/
    inline double slow_literal_block_distance_average(void) const noexcept {
        return m_state.slow_literal_block_distance_average;
    }

    /*************************************************************************/
    inline void check_and_update_best_solution(void) {
        auto solution =
            CDCLCoreSolutionExtractor::extract_current_solution(m_model);
        const double VIOLATION =
            CDCLCoreSolutionExtractor::compute_total_violation(
                m_model.static_model(), solution);
        if (VIOLATION < m_state.best_total_violation) {
            m_state.best_total_violation = VIOLATION;
            m_state.best_solution        = std::move(solution);
        }
    }

    /*************************************************************************/
    inline void update_feasible_solution(void) {
        const int NUMBER_OF_VARIABLES = m_model.number_of_variables();
        m_state.solution.resize(NUMBER_OF_VARIABLES);
        for (int variable_index = 0; variable_index < NUMBER_OF_VARIABLES;
             variable_index++) {
            m_state.solution[variable_index] =
                m_model.variable(variable_index).value;
        }
        m_state.best_solution        = m_state.solution;
        m_state.best_total_violation = 0.0;
    }

    /*************************************************************************/
    inline const std::vector<int>& solution(void) const noexcept {
        return m_state.solution;
    }

    /*************************************************************************/
    inline const std::vector<int>& best_solution(void) const noexcept {
        return m_state.best_solution;
    }

    /*************************************************************************/
    inline double best_total_violation(void) const noexcept {
        return m_state.best_total_violation;
    }

    /*************************************************************************/
    inline int max_trail_size(void) const noexcept {
        return m_state.max_trail_size;
    }

    /*************************************************************************/
    inline void set_max_trail_size(const int a_MAX_TRAIL_SIZE) noexcept {
        m_state.max_trail_size = a_MAX_TRAIL_SIZE;
    }
};
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

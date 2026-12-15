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
#include "cdcl_core_brancher.h"
#include "cdcl_core_conflict_analyzer.h"
#include "cdcl_core_logger.h"
#include "cdcl_clause_sharer.h"

#include "cdcl_iteration_event_type.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
class CDCLCore {
   private:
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
    CDCLClauseSharer* m_clause_sharer_ptr;
    int               m_thread_id;
    uint64_t          m_shared_clause_cursor;
    std::vector<CDCLClauseSharer::SharedClause> m_imported_clauses_buffer;
    std::vector<int>                            m_filtered_shared_literals;

    CDCLCoreStateManager     m_state_manager;
    CDCLCoreBrancher         m_brancher;
    CDCLCoreConflictAnalyzer m_conflict_analyzer;
    CDCLCoreLogger           m_logger;
    CDCLCoreResult           m_result;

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
        m_state_manager.reset_intensity_statistics();
        m_conflict_analyzer.setup(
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
        for (int trail_index = TRAIL_SIZE - 1; trail_index >= BACKTRACK_INDEX;
             trail_index--) {
            const int VARIABLE_INDEX = TRAIL[trail_index];
            m_state_manager.on_variable_unassigned(VARIABLE_INDEX);
            m_brancher.on_variable_unassigned(VARIABLE_INDEX);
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
            m_state_manager.set_conflict_constraint(CONFLICT_REFERENCE);
            return false;
        }
        return true;
    }

    /*************************************************************************/
    inline bool branch(void) {
        const int BEST_VARIABLE_INDEX = m_brancher.select_branching_variable(
            m_state_manager.model(),
            m_option.cdcl.random_variable_selection_rate, m_random_engine);
        if (BEST_VARIABLE_INDEX == CDCLCoreConstant::NO_VARIABLE) {
            return false;
        }

        m_state_manager.on_decision(BEST_VARIABLE_INDEX);
        m_state_manager.increment_decision_level();

        /**
         * NOTE: Reuse the previously saved value if available (Phase Saving).
         * Typically, all variables have their initial phases pre-assigned by
         * CDCLStaticModelBuilder. NO_PHASE only occurs in exceptional
         * uninitialized cases, where 0 is used as fallback.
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
                const int WINDOW = m_option.cdcl.restart_adaptive_window;
                if (WINDOW <= 0 ||
                    m_state_manager.conflicts_since_last_restart() < WINDOW ||
                    m_state_manager.total_learned_count() <= 0) {
                    return false;
                }
                return m_state_manager.fast_literal_block_distance_average() >=
                       m_state_manager.slow_literal_block_distance_average() *
                           m_option.cdcl
                               .restart_adaptive_literal_block_distance_ratio_threshold;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline bool should_reduce_learned_clauses(void) const {
        return m_option.cdcl.is_enabled_learned_constraint_reduction &&
               m_state_manager.model().number_of_learned_clauses() >
                   m_option.cdcl.learned_constraint_capacity;
    }

    /*************************************************************************/
    inline int compute_restart_backjump_level(void) {
        if (!m_option.cdcl.is_enabled_phase_saving ||
            m_option.cdcl.random_variable_selection_rate > 0.0) {
            return 0;
        }
        const int CURRENT_DECISION_LEVEL =
            m_state_manager.current_decision_level();
        if (CURRENT_DECISION_LEVEL <= 0) {
            return 0;
        }
        const int NEXT_VARIABLE_INDEX =
            m_brancher.peek_max_unassigned_variable(m_state_manager.model());
        if (NEXT_VARIABLE_INDEX == CDCLCoreConstant::NO_VARIABLE) {
            return 0;
        }

        const auto& TRAIL        = m_state_manager.trail();
        int         target_level = 0;
        const int   MAX_LEVEL    = std::min(
            CURRENT_DECISION_LEVEL, m_state_manager.trail_level_offsets_size());
        for (int level = 1; level <= MAX_LEVEL; level++) {
            const int OFFSET = m_state_manager.trail_level_offset_at(level - 1);
            if (OFFSET < 0 || OFFSET >= static_cast<int>(TRAIL.size())) {
                break;
            }
            const int DECISION_VARIABLE_INDEX = TRAIL[OFFSET];
            if (m_brancher.is_higher_priority(DECISION_VARIABLE_INDEX,
                                              NEXT_VARIABLE_INDEX)) {
                target_level = level;
            } else {
                break;
            }
        }
        return target_level;
    }

    /*************************************************************************/
    inline void restart(const bool a_FORCE_LEVEL_ZERO = false) {
        if (m_option.cdcl.is_enabled_evaluate_full_solutions) {
            m_state_manager.check_and_update_best_solution();
        }
        m_state_manager.on_restart();
        const int TARGET_LEVEL =
            a_FORCE_LEVEL_ZERO ? 0 : this->compute_restart_backjump_level();
        this->backjump(TARGET_LEVEL);
    }

    /*************************************************************************/
    inline void export_learned_clause(
        const std::vector<int>& a_LEARNED_LITERALS,
        const int               a_LITERAL_BLOCK_DISTANCE) {
        if (m_clause_sharer_ptr == nullptr || a_LEARNED_LITERALS.empty()) {
            return;
        }
        const int  CLAUSE_SIZE = static_cast<int>(a_LEARNED_LITERALS.size());
        const bool IS_ELIGIBLE =
            (CLAUSE_SIZE <= 2) ||
            (CLAUSE_SIZE <= CDCLCoreConstant::SHARED_CLAUSE_MAX_LENGTH &&
             a_LITERAL_BLOCK_DISTANCE <=
                 m_option.cdcl.literal_block_distance_protection_threshold);
        if (IS_ELIGIBLE) {
            m_clause_sharer_ptr->export_clause(m_thread_id, a_LEARNED_LITERALS,
                                               a_LITERAL_BLOCK_DISTANCE);
        }
    }

    /*************************************************************************/
    inline bool import_shared_clauses(void) {
        if (m_clause_sharer_ptr == nullptr) {
            return true;
        }
        m_clause_sharer_ptr->import_clauses(
            m_thread_id, &m_shared_clause_cursor, &m_imported_clauses_buffer);
        if (m_imported_clauses_buffer.empty()) {
            return true;
        }

        auto& model = m_state_manager.mutable_model();
        for (const auto& shared_clause : m_imported_clauses_buffer) {
            m_filtered_shared_literals.clear();
            bool is_satisfied = false;
            for (const int literal : shared_clause.literals) {
                const int    VARIABLE_INDEX = literal_variable(literal);
                const int    SIGN           = literal_sign(literal);
                const int8_t VALUE          = model.value(VARIABLE_INDEX);
                if (VALUE == (SIGN ^ 1)) {
                    is_satisfied = true;
                    break;
                }
                if (VALUE == CDCLCoreConstant::UNASSIGNED) {
                    m_filtered_shared_literals.push_back(literal);
                }
            }
            if (is_satisfied) {
                continue;
            }
            if (m_filtered_shared_literals.empty()) {
                return false;
            }
            if (m_filtered_shared_literals.size() == 1) {
                const int UNIT_LITERAL = m_filtered_shared_literals[0];
                this->assign(
                    literal_variable(UNIT_LITERAL),
                    literal_sign(UNIT_LITERAL) == 0 ? 1 : 0,
                    CDCLConstraintReference{CDCLConstraintType::NONE,
                                            CDCLCoreConstant::DECISION});
                continue;
            }
            model.add_clause(
                m_filtered_shared_literals.data(),
                static_cast<int>(m_filtered_shared_literals.size()),
                shared_clause.literal_block_distance, true, false);
        }
        return true;
    }

    /*************************************************************************/
    inline ConflictHandlingResult handle_conflict(void) {
        if (m_state_manager.current_decision_level() == 0) {
            m_state_manager.set_termination_status(
                CDCLCoreTerminationStatus::INFEASIBLE);
            return {false, CDCLIterationEventType::None};
        }

        const CDCLConstraintReference CURRENT_CONFLICT =
            m_state_manager.conflict_constraint();
        m_state_manager.record_conflict_constraint(CURRENT_CONFLICT);

        const auto [BACKJUMP_LEVEL, UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX,
                    UNIQUE_IMPLICATION_POINT_FORCED_VALUE,
                    LITERAL_BLOCK_DISTANCE] =
            m_conflict_analyzer.analyze(m_state_manager, m_option, &m_brancher);

        /**
         * analyze returns BACKJUMP_LEVEL = NO_VARIABLE (= -1) when
         * the trail was empty (degenerate level-0 conflict detected inside
         * find_first_unique_implication_point).  Treat this as INFEASIBLE.
         */
        if (BACKJUMP_LEVEL == CDCLCoreConstant::NO_VARIABLE) {
            m_state_manager.set_termination_status(
                CDCLCoreTerminationStatus::INFEASIBLE);
            return {false, CDCLIterationEventType::None};
        }

        const auto& LEARNED_LITERALS = m_conflict_analyzer.learned_literals();

        m_state_manager.on_learned_clause_added(
            LITERAL_BLOCK_DISTANCE, static_cast<int>(LEARNED_LITERALS.size()));

        m_brancher.decay_activity_increment(
            m_option.cdcl.variable_activity_decay_rate);
        m_state_manager.increment_number_of_conflicts();

        this->backjump(BACKJUMP_LEVEL);

        CDCLConstraintReference new_clause_reference =
            m_state_manager.mutable_model().add_clause(
                LEARNED_LITERALS.data(),
                static_cast<int>(LEARNED_LITERALS.size()),
                LITERAL_BLOCK_DISTANCE, true, true);

        this->export_learned_clause(LEARNED_LITERALS, LITERAL_BLOCK_DISTANCE);

        if (UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX !=
                CDCLCoreConstant::NO_VARIABLE &&
            !m_state_manager.model()
                 .variable(UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX)
                 .is_assigned()) {
            this->assign(UNIQUE_IMPLICATION_POINT_VARIABLE_INDEX,
                         UNIQUE_IMPLICATION_POINT_FORCED_VALUE,
                         new_clause_reference);
        }

        if (this->should_restart()) {
            const bool HAS_PENDING_SHARED_CLAUSES =
                (m_clause_sharer_ptr != nullptr &&
                 m_clause_sharer_ptr->has_pending_clauses(
                     m_shared_clause_cursor));
            this->restart(HAS_PENDING_SHARED_CLAUSES);
            if (HAS_PENDING_SHARED_CLAUSES) {
                if (!this->import_shared_clauses()) {
                    m_state_manager.set_termination_status(
                        CDCLCoreTerminationStatus::INFEASIBLE);
                    return {false, CDCLIterationEventType::None};
                }
            }
            if (this->should_reduce_learned_clauses()) {
                [[maybe_unused]] const int PURGED_COUNT =
                    m_state_manager.mutable_model().reduce_learned_clauses(
                        m_option.cdcl.learned_constraint_reduction_rate,
                        m_option.cdcl
                            .literal_block_distance_protection_threshold,
                        &m_state_manager.trail());
            }
            return {true, CDCLIterationEventType::Restart};
        }

        if (!m_option.cdcl.is_enabled_restart &&
            this->should_reduce_learned_clauses()) {
            [[maybe_unused]] const int PURGED_COUNT =
                m_state_manager.mutable_model().reduce_learned_clauses(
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
    inline void postprocess(void) {
        if (m_option.cdcl.is_enabled_evaluate_full_solutions &&
            m_state_manager.termination_status() !=
                CDCLCoreTerminationStatus::FEASIBLE) {
            m_state_manager.check_and_update_best_solution();
        }
        m_result = CDCLCoreResult(m_state_manager.state(), m_option);

        m_logger.print_conflict_constraints_summary();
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
                 a_historical_max_number_of_assigned_variables_ptr = nullptr,
             CDCLClauseSharer* a_clause_sharer_ptr                 = nullptr,
             const int         a_THREAD_ID                         = 0) {
        this->setup(a_static_model_ptr, a_CHECK_INTERRUPT, a_OPTION,
                    a_historical_max_number_of_assigned_variables_ptr,
                    a_clause_sharer_ptr, a_THREAD_ID);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_static_model_ptr                                = nullptr;
        m_check_interrupt                                 = std::nullopt;
        m_historical_max_number_of_assigned_variables_ptr = nullptr;
        m_historical_max_number_of_assigned_variables     = 0;
        m_clause_sharer_ptr                               = nullptr;
        m_thread_id                                       = 0;
        m_shared_clause_cursor                            = 0;
        m_imported_clauses_buffer.clear();
        m_filtered_shared_literals.clear();
        m_option.initialize();
        m_state_manager.initialize();
        m_brancher.initialize();
        m_conflict_analyzer.initialize();
        m_logger.initialize();
        m_result.initialize();
    }

    /*************************************************************************/
    inline void setup(
        const CDCLStaticModel*                      a_static_model_ptr,
        const std::optional<std::function<bool()>>& a_CHECK_INTERRUPT,
        const option::Option&                       a_OPTION,
        std::atomic<int>* a_historical_max_number_of_assigned_variables_ptr =
            nullptr,
        CDCLClauseSharer* a_clause_sharer_ptr = nullptr,
        const int         a_THREAD_ID         = 0) {
        this->initialize();
        m_static_model_ptr = a_static_model_ptr;
        m_check_interrupt  = a_CHECK_INTERRUPT;
        m_option           = a_OPTION;
        m_historical_max_number_of_assigned_variables_ptr =
            a_historical_max_number_of_assigned_variables_ptr;
        m_clause_sharer_ptr = a_clause_sharer_ptr;
        m_thread_id         = a_THREAD_ID;
        m_random_engine.seed(static_cast<unsigned int>(m_option.general.seed));

        m_state_manager.setup(m_static_model_ptr, m_option);

        if (m_option.cdcl.initial_activity_noise_ratio > 0.0 ||
            m_option.cdcl.initial_phase_perturbation_rate > 0.0) {
            std::mt19937 initialization_random_engine(
                static_cast<unsigned int>(m_option.general.seed));
            m_brancher.setup(m_state_manager.model().initial_activities(),
                             m_option.cdcl.initial_activity_noise_ratio,
                             &initialization_random_engine);
            m_state_manager.perturb_initial_phases(
                &initialization_random_engine);
        } else {
            m_brancher.setup(m_state_manager.model().initial_activities());
        }

        m_conflict_analyzer.setup(
            m_state_manager.model().number_of_variables());
        m_logger.setup(m_static_model_ptr, &m_state_manager, &m_option);
    }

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

        m_logger.print_table_header(IS_ENABLED_PRINT_TABLE);
        m_logger.print_table_initial(IS_ENABLED_PRINT_TABLE);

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
                m_logger.print_table_body(event_type, IS_ENABLED_PRINT_TABLE);
            }
        }

        m_logger.print_table_body(CDCLIterationEventType::None,
                                  IS_ENABLED_PRINT_TABLE);
        m_logger.print_table_footer(IS_ENABLED_PRINT_TABLE);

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

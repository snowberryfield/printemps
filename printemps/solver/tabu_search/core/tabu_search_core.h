/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CORE_TABU_SEARCH_CORE_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CORE_TABU_SEARCH_CORE_H__

#include "../../integer_step_size_adjuster.h"
#include "../../memory.h"
#include "tabu_search_core_move_score.h"
#include "tabu_search_core_move_evaluator.h"
#include "tabu_search_core_termination_status.h"
#include "tabu_search_core_state.h"
#include "tabu_search_core_state_manager.h"
#include "tabu_search_core_result.h"

namespace printemps::solver::tabu_search::core {
/*****************************************************************************/
struct TabuSearchCoreConstant {
    static constexpr int MOVE_EVALUATION_PARALLELIZATION_THRESHOLD = 0;
};

/*****************************************************************************/
struct TotalScoreReduction {
    double score = constant::LARGE_VALUE_100;
    int    index = std::numeric_limits<int>::max();
};

/*****************************************************************************/
struct GlobalAugmentedObjectiveReduction {
    double objective      = constant::LARGE_VALUE_100;
    int    index          = std::numeric_limits<int>::max();
    bool   is_permissible = false;
};

/*****************************************************************************/
struct TabuSearchCoreMoveSelectionResult {
    int                     selected_move_index = 0;
    bool                    is_aspirated        = false;
    bool                    has_permissible     = false;
    double                  cache_hit_rate      = -1.0;
    solution::SolutionScore selected_solution_score;
};

#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp declare reduction(min_total_score:TotalScoreReduction : omp_out = \
                                  (omp_in.score < omp_out.score ||            \
                                       (omp_in.score == omp_out.score &&      \
                                            omp_in.index < omp_out.index))    \
                                          ? omp_in                            \
                                          : omp_out)                          \
    initializer(omp_priv = TotalScoreReduction())

#pragma omp declare reduction(                                             \
        min_global_objective:GlobalAugmentedObjectiveReduction : omp_out = \
            (omp_in.objective < omp_out.objective ||                       \
                 (omp_in.objective == omp_out.objective &&                 \
                      omp_in.index < omp_out.index))                       \
                    ? omp_in                                               \
                    : omp_out)                                             \
    initializer(omp_priv = GlobalAugmentedObjectiveReduction())
#endif

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class TabuSearchCore {
   private:
    model::Model<T_Variable, T_Expression>* m_model_ptr;
    GlobalState<T_Variable, T_Expression>*  m_global_state_ptr;

    solution::SparseSolution<T_Variable, T_Expression> m_initial_solution;
    std::optional<std::function<bool()>>               m_check_interrupt;
    option::Option                                     m_option;

    std::vector<solution::SparseSolution<T_Variable, T_Expression>>
        m_feasible_solutions;
    std::vector<solution::SparseSolution<T_Variable, T_Expression>>
        m_incumbent_solutions;

    TabuSearchCoreStateManager<T_Variable, T_Expression> m_state_manager;
    TabuSearchCoreResult                                 m_result;
    std::mt19937                                         m_mt19937;

    /*************************************************************************/
    inline void preprocess(void) {
        /**
         * Reset the local augmented incumbent.
         */
        m_global_state_ptr->incumbent_holder.reset_local_augmented_incumbent();

        /**
         * Reset the last update iterations.
         */
        m_global_state_ptr->memory.reset_local_last_update_iterations();

        /**
         * Reset the feasible solutions storage.
         */
        m_feasible_solutions.clear();

        /**
         * Reset the incumbent solutions storage.
         */
        m_incumbent_solutions.clear();

        /**
         * Prepare a random generator, which is used for shuffling moves.
         */
        m_mt19937.seed(m_option.general.seed);

        /**
         * Initialize the solution and update the model.
         */
        m_model_ptr->initial_solution_handler().import_solution(
            m_initial_solution, false);

        m_model_ptr->verifier().verify_and_correct(false, false);

        m_model_ptr->updater().update();

        /**
         * Reset the variable improvability.
         */
        m_model_ptr->updater().reset_variable_objective_improvabilities();
        m_model_ptr->updater().reset_variable_feasibility_improvabilities();

        m_state_manager.setup(m_model_ptr, m_global_state_ptr, m_option);

        this->initial_modification();

        m_model_ptr->neighborhood().setup_cache_parameters(
            m_option.evaluation_cache.is_enabled,
            m_option.evaluation_cache.max_edge_count,
            m_option.evaluation_cache.survival_rate_threshold,
            m_option.evaluation_cache.screening_rate_threshold,
            m_option.evaluation_cache.dense_variable_rate_threshold,
            m_option.parallel.is_enabled_preprocess_parallelization,
            m_option.parallel.number_of_threads_preprocess);
        if (!m_model_ptr->neighborhood().is_cache_enabled()) {
            m_option.evaluation_cache.is_enabled = false;
        }
        m_model_ptr->neighborhood().reset_cache();
    }

    /*************************************************************************/
    inline void postprocess(void) {
        /**
         * Update model to complete consistent state upon exiting tabu search.
         */
        m_model_ptr->updater().update();
        m_model_ptr->updater()
            .update_dependent_variables_and_disabled_constraints();

        /**
         * Reset the evaluation cache.
         */
        m_model_ptr->neighborhood().reset_cache();

        /**
         * Prepare the result.
         */
        m_result = TabuSearchCoreResult(m_state_manager.state(), m_option);
    }

    /*************************************************************************/
    inline bool satisfy_interrupted_terminate_condition(void) {
        if (this->check_interrupt()) {
            m_state_manager.set_termination_status(
                TabuSearchCoreTerminationStatus::INTERRUPTION);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_time_over_terminate_condition(
        const double a_TIME_OFFSET) {
        const auto& STATE = m_state_manager.state();

        if (m_option.tabu_search.inner_time_max >= 0 &&
            STATE.elapsed_time > m_option.tabu_search.inner_time_max) {
            m_state_manager.set_termination_status(
                TabuSearchCoreTerminationStatus::TIME_OVER);
            return true;
        }

        if (m_option.general.time_max >= 0 &&
            STATE.elapsed_time + a_TIME_OFFSET > m_option.general.time_max) {
            m_state_manager.set_termination_status(
                TabuSearchCoreTerminationStatus::TIME_OVER);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_iteration_over_terminate_condition(void) {
        const auto& STATE = m_state_manager.state();

        if (STATE.iteration >= m_option.tabu_search.inner_iteration_max) {
            m_state_manager.set_termination_status(
                TabuSearchCoreTerminationStatus::ITERATION_OVER);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_reach_target_terminate_condition(void) {
        if (m_global_state_ptr->incumbent_holder.is_reached_target(
                m_option.general.target_objective_value)) {
            m_state_manager.set_termination_status(
                TabuSearchCoreTerminationStatus::REACH_TARGET);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_early_stop_terminate_condition(void) {
        const auto& STATE = m_state_manager.state();

        if (STATE.number_of_ineffective_updates >
            m_option.tabu_search.pruning_rate_threshold *
                m_option.tabu_search.inner_iteration_max) {
            m_state_manager.set_termination_status(
                TabuSearchCoreTerminationStatus::EARLY_STOP);
            return true;
        }
        return false;
    }

    /*************************************************************************/
    inline bool satisfy_optimal_or_no_move_terminate_condition(void) {
        const auto& STATE = m_state_manager.state();

        if (m_global_state_ptr->incumbent_holder.is_proven_optimal()) {
            m_state_manager.set_termination_status(
                TabuSearchCoreTerminationStatus::OPTIMAL);
            return true;
        }

        if (STATE.number_of_moves > 0) {
            return false;
        }

        if (m_model_ptr->is_feasible()) {
            /**
             * NOTE: If the current solution is feasible and there is no
             * improvable solution, the solution should be an optimum. It can
             * happen for decomp2 instance in MIPLIB 2017.
             */
            m_state_manager.set_termination_status(
                TabuSearchCoreTerminationStatus::OPTIMAL);
            for (const auto& variable_ptr :
                 m_model_ptr->reference().variable.variable_ptrs) {
                if (variable_ptr->is_objective_improvable()) {
                    m_state_manager.set_termination_status(
                        TabuSearchCoreTerminationStatus::NO_MOVE);
                    break;
                }
            }
            return true;
        } else {
            m_state_manager.set_termination_status(
                TabuSearchCoreTerminationStatus::NO_MOVE);
            return true;
        }

        return false;
    }

    /*************************************************************************/
    inline void initial_modification(void) {
        const auto& STATE = m_state_manager.state();

        std::vector<neighborhood::Move<T_Variable, T_Expression>*>
                            candidate_move_ptrs;
        std::vector<double> candidate_move_weights;

        TabuSearchCoreMoveEvaluator<T_Variable, T_Expression> move_evaluator(
            m_model_ptr, &(m_global_state_ptr->memory), m_option);

        for (int i = 0; i < m_option.tabu_search.number_of_initial_modification;
             i++) {
            m_model_ptr->neighborhood().update_moves(true, true, true);

            const auto& TRIAL_MOVE_PTRS =
                m_model_ptr->neighborhood().move_ptrs();
            const int TRIAL_MOVES_SIZE = TRIAL_MOVE_PTRS.size();

            candidate_move_ptrs.clear();
            candidate_move_weights.clear();

            for (int j = 0; j < TRIAL_MOVES_SIZE; j++) {
                const bool IS_PERMISSIBLE =
                    move_evaluator.compute_permissibility(*TRIAL_MOVE_PTRS[j],
                                                          0);
                if (!IS_PERMISSIBLE) {
                    continue;
                }

                if (TRIAL_MOVE_PTRS[j]->type ==
                    neighborhood::MoveType::Integer) {
                    const auto* VARIABLE_PTR =
                        TRIAL_MOVE_PTRS[j]->univariable.variable_ptr;
                    const T_Variable CURRENT_VALUE = VARIABLE_PTR->value();
                    const T_Variable TARGET_VALUE =
                        TRIAL_MOVE_PTRS[j]->univariable.target_value;

                    if (std::abs(CURRENT_VALUE - TARGET_VALUE) > 1) {
                        continue;
                    }
                }

                const double WEIGHT =
                    std::pow(1.0 / (move_evaluator.compute_minimum_update_count(
                                        *TRIAL_MOVE_PTRS[j]) +
                                    1.0),
                             2.0);

                candidate_move_ptrs.push_back(TRIAL_MOVE_PTRS[j]);
                candidate_move_weights.push_back(WEIGHT);
            }

            if (candidate_move_ptrs.empty()) {
                break;
            }

            std::discrete_distribution<> dist(candidate_move_weights.begin(),
                                              candidate_move_weights.end());

            const int SELECTED_INDEX = dist(m_mt19937);

            auto* selected_move_ptr = candidate_move_ptrs[SELECTED_INDEX];

            const auto& CURRENT_SOLUTION_SCORE = STATE.current_solution_score;
            const auto& EVALUATOR              = m_model_ptr->evaluator();

            const auto SELECTED_SOLUTION_SCORE =
                EVALUATOR.evaluate(*selected_move_ptr, CURRENT_SOLUTION_SCORE);

            neighborhood::Move<T_Variable, T_Expression> transition_move;
            auto* move_to_apply = selected_move_ptr;
            if (selected_move_ptr->is_binary_move) {
                transition_move = selected_move_ptr->create_binary_flip_move();
                move_to_apply   = &transition_move;
            } else if (selected_move_ptr->is_univariable_move) {
                transition_move =
                    selected_move_ptr->create_integer_transition_move();
                move_to_apply = &transition_move;
            } else if (selected_move_ptr->is_bivariable_move) {
                transition_move =
                    selected_move_ptr->create_bivariable_transition_move();
                move_to_apply = &transition_move;
            }

            this->update_memory(*move_to_apply);

            m_model_ptr->updater().update_fast(
                *move_to_apply, SELECTED_SOLUTION_SCORE.objective,
                SELECTED_SOLUTION_SCORE.is_feasible,
                m_option.neighborhood.improvability_screening_mode ==
                    option::improvability_screening_mode::Off);

            m_state_manager.update(move_to_apply, false,
                                   SELECTED_SOLUTION_SCORE, true);
        }
    }

    /*************************************************************************/
    inline void update_moves(utility::TimeKeeper* a_time_keeper_ptr) {
        const auto& STATE = m_state_manager.state();

        bool accept_all                    = true;
        bool accept_objective_improvable   = true;
        bool accept_feasibility_improvable = true;
        if (m_option.neighborhood.improvability_screening_mode ==
            option::improvability_screening_mode::Off) {
            const double START_TIME = a_time_keeper_ptr->clock();
            m_model_ptr->neighborhood().update_moves(
                accept_all,                   //
                accept_objective_improvable,  //
                accept_feasibility_improvable);
            const double END_TIME = a_time_keeper_ptr->clock();

            m_state_manager.update_move_update_statistics(
                m_model_ptr->neighborhood().number_of_updated_moves(),
                END_TIME - START_TIME);

            m_state_manager.set_number_of_moves(
                m_model_ptr->neighborhood().move_ptrs().size());
            return;
        }

        /**
         * If the option improvability_screening_mode is not Off, only
         * improvable moves will be generated.
         */
        if (STATE.iteration == 0) {
            m_model_ptr->updater().update_variable_objective_improvabilities();
        } else {
            m_model_ptr->updater().update_variable_objective_improvabilities(
                STATE.current_move.related_variable_ptrs_vector());
        }

        switch (m_option.neighborhood.improvability_screening_mode) {
            case option::improvability_screening_mode::Soft: {
                if (m_model_ptr->is_feasible()) {
                    accept_all                    = false;
                    accept_objective_improvable   = true;
                    accept_feasibility_improvable = false;
                } else {
                    m_model_ptr->updater()
                        .reset_variable_feasibility_improvabilities();

                    m_model_ptr->updater()
                        .update_variable_feasibility_improvabilities(
                            m_model_ptr->current_violative_constraint_ptrs());

                    accept_all                    = false;
                    accept_objective_improvable   = true;
                    accept_feasibility_improvable = true;
                }
                break;
            }
            case option::improvability_screening_mode::Aggressive: {
                if (m_model_ptr->is_feasible()) {
                    accept_all                    = false;
                    accept_objective_improvable   = true;
                    accept_feasibility_improvable = false;
                } else {
                    m_model_ptr->updater()
                        .reset_variable_feasibility_improvabilities();

                    m_model_ptr->updater()
                        .update_variable_feasibility_improvabilities(
                            m_model_ptr->current_violative_constraint_ptrs());

                    accept_all                    = false;
                    accept_objective_improvable   = false;
                    accept_feasibility_improvable = true;
                }
                break;
            }
            case option::improvability_screening_mode::Intensive: {
                if (m_model_ptr->is_feasible()) {
                    accept_all                    = false;
                    accept_objective_improvable   = true;
                    accept_feasibility_improvable = false;
                } else {
                    m_model_ptr->updater()
                        .reset_variable_feasibility_improvabilities();

                    if (STATE.iteration == 0) {
                        m_model_ptr->updater()
                            .update_variable_feasibility_improvabilities();
                    } else {
                        m_model_ptr->updater()
                            .update_variable_feasibility_improvabilities(
                                STATE.current_move.general
                                    .related_constraint_ptrs);
                    }

                    accept_all                    = false;
                    accept_objective_improvable   = false;
                    accept_feasibility_improvable = true;
                }
                break;
            }
            default: {
                throw std::logic_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "The specified improvability screening mode is "
                    "invalid."));
            }
        }

        const double START_TIME       = a_time_keeper_ptr->clock();
        const bool   IS_GLOBAL_SEARCH = (STATE.iteration == 0);
        m_model_ptr->neighborhood().update_moves(
            accept_all,                     //
            accept_objective_improvable,    //
            accept_feasibility_improvable,  //
            IS_GLOBAL_SEARCH);
        const double END_TIME = a_time_keeper_ptr->clock();

        m_state_manager.update_move_update_statistics(
            m_model_ptr->neighborhood().number_of_updated_moves(),
            END_TIME - START_TIME);

        m_state_manager.set_number_of_moves(
            m_model_ptr->neighborhood().move_ptrs().size());
    }

    /*************************************************************************/
    inline void curtail_moves(void) {
        m_state_manager.set_number_of_moves(static_cast<int>(
            floor(m_option.tabu_search.move_preserve_rate *
                  m_model_ptr->neighborhood().move_ptrs().size())));
    }

    /*************************************************************************/
    template <bool T_AllCoefficientsOne>
    inline solution::EvaluationScoreDiff evaluate_diff(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE)
        const noexcept {
        return m_model_ptr->evaluator()
            .template evaluate_diff<true, T_AllCoefficientsOne>(a_MOVE);
    }

    /*************************************************************************/
    template <bool T_AllCoefficientsOne>
    inline TabuSearchCoreMoveSelectionResult evaluate_and_select_move(
        const int                      a_NUMBER_OF_MOVES,
        const solution::SolutionScore& a_CURRENT_SOLUTION_SCORE,
        const uint16_t a_CACHE_ITERATION, const int a_DURATION,
        const std::vector<neighborhood::Move<T_Variable, T_Expression>*>&
            a_TRIAL_MOVE_PTRS,
        const TabuSearchCoreMoveEvaluator<T_Variable, T_Expression>&
            a_MOVE_EVALUATOR) {
        const auto& SOLUTION_EVALUATOR = m_model_ptr->evaluator();
        auto& evaluation_cache = m_model_ptr->neighborhood().evaluation_cache();
        const bool IS_CACHING  = evaluation_cache.is_enabled();

        const double CURRENT_GLOBAL_AUGMENTED_OBJECTIVE =
            a_CURRENT_SOLUTION_SCORE.global_augmented_objective;
        const double GLOBAL_INCUMBENT_OBJECTIVE =
            m_global_state_ptr->incumbent_holder
                .global_augmented_incumbent_objective();
        const double ASPIRATION_OBJECTIVE_LIMIT =
            m_option.tabu_search.is_enabled_ignore_tabu_if_global_incumbent
                ? (GLOBAL_INCUMBENT_OBJECTIVE -
                   CURRENT_GLOBAL_AUGMENTED_OBJECTIVE)
                : -constant::LARGE_VALUE_100;

        int64_t cache_hits      = 0;
        int64_t cache_misses    = 0;
        bool    has_permissible = false;

        TotalScoreReduction               best_total;
        GlobalAugmentedObjectiveReduction best_global;

        auto evaluate_move = [&](const int a_INDEX, int64_t& a_cache_hits,
                                 int64_t&             a_cache_misses,
                                 bool&                a_has_permissible,
                                 TotalScoreReduction& a_best_total,
                                 GlobalAugmentedObjectiveReduction&
                                     a_best_global) {
            const auto& MOVE       = *a_TRIAL_MOVE_PTRS[a_INDEX];
            const int   MOVE_INDEX = MOVE.move_index();

            solution::EvaluationScoreDiff diff;

            if (IS_CACHING && evaluation_cache.is_cachable(MOVE_INDEX)) {
                if (evaluation_cache.is_valid(MOVE_INDEX)) {
                    a_cache_hits++;
                    diff = evaluation_cache.difference(MOVE_INDEX);
                } else {
                    a_cache_misses++;
                    diff = this->template evaluate_diff<T_AllCoefficientsOne>(
                        MOVE);
                    evaluation_cache.set_difference(MOVE_INDEX, diff,
                                                    a_CACHE_ITERATION);
                }
            } else {
                diff = this->template evaluate_diff<T_AllCoefficientsOne>(MOVE);
            }

            const double DIFF_LOCAL_AUGMENTED_OBJECTIVE =
                diff.diff_local_augmented_objective;
            const double DIFF_GLOBAL_AUGMENTED_OBJECTIVE =
                diff.diff_global_augmented_objective;
            const bool IS_IMPROVABLE = diff.is_improvable();

            const double GLOBAL_THRESHOLD =
                std::min(a_best_global.objective, ASPIRATION_OBJECTIVE_LIMIT);

            if (DIFF_LOCAL_AUGMENTED_OBJECTIVE >= a_best_total.score &&
                DIFF_GLOBAL_AUGMENTED_OBJECTIVE >= GLOBAL_THRESHOLD) {
                return;
            }

            const bool CAN_IMPROVE_TOTAL =
                (DIFF_LOCAL_AUGMENTED_OBJECTIVE < a_best_total.score);

            if (CAN_IMPROVE_TOTAL) {
                const auto MOVE_SCORE =
                    a_MOVE_EVALUATOR.evaluate(MOVE, a_DURATION);

                if (MOVE_SCORE.is_permissible) {
                    a_has_permissible = true;
                }

                const double DIFF_TOTAL_SCORE =
                    DIFF_LOCAL_AUGMENTED_OBJECTIVE +
                    MOVE_SCORE.frequency_penalty +
                    MOVE_SCORE.lagrangian_penalty +
                    (!MOVE_SCORE.is_permissible ? constant::LARGE_VALUE_50
                                                : 0.0) +
                    (MOVE.is_special_neighborhood_move && !IS_IMPROVABLE
                         ? constant::LARGE_VALUE_100
                         : 0.0);

                if (DIFF_TOTAL_SCORE < a_best_total.score) {
                    a_best_total.score = DIFF_TOTAL_SCORE;
                    a_best_total.index = a_INDEX;
                }

                if (DIFF_GLOBAL_AUGMENTED_OBJECTIVE < GLOBAL_THRESHOLD) {
                    a_best_global.objective = DIFF_GLOBAL_AUGMENTED_OBJECTIVE;
                    a_best_global.index     = a_INDEX;
                    a_best_global.is_permissible = MOVE_SCORE.is_permissible;
                }
            } else {
                const bool IS_PERMISSIBLE =
                    a_MOVE_EVALUATOR.compute_permissibility(MOVE, a_DURATION);

                if (IS_PERMISSIBLE) {
                    a_has_permissible = true;
                }

                a_best_global.objective      = DIFF_GLOBAL_AUGMENTED_OBJECTIVE;
                a_best_global.index          = a_INDEX;
                a_best_global.is_permissible = IS_PERMISSIBLE;
            }
        };

#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp                                                                  \
    parallel for if (m_option.parallel                                       \
                         .is_enabled_move_evaluation_parallelization &&      \
                         a_NUMBER_OF_MOVES >= TabuSearchCoreConstant::       \
                                 MOVE_EVALUATION_PARALLELIZATION_THRESHOLD)  \
    schedule(static)                                                         \
    num_threads(m_option.parallel.number_of_threads_move_evaluation.value()) \
    reduction(+ : cache_hits, cache_misses) reduction(|| : has_permissible)  \
    reduction(min_total_score : best_total)                                  \
    reduction(min_global_objective : best_global)
        for (int i = 0; i < a_NUMBER_OF_MOVES; i++) {
            evaluate_move(i, cache_hits, cache_misses, has_permissible,
                          best_total, best_global);
        }
#elif defined(_OPENMP)
#pragma omp                                                             \
    parallel if (m_option.parallel                                      \
                     .is_enabled_move_evaluation_parallelization &&     \
                     a_NUMBER_OF_MOVES >= TabuSearchCoreConstant::      \
                             MOVE_EVALUATION_PARALLELIZATION_THRESHOLD) \
    num_threads(m_option.parallel.number_of_threads_move_evaluation.value())
        {
            int64_t                           local_cache_hits      = 0;
            int64_t                           local_cache_misses    = 0;
            bool                              local_has_permissible = false;
            TotalScoreReduction               local_best_total;
            GlobalAugmentedObjectiveReduction local_best_global;

#pragma omp for schedule(static) nowait
            for (int i = 0; i < a_NUMBER_OF_MOVES; i++) {
                evaluate_move(i, local_cache_hits, local_cache_misses,
                              local_has_permissible, local_best_total,
                              local_best_global);
            }

#pragma omp critical
            {
                cache_hits += local_cache_hits;
                cache_misses += local_cache_misses;
                has_permissible = has_permissible || local_has_permissible;
                if (local_best_total.score < best_total.score ||
                    (local_best_total.score == best_total.score &&
                     local_best_total.index < best_total.index)) {
                    best_total = local_best_total;
                }
                if (local_best_global.objective < best_global.objective ||
                    (local_best_global.objective == best_global.objective &&
                     local_best_global.index < best_global.index)) {
                    best_global = local_best_global;
                }
            }
        }
#else
        for (int i = 0; i < a_NUMBER_OF_MOVES; i++) {
            evaluate_move(i, cache_hits, cache_misses, has_permissible,
                          best_total, best_global);
        }
#endif

        const int BEST_TOTAL_INDEX =
            (best_total.index == std::numeric_limits<int>::max())
                ? 0
                : best_total.index;

        const int BEST_GLOBAL_INDEX =
            (best_global.index == std::numeric_limits<int>::max())
                ? 0
                : best_global.index;

        if (IS_CACHING) {
            evaluation_cache.record_cache_access(cache_hits, cache_misses);
        }

        const int64_t TOTAL_CACHE_ACCESSES = cache_hits + cache_misses;
        const double  CACHE_HIT_RATE =
            (IS_CACHING && TOTAL_CACHE_ACCESSES > 0)
                 ? (static_cast<double>(cache_hits) /
                   static_cast<double>(TOTAL_CACHE_ACCESSES))
                 : -1.0;

        const bool IS_GLOBAL_ASPIRATED =
            m_option.tabu_search.is_enabled_ignore_tabu_if_global_incumbent &&
            (CURRENT_GLOBAL_AUGMENTED_OBJECTIVE + best_global.objective +
                 constant::EPSILON <
             GLOBAL_INCUMBENT_OBJECTIVE);

        const int SELECTED_INDEX =
            IS_GLOBAL_ASPIRATED ? BEST_GLOBAL_INDEX : BEST_TOTAL_INDEX;
        const bool IS_ASPIRATED =
            IS_GLOBAL_ASPIRATED && !best_global.is_permissible;

        /**
         * Evaluate the selected move lazily to populate the full solution
         * score for state management.
         */
        const auto SELECTED_SOLUTION_SCORE =
            SOLUTION_EVALUATOR.template evaluate<false, T_AllCoefficientsOne,
                                                 solution::SolutionScore>(
                *a_TRIAL_MOVE_PTRS[SELECTED_INDEX], a_CURRENT_SOLUTION_SCORE);

        return TabuSearchCoreMoveSelectionResult{
            SELECTED_INDEX, IS_ASPIRATED, has_permissible, CACHE_HIT_RATE,
            SELECTED_SOLUTION_SCORE};
    }

    /*************************************************************************/
    inline void update_memory(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE) {
        const auto& STATE = m_state_manager.state();

        const int RANDOM_WIDTH =
            static_cast<int>(m_option.tabu_search.tabu_tenure_randomize_rate *
                             STATE.tabu_tenure);
        m_global_state_ptr->memory.update(a_MOVE,           //
                                          STATE.iteration,  //
                                          RANDOM_WIDTH,     //
                                          &m_mt19937);
    }

    /*************************************************************************/
    inline void update_chain_moves(void) {
        const auto& STATE = m_state_manager.state();

        auto get_first_alteration = [](const auto& a_MOVE)
            -> std::pair<
                const model_component::Variable<T_Variable, T_Expression>*,
                T_Variable> {
            if (a_MOVE.is_univariable_move) {
                return {a_MOVE.univariable.variable_ptr,
                        a_MOVE.univariable.target_value};
            } else if (a_MOVE.is_bivariable_move) {
                return {a_MOVE.bivariable.alterations[0].first,
                        a_MOVE.bivariable.alterations[0].second};
            } else if (!a_MOVE.general.alterations.empty()) {
                return {a_MOVE.general.alterations.front().first,
                        a_MOVE.general.alterations.front().second};
            }
            return {nullptr, 0};
        };

        const bool IS_BINARY_PAIR =
            (STATE.previous_move.type == neighborhood::MoveType::Binary &&
             STATE.current_move.type == neighborhood::MoveType::Binary &&
             get_first_alteration(STATE.previous_move).second !=
                 get_first_alteration(STATE.current_move).second);

        const bool IS_CHAIN_PAIR =
            (STATE.previous_move.type == neighborhood::MoveType::Chain &&
             STATE.current_move.type == neighborhood::MoveType::Chain);

        const bool IS_TWO_FLIP_PAIR =
            (STATE.previous_move.type == neighborhood::MoveType::TwoFlip &&
             STATE.current_move.type == neighborhood::MoveType::TwoFlip);

        if (!IS_BINARY_PAIR && !IS_CHAIN_PAIR && !IS_TWO_FLIP_PAIR) {
            return;
        }

        const auto PREVIOUS_FIRST = get_first_alteration(STATE.previous_move);
        const auto CURRENT_FIRST  = get_first_alteration(STATE.current_move);
        if (PREVIOUS_FIRST.first == nullptr || CURRENT_FIRST.first == nullptr) {
            return;
        }

        const auto THRESHOLD = static_cast<float>(
            m_option.neighborhood.chain_move_overlap_rate_threshold);

        const bool FIRST_IS_PREVIOUS = PREVIOUS_FIRST.first->global_index() <
                                       CURRENT_FIRST.first->global_index();

        const auto& FIRST_MOVE =
            FIRST_IS_PREVIOUS ? STATE.previous_move : STATE.current_move;
        const auto& SECOND_MOVE =
            FIRST_IS_PREVIOUS ? STATE.current_move : STATE.previous_move;

        if (auto chain_move = neighborhood::try_create_chain_move(
                FIRST_MOVE, SECOND_MOVE, THRESHOLD)) {
            auto back_chain_move = *chain_move;
            if (back_chain_move.is_bivariable_move) {
                back_chain_move.bivariable.alterations[0].second =
                    1 - back_chain_move.bivariable.alterations[0].second;
                back_chain_move.bivariable.alterations[1].second =
                    1 - back_chain_move.bivariable.alterations[1].second;
            } else {
                for (auto&& alteration : back_chain_move.general.alterations) {
                    alteration.second = 1 - alteration.second;
                }
            }
            back_chain_move.setup_hash();
            m_model_ptr->neighborhood().chain().register_move(
                std::move(*chain_move));
            m_model_ptr->neighborhood().chain().register_move(
                std::move(back_chain_move));
        }
    }

    /*************************************************************************/
    inline void print_table_header(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        utility::print(
            "---------+-------+----------------+----------------------+--------"
            "--------------",
            true);
        utility::print(
            "Iteration| Moves |  Selected Move |   Current Solution   |"
            "  Incumbent Solution ",
            true);
        utility::print(
            "         |       |   Vars Constrs |   Objective (Viol.)  | "
            "  Objective (Viol.)  ",
            true);
        utility::print(
            "---------+-------+----------------+----------------------+--------"
            "--------------",
            true);
    }
    /*************************************************************************/
    inline void print_table_initial(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        const auto& STATE = m_state_manager.state();
        const auto  SIGN  = m_model_ptr->sign();

        const auto& CURRENT_SOLUTION_SCORE = STATE.current_solution_score;
        const auto& INCUMBENT_SOLUTION_SCORE =
            m_global_state_ptr->incumbent_holder
                .global_augmented_incumbent_score();

        std::string color_current_feasible_begin   = "";
        std::string color_current_feasible_end     = "";
        std::string color_incumbent_feasible_begin = "";
        std::string color_incumbent_feasible_end   = "";

        if (utility::is_styling_enabled()) {
            if (CURRENT_SOLUTION_SCORE.is_feasible) {
                color_current_feasible_begin = constant::CYAN;
                color_current_feasible_end   = constant::NO_COLOR;
            }

            if (INCUMBENT_SOLUTION_SCORE.is_feasible) {
                color_incumbent_feasible_begin = constant::CYAN;
                color_incumbent_feasible_end   = constant::NO_COLOR;
            }
        }

        std::printf(
            " INITIAL |     - |      -       - | %9.2e %s(%8.2e)%s | %9.2e "
            "%s(%8.2e)%s\n",
            CURRENT_SOLUTION_SCORE.objective * SIGN,
            color_current_feasible_begin.c_str(),
            CURRENT_SOLUTION_SCORE.is_feasible
                ? 0.0
                : CURRENT_SOLUTION_SCORE.total_violation,  //
            color_current_feasible_end.c_str(),
            INCUMBENT_SOLUTION_SCORE.objective * SIGN,
            color_incumbent_feasible_begin.c_str(),
            std::max(INCUMBENT_SOLUTION_SCORE.total_violation, 0.0),
            color_incumbent_feasible_end.c_str());
    }

    /*************************************************************************/
    inline void print_table_body(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        const auto& STATE = m_state_manager.state();
        const auto  SIGN  = m_model_ptr->sign();

        const auto& CURRENT_SOLUTION_SCORE = STATE.current_solution_score;
        const auto& INCUMBENT_SOLUTION_SCORE =
            m_global_state_ptr->incumbent_holder
                .global_augmented_incumbent_score();

        char mark_current                    = ' ';
        char mark_global_augmented_incumbent = ' ';

        if (STATE.update_status &  //
            solution::IncumbentHolderConstant::
                STATUS_FEASIBLE_INCUMBENT_UPDATE) {
            mark_current                    = '*';
            mark_global_augmented_incumbent = '*';
        } else if (STATE.update_status &  //
                   solution::IncumbentHolderConstant::
                       STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE) {
            mark_current                    = '#';
            mark_global_augmented_incumbent = '#';
            if (STATE.is_aspirated) {
                mark_current                    = '@';
                mark_global_augmented_incumbent = '@';
            }
        } else if (STATE.update_status &  //
                   solution::IncumbentHolderConstant::
                       STATUS_LOCAL_AUGMENTED_INCUMBENT_UPDATE) {
            mark_current = '!';
        }

        std::string color_current_feasible_begin   = "";
        std::string color_current_feasible_end     = "";
        std::string color_incumbent_feasible_begin = "";
        std::string color_incumbent_feasible_end   = "";
        std::string color_incumbent_update_begin   = "";
        std::string color_incumbent_update_end     = "";

        if (utility::is_styling_enabled()) {
            if (CURRENT_SOLUTION_SCORE.is_feasible) {
                color_current_feasible_begin = constant::CYAN;
                color_current_feasible_end   = constant::NO_COLOR;
            }

            if (INCUMBENT_SOLUTION_SCORE.is_feasible) {
                color_incumbent_feasible_begin = constant::CYAN;
                color_incumbent_feasible_end   = constant::NO_COLOR;
            }

            if (STATE.update_status &  //
                solution::IncumbentHolderConstant::
                    STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE) {
                color_current_feasible_begin = constant::YELLOW;
                color_current_feasible_end   = constant::NO_COLOR;

                color_incumbent_feasible_begin = constant::YELLOW;
                color_incumbent_feasible_end   = constant::NO_COLOR;

                color_incumbent_update_begin = constant::YELLOW;
                color_incumbent_update_end   = constant::NO_COLOR;
            }
        }

        int number_of_variables   = 0;
        int number_of_constraints = 0;

        if (STATE.current_move.is_univariable_move) {
            number_of_variables = 1;
            if (STATE.current_move.univariable.variable_ptr != nullptr) {
                number_of_constraints = static_cast<int>(
                    STATE.current_move.univariable.variable_ptr
                        ->related_constraint_ptrs()
                        .size());
            }
        } else if (STATE.current_move.is_bivariable_move) {
            number_of_variables   = 2;
            number_of_constraints = static_cast<int>(
                STATE.current_move.general.related_constraint_ptrs.size());
        } else {
            number_of_variables =
                static_cast<int>(STATE.current_move.general.alterations.size());
            number_of_constraints = static_cast<int>(
                STATE.current_move.general.related_constraint_ptrs.size());
        }

        std::printf(  //
            "%s |%s |  %s   %s |%s%c%9.2e%s %s(%8.2e)%s |%s%c%9.2e%s "
            "%s(%8.2e)%s\n",
            utility::int_format(STATE.iteration, 8).c_str(),
            utility::int_format(STATE.number_of_all_neighborhoods, 6).c_str(),
            utility::int_format(number_of_variables, 5).c_str(),
            utility::int_format(number_of_constraints, 5).c_str(),
            color_incumbent_update_begin.c_str(), mark_current,  //
            CURRENT_SOLUTION_SCORE.objective * SIGN,
            color_incumbent_update_end.c_str(),
            color_current_feasible_begin.c_str(),
            CURRENT_SOLUTION_SCORE.is_feasible
                ? 0.0
                : CURRENT_SOLUTION_SCORE.total_violation,
            color_current_feasible_end.c_str(),  //
            color_incumbent_update_begin.c_str(),
            mark_global_augmented_incumbent,
            INCUMBENT_SOLUTION_SCORE.objective * SIGN,
            color_incumbent_update_end.c_str(),
            color_incumbent_feasible_begin.c_str(),
            std::max(INCUMBENT_SOLUTION_SCORE.total_violation, 0.0),
            color_incumbent_feasible_end.c_str());
    }
    /*************************************************************************/
    inline void print_table_footer(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT) {
            return;
        }

        utility::print(
            "---------+-------+----------------+----------------------+--------"
            "--------------");
        utility::print_info(  //
            " -- *: Feasible incumbent solution was updated.", true);
        utility::print_info(  //
            " -- #: Global incumbent solution was updated.", true);
        utility::print_info(  //
            " -- @: Global incumbent solution was updated by aspiration "
            "criteria.",
            true);
        utility::print_info(  //
            " -- !: Local incumbent solution was updated.", true);
        utility::print_single_line(true);
    }

   public:
    /*************************************************************************/
    TabuSearchCore(void) {
        this->initialize();
    }

    /*************************************************************************/
    TabuSearchCore(
        model::Model<T_Variable, T_Expression>*     a_model_ptr,
        GlobalState<T_Variable, T_Expression>*      a_global_state_ptr,
        const std::optional<std::function<bool()>>& a_CHECK_INTERRUPT) {
        this->initialize();
        m_model_ptr        = a_model_ptr;
        m_global_state_ptr = a_global_state_ptr;
        m_check_interrupt  = a_CHECK_INTERRUPT;
    }

    /*************************************************************************/
    TabuSearchCore(
        model::Model<T_Variable, T_Expression>* a_model_ptr,             //
        GlobalState<T_Variable, T_Expression>*  a_global_state_ptr,      //
        const solution::SparseSolution<T_Variable, T_Expression>&        //
                                                    a_INITIAL_SOLUTION,  //
        const std::optional<std::function<bool()>>& a_CHECK_INTERRUPT,   //
        const option::Option&                       a_OPTION) {
        this->setup(a_model_ptr,         //
                    a_global_state_ptr,  //
                    a_INITIAL_SOLUTION,  //
                    a_CHECK_INTERRUPT,   //
                    a_OPTION);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr        = nullptr;
        m_global_state_ptr = nullptr;

        m_initial_solution.initialize();
        m_check_interrupt.reset();
        m_option.initialize();

        m_feasible_solutions.clear();
        m_incumbent_solutions.clear();

        m_state_manager.initialize();
        m_result.initialize();
        m_mt19937.seed(0);
    }

    /*************************************************************************/
    inline void reset(const solution::SparseSolution<T_Variable, T_Expression>&
                                            a_INITIAL_SOLUTION,
                      const option::Option& a_OPTION) {
        m_initial_solution = a_INITIAL_SOLUTION;
        m_option           = a_OPTION;

        m_feasible_solutions.clear();
        m_incumbent_solutions.clear();

        m_state_manager.initialize();
        m_result.initialize();
        m_mt19937.seed(0);
    }

    /*************************************************************************/
    inline void setup(                                                   //
        model::Model<T_Variable, T_Expression>* a_model_ptr,             //
        GlobalState<T_Variable, T_Expression>*  a_global_state_ptr,      //
        const solution::SparseSolution<T_Variable, T_Expression>&        //
                                                    a_INITIAL_SOLUTION,  //
        const std::optional<std::function<bool()>>& a_CHECK_INTERRUPT,   //
        const option::Option&                       a_OPTION) {
        m_model_ptr        = a_model_ptr;
        m_global_state_ptr = a_global_state_ptr;
        m_check_interrupt  = a_CHECK_INTERRUPT;
        this->reset(a_INITIAL_SOLUTION, a_OPTION);
    }

    /*************************************************************************/
    inline void run(const double a_TIME_OFFSET = 0.0) {
        /**
         * Start to measure computational time.
         */
        utility::TimeKeeper time_keeper;
        time_keeper.set_start_time();

        const auto& STATE = m_state_manager.state();

        /**
         * Preprocess.
         */
        PROFILE("preprocess") {
            this->preprocess();
        }

        /**
         * Prepare a move evaluator.
         */
        TabuSearchCoreMoveEvaluator<T_Variable, T_Expression> move_evaluator(
            m_model_ptr, &(m_global_state_ptr->memory), m_option);

        /**
         * Prepare an step size adjuster for integer moves.
         */
        IntegerStepSizeAdjuster integer_step_size_adjuster(m_model_ptr,
                                                           m_option);

        /**
         * Print the header of optimization progress table and print the initial
         * solution status.
         */
        utility::print_single_line(m_option.output.verbose >=
                                   option::verbose::Outer);
        utility::print_message(
            "Tabu search starts.",
            m_option.output.verbose >= option::verbose::Outer);

        this->print_table_header(m_option.output.verbose >=
                                 option::verbose::Inner);
        this->print_table_initial(m_option.output.verbose >=
                                  option::verbose::Inner);

        /**
         * Iterations start.
         */
        m_state_manager.reset_iteration();
        m_model_ptr->neighborhood().reset_cache();
        uint16_t cache_iteration = 1;

        PROFILE("iterations") {
            while (true) {
                if (cache_iteration >= 60000) {
                    m_model_ptr->neighborhood().reset_cache();
                    cache_iteration = 1;
                }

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

                /**
                 * Terminate the loop if the iteration is over.
                 */
                if (this->satisfy_iteration_over_terminate_condition()) {
                    break;
                }

                /**
                 * Terminate the loop if the objective value of the feasible
                 * incumbent reaches the target value.
                 */
                if (this->satisfy_reach_target_terminate_condition()) {
                    break;
                }

                /**
                 * Terminate the loop if "early stop" condition is satisfied.
                 */
                if (this->satisfy_early_stop_terminate_condition()) {
                    break;
                }

                /**
                 * Update the moves.
                 */
                PROFILE("update_moves") {
                    this->update_moves(&time_keeper);
                }

                /**
                 * Shuffle the moves.
                 */
                PROFILE("shuffle_and_curtail") {
                    if (m_option.tabu_search.is_enabled_shuffle) {
                        m_model_ptr->neighborhood().shuffle_moves(&m_mt19937);
                    }

                    /**
                     * Curtail moves (optional).
                     */
                    if (m_option.tabu_search.is_enabled_move_curtail) {
                        this->curtail_moves();
                    }
                }

                /**
                 * Terminate the loop if the optimal solution is found or there
                 * are no improving moves.
                 */
                if (this->satisfy_optimal_or_no_move_terminate_condition()) {
                    break;
                }

                /**
                 * Evaluate the moves and select the best move for the next
                 * solution.
                 */
                const auto& TRIAL_MOVE_PTRS =
                    m_model_ptr->neighborhood().move_ptrs();

                const double START_TIME = time_keeper.clock();

                const auto  NUMBER_OF_MOVES = STATE.number_of_moves;
                const auto& CURRENT_SOLUTION_SCORE =
                    STATE.current_solution_score;
                const auto ITERATION   = STATE.iteration;
                const auto TABU_TENURE = STATE.tabu_tenure;
                const auto DURATION    = ITERATION - TABU_TENURE;

                move_evaluator.update_iteration_coefficient(ITERATION);

                TabuSearchCoreMoveSelectionResult selection_result;
                PROFILE("evaluate_moves") {
                    if (m_model_ptr->is_all_one_constraint_coefficients()) {
                        selection_result = this->evaluate_and_select_move<true>(
                            NUMBER_OF_MOVES, CURRENT_SOLUTION_SCORE,
                            cache_iteration, DURATION, TRIAL_MOVE_PTRS,
                            move_evaluator);
                    } else {
                        selection_result =
                            this->evaluate_and_select_move<false>(
                                NUMBER_OF_MOVES, CURRENT_SOLUTION_SCORE,
                                cache_iteration, DURATION, TRIAL_MOVE_PTRS,
                                move_evaluator);
                    }
                }

                const double END_TIME = time_keeper.clock();

                m_state_manager.update_move_evaluation_statistics(
                    NUMBER_OF_MOVES, END_TIME - START_TIME);
                m_state_manager.update_cache_hit_rate(
                    selection_result.cache_hit_rate);

                const auto SELECTED_INDEX =
                    selection_result.selected_move_index;
                const auto IS_ASPIRATED = selection_result.is_aspirated;
                auto       selected_solution_score =
                    selection_result.selected_solution_score;

                /**
                 * Update the model and state by the selected move.
                 */
                auto* selected_move_ptr = TRIAL_MOVE_PTRS[SELECTED_INDEX];

                PROFILE("select_and_update") {
                    /**
                     * If the selected move updates the global incumbent
                     * solution and its type is "Integer", adjust the step size
                     * to obtain better solution.
                     */
                    PROFILE("adjust_step_size") {
                        if (m_option.neighborhood
                                .is_enabled_integer_step_size_adjuster &&
                            selected_move_ptr->type ==
                                neighborhood::MoveType::Integer &&
                            selected_solution_score.global_augmented_objective <
                                m_global_state_ptr->incumbent_holder
                                    .global_augmented_incumbent_objective()) {
                            integer_step_size_adjuster.adjust(
                                selected_move_ptr, CURRENT_SOLUTION_SCORE);
                            selected_solution_score =
                                m_model_ptr->evaluator().evaluate_multi(
                                    *selected_move_ptr, CURRENT_SOLUTION_SCORE);
                        }
                    }

                    /**
                     * Create transition move if the selected move is a binary
                     * move or an integer move (ensures immutability of binary
                     * moves in the pool and general representation for
                     * updater).
                     */
                    neighborhood::Move<T_Variable, T_Expression>
                          transition_move;
                    auto* move_to_apply = selected_move_ptr;
                    PROFILE("create_transition_move") {
                        if (selected_move_ptr->is_binary_move) {
                            transition_move =
                                selected_move_ptr->create_binary_flip_move();
                            move_to_apply = &transition_move;
                        } else if (selected_move_ptr->is_univariable_move) {
                            transition_move =
                                selected_move_ptr
                                    ->create_integer_transition_move();
                            move_to_apply = &transition_move;
                        } else if (selected_move_ptr->is_bivariable_move) {
                            transition_move =
                                selected_move_ptr
                                    ->create_bivariable_transition_move();
                            move_to_apply = &transition_move;
                        }
                    }

                    /**
                     * Update the memory.
                     */
                    PROFILE("update_memory") {
                        this->update_memory(*move_to_apply);
                    }

                    /**
                     * Update the model.
                     */
                    PROFILE("update_model") {
                        m_model_ptr->updater().update_fast(
                            *move_to_apply, selected_solution_score.objective,
                            selected_solution_score.is_feasible,
                            m_option.neighborhood
                                    .improvability_screening_mode ==
                                option::improvability_screening_mode::Off);
                    }

                    /**
                     * Invalidate the cache.
                     */
                    PROFILE("invalidate_cache") {
                        if (m_option.evaluation_cache.is_enabled) {
                            m_model_ptr->neighborhood().invalidate_cache(
                                *move_to_apply,
                                static_cast<uint16_t>(cache_iteration + 1));
                        }
                    }

                    /**
                     * Update the state.
                     */
                    PROFILE("update_state") {
                        m_state_manager.update(
                            move_to_apply,            //
                            IS_ASPIRATED,             //
                            selected_solution_score,  //
                            selection_result.has_permissible);
                    }

                    cache_iteration++;

                    /**
                     * To avoid cycling, each special neighborhood can be used
                     * only once in one tabu search loop.
                     */
                    if (selected_move_ptr->is_special_neighborhood_move) {
                        selected_move_ptr->is_available = false;
                    }

                    /**
                     * Update the stored chain moves.
                     */
                    PROFILE("update_chain_moves") {
                        if (STATE.iteration > 0 &&
                            m_option.neighborhood.is_enabled_chain_move) {
                            this->update_chain_moves();
                        }
                    }
                }

                /**
                 * Store the current feasible solution.
                 */
                PROFILE("store_feasible_solution") {
                    if (m_option.output.is_enabled_store_feasible_solutions &&
                        STATE.current_solution_score.is_feasible) {
                        m_model_ptr->updater()
                            .update_dependent_variables_and_disabled_constraints();
                        m_feasible_solutions.push_back(
                            m_model_ptr->state_exporter()
                                .export_sparse_solution());
                    }
                }

                /**
                 * Print the optimization progress.
                 */
                PROFILE("print_progress") {
                    if ((STATE.iteration % m_option.tabu_search.log_interval) ==
                            0 ||
                        STATE.update_status > 0) {
                        this->print_table_body(m_option.output.verbose >=
                                               option::verbose::Inner);
                    }
                }

                PROFILE("next_iteration") {
                    m_state_manager.next_iteration();
                }
            }
        }

        /**
         * Print the footer of the optimization progress table.
         */
        this->print_table_footer(m_option.output.verbose >=
                                 option::verbose::Inner);

        /**
         * Store the incumbent solution.
         */
        if (STATE.total_update_status &  //
            solution::IncumbentHolderConstant::
                STATUS_GLOBAL_AUGMENTED_INCUMBENT_UPDATE) {
            m_incumbent_solutions.push_back(
                m_global_state_ptr->incumbent_holder
                    .global_augmented_incumbent_sparse_solution());
        }
        /**
         * Postprocess.
         */
        m_state_manager.set_elapsed_time(time_keeper.clock());
        PROFILE("postprocess") {
            this->postprocess();
        }
    }

    /*************************************************************************/
    inline const std::vector<
        solution::SparseSolution<T_Variable, T_Expression>>&
    feasible_solutions(void) const {
        return m_feasible_solutions;
    }

    /*************************************************************************/
    inline const std::vector<
        solution::SparseSolution<T_Variable, T_Expression>>&
    incumbent_solutions(void) const {
        return m_incumbent_solutions;
    }

    /*************************************************************************/
    inline bool check_interrupt(void) const {
        return m_check_interrupt.has_value() && m_check_interrupt.value()();
    }

    /*************************************************************************/
    inline const TabuSearchCoreResult& result(void) const {
        return m_result;
    }
};
}  // namespace printemps::solver::tabu_search::core
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

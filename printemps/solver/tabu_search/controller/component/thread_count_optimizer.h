/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_THREAD_COUNT_OPTIMIZER_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_THREAD_COUNT_OPTIMIZER_H__

namespace printemps::solver::tabu_search::controller::component {
/*****************************************************************************/
struct ThreadCountState {
    bool   is_enabled_move_evaluation_parallelization;
    int    number_of_threads_move_evaluation;
    long   total_number_of_threads_move_evaluation;
    double averaged_number_of_threads_move_evaluation;
    int    max_number_of_threads_move_evaluation;

    /*************************************************************************/
    ThreadCountState(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->is_enabled_move_evaluation_parallelization = false;
        this->number_of_threads_move_evaluation          = 1;
        this->total_number_of_threads_move_evaluation    = 0;
        this->averaged_number_of_threads_move_evaluation = 0.0;
        this->max_number_of_threads_move_evaluation      = 1;
    }
};

/*****************************************************************************/
class ThreadCountOptimizer {
   private:
    option::Option              m_option;
    utility::ucb1::Learner<int> m_learner;

   public:
    /*************************************************************************/
    ThreadCountOptimizer(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_option.initialize();
        m_learner.initialize();
    }

    /*************************************************************************/
    inline void setup(const option::Option& a_OPTION,
                      ThreadCountState*     a_state_ptr) {
        this->initialize();
        m_option = a_OPTION;
        a_state_ptr->initialize();

#ifdef _OPENMP
        a_state_ptr->max_number_of_threads_move_evaluation =
            m_option.parallel.number_of_threads_move_evaluation;
#pragma omp parallel
        {
#pragma omp single
            {
                const int MAX_THREADS = omp_get_max_threads();
                if (a_state_ptr->max_number_of_threads_move_evaluation <= 0) {
                    a_state_ptr->max_number_of_threads_move_evaluation =
                        MAX_THREADS;
                } else {
                    a_state_ptr->max_number_of_threads_move_evaluation =
                        std::min(
                            a_state_ptr->max_number_of_threads_move_evaluation,
                            MAX_THREADS);
                }
            }
        }

        if (m_option.parallel.is_enabled_move_evaluation_parallelization &&
            m_option.parallel.is_enabled_thread_count_optimization) {
            std::vector<int> thread_patterns;

            int number_of_threads_move_evaluation = 1;
            while (number_of_threads_move_evaluation <
                   a_state_ptr->max_number_of_threads_move_evaluation) {
                thread_patterns.push_back(number_of_threads_move_evaluation);
                number_of_threads_move_evaluation <<= 1;
            }
            thread_patterns.push_back(
                a_state_ptr->max_number_of_threads_move_evaluation);

            std::vector<utility::ucb1::Action<int>> actions;
            for (const auto threads : thread_patterns) {
                actions.push_back(threads);
            }
            m_learner.setup(
                actions,
                m_option.parallel.thread_count_optimization_decay_factor);

            a_state_ptr->number_of_threads_move_evaluation =
                m_learner.best_action().body;
        } else {
            if (m_option.parallel.is_enabled_move_evaluation_parallelization) {
                a_state_ptr->number_of_threads_move_evaluation =
                    a_state_ptr->max_number_of_threads_move_evaluation;
            } else {
                a_state_ptr->number_of_threads_move_evaluation = 1;
            }
        }
#else
        a_state_ptr->number_of_threads_move_evaluation = 1;
#endif

        a_state_ptr->is_enabled_move_evaluation_parallelization =
            a_state_ptr->number_of_threads_move_evaluation > 1;
    }

    /*************************************************************************/
    inline void apply_to_option(const ThreadCountState& a_STATE,
                                option::Option*         a_option_ptr) const {
        a_option_ptr->parallel.is_enabled_move_evaluation_parallelization =
            a_STATE.is_enabled_move_evaluation_parallelization;
        a_option_ptr->parallel.number_of_threads_move_evaluation =
            a_STATE.number_of_threads_move_evaluation;
    }

    /*************************************************************************/
    inline void update(const tabu_search::core::TabuSearchCoreResult& a_RESULT,
                       const int a_ITERATION, ThreadCountState* a_state_ptr) {
#ifdef _OPENMP
        this->learn(a_RESULT);
#else
        (void)a_RESULT;
#endif
        this->update_parallelization(a_ITERATION, a_state_ptr);
    }

    /*************************************************************************/
    inline void learn(const tabu_search::core::TabuSearchCoreResult& a_RESULT) {
        if (m_option.parallel.is_enabled_move_evaluation_parallelization &&
            m_option.parallel.is_enabled_thread_count_optimization) {
            const double SCORE =
                a_RESULT.number_of_evaluated_moves /
                std::max(constant::EPSILON_10,
                         a_RESULT.elapsed_time_for_move_update +
                             a_RESULT.elapsed_time_for_move_evaluation);
            m_learner.learn(SCORE);
        }
    }

    /*************************************************************************/
    inline void update_parallelization(const int         a_ITERATION,
                                       ThreadCountState* a_state_ptr) {
        a_state_ptr->total_number_of_threads_move_evaluation +=
            a_state_ptr->number_of_threads_move_evaluation;

        a_state_ptr->averaged_number_of_threads_move_evaluation =
            a_state_ptr->total_number_of_threads_move_evaluation /
            static_cast<double>(a_ITERATION + 1);

#ifdef _OPENMP
        if (m_option.parallel.is_enabled_move_evaluation_parallelization &&
            m_option.parallel.is_enabled_thread_count_optimization) {
            auto& best_action = m_learner.best_action();
            a_state_ptr->number_of_threads_move_evaluation = best_action.body;
        } else {
            if (m_option.parallel.is_enabled_move_evaluation_parallelization) {
                a_state_ptr->number_of_threads_move_evaluation =
                    a_state_ptr->max_number_of_threads_move_evaluation;
            } else {
                a_state_ptr->number_of_threads_move_evaluation = 1;
            }
        }
#else
        a_state_ptr->number_of_threads_move_evaluation = 1;
#endif

        a_state_ptr->is_enabled_move_evaluation_parallelization =
            a_state_ptr->number_of_threads_move_evaluation > 1;
    }

    /*************************************************************************/
    inline const utility::ucb1::Learner<int>& learner(void) const {
        return m_learner;
    }
};
}  // namespace printemps::solver::tabu_search::controller::component
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

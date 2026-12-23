/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_TABU_SEARCH_CONTROLLER_STATE_MANAGER_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_TABU_SEARCH_CONTROLLER_STATE_MANAGER_H__

namespace printemps::solver::tabu_search::controller {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class TabuSearchControllerStateManager {
   private:
    TabuSearchControllerState<T_Variable, T_Expression> m_state;
    option::Option                                      m_option;

    component::Observer<T_Variable, T_Expression>         m_observer;
    component::StrategySelector<T_Variable, T_Expression> m_strategy_selector;
    component::PenaltyAdjuster<T_Variable, T_Expression>  m_penalty_adjuster;
    component::RestartHandler<T_Variable, T_Expression>   m_restart_handler;
    component::OptionAdjuster<T_Variable, T_Expression>   m_option_adjuster;
    component::NeighborhoodHandler<T_Variable, T_Expression>
                                    m_neighborhood_handler;
    component::ThreadCountOptimizer m_thread_count_optimizer;

   public:
    /*************************************************************************/
    TabuSearchControllerStateManager(
        model::Model<T_Variable, T_Expression>* a_model_ptr,         //
        GlobalState<T_Variable, T_Expression>*  a_global_state_ptr,  //
        const option::Option&                   a_OPTION) {
        this->setup(a_model_ptr, a_global_state_ptr, a_OPTION);
    }

    /*************************************************************************/
    TabuSearchControllerStateManager(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_state.initialize();
        m_option.initialize();

        m_observer.initialize();
        m_strategy_selector.initialize();
        m_penalty_adjuster.initialize();
        m_restart_handler.initialize();
        m_option_adjuster.initialize();
        m_neighborhood_handler.initialize();
        m_thread_count_optimizer.initialize();
    }

    /*************************************************************************/
    inline void setup(
        model::Model<T_Variable, T_Expression>* a_model_ptr,         //
        GlobalState<T_Variable, T_Expression>*  a_global_state_ptr,  //
        const option::Option&                   a_OPTION) {
        this->initialize();
        m_option = a_OPTION;

        m_observer.setup(a_global_state_ptr, a_OPTION, &m_state.observation);
        m_strategy_selector.setup(a_global_state_ptr, a_OPTION,
                                  &m_state.strategy);
        m_penalty_adjuster.setup(a_model_ptr, a_global_state_ptr, a_OPTION,
                                 &m_state.penalty);
        m_restart_handler.setup(a_global_state_ptr, &m_state.restart);
        m_option_adjuster.setup(a_model_ptr, a_global_state_ptr, a_OPTION,
                                &m_state.option);
        m_neighborhood_handler.setup(a_model_ptr, a_OPTION,
                                     &m_state.neighborhood);
        m_thread_count_optimizer.setup(a_OPTION, &m_state.thread_count);
    }

    /*************************************************************************/
    inline option::Option create_option(void) const {
        option::Option option = m_option;
        m_thread_count_optimizer.apply_to_option(m_state.thread_count, &option);
        m_option_adjuster.apply_to_option(m_state.option, m_state.iteration,
                                          &option);
        return option;
    }

    /*************************************************************************/
    inline void update(const tabu_search::core::TabuSearchCoreResult& a_RESULT,
                       std::mt19937* a_mt19937_ptr) {
        /**
         * Phase 1: Observe the result of the last tabu search loop.
         */
        m_observer.update(a_RESULT, m_state.tabu_search_elapsed_time,
                          m_state.restart.current_solution,
                          m_state.restart.global_augmented_incumbent_solution,
                          m_state.penalty.iteration_after_relaxation,
                          &m_state.observation);

        const auto PREVIOUS_SEARCH_MODE = m_state.strategy.search_mode;

        PROFILE("keep_previous_solution") {
            m_restart_handler.update_reference_solutions(
                m_state.observation, PREVIOUS_SEARCH_MODE, &m_state.restart);
        }

        /**
         * Phase 2: Select the strategy for the next loop.
         */
        PROFILE("update_restart_mode") {
            m_state.strategy = m_strategy_selector.select(
                m_state.observation, m_state.restart.restart_count,
                PREVIOUS_SEARCH_MODE);
        }

        /**
         * Phase 3: Apply the selected strategy and observation to each
         * component.
         */
        PROFILE("update_penalty_coefficients") {
            m_penalty_adjuster.update(
                m_state.strategy, m_state.observation,
                m_state.restart.employing_local_solution_count_after_relaxation,
                m_state.restart
                    .employing_global_solution_count_after_relaxation,
                m_state.restart
                    .employing_previous_solution_count_after_relaxation,
                &m_state.penalty);
        }

        m_option_adjuster.update(m_state.observation, m_state.strategy,
                                 m_state.penalty.relaxation_count,
                                 a_mt19937_ptr, &m_state.option);

        m_neighborhood_handler.update(m_state.observation, a_mt19937_ptr,
                                      &m_state.neighborhood);

        PROFILE("update_current_solution") {
            m_restart_handler.update_current_solution(m_state.strategy,
                                                      &m_state.restart);
        }

        PROFILE("update_relaxation_status") {
            m_penalty_adjuster.update_relaxation_status(
                m_state.strategy, m_state.observation, &m_state.penalty);
        }

        PROFILE("update_parallelization") {
            m_thread_count_optimizer.update(
                m_state.observation.tabu_search_result, m_state.iteration,
                &m_state.thread_count);
        }
    }

    /*************************************************************************/
    inline void set_total_elapsed_time(const double a_TOTAL_ELAPSED_TIME) {
        m_state.total_elapsed_time = a_TOTAL_ELAPSED_TIME;
        m_state.tabu_search_elapsed_time =
            m_state.total_elapsed_time - m_state.tabu_search_start_time;
    }

    /*************************************************************************/
    inline void set_tabu_search_start_time(const double a_START_TIME) {
        m_state.tabu_search_start_time = a_START_TIME;
    }

    /*************************************************************************/
    inline void reset_iteration(void) {
        m_state.iteration = 0;
    }

    /*************************************************************************/
    inline void next_iteration(void) {
        m_state.iteration++;
    }

    /*************************************************************************/
    inline TabuSearchControllerState<T_Variable, T_Expression>& state(void) {
        return m_state;
    }

    /*************************************************************************/
    inline const TabuSearchControllerState<T_Variable, T_Expression>& state(
        void) const {
        return m_state;
    }

    /*************************************************************************/
    inline component::Observer<T_Variable, T_Expression>& observer(void) {
        return m_observer;
    }

    /*************************************************************************/
    inline const component::Observer<T_Variable, T_Expression>& observer(
        void) const {
        return m_observer;
    }

    /*************************************************************************/
    inline component::StrategySelector<T_Variable, T_Expression>&
    strategy_selector(void) {
        return m_strategy_selector;
    }

    /*************************************************************************/
    inline const component::StrategySelector<T_Variable, T_Expression>&
    strategy_selector(void) const {
        return m_strategy_selector;
    }

    /*************************************************************************/
    inline component::PenaltyAdjuster<T_Variable, T_Expression>&
    penalty_adjuster(void) {
        return m_penalty_adjuster;
    }

    /*************************************************************************/
    inline const component::PenaltyAdjuster<T_Variable, T_Expression>&
    penalty_adjuster(void) const {
        return m_penalty_adjuster;
    }

    /*************************************************************************/
    inline component::RestartHandler<T_Variable, T_Expression>& restart_handler(
        void) {
        return m_restart_handler;
    }

    /*************************************************************************/
    inline const component::RestartHandler<T_Variable, T_Expression>&
    restart_handler(void) const {
        return m_restart_handler;
    }

    /*************************************************************************/
    inline component::OptionAdjuster<T_Variable, T_Expression>& option_adjuster(
        void) {
        return m_option_adjuster;
    }

    /*************************************************************************/
    inline const component::OptionAdjuster<T_Variable, T_Expression>&
    option_adjuster(void) const {
        return m_option_adjuster;
    }

    /*************************************************************************/
    inline component::NeighborhoodHandler<T_Variable, T_Expression>&
    neighborhood_handler(void) {
        return m_neighborhood_handler;
    }

    /*************************************************************************/
    inline const component::NeighborhoodHandler<T_Variable, T_Expression>&
    neighborhood_handler(void) const {
        return m_neighborhood_handler;
    }

    /*************************************************************************/
    inline component::ThreadCountOptimizer& thread_count_optimizer(void) {
        return m_thread_count_optimizer;
    }

    /*************************************************************************/
    inline const component::ThreadCountOptimizer& thread_count_optimizer(
        void) const {
        return m_thread_count_optimizer;
    }
};
}  // namespace printemps::solver::tabu_search::controller
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

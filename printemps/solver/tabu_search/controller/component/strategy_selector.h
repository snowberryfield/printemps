/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_STRATEGY_SELECTOR_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_STRATEGY_SELECTOR_H__

namespace printemps::solver::tabu_search::controller::component {
/*****************************************************************************/
struct StrategySelectorConstant {
    static constexpr double RELATIVE_RANGE_THRESHOLD = 1E-2;
    static constexpr double GAP_TOLERANCE            = constant::EPSILON;
};

/*****************************************************************************/
struct Strategy {
    InitialSolutionMode          initial_solution_mode;
    PenaltyCoefficientUpdateMode penalty_coefficient_update_mode;
    SearchMode                   search_mode;
    bool                         is_enabled_forcibly_initial_modification;
    bool                         is_restarted;

    /*************************************************************************/
    Strategy(void) {
        this->initialize();
    }

    /*************************************************************************/
    void initialize(void) {
        this->initial_solution_mode = InitialSolutionMode::Global;
        this->penalty_coefficient_update_mode =
            PenaltyCoefficientUpdateMode::Keep;
        this->search_mode                              = SearchMode::Intensify;
        this->is_enabled_forcibly_initial_modification = false;
        this->is_restarted                             = false;
    }
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class StrategySelector {
   private:
    GlobalState<T_Variable, T_Expression>* m_global_state_ptr;
    option::Option                         m_option;

   public:
    /*************************************************************************/
    StrategySelector(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_global_state_ptr = nullptr;
        m_option.initialize();
    }

    /*************************************************************************/
    inline void setup(GlobalState<T_Variable, T_Expression>* a_global_state_ptr,
                      const option::Option&                  a_OPTION,
                      Strategy*                              a_strategy_ptr) {
        this->initialize();
        m_global_state_ptr = a_global_state_ptr;
        m_option           = a_OPTION;
        a_strategy_ptr->initialize();
    }

    /*************************************************************************/
    inline Strategy select(const Observation& a_OBSERVATION,
                           const int          a_RESTART_COUNT,
                           const SearchMode   a_PREVIOUS_SEARCH_MODE) const {
        switch (m_option.tabu_search.restart_mode) {
            case option::tabu_search_restart_mode::Simple: {
                return this->select_simple(a_OBSERVATION,
                                           a_PREVIOUS_SEARCH_MODE);
            }
            case option::tabu_search_restart_mode::Smart: {
                return this->select_smart(a_OBSERVATION, a_RESTART_COUNT,
                                          a_PREVIOUS_SEARCH_MODE);
            }
            default: {
                throw std::logic_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "The specified restart mode is invalid."));
            }
        }
    }

    /*************************************************************************/
    inline Strategy select_simple(
        const Observation& a_OBSERVATION,
        const SearchMode   a_PREVIOUS_SEARCH_MODE) const {
        Strategy strategy;
        strategy.search_mode = a_PREVIOUS_SEARCH_MODE;
        strategy.is_enabled_forcibly_initial_modification = false;
        strategy.is_restarted                             = false;

        const double RELATIVE_RANGE =
            a_OBSERVATION.tabu_search_result.global_augmented_objective_range /
            std::max(1.0,
                     std::fabs(m_global_state_ptr->incumbent_holder
                                   .global_augmented_incumbent_objective()));

        strategy.initial_solution_mode = InitialSolutionMode::Local;
        if (a_OBSERVATION.is_global_augmented_incumbent_updated) {
            strategy.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Relax;
            return strategy;
        }

        if (a_OBSERVATION.is_not_updated) {
            strategy.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Relax;
            return strategy;
        }

        if (m_global_state_ptr->incumbent_holder
                .local_augmented_incumbent_score()
                .is_feasible) {
            strategy.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Relax;
            return strategy;
        }

        if (RELATIVE_RANGE <
            StrategySelectorConstant::RELATIVE_RANGE_THRESHOLD) {
            strategy.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Relax;
        } else {
            strategy.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Tighten;
        }
        return strategy;
    }

    /*************************************************************************/
    inline Strategy select_smart(
        const Observation& a_OBSERVATION, const int a_RESTART_COUNT,
        const SearchMode a_PREVIOUS_SEARCH_MODE) const {
        Strategy strategy;
        strategy.search_mode = a_PREVIOUS_SEARCH_MODE;
        strategy.is_enabled_forcibly_initial_modification = false;
        strategy.is_restarted                             = false;

        const auto& RESULT_LOCAL_AUGMENTED_INCUMBENT_SCORE =
            m_global_state_ptr->incumbent_holder
                .local_augmented_incumbent_score();

        /**
         *  NOTE: The gap can takes both of positive and negative value.
         */
        const double GAP = m_global_state_ptr->incumbent_holder
                               .global_augmented_incumbent_objective() -
                           m_global_state_ptr->incumbent_holder
                               .local_augmented_incumbent_objective();
        const double RELATIVE_RANGE =
            a_OBSERVATION.tabu_search_result.global_augmented_objective_range /
            std::max(1.0,
                     std::fabs(m_global_state_ptr->incumbent_holder
                                   .global_augmented_incumbent_objective()));

        /**
         * If the global incumbent solution was updated in the last loop, the
         * global incumbent is employed as the initial solution for the next
         * loop. The penalty coefficients are to be relaxed.
         */
        if (a_OBSERVATION.is_global_augmented_incumbent_updated) {
            strategy.initial_solution_mode = InitialSolutionMode::Global;
            strategy.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Relax;
            return strategy;
        }

        /**
         * If the search stagnates (no updates or improvement below threshold):
         * - Periodically alternate between Intensify (employing the global
         *   incumbent with modifications) and Diversify (pending initial
         *   solution) to break out of local optima.
         * - Relax the penalty coefficients to expand the search space.
         */
        if (a_OBSERVATION.is_not_updated ||
            GAP < StrategySelectorConstant::GAP_TOLERANCE ||
            RELATIVE_RANGE <
                StrategySelectorConstant::RELATIVE_RANGE_THRESHOLD) {
            if (a_RESTART_COUNT % 4 != 0) {
                strategy.initial_solution_mode = InitialSolutionMode::Global;
                strategy.is_enabled_forcibly_initial_modification = true;
                strategy.search_mode = SearchMode::Intensify;
            } else {
                strategy.initial_solution_mode = InitialSolutionMode::Pending;
                strategy.search_mode           = SearchMode::Diversify;
            }

            strategy.is_restarted = true;
            strategy.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Relax;
            return strategy;
        }

        /**
         * If the local incumbent is feasible, employ it as the initial solution
         * for the next loop, and relax the penalty coefficients.
         */
        if (RESULT_LOCAL_AUGMENTED_INCUMBENT_SCORE.is_feasible) {
            strategy.initial_solution_mode = InitialSolutionMode::Local;
            strategy.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Relax;
            return strategy;
        }

        /**
         * If the local incumbent is infeasible:
         * - If a feasible solution was already found but no improvement was
         *   made, revert to the previous initial solution with forced
         *   modifications.
         * - Otherwise, employ the local incumbent as the next initial solution.
         * - Tighten the penalty coefficients to guide the search toward
         *   feasibility.
         */
        if (m_global_state_ptr->incumbent_holder.is_found_feasible_solution()) {
            if (a_OBSERVATION.is_improved) {
                strategy.initial_solution_mode = InitialSolutionMode::Local;
            } else {
                strategy.initial_solution_mode = InitialSolutionMode::Previous;
                strategy.is_enabled_forcibly_initial_modification = true;
            }
        } else {
            strategy.initial_solution_mode = InitialSolutionMode::Local;
        }
        strategy.penalty_coefficient_update_mode =
            PenaltyCoefficientUpdateMode::Tighten;

        /**
         * If the search is stagnating in terms of both objective and
         * feasibility (indicated by small gap and relative range) and both
         * inner and outer stagnation are detected, reset the penalty
         * coefficients to escape from the stagnation.
         */
        if (strategy.search_mode != SearchMode::Diversify &&
            m_option.penalty.is_enabled_inner_stagnation_breaker &&
            a_OBSERVATION.is_outer_stagnation &&
            a_OBSERVATION.is_inner_stagnation) {
            strategy.penalty_coefficient_update_mode =
                PenaltyCoefficientUpdateMode::Reset;
        }

        return strategy;
    }
};
}  // namespace printemps::solver::tabu_search::controller::component
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

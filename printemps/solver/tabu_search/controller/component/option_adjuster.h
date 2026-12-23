/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_OPTION_ADJUSTER_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_OPTION_ADJUSTER_H__

namespace printemps::solver::tabu_search::controller::component {
/*****************************************************************************/
struct OptionState {
    option::improvability_screening_mode::ImprovabilityScreeningMode
           improvability_screening_mode;
    int    initial_tabu_tenure;
    double pruning_rate_threshold;
    int    number_of_initial_modification;
    int    iteration_max;

    /*************************************************************************/
    OptionState(void) {
        this->initialize();
    }

    /*************************************************************************/
    void initialize(void) {
        this->improvability_screening_mode =
            option::improvability_screening_mode::Off;
        this->initial_tabu_tenure            = 0;
        this->pruning_rate_threshold         = 0.0;
        this->number_of_initial_modification = 0;
        this->iteration_max                  = 0;
    }
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class OptionAdjuster {
   private:
    model::Model<T_Variable, T_Expression>* m_model_ptr;
    GlobalState<T_Variable, T_Expression>*  m_global_state_ptr;
    option::Option                          m_option;

   public:
    /*************************************************************************/
    OptionAdjuster(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr        = nullptr;
        m_global_state_ptr = nullptr;
        m_option.initialize();
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression>* a_model_ptr,
                      GlobalState<T_Variable, T_Expression>* a_global_state_ptr,
                      const option::Option&                  a_OPTION,
                      OptionState*                           a_state_ptr) {
        this->initialize();
        m_model_ptr        = a_model_ptr;
        m_global_state_ptr = a_global_state_ptr;
        m_option           = a_OPTION;

        a_state_ptr->initialize();
        a_state_ptr->initial_tabu_tenure =
            m_option.tabu_search.initial_tabu_tenure;
        a_state_ptr->pruning_rate_threshold =
            m_option.tabu_search.pruning_rate_threshold;
        a_state_ptr->number_of_initial_modification = 0;
        a_state_ptr->iteration_max = m_option.tabu_search.inner_iteration_max;

        a_state_ptr->improvability_screening_mode =
            m_option.neighborhood.improvability_screening_mode;
        if (a_state_ptr->improvability_screening_mode ==
            option::improvability_screening_mode::Automatic) {
            a_state_ptr->improvability_screening_mode =
                option::improvability_screening_mode::Intensive;
        }
    }

    /*************************************************************************/
    inline void apply_to_option(const OptionState& a_STATE,
                                const int          a_ITERATION,
                                option::Option*    a_option_ptr) const {
        a_option_ptr->neighborhood.improvability_screening_mode =
            a_STATE.improvability_screening_mode;
        a_option_ptr->tabu_search.inner_iteration_max = a_STATE.iteration_max;
        a_option_ptr->general.seed = m_option.general.seed + a_ITERATION;
        a_option_ptr->tabu_search.number_of_initial_modification =
            a_STATE.number_of_initial_modification;
        a_option_ptr->tabu_search.initial_tabu_tenure =
            a_STATE.initial_tabu_tenure;
        a_option_ptr->tabu_search.pruning_rate_threshold =
            a_STATE.pruning_rate_threshold;
    }

    /*************************************************************************/
    inline void update(const Observation& a_OBSERVATION,
                       const Strategy& a_STRATEGY, const int a_RELAXATION_COUNT,
                       std::mt19937* a_mt19937_ptr,
                       OptionState*  a_state_ptr) const {
        if (m_option.neighborhood.improvability_screening_mode ==
            option::improvability_screening_mode::Automatic) {
            PROFILE("update_improvability_screening_mode") {
                this->update_improvability_screening_mode(
                    a_OBSERVATION, a_RELAXATION_COUNT, a_state_ptr);
            }
        }

        if (m_option.tabu_search.is_enabled_automatic_tabu_tenure_adjustment) {
            PROFILE("update_initial_tabu_tenure") {
                this->update_initial_tabu_tenure(a_OBSERVATION, a_state_ptr);
            }
        }

        if (m_option.tabu_search.is_enabled_initial_modification) {
            PROFILE("update_number_of_initial_modification") {
                this->update_number_of_initial_modification(
                    a_OBSERVATION, a_STRATEGY, a_mt19937_ptr, a_state_ptr);
            }
        }

        if (m_option.tabu_search.is_enabled_automatic_iteration_adjustment) {
            PROFILE("update_iteration_max") {
                this->update_iteration_max(a_OBSERVATION, a_state_ptr);
            }
            PROFILE("update_pruning_rate_threshold") {
                this->update_pruning_rate_threshold(a_state_ptr);
            }
        }
    }

    /*************************************************************************/
    inline void update_improvability_screening_mode(
        const Observation& a_OBSERVATION, const int a_RELAXATION_COUNT,
        OptionState* a_state_ptr) const {
        if (a_OBSERVATION.tabu_search_result.termination_status ==
            tabu_search::core::TabuSearchCoreTerminationStatus::NO_MOVE) {
            a_state_ptr->improvability_screening_mode =
                option::improvability_screening_mode::Soft;
            return;
        }

        /**
         * If the number of evaluated moves is less than 1% of the total
         * neighborhood size, it is likely that the search is trapped in a
         * local optimum. In this case, the improvability screening mode is
         * set to "Soft" for search diversity.
         */
        if (a_OBSERVATION.tabu_search_result.number_of_evaluated_moves <
            a_OBSERVATION.tabu_search_result.number_of_iterations *
                m_model_ptr->reference().number_of_mutable_variables() * 0.01) {
            a_state_ptr->improvability_screening_mode =
                option::improvability_screening_mode::Soft;
            return;
        }

        /**
         * If the incumbent solution was updated in the last loop, the
         * improvability screening mode is set to "Intensive" to search better
         * solutions by intensive search.
         */
        if (a_OBSERVATION.is_global_augmented_incumbent_updated) {
            a_state_ptr->improvability_screening_mode =
                option::improvability_screening_mode::Intensive;
            return;
        }

        /**
         * If the last loop encountered a situation where there is no
         * permissible solution, the improvability screening mode is set to
         * "Soft" for search diversity.
         */
        if (a_OBSERVATION.tabu_search_result.is_few_permissible_neighborhood) {
            a_state_ptr->improvability_screening_mode =
                option::improvability_screening_mode::Soft;
            return;
        }

        /**
         * If the last loop failed to find any feasible solution, the
         * improvability screening mode is set to "Aggressive" or "Intensive" to
         * prioritize the search for feasible solutions.
         */
        if (!a_OBSERVATION.tabu_search_result.is_found_new_feasible_solution) {
            if (a_OBSERVATION.is_outer_stagnation &&
                !m_global_state_ptr->incumbent_holder
                     .is_found_feasible_solution()) {
                if (a_RELAXATION_COUNT % 2 == 0) {
                    a_state_ptr->improvability_screening_mode =
                        option::improvability_screening_mode::Intensive;
                } else {
                    a_state_ptr->improvability_screening_mode =
                        option::improvability_screening_mode::Aggressive;
                }
            } else {
                a_state_ptr->improvability_screening_mode =
                    option::improvability_screening_mode::Aggressive;
            }
            return;
        }

        /**
         * Otherwise, the improvability screening mode is set to "Soft" for
         * search diversity.
         */
        a_state_ptr->improvability_screening_mode =
            option::improvability_screening_mode::Soft;
    }

    /*************************************************************************/
    inline void update_initial_tabu_tenure(const Observation& a_OBSERVATION,
                                           OptionState* a_state_ptr) const {
        if (a_OBSERVATION.is_global_augmented_incumbent_updated) {
            a_state_ptr->initial_tabu_tenure = std::min(
                m_option.tabu_search.initial_tabu_tenure.value(),
                m_model_ptr->reference().number_of_mutable_variables());
            return;
        }

        if (a_OBSERVATION.is_not_updated) {
            a_state_ptr->initial_tabu_tenure = std::max(
                a_state_ptr->initial_tabu_tenure - 1,
                std::min(
                    m_option.tabu_search.initial_tabu_tenure.value(),
                    m_model_ptr->reference().number_of_mutable_variables()));
            return;
        }

        const auto LAST_TABU_TENURE =
            a_OBSERVATION.tabu_search_result.tabu_tenure;
        if (LAST_TABU_TENURE > a_state_ptr->initial_tabu_tenure) {
            a_state_ptr->initial_tabu_tenure = std::min(
                a_state_ptr->initial_tabu_tenure + 1,
                m_model_ptr->reference().number_of_mutable_variables());
            return;
        }

        if ((LAST_TABU_TENURE == a_state_ptr->initial_tabu_tenure) &&
            ((a_OBSERVATION.current_primal_intensity >
              a_OBSERVATION.previous_primal_intensity) ||
             (a_OBSERVATION.current_dual_intensity >
              a_OBSERVATION.previous_dual_intensity))) {
            return;
        }

        a_state_ptr->initial_tabu_tenure = std::max(
            a_state_ptr->initial_tabu_tenure - 1,
            std::min(m_option.tabu_search.initial_tabu_tenure.value(),
                     m_model_ptr->reference().number_of_mutable_variables()));
    }

    /*************************************************************************/
    inline void update_number_of_initial_modification(
        const Observation& a_OBSERVATION, const Strategy& a_STRATEGY,
        std::mt19937* a_mt19937_ptr, OptionState* a_state_ptr) const {
        if (a_OBSERVATION.is_global_augmented_incumbent_updated) {
            a_state_ptr->number_of_initial_modification = 0;
            return;
        }

        if (!a_STRATEGY.is_enabled_forcibly_initial_modification) {
            a_state_ptr->number_of_initial_modification = 0;
            return;
        }

        int number_of_initial_modification = static_cast<int>(
            std::floor(m_option.tabu_search.initial_modification_fixed_rate *
                       a_state_ptr->initial_tabu_tenure));

        const int RANDOM_WIDTH = static_cast<int>(
            m_option.tabu_search.initial_modification_randomize_rate *
            number_of_initial_modification);

        if (RANDOM_WIDTH > 0) {
            number_of_initial_modification +=
                (*a_mt19937_ptr)() % (2 * RANDOM_WIDTH) - RANDOM_WIDTH;
        }

        number_of_initial_modification =
            std::max(1, number_of_initial_modification);

        a_state_ptr->number_of_initial_modification =
            number_of_initial_modification;
    }

    /*************************************************************************/
    inline void update_iteration_max(const Observation& a_OBSERVATION,
                                     OptionState*       a_state_ptr) const {
        if (a_OBSERVATION.tabu_search_result.number_of_iterations !=
            a_state_ptr->iteration_max) {
            return;
        }

        int iteration_max = 0;

        if (a_OBSERVATION.is_global_augmented_incumbent_updated) {
            iteration_max = static_cast<int>(
                ceil(a_OBSERVATION.tabu_search_result
                         .last_local_augmented_incumbent_update_iteration *
                     m_option.tabu_search.iteration_increase_rate));
        } else {
            iteration_max = static_cast<int>(
                ceil(a_state_ptr->iteration_max *
                     m_option.tabu_search.iteration_increase_rate));
        }

        a_state_ptr->iteration_max =
            std::max(m_option.tabu_search.initial_tabu_tenure.value(),
                     std::min(m_option.tabu_search.inner_iteration_max.value(),
                              iteration_max));
    }

    /*************************************************************************/
    inline void update_pruning_rate_threshold(OptionState* a_state_ptr) const {
        a_state_ptr->pruning_rate_threshold =
            (a_state_ptr->iteration_max ==
             m_option.tabu_search.inner_iteration_max)
                ? m_option.tabu_search.pruning_rate_threshold.value()
                : 1.0;
    }
};
}  // namespace printemps::solver::tabu_search::controller::component
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

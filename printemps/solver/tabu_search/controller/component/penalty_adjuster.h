/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_PENALTY_ADJUSTER_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_PENALTY_ADJUSTER_H__

namespace printemps::solver::tabu_search::controller::component {
/*****************************************************************************/
struct PenaltyState {
    double                 penalty_coefficient_relaxing_rate;
    double                 penalty_coefficient_tightening_rate;
    utility::Range<double> local_penalty_coefficient_range;

    int    iteration_after_relaxation;
    int    relaxation_count;
    double current_primal_intensity_before_relaxation;
    double current_dual_intensity_before_relaxation;

    /*************************************************************************/
    PenaltyState(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->penalty_coefficient_relaxing_rate   = 0.0;
        this->penalty_coefficient_tightening_rate = 0.0;
        this->local_penalty_coefficient_range.initialize();

        this->iteration_after_relaxation                 = 0;
        this->relaxation_count                           = 0;
        this->current_primal_intensity_before_relaxation = 0.0;
        this->current_dual_intensity_before_relaxation   = 0.0;
    }
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class PenaltyAdjuster {
   private:
    model::Model<T_Variable, T_Expression>* m_model_ptr;
    GlobalState<T_Variable, T_Expression>*  m_global_state_ptr;
    option::Option                          m_option;

   public:
    /*************************************************************************/
    PenaltyAdjuster(void) {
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
                      PenaltyState*                          a_state_ptr) {
        this->initialize();
        m_model_ptr        = a_model_ptr;
        m_global_state_ptr = a_global_state_ptr;
        m_option           = a_OPTION;

        a_state_ptr->initialize();
        a_state_ptr->penalty_coefficient_relaxing_rate =
            m_option.penalty.penalty_coefficient_relaxing_rate;
        a_state_ptr->penalty_coefficient_tightening_rate =
            m_option.penalty.penalty_coefficient_tightening_rate;
    }

    /*************************************************************************/
    inline void update(const Strategy&    a_STRATEGY,
                       const Observation& a_OBSERVATION,
                       const int          a_EMPLOYING_LOCAL_COUNT,
                       const int          a_EMPLOYING_GLOBAL_COUNT,
                       const int          a_EMPLOYING_PREVIOUS_COUNT,
                       PenaltyState*      a_state_ptr) {
        if (a_STRATEGY.penalty_coefficient_update_mode ==
            PenaltyCoefficientUpdateMode::Relax) {
            this->update_penalty_coefficient_relaxing_rate(
                a_OBSERVATION, a_EMPLOYING_LOCAL_COUNT,
                a_EMPLOYING_GLOBAL_COUNT, a_EMPLOYING_PREVIOUS_COUNT,
                a_state_ptr);
        }

        switch (a_STRATEGY.penalty_coefficient_update_mode) {
            case PenaltyCoefficientUpdateMode::Keep: {
                break;
            }
            case PenaltyCoefficientUpdateMode::Relax: {
                this->relax_local_penalty_coefficient(a_OBSERVATION,
                                                      *a_state_ptr);
                break;
            }
            case PenaltyCoefficientUpdateMode::Tighten: {
                this->tighten_local_penalty_coefficient(*a_state_ptr);
                break;
            }
            case PenaltyCoefficientUpdateMode::Reset: {
                this->reset_local_penalty_coefficient();
                break;
            }
            default: {
                throw std::logic_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "The specified penalty coefficient update mode is "
                    "invalid."));
            }
        }

        this->pullback_local_penalty_coefficient();
        this->update_local_penalty_coefficient_range(a_state_ptr);
    }

    /*************************************************************************/
    inline void update_relaxation_status(const Strategy&    a_STRATEGY,
                                         const Observation& a_OBSERVATION,
                                         PenaltyState*      a_state_ptr) const {
        if (a_STRATEGY.penalty_coefficient_update_mode ==
            PenaltyCoefficientUpdateMode::Relax) {
            a_state_ptr->current_primal_intensity_before_relaxation =
                a_OBSERVATION.current_primal_intensity;
            a_state_ptr->current_dual_intensity_before_relaxation =
                a_OBSERVATION.current_dual_intensity;
            a_state_ptr->iteration_after_relaxation = 0;
            a_state_ptr->relaxation_count++;
        } else {
            a_state_ptr->iteration_after_relaxation++;
        }
    }

    /*************************************************************************/
    inline void update_penalty_coefficient_relaxing_rate(
        const Observation& a_OBSERVATION, const int a_EMPLOYING_LOCAL_COUNT,
        const int a_EMPLOYING_GLOBAL_COUNT,
        const int a_EMPLOYING_PREVIOUS_COUNT, PenaltyState* a_state_ptr) const {
        /**
         * Decrease penalty coefficient relaxing rate if the current primal and
         * dual intensities are both greater than their values before the last
         * relaxation, and no feasible solution has been found yet.
         */
        if (!m_global_state_ptr->incumbent_holder
                 .is_found_feasible_solution() &&
            ((a_OBSERVATION.current_primal_intensity >
              a_state_ptr->current_primal_intensity_before_relaxation) &&
             (a_OBSERVATION.current_dual_intensity >
              a_state_ptr->current_dual_intensity_before_relaxation))) {
            a_state_ptr->penalty_coefficient_relaxing_rate = std::max(
                m_option.penalty.penalty_coefficient_relaxing_rate_min.value(),
                a_state_ptr->penalty_coefficient_relaxing_rate *
                    m_option.penalty
                        .penalty_coefficient_relaxing_rate_decrease_rate);
            return;
        }

        /**
         * Revert penalty coefficient relaxing rate if the feasible incumbent
         * solution is updated.
         */
        if (a_OBSERVATION.current_is_feasible_incumbent_updated) {
            a_state_ptr->penalty_coefficient_relaxing_rate =
                m_option.penalty.penalty_coefficient_relaxing_rate;
            return;
        }

        /**
         * Increase penalty coefficient relaxing rate if previous solutions are
         * employed as initial solution frequently, which indicates
         * overrelaxation.
         */
        if (a_EMPLOYING_PREVIOUS_COUNT >
            std::max(a_EMPLOYING_LOCAL_COUNT, a_EMPLOYING_GLOBAL_COUNT)) {
            a_state_ptr->penalty_coefficient_relaxing_rate = std::min(
                m_option.penalty.penalty_coefficient_relaxing_rate_max.value(),
                sqrt(a_state_ptr->penalty_coefficient_relaxing_rate));
            return;
        }

        /**
         * Otherwise, draw back the penalty coefficient relaxing rate to the
         * original value.
         */
        a_state_ptr->penalty_coefficient_relaxing_rate +=
            m_option.penalty.penalty_coefficient_relaxing_rate_increase_rate *
            (m_option.penalty.penalty_coefficient_relaxing_rate -
             a_state_ptr->penalty_coefficient_relaxing_rate);
    }

    /*************************************************************************/
    inline void reset_local_penalty_coefficient(void) {
        const auto& ENABLED_CONSTRAINT_PTRS =
            m_model_ptr->reference().constraint.enabled_constraint_ptrs;
        for (auto&& constraint_ptr : ENABLED_CONSTRAINT_PTRS) {
            constraint_ptr->reset_local_penalty_coefficient();
        }
    }

    /*************************************************************************/
    inline void tighten_local_penalty_coefficient(const PenaltyState& a_STATE) {
        double total_violation         = 0.0;
        double total_squared_violation = 0.0;

        const auto& ENABLED_CONSTRAINT_PTRS =
            m_model_ptr->reference().constraint.enabled_constraint_ptrs;
        const int NUMBER_OF_ENABLED_CONSTRAINTS =
            ENABLED_CONSTRAINT_PTRS.size();

        m_global_state_ptr->incumbent_holder
            .restore_local_augmented_incumbent_to_model();

        for (int i = 0; i < NUMBER_OF_ENABLED_CONSTRAINTS; i++) {
            auto*        constraint_ptr   = ENABLED_CONSTRAINT_PTRS[i];
            const double CONSTRAINT_VALUE = constraint_ptr->constraint_value();
            const double VIOLATION_VALUE  = constraint_ptr->violation_value();
            const long   VIOLATION_COUNT =
                m_global_state_ptr->memory.violation_count(constraint_ptr,
                                                           CONSTRAINT_VALUE);

            const double WEIGHT = 1.0 + std::log(1.0 + VIOLATION_COUNT);

            total_violation += VIOLATION_VALUE;
            total_squared_violation +=
                WEIGHT * VIOLATION_VALUE * VIOLATION_VALUE;
        }

        if (total_violation <= constant::EPSILON ||
            total_squared_violation <= constant::EPSILON) {
            return;
        }

        const double BALANCE =
            m_option.penalty.penalty_coefficient_updating_balance;
        const double GAP = m_global_state_ptr->incumbent_holder
                               .global_augmented_incumbent_objective() -
                           m_global_state_ptr->incumbent_holder
                               .local_augmented_incumbent_objective();
        const double POSITIVE_GAP = std::max(0.0, GAP);
        const double DELTA_PENALTY_COEFFICIENT_CONSTANT =
            POSITIVE_GAP / total_violation;
        const double PROPORTIONAL_FACTOR =
            POSITIVE_GAP / total_squared_violation;

        for (int i = 0; i < NUMBER_OF_ENABLED_CONSTRAINTS; i++) {
            auto*        constraint_ptr   = ENABLED_CONSTRAINT_PTRS[i];
            const double CONSTRAINT_VALUE = constraint_ptr->constraint_value();
            const double VIOLATION_VALUE  = constraint_ptr->violation_value();
            const long   VIOLATION_COUNT =
                m_global_state_ptr->memory.violation_count(constraint_ptr);
            const double WEIGHT = 1.0 + std::log(1.0 + VIOLATION_COUNT);

            const double DELTA_PENALTY_COEFFICIENT_PROPORTIONAL =
                PROPORTIONAL_FACTOR * WEIGHT * VIOLATION_VALUE;

            switch (constraint_ptr->sense()) {
                case model_component::ConstraintSense::Less: {
                    const double DELTA_PENALTY_COEFFICIENT =
                        (BALANCE * DELTA_PENALTY_COEFFICIENT_CONSTANT +
                         (1.0 - BALANCE) *
                             DELTA_PENALTY_COEFFICIENT_PROPORTIONAL);
                    constraint_ptr->local_penalty_coefficient_less() +=
                        a_STATE.penalty_coefficient_tightening_rate *
                        DELTA_PENALTY_COEFFICIENT;
                    break;
                }
                case model_component::ConstraintSense::Greater: {
                    const double DELTA_PENALTY_COEFFICIENT =
                        (BALANCE * DELTA_PENALTY_COEFFICIENT_CONSTANT +
                         (1.0 - BALANCE) *
                             DELTA_PENALTY_COEFFICIENT_PROPORTIONAL);
                    constraint_ptr->local_penalty_coefficient_greater() +=
                        a_STATE.penalty_coefficient_tightening_rate *
                        DELTA_PENALTY_COEFFICIENT;
                    break;
                }
                case model_component::ConstraintSense::Equal: {
                    double delta_penalty_coefficient_less    = 0.0;
                    double delta_penalty_coefficient_greater = 0.0;
                    if (CONSTRAINT_VALUE > 0) {
                        delta_penalty_coefficient_less =
                            (BALANCE * DELTA_PENALTY_COEFFICIENT_CONSTANT +
                             (1.0 - BALANCE) *
                                 DELTA_PENALTY_COEFFICIENT_PROPORTIONAL);
                        delta_penalty_coefficient_greater =
                            BALANCE * DELTA_PENALTY_COEFFICIENT_CONSTANT;
                    } else {
                        delta_penalty_coefficient_less =
                            BALANCE * DELTA_PENALTY_COEFFICIENT_CONSTANT;

                        delta_penalty_coefficient_greater =
                            (BALANCE * DELTA_PENALTY_COEFFICIENT_CONSTANT +
                             (1.0 - BALANCE) *
                                 DELTA_PENALTY_COEFFICIENT_PROPORTIONAL);
                    }

                    constraint_ptr->local_penalty_coefficient_less() +=
                        a_STATE.penalty_coefficient_tightening_rate *
                        delta_penalty_coefficient_less;
                    constraint_ptr->local_penalty_coefficient_greater() +=
                        a_STATE.penalty_coefficient_tightening_rate *
                        delta_penalty_coefficient_greater;
                    break;
                }
                default: {
                    throw std::logic_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Invalid constraint sense."));
                }
            }
        }

        if (m_option.penalty.is_enabled_group_penalty_coefficient) {
            for (auto&& proxy : this->m_model_ptr->constraint_proxies()) {
                double max_local_penalty_coefficient = 0;
                for (auto&& constraint : proxy.flat_indexed_constraints()) {
                    if (!constraint.is_enabled()) {
                        continue;
                    }
                    max_local_penalty_coefficient =
                        std::max(max_local_penalty_coefficient,
                                 constraint.local_penalty_coefficient_less());
                    max_local_penalty_coefficient = std::max(
                        max_local_penalty_coefficient,
                        constraint.local_penalty_coefficient_greater());
                }
                for (auto&& constraint : proxy.flat_indexed_constraints()) {
                    if (!constraint.is_enabled()) {
                        continue;
                    }
                    constraint.local_penalty_coefficient_less() =
                        max_local_penalty_coefficient;
                    constraint.local_penalty_coefficient_greater() =
                        max_local_penalty_coefficient;
                }
            }
        }

        /**
         * Penalty coefficients are bounded by the initial penalty
         * coefficient specified in option.
         */
        const double INITIAL_PENALTY_COEFFICIENT =
            m_model_ptr->global_penalty_coefficient();
        for (auto&& constraint_ptr : ENABLED_CONSTRAINT_PTRS) {
            if (constraint_ptr->local_penalty_coefficient_less() >
                INITIAL_PENALTY_COEFFICIENT) {
                constraint_ptr->local_penalty_coefficient_less() =
                    INITIAL_PENALTY_COEFFICIENT;
            }

            if (constraint_ptr->local_penalty_coefficient_greater() >
                INITIAL_PENALTY_COEFFICIENT) {
                constraint_ptr->local_penalty_coefficient_greater() =
                    INITIAL_PENALTY_COEFFICIENT;
            }
        }
    }

    /*************************************************************************/
    inline void relax_local_penalty_coefficient(
        const Observation& a_OBSERVATION, const PenaltyState& a_STATE) {
        double corrected_penalty_coefficient_relaxing_rate =
            a_STATE.penalty_coefficient_relaxing_rate;

        const auto& RESULT = a_OBSERVATION.tabu_search_result;
        if (RESULT.objective_constraint_rate > constant::EPSILON) {
            if (m_global_state_ptr->incumbent_holder
                    .local_augmented_incumbent_score()
                    .is_feasible) {
                constexpr double MARGIN = 1.0;
                corrected_penalty_coefficient_relaxing_rate =
                    std::min(a_STATE.penalty_coefficient_relaxing_rate,
                             RESULT.objective_constraint_rate * MARGIN);
            }
        }

        const auto& ENABLED_CONSTRAINT_PTRS =
            m_model_ptr->reference().constraint.enabled_constraint_ptrs;
        const int NUMBER_OF_ENABLED_CONSTRAINTS =
            ENABLED_CONSTRAINT_PTRS.size();

        m_global_state_ptr->incumbent_holder
            .restore_local_augmented_incumbent_to_model();

        for (int i = 0; i < NUMBER_OF_ENABLED_CONSTRAINTS; i++) {
            auto*        constraint_ptr   = ENABLED_CONSTRAINT_PTRS[i];
            const double CONSTRAINT_VALUE = constraint_ptr->constraint_value();
            const double POSITIVE_PART    = std::max(CONSTRAINT_VALUE, 0.0);
            const double NEGATIVE_PART    = std::max(-CONSTRAINT_VALUE, 0.0);

            if (constraint_ptr->is_less_or_equal() &&
                POSITIVE_PART < constant::EPSILON) {
                constraint_ptr->local_penalty_coefficient_less() *=
                    corrected_penalty_coefficient_relaxing_rate;
            }
            if (constraint_ptr->is_greater_or_equal() &&
                NEGATIVE_PART < constant::EPSILON) {
                constraint_ptr->local_penalty_coefficient_greater() *=
                    corrected_penalty_coefficient_relaxing_rate;
            }
        }
    }

    /*************************************************************************/
    inline void pullback_local_penalty_coefficient(void) {
        if (m_option.penalty.penalty_coefficient_pullback_rate <
            constant::EPSILON) {
            return;
        }
        const double RATE = m_option.penalty.penalty_coefficient_pullback_rate;
        const double ONE_MINUS_RATE = 1.0 - RATE;
        const double INITIAL_PENALTY_COEFFICIENT =
            m_model_ptr->global_penalty_coefficient();
        const auto& ENABLED_CONSTRAINT_PTRS =
            m_model_ptr->reference().constraint.enabled_constraint_ptrs;

        if (INITIAL_PENALTY_COEFFICIENT <= constant::EPSILON) {
            for (auto&& constraint_ptr : ENABLED_CONSTRAINT_PTRS) {
                if (constraint_ptr->is_less_or_equal()) {
                    constraint_ptr->local_penalty_coefficient_less() = 0.0;
                }
                if (constraint_ptr->is_greater_or_equal()) {
                    constraint_ptr->local_penalty_coefficient_greater() = 0.0;
                }
            }
            return;
        }

        const double INITIAL_PENALTY_POWER =
            std::pow(INITIAL_PENALTY_COEFFICIENT, RATE);

        for (auto&& constraint_ptr : ENABLED_CONSTRAINT_PTRS) {
            if (constraint_ptr->is_less_or_equal()) {
                const double CURRENT_PENALTY_COEFFICIENT =
                    constraint_ptr->local_penalty_coefficient_less();
                if (std::fabs(CURRENT_PENALTY_COEFFICIENT -
                              INITIAL_PENALTY_COEFFICIENT) <=
                    constant::EPSILON) {
                    constraint_ptr->local_penalty_coefficient_less() =
                        INITIAL_PENALTY_COEFFICIENT;
                } else {
                    constraint_ptr->local_penalty_coefficient_less() =
                        std::pow(CURRENT_PENALTY_COEFFICIENT, ONE_MINUS_RATE) *
                        INITIAL_PENALTY_POWER;
                }
            }
            if (constraint_ptr->is_greater_or_equal()) {
                const double CURRENT_PENALTY_COEFFICIENT =
                    constraint_ptr->local_penalty_coefficient_greater();
                if (std::fabs(CURRENT_PENALTY_COEFFICIENT -
                              INITIAL_PENALTY_COEFFICIENT) <=
                    constant::EPSILON) {
                    constraint_ptr->local_penalty_coefficient_greater() =
                        INITIAL_PENALTY_COEFFICIENT;
                } else {
                    constraint_ptr->local_penalty_coefficient_greater() =
                        std::pow(CURRENT_PENALTY_COEFFICIENT, ONE_MINUS_RATE) *
                        INITIAL_PENALTY_POWER;
                }
            }
        }
    }

    /*************************************************************************/
    inline void update_local_penalty_coefficient_range(
        PenaltyState* a_state_ptr) const {
        a_state_ptr->local_penalty_coefficient_range.initialize();
        const auto& ENABLED_CONSTRAINT_PTRS =
            m_model_ptr->reference().constraint.enabled_constraint_ptrs;
        for (auto&& constraint_ptr : ENABLED_CONSTRAINT_PTRS) {
            if (constraint_ptr->is_less_or_equal()) {
                a_state_ptr->local_penalty_coefficient_range.update(
                    constraint_ptr->local_penalty_coefficient_less());
            }

            if (constraint_ptr->is_greater_or_equal()) {
                a_state_ptr->local_penalty_coefficient_range.update(
                    constraint_ptr->local_penalty_coefficient_greater());
            }
        }
    }
};
}  // namespace printemps::solver::tabu_search::controller::component
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

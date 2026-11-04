/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_SIZE_REDUCER_PROBLEM_SIZE_REDUCER_H__
#define PRINTEMPS_PREPROCESS_SIZE_REDUCER_PROBLEM_SIZE_REDUCER_H__

#include "reduction_action.h"
#include "reduction_message.h"

namespace printemps::preprocess {

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class ProblemSizeReducer {
   public:
    static constexpr auto NAME_INSENSITIVE_VARIABLE = "insensitive variable";
    static constexpr auto NAME_INACTIVE_BINARY_VARIABLE =
        "inactive binary variable";
    static constexpr auto NAME_BOUND_TIGHTENING = "bound tightening";
    static constexpr auto NAME_IMPLICIT_FIXED_VARIABLE =
        "implicit fixed variable";

   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;
    int  m_variable_bound_update_count_in_preprocess;
    int  m_variable_bound_update_count_in_optimization;
    bool m_is_preprocess;

   public:
    /*************************************************************************/
    ProblemSizeReducer(void) {
        this->initialize();
    }

    /*************************************************************************/
    ProblemSizeReducer(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->initialize();
        this->m_model_ptr = a_model_ptr;
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr                                   = nullptr;
        m_variable_bound_update_count_in_preprocess   = 0;
        m_variable_bound_update_count_in_optimization = 0;
        m_is_preprocess                               = true;
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult apply(
        const std::vector<ReductionAction<T_Variable, T_Expression>>
            &a_ACTIONS) {
        ProblemSizeReducerResult result;
        int                     *variable_bound_update_count_ptr =
            m_is_preprocess ? &m_variable_bound_update_count_in_preprocess
                            : &m_variable_bound_update_count_in_optimization;

        std::unordered_map<model_component::Variable<T_Variable, T_Expression> *,
                           T_Variable>
            lower_bound_requirements;
        std::unordered_map<model_component::Variable<T_Variable, T_Expression> *,
                           T_Variable>
            upper_bound_requirements;

        for (const auto &action : a_ACTIONS) {
            switch (action.type) {
                case ReductionActionType::DisableConstraint: {
                    if (action.constraint_ptr &&
                        action.constraint_ptr->is_enabled()) {
                        action.constraint_ptr->disable();
                        result.number_of_disabled_constraints++;
                    }
                    break;
                }
                case ReductionActionType::FixVariable: {
                    if (action.variable_ptr &&
                        !action.variable_ptr->is_fixed()) {
                        action.variable_ptr->fix_by(action.value);
                        result.number_of_fixed_variables++;
                    }
                    break;
                }
                case ReductionActionType::TightenLowerBound: {
                    if (action.variable_ptr &&
                        !action.variable_ptr->is_fixed()) {
                        auto iterator = lower_bound_requirements.find(
                            action.variable_ptr);
                        if (iterator == lower_bound_requirements.end()) {
                            lower_bound_requirements[action.variable_ptr] =
                                action.value;
                        } else {
                            iterator->second =
                                std::max(iterator->second, action.value);
                        }
                    }
                    break;
                }
                case ReductionActionType::TightenUpperBound: {
                    if (action.variable_ptr &&
                        !action.variable_ptr->is_fixed()) {
                        auto iterator = upper_bound_requirements.find(
                            action.variable_ptr);
                        if (iterator == upper_bound_requirements.end()) {
                            upper_bound_requirements[action.variable_ptr] =
                                action.value;
                        } else {
                            iterator->second =
                                std::min(iterator->second, action.value);
                        }
                    }
                    break;
                }
                case ReductionActionType::Infeasible: {
                    const std::string CONSTRAINT_NAME =
                        action.constraint_ptr ? action.constraint_ptr->name()
                                              : "";
                    throw error_handler::InfeasibleError(
                        utility::format_error_location(
                            __FILE__, __LINE__, __func__,
                            "The constraint " + CONSTRAINT_NAME +
                                " cannot be satisfied."));
                }
            }
        }

        for (auto &&requirement : lower_bound_requirements) {
            auto      *variable_ptr = requirement.first;
            const auto REQUIRED_LOWER_BOUND = requirement.second;
            if (REQUIRED_LOWER_BOUND > variable_ptr->lower_bound()) {
                variable_ptr->set_bound(REQUIRED_LOWER_BOUND,
                                        variable_ptr->upper_bound());
                result.number_of_updated_variable_bounds++;
                (*variable_bound_update_count_ptr)++;
            }
        }

        for (auto &&requirement : upper_bound_requirements) {
            auto      *variable_ptr = requirement.first;
            const auto REQUIRED_UPPER_BOUND = requirement.second;
            if (REQUIRED_UPPER_BOUND < variable_ptr->upper_bound()) {
                variable_ptr->set_bound(variable_ptr->lower_bound(),
                                        REQUIRED_UPPER_BOUND);
                result.number_of_updated_variable_bounds++;
                (*variable_bound_update_count_ptr)++;
            }
        }

        return result;
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult apply_actions(
        const std::vector<ReductionAction<T_Variable, T_Expression>>
            &a_ACTIONS) {
        return this->apply(a_ACTIONS);
    }

    /*************************************************************************/
    inline std::string format_message(
        const ReductionAction<T_Variable, T_Expression> &a_ACTION) const {
        switch (a_ACTION.reason) {
            case ReductionReason::InsensitiveZeroSensitivity:
            case ReductionReason::InsensitiveObjectiveBound: {
                if (a_ACTION.variable_ptr == nullptr) {
                    return "";
                }
                return reduction_message::variable_fixed(
                    a_ACTION.variable_ptr->name(), a_ACTION.value,
                    NAME_INSENSITIVE_VARIABLE);
            }
            case ReductionReason::InactiveBinaryZero:
            case ReductionReason::InactiveBinaryOne: {
                if (a_ACTION.variable_ptr == nullptr) {
                    return "";
                }
                return reduction_message::variable_fixed(
                    a_ACTION.variable_ptr->name(), a_ACTION.value,
                    NAME_INACTIVE_BINARY_VARIABLE);
            }
            case ReductionReason::TightenLowerBound: {
                if (a_ACTION.variable_ptr == nullptr ||
                    a_ACTION.constraint_ptr == nullptr) {
                    return "";
                }
                return reduction_message::bound_tightened(
                    a_ACTION.variable_ptr->name(), true,
                    a_ACTION.previous_bound_value, a_ACTION.value,
                    NAME_BOUND_TIGHTENING, a_ACTION.constraint_ptr->name());
            }
            case ReductionReason::TightenUpperBound: {
                if (a_ACTION.variable_ptr == nullptr ||
                    a_ACTION.constraint_ptr == nullptr) {
                    return "";
                }
                return reduction_message::bound_tightened(
                    a_ACTION.variable_ptr->name(), false,
                    a_ACTION.previous_bound_value, a_ACTION.value,
                    NAME_BOUND_TIGHTENING, a_ACTION.constraint_ptr->name());
            }
            case ReductionReason::RedundantConstraint: {
                if (a_ACTION.constraint_ptr == nullptr) {
                    return "";
                }
                return reduction_message::constraint_removed(
                    a_ACTION.constraint_ptr->name(), NAME_BOUND_TIGHTENING);
            }
            case ReductionReason::ImplicitFixedVariable: {
                if (a_ACTION.variable_ptr == nullptr ||
                    a_ACTION.constraint_ptr == nullptr) {
                    return "";
                }
                return reduction_message::variable_fixed(
                    a_ACTION.variable_ptr->name(), a_ACTION.value,
                    NAME_IMPLICIT_FIXED_VARIABLE,
                    a_ACTION.constraint_ptr->name());
            }
            default: {
                return "";
            }
        }
    }

    /*************************************************************************/
    inline void print(
        const std::vector<ReductionAction<T_Variable, T_Expression>>
            &a_ACTIONS) const {
        for (const auto &action : a_ACTIONS) {
            const auto MESSAGE = this->format_message(action);
            if (!MESSAGE.empty()) {
                utility::print_message(MESSAGE, true);
            }
        }
    }

    /*************************************************************************/
    inline void print_actions(
        const std::vector<ReductionAction<T_Variable, T_Expression>>
                  &a_ACTIONS,
        const bool a_IS_ENABLED_PRINT = false) const {
        if (a_IS_ENABLED_PRINT) {
            this->print(a_ACTIONS);
        }
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult run(
        const bool a_IS_ENABLED_PRINT    = false,
        const bool a_IS_ENABLED_PARALLEL = false,
        const int  a_NUMBER_OF_THREADS   = 1) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Reducing problem size...", a_IS_ENABLED_PRINT);

        ProblemSizeReducerResult result;
        ProblemSizeReducerResult inner_result;

        while (true) {
            inner_result.reset();

            inner_result += this->remove_insensitive_variables(
                a_IS_ENABLED_PRINT, a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);

            inner_result += this->remove_inactive_binary_variables(
                a_IS_ENABLED_PRINT, a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);

            inner_result +=
                this->remove_redundant_constraints_with_tightening_variable_bounds(
                    a_IS_ENABLED_PRINT, a_IS_ENABLED_PARALLEL,
                    a_NUMBER_OF_THREADS);

            inner_result += this->remove_implicit_fixed_variables(
                a_IS_ENABLED_PRINT, a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);

            result += inner_result;

            if (!inner_result.is_reduced()) {
                break;
            }

            m_model_ptr->builder().update_derived_components();
        }

        utility::print_message("Done.", a_IS_ENABLED_PRINT);
        return result;
    }

    /*************************************************************************/
    /// 1. Insensitive variables
    /*************************************************************************/
    inline std::vector<ReductionAction<T_Variable, T_Expression>>
    extract_insensitive_variable(
        model_component::Variable<T_Variable, T_Expression> *a_variable_ptr,
        const bool                                           a_IS_MINIMIZATION) {
        std::vector<ReductionAction<T_Variable, T_Expression>> actions;
        if (a_variable_ptr->related_constraint_ptrs().size() != 0) {
            return actions;
        }
        if (a_variable_ptr->type() ==
                model_component::VariableType::DependentBinary ||
            a_variable_ptr->type() ==
                model_component::VariableType::DependentInteger) {
            return actions;
        }

        const auto SENSITIVITY = a_variable_ptr->objective_sensitivity();
        if (std::fabs(SENSITIVITY) < constant::EPSILON_10) {
            actions.push_back(
                ReductionAction<T_Variable, T_Expression>::fix_variable(
                    a_variable_ptr, 0,
                    ReductionReason::InsensitiveZeroSensitivity));
        } else if (SENSITIVITY > 0) {
            if (a_IS_MINIMIZATION) {
                const auto FIX_VALUE = a_variable_ptr->lower_bound();
                actions.push_back(
                    ReductionAction<T_Variable, T_Expression>::fix_variable(
                        a_variable_ptr, FIX_VALUE,
                        ReductionReason::InsensitiveObjectiveBound));
            } else {
                const auto FIX_VALUE = a_variable_ptr->upper_bound();
                actions.push_back(
                    ReductionAction<T_Variable, T_Expression>::fix_variable(
                        a_variable_ptr, FIX_VALUE,
                        ReductionReason::InsensitiveObjectiveBound));
            }
        } else {
            if (a_IS_MINIMIZATION) {
                const auto FIX_VALUE = a_variable_ptr->upper_bound();
                actions.push_back(
                    ReductionAction<T_Variable, T_Expression>::fix_variable(
                        a_variable_ptr, FIX_VALUE,
                        ReductionReason::InsensitiveObjectiveBound));
            } else {
                const auto FIX_VALUE = a_variable_ptr->lower_bound();
                actions.push_back(
                    ReductionAction<T_Variable, T_Expression>::fix_variable(
                        a_variable_ptr, FIX_VALUE,
                        ReductionReason::InsensitiveObjectiveBound));
            }
        }
        return actions;
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult remove_insensitive_variable(
        model_component::Variable<T_Variable, T_Expression> *a_variable_ptr,
        const bool                                           a_IS_MINIMIZATION,
        const bool a_IS_ENABLED_PRINT = false) {
        const auto ACTIONS = this->extract_insensitive_variable(
            a_variable_ptr, a_IS_MINIMIZATION);
        const auto RESULT = this->apply(ACTIONS);
        if (a_IS_ENABLED_PRINT) {
            this->print(ACTIONS);
        }
        return RESULT;
    }

    /*************************************************************************/
    inline std::vector<ReductionAction<T_Variable, T_Expression>>
    extract_insensitive_variables(const bool a_IS_ENABLED_PARALLEL = false,
                                  const int  a_NUMBER_OF_THREADS   = 1) {
        auto &proxies = m_model_ptr->variable_proxies();
        std::vector<model_component::Variable<T_Variable, T_Expression> *>
            all_variables;
        for (auto &&proxy : proxies) {
            for (auto &&variable : proxy.flat_indexed_variables()) {
                if (!variable.is_fixed()) {
                    all_variables.push_back(&variable);
                }
            }
        }

        const int  TOTAL_VARIABLES = all_variables.size();
        const bool IS_MINIMIZATION = m_model_ptr->is_minimization();

#ifdef _OPENMP
        const int NUMBER_OF_THREADS =
            a_IS_ENABLED_PARALLEL ? a_NUMBER_OF_THREADS : 1;
#else
        const int NUMBER_OF_THREADS = 1;
#endif
        std::vector<std::vector<ReductionAction<T_Variable, T_Expression>>>
            thread_actions(NUMBER_OF_THREADS);

#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(static) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
        for (int i = 0; i < TOTAL_VARIABLES; i++) {
            int thread_id = 0;
#ifdef _OPENMP
            if (a_IS_ENABLED_PARALLEL) {
                thread_id = omp_get_thread_num();
            }
#endif
            const auto ACTIONS = this->extract_insensitive_variable(
                all_variables[i], IS_MINIMIZATION);
            thread_actions[thread_id].insert(thread_actions[thread_id].end(),
                                             ACTIONS.begin(), ACTIONS.end());
        }

        std::vector<ReductionAction<T_Variable, T_Expression>> actions;
        for (auto &actions_in_thread : thread_actions) {
            actions.insert(actions.end(), actions_in_thread.begin(),
                           actions_in_thread.end());
        }
        return actions;
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult remove_insensitive_variables(
        const bool a_IS_ENABLED_PRINT    = false,
        const bool a_IS_ENABLED_PARALLEL = false,
        const int  a_NUMBER_OF_THREADS   = 1) {
        const auto ACTIONS = this->extract_insensitive_variables(
            a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);
        const auto RESULT = this->apply(ACTIONS);
        if (a_IS_ENABLED_PRINT) {
            this->print(ACTIONS);
        }
        return RESULT;
    }

    /*************************************************************************/
    /// 2. Inactive binary variables
    /*************************************************************************/
    inline std::vector<ReductionAction<T_Variable, T_Expression>>
    extract_inactive_binary_variable(
        model_component::Variable<T_Variable, T_Expression> *a_variable_ptr,
        const bool                                           a_IS_MINIMIZATION) {
        std::vector<ReductionAction<T_Variable, T_Expression>> actions;
        if (a_variable_ptr->type() != model_component::VariableType::Binary) {
            return actions;
        }

        bool has_positive_less        = false;
        bool has_not_positive_less    = false;
        bool has_positive_greater     = false;
        bool has_not_positive_greater = false;

        for (const auto &sensitivity :
             a_variable_ptr->constraint_sensitivities()) {
            auto *constraint_ptr = sensitivity.first;
            if (!constraint_ptr->is_enabled()) {
                continue;
            }

            const auto SENSE = constraint_ptr->sense();
            if (SENSE == model_component::ConstraintSense::Equal) {
                return actions;
            }

            const auto SENSITIVITY = sensitivity.second;
            if (SENSE == model_component::ConstraintSense::Less) {
                if (SENSITIVITY > 0) {
                    has_positive_less = true;
                } else {
                    has_not_positive_less = true;
                }
            } else if (SENSE == model_component::ConstraintSense::Greater) {
                if (SENSITIVITY > 0) {
                    has_positive_greater = true;
                } else {
                    has_not_positive_greater = true;
                }
            }
        }

        const auto OBJECTIVE_SENSITIVITY =
            a_variable_ptr->objective_sensitivity();

        if ((OBJECTIVE_SENSITIVITY > 0 && a_IS_MINIMIZATION) ||
            (OBJECTIVE_SENSITIVITY < 0 && !a_IS_MINIMIZATION) ||
            std::fabs(OBJECTIVE_SENSITIVITY) < constant::EPSILON_10) {
            if (!has_not_positive_less && !has_positive_greater) {
                actions.push_back(
                    ReductionAction<T_Variable, T_Expression>::fix_variable(
                        a_variable_ptr, 0,
                        ReductionReason::InactiveBinaryZero));
                return actions;
            }
        }

        if ((OBJECTIVE_SENSITIVITY > 0 && !a_IS_MINIMIZATION) ||
            (OBJECTIVE_SENSITIVITY < 0 && a_IS_MINIMIZATION) ||
            std::fabs(OBJECTIVE_SENSITIVITY) < constant::EPSILON_10) {
            if (!has_positive_less && !has_not_positive_greater) {
                actions.push_back(
                    ReductionAction<T_Variable, T_Expression>::fix_variable(
                        a_variable_ptr, 1, ReductionReason::InactiveBinaryOne));
                return actions;
            }
        }
        return actions;
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult remove_inactive_binary_variable(
        model_component::Variable<T_Variable, T_Expression> *a_variable_ptr,
        const bool                                           a_IS_MINIMIZATION,
        const bool a_IS_ENABLED_PRINT = false) {
        const auto ACTIONS = this->extract_inactive_binary_variable(
            a_variable_ptr, a_IS_MINIMIZATION);
        const auto RESULT = this->apply(ACTIONS);
        if (a_IS_ENABLED_PRINT) {
            this->print(ACTIONS);
        }
        return RESULT;
    }

    /*************************************************************************/
    inline std::vector<ReductionAction<T_Variable, T_Expression>>
    extract_inactive_binary_variables(const bool a_IS_ENABLED_PARALLEL = false,
                                      const int  a_NUMBER_OF_THREADS   = 1) {
        auto &proxies = m_model_ptr->variable_proxies();
        std::vector<model_component::Variable<T_Variable, T_Expression> *>
            all_variables;
        for (auto &&proxy : proxies) {
            for (auto &&variable : proxy.flat_indexed_variables()) {
                if (!variable.is_fixed() &&
                    variable.type() == model_component::VariableType::Binary) {
                    all_variables.push_back(&variable);
                }
            }
        }

        const int  TOTAL_VARIABLES = all_variables.size();
        const bool IS_MINIMIZATION = m_model_ptr->is_minimization();

#ifdef _OPENMP
        const int NUMBER_OF_THREADS =
            a_IS_ENABLED_PARALLEL ? a_NUMBER_OF_THREADS : 1;
#else
        const int NUMBER_OF_THREADS = 1;
#endif
        std::vector<std::vector<ReductionAction<T_Variable, T_Expression>>>
            thread_actions(NUMBER_OF_THREADS);

#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(static) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
        for (int i = 0; i < TOTAL_VARIABLES; i++) {
            int thread_id = 0;
#ifdef _OPENMP
            if (a_IS_ENABLED_PARALLEL) {
                thread_id = omp_get_thread_num();
            }
#endif
            const auto ACTIONS = this->extract_inactive_binary_variable(
                all_variables[i], IS_MINIMIZATION);
            thread_actions[thread_id].insert(thread_actions[thread_id].end(),
                                             ACTIONS.begin(), ACTIONS.end());
        }

        std::vector<ReductionAction<T_Variable, T_Expression>> actions;
        for (auto &actions_in_thread : thread_actions) {
            actions.insert(actions.end(), actions_in_thread.begin(),
                           actions_in_thread.end());
        }
        return actions;
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult remove_inactive_binary_variables(
        const bool a_IS_ENABLED_PRINT    = false,
        const bool a_IS_ENABLED_PARALLEL = false,
        const int  a_NUMBER_OF_THREADS   = 1) {
        const auto ACTIONS = this->extract_inactive_binary_variables(
            a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);
        const auto RESULT = this->apply(ACTIONS);
        if (a_IS_ENABLED_PRINT) {
            this->print(ACTIONS);
        }
        return RESULT;
    }

    /*************************************************************************/
    /// 3. Redundant constraints with tightening variable bounds
    /*************************************************************************/
    inline std::vector<ReductionAction<T_Variable, T_Expression>>
    extract_redundant_constraint_with_tightening_variable_bound(
        model_component::Constraint<T_Variable, T_Expression>
            *a_constraint_ptr) {
        constexpr int BOUND_LIMIT = 100000;
        std::vector<ReductionAction<T_Variable, T_Expression>> actions;

        const auto &SENSITIVITIES =
            a_constraint_ptr->expression().sensitivities();
        const auto CONSTRAINT_CONSTANT_VALUE =
            a_constraint_ptr->expression().constant_value();

        double constraint_lower_bound      = CONSTRAINT_CONSTANT_VALUE;
        double constraint_upper_bound      = CONSTRAINT_CONSTANT_VALUE;
        double constraint_fixed_term_value = 0.0;

        int mutable_variable_count = 0;
        model_component::Variable<T_Variable, T_Expression>
                    *first_mutable_variable_ptr = nullptr;
        T_Expression first_mutable_coefficient  = 0;

        for (const auto &sensitivity : SENSITIVITIES) {
            auto      *variable_ptr = sensitivity.first;
            const auto COEFFICIENT  = sensitivity.second;
            if (variable_ptr->is_fixed()) {
                const auto TERM = COEFFICIENT * variable_ptr->value();
                constraint_lower_bound += TERM;
                constraint_upper_bound += TERM;
                constraint_fixed_term_value += TERM;
            } else {
                if (mutable_variable_count == 0) {
                    first_mutable_variable_ptr = variable_ptr;
                    first_mutable_coefficient  = COEFFICIENT;
                }
                mutable_variable_count++;
                if (COEFFICIENT > 0) {
                    constraint_lower_bound +=
                        COEFFICIENT * variable_ptr->lower_bound();
                    constraint_upper_bound +=
                        COEFFICIENT * variable_ptr->upper_bound();
                } else {
                    constraint_lower_bound +=
                        COEFFICIENT * variable_ptr->upper_bound();
                    constraint_upper_bound +=
                        COEFFICIENT * variable_ptr->lower_bound();
                }
            }
        }

        /// Check Infeasibility
        if ((a_constraint_ptr->sense() ==
                 model_component::ConstraintSense::Equal &&
             (constraint_lower_bound > constant::EPSILON ||
              constraint_upper_bound < -constant::EPSILON)) ||
            (a_constraint_ptr->sense() ==
                 model_component::ConstraintSense::Less &&
             constraint_lower_bound > constant::EPSILON) ||
            (a_constraint_ptr->sense() ==
                 model_component::ConstraintSense::Greater &&
             constraint_upper_bound < -constant::EPSILON)) {
            actions.push_back(
                ReductionAction<T_Variable, T_Expression>::infeasible(
                    a_constraint_ptr));
            return actions;
        }

        /// Check Redundant constraint
        if ((a_constraint_ptr->sense() ==
                 model_component::ConstraintSense::Equal &&
             constraint_lower_bound == 0 && constraint_upper_bound == 0) ||
            (a_constraint_ptr->sense() ==
                 model_component::ConstraintSense::Less &&
             constraint_upper_bound <= 0) ||
            (a_constraint_ptr->sense() ==
                 model_component::ConstraintSense::Greater &&
             constraint_lower_bound >= 0)) {
            actions.push_back(
                ReductionAction<T_Variable, T_Expression>::disable_constraint(
                    a_constraint_ptr, ReductionReason::RedundantConstraint));
            return actions;
        }

        /// Singleton constraint
        if (mutable_variable_count == 1) {
            auto variable_ptr = first_mutable_variable_ptr;
            auto coefficient  = first_mutable_coefficient;

            auto variable_lower_bound = variable_ptr->lower_bound();
            auto variable_upper_bound = variable_ptr->upper_bound();

            auto bound_temp =
                -(constraint_fixed_term_value + CONSTRAINT_CONSTANT_VALUE) /
                coefficient;

            if (a_constraint_ptr->sense() ==
                model_component::ConstraintSense::Equal) {
                actions.push_back(
                    ReductionAction<T_Variable, T_Expression>::
                        disable_constraint(
                            a_constraint_ptr,
                            ReductionReason::RedundantConstraint));
                actions.push_back(
                    ReductionAction<T_Variable, T_Expression>::fix_variable(
                        variable_ptr, bound_temp,
                        ReductionReason::ImplicitFixedVariable,
                        a_constraint_ptr));
            } else if ((a_constraint_ptr->sense() ==
                            model_component::ConstraintSense::Less &&
                        coefficient > 0) ||
                       (a_constraint_ptr->sense() ==
                            model_component::ConstraintSense::Greater &&
                        coefficient < 0)) {
                const double BOUND_FLOOR = std::floor(bound_temp);
                if (std::isfinite(BOUND_FLOOR) &&
                    std::abs(BOUND_FLOOR) < static_cast<double>(BOUND_LIMIT)) {
                    auto bound_floor = static_cast<T_Variable>(BOUND_FLOOR);
                    if (bound_floor < variable_upper_bound) {
                        actions.push_back(
                            ReductionAction<T_Variable, T_Expression>::
                                tighten_upper_bound(
                                    variable_ptr, bound_floor,
                                    variable_upper_bound,
                                    ReductionReason::TightenUpperBound,
                                    a_constraint_ptr));
                    }
                }
                actions.push_back(
                    ReductionAction<T_Variable, T_Expression>::
                        disable_constraint(
                            a_constraint_ptr,
                            ReductionReason::RedundantConstraint));
            } else if ((a_constraint_ptr->sense() ==
                            model_component::ConstraintSense::Greater &&
                        coefficient > 0) ||
                       (a_constraint_ptr->sense() ==
                            model_component::ConstraintSense::Less &&
                        coefficient < 0)) {
                const double BOUND_CEIL = std::ceil(bound_temp);
                if (std::isfinite(BOUND_CEIL) &&
                    std::abs(BOUND_CEIL) < static_cast<double>(BOUND_LIMIT)) {
                    auto bound_ceil = static_cast<T_Variable>(BOUND_CEIL);
                    if (bound_ceil > variable_lower_bound) {
                        actions.push_back(
                            ReductionAction<T_Variable, T_Expression>::
                                tighten_lower_bound(
                                    variable_ptr, bound_ceil,
                                    variable_lower_bound,
                                    ReductionReason::TightenLowerBound,
                                    a_constraint_ptr));
                    }
                }
                actions.push_back(
                    ReductionAction<T_Variable, T_Expression>::
                        disable_constraint(
                            a_constraint_ptr,
                            ReductionReason::RedundantConstraint));
            }
            return actions;
        }

        /// Tighten bounds based on the rest part
        for (const auto &sensitivity : SENSITIVITIES) {
            auto variable_ptr = sensitivity.first;
            auto coefficient  = sensitivity.second;
            if (variable_ptr->is_fixed() || coefficient <= 0) {
                continue;
            }

            auto variable_lower_bound = variable_ptr->lower_bound();
            auto variable_upper_bound = variable_ptr->upper_bound();

            if (a_constraint_ptr->is_greater_or_equal()) {
                auto bound_temp = -(constraint_upper_bound -
                                    coefficient * variable_upper_bound) /
                                  coefficient;
                const double BOUND_CEIL = std::ceil(bound_temp);
                if (std::isfinite(BOUND_CEIL) &&
                    std::abs(BOUND_CEIL) < static_cast<double>(BOUND_LIMIT)) {
                    auto bound_ceil = static_cast<T_Variable>(BOUND_CEIL);
                    if (bound_ceil > variable_lower_bound) {
                        actions.push_back(
                            ReductionAction<T_Variable, T_Expression>::
                                tighten_lower_bound(
                                    variable_ptr, bound_ceil,
                                    variable_lower_bound,
                                    ReductionReason::TightenLowerBound,
                                    a_constraint_ptr));
                    }
                }
            }
            if (a_constraint_ptr->is_less_or_equal()) {
                auto bound_temp = -(constraint_lower_bound -
                                    coefficient * variable_lower_bound) /
                                  coefficient;
                const double BOUND_FLOOR = std::floor(bound_temp);
                if (std::isfinite(BOUND_FLOOR) &&
                    std::abs(BOUND_FLOOR) < static_cast<double>(BOUND_LIMIT)) {
                    auto bound_floor = static_cast<T_Variable>(BOUND_FLOOR);
                    if (bound_floor < variable_upper_bound) {
                        actions.push_back(
                            ReductionAction<T_Variable, T_Expression>::
                                tighten_upper_bound(
                                    variable_ptr, bound_floor,
                                    variable_upper_bound,
                                    ReductionReason::TightenUpperBound,
                                    a_constraint_ptr));
                    }
                }
            }
        }

        for (const auto &sensitivity : SENSITIVITIES) {
            auto variable_ptr = sensitivity.first;
            auto coefficient  = sensitivity.second;
            if (variable_ptr->is_fixed() || coefficient > 0) {
                continue;
            }

            auto variable_lower_bound = variable_ptr->lower_bound();
            auto variable_upper_bound = variable_ptr->upper_bound();

            if (a_constraint_ptr->is_greater_or_equal()) {
                auto bound_temp = -(constraint_upper_bound -
                                    coefficient * variable_lower_bound) /
                                  coefficient;
                const double BOUND_FLOOR = std::floor(bound_temp);
                if (std::isfinite(BOUND_FLOOR) &&
                    std::abs(BOUND_FLOOR) < static_cast<double>(BOUND_LIMIT)) {
                    auto bound_floor = static_cast<T_Variable>(BOUND_FLOOR);
                    if (bound_floor < variable_upper_bound) {
                        actions.push_back(
                            ReductionAction<T_Variable, T_Expression>::
                                tighten_upper_bound(
                                    variable_ptr, bound_floor,
                                    variable_upper_bound,
                                    ReductionReason::TightenUpperBound,
                                    a_constraint_ptr));
                    }
                }
            }
            if (a_constraint_ptr->is_less_or_equal()) {
                auto bound_temp = -(constraint_lower_bound -
                                    coefficient * variable_upper_bound) /
                                  coefficient;
                const double BOUND_CEIL = std::ceil(bound_temp);
                if (std::isfinite(BOUND_CEIL) &&
                    std::abs(BOUND_CEIL) < static_cast<double>(BOUND_LIMIT)) {
                    auto bound_ceil = static_cast<T_Variable>(BOUND_CEIL);
                    if (bound_ceil > variable_lower_bound) {
                        actions.push_back(
                            ReductionAction<T_Variable, T_Expression>::
                                tighten_lower_bound(
                                    variable_ptr, bound_ceil,
                                    variable_lower_bound,
                                    ReductionReason::TightenLowerBound,
                                    a_constraint_ptr));
                    }
                }
            }
        }

        return actions;
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult
    remove_redundant_constraint_with_tightening_variable_bound(
        model_component::Constraint<T_Variable, T_Expression> *a_constraint_ptr,
        const bool a_IS_ENABLED_PRINT = false) {
        const auto ACTIONS =
            this->extract_redundant_constraint_with_tightening_variable_bound(
                a_constraint_ptr);
        const auto RESULT = this->apply(ACTIONS);
        if (a_IS_ENABLED_PRINT) {
            this->print(ACTIONS);
        }
        return RESULT;
    }

    /*************************************************************************/
    inline std::vector<ReductionAction<T_Variable, T_Expression>>
    extract_redundant_constraints_with_tightening_variable_bounds(
        const bool a_IS_ENABLED_PARALLEL = false,
        const int  a_NUMBER_OF_THREADS   = 1) {
        auto &proxies = m_model_ptr->constraint_proxies();
        std::vector<model_component::Constraint<T_Variable, T_Expression> *>
            all_constraints;
        for (auto &&proxy : proxies) {
            for (auto &&constraint : proxy.flat_indexed_constraints()) {
                if (constraint.is_enabled()) {
                    all_constraints.push_back(&constraint);
                }
            }
        }

        const int TOTAL_CONSTRAINTS = all_constraints.size();
#ifdef _OPENMP
        const int NUMBER_OF_THREADS =
            a_IS_ENABLED_PARALLEL ? a_NUMBER_OF_THREADS : 1;
#else
        const int NUMBER_OF_THREADS = 1;
#endif
        std::vector<std::vector<ReductionAction<T_Variable, T_Expression>>>
            thread_actions(NUMBER_OF_THREADS);

#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(static) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
        for (int i = 0; i < TOTAL_CONSTRAINTS; i++) {
            int thread_id = 0;
#ifdef _OPENMP
            if (a_IS_ENABLED_PARALLEL) {
                thread_id = omp_get_thread_num();
            }
#endif
            const auto ACTIONS =
                this->extract_redundant_constraint_with_tightening_variable_bound(
                    all_constraints[i]);
            thread_actions[thread_id].insert(thread_actions[thread_id].end(),
                                             ACTIONS.begin(), ACTIONS.end());
        }

        std::vector<ReductionAction<T_Variable, T_Expression>> actions;
        for (auto &actions_in_thread : thread_actions) {
            actions.insert(actions.end(), actions_in_thread.begin(),
                           actions_in_thread.end());
        }
        return actions;
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult
    remove_redundant_constraints_with_tightening_variable_bounds(
        const bool a_IS_ENABLED_PRINT    = false,
        const bool a_IS_ENABLED_PARALLEL = false,
        const int  a_NUMBER_OF_THREADS   = 1) {
        const auto ACTIONS =
            this->extract_redundant_constraints_with_tightening_variable_bounds(
                a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);
        const auto RESULT = this->apply(ACTIONS);
        if (a_IS_ENABLED_PRINT) {
            this->print(ACTIONS);
        }
        return RESULT;
    }

    /*************************************************************************/
    /// 4. Implicit fixed variables
    /*************************************************************************/
    inline std::vector<ReductionAction<T_Variable, T_Expression>>
    extract_implicit_fixed_variable(
        model_component::Variable<T_Variable, T_Expression> *a_variable_ptr) {
        std::vector<ReductionAction<T_Variable, T_Expression>> actions;
        const auto LOWER_BOUND = a_variable_ptr->lower_bound();
        const auto UPPER_BOUND = a_variable_ptr->upper_bound();
        if (LOWER_BOUND == UPPER_BOUND) {
            actions.push_back(
                ReductionAction<T_Variable, T_Expression>::fix_variable(
                    a_variable_ptr, LOWER_BOUND,
                    ReductionReason::ImplicitFixedVariable));
        }
        return actions;
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult remove_implicit_fixed_variable(
        model_component::Variable<T_Variable, T_Expression> *a_variable_ptr,
        const bool a_IS_ENABLED_PRINT = false) {
        const auto ACTIONS =
            this->extract_implicit_fixed_variable(a_variable_ptr);
        const auto RESULT = this->apply(ACTIONS);
        if (a_IS_ENABLED_PRINT) {
            this->print(ACTIONS);
        }
        return RESULT;
    }

    /*************************************************************************/
    inline std::vector<ReductionAction<T_Variable, T_Expression>>
    extract_implicit_fixed_variables(const bool a_IS_ENABLED_PARALLEL = false,
                                     const int  a_NUMBER_OF_THREADS   = 1) {
        auto &proxies = m_model_ptr->variable_proxies();
        std::vector<model_component::Variable<T_Variable, T_Expression> *>
            all_variables;
        for (auto &&proxy : proxies) {
            for (auto &&variable : proxy.flat_indexed_variables()) {
                if (!variable.is_fixed()) {
                    all_variables.push_back(&variable);
                }
            }
        }

        const int TOTAL_VARIABLES = all_variables.size();
#ifdef _OPENMP
        const int NUMBER_OF_THREADS =
            a_IS_ENABLED_PARALLEL ? a_NUMBER_OF_THREADS : 1;
#else
        const int NUMBER_OF_THREADS = 1;
#endif
        std::vector<std::vector<ReductionAction<T_Variable, T_Expression>>>
            thread_actions(NUMBER_OF_THREADS);

#ifdef _OPENMP
#pragma omp parallel for if (a_IS_ENABLED_PARALLEL) schedule(static) \
    num_threads(a_NUMBER_OF_THREADS)
#endif
        for (int i = 0; i < TOTAL_VARIABLES; i++) {
            int thread_id = 0;
#ifdef _OPENMP
            if (a_IS_ENABLED_PARALLEL) {
                thread_id = omp_get_thread_num();
            }
#endif
            const auto ACTIONS = this->extract_implicit_fixed_variable(
                all_variables[i]);
            thread_actions[thread_id].insert(thread_actions[thread_id].end(),
                                             ACTIONS.begin(), ACTIONS.end());
        }

        std::vector<ReductionAction<T_Variable, T_Expression>> actions;
        for (auto &actions_in_thread : thread_actions) {
            actions.insert(actions.end(), actions_in_thread.begin(),
                           actions_in_thread.end());
        }
        return actions;
    }

    /*************************************************************************/
    inline ProblemSizeReducerResult remove_implicit_fixed_variables(
        const bool a_IS_ENABLED_PRINT    = false,
        const bool a_IS_ENABLED_PARALLEL = false,
        const int  a_NUMBER_OF_THREADS   = 1) {
        const auto ACTIONS = this->extract_implicit_fixed_variables(
            a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS);
        const auto RESULT = this->apply(ACTIONS);
        if (a_IS_ENABLED_PRINT) {
            this->print(ACTIONS);
        }
        return RESULT;
    }

    /*************************************************************************/
    inline int variable_bound_update_count_in_preprocess(void) const {
        return m_variable_bound_update_count_in_preprocess;
    }

    /*************************************************************************/
    inline int variable_bound_update_count_in_optimization(void) const {
        return m_variable_bound_update_count_in_optimization;
    }

    /*************************************************************************/
    inline void set_is_preprocess(const bool a_IS_PREPROCESS) {
        m_is_preprocess = a_IS_PREPROCESS;
    }

    /*************************************************************************/
    inline bool is_preprocess(void) const {
        return m_is_preprocess;
    }
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
using ProblemSizeReducerBasic = ProblemSizeReducer<T_Variable, T_Expression>;

}  // namespace printemps::preprocess
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

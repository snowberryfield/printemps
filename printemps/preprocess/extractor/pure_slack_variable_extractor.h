/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PREPROCESS_EXTRACTOR_PURE_SLACK_VARIABLE_EXTRACTOR_H__
#define PRINTEMPS_PREPROCESS_EXTRACTOR_PURE_SLACK_VARIABLE_EXTRACTOR_H__

namespace printemps::preprocess {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct PureSlackVariableExtractorResult {
    std::vector<model_component::PureSlackVariable<T_Variable, T_Expression>>
        pure_slack_variables;
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class PureSlackVariableExtractor {
   public:
    inline static const std::string LABEL = "Pure Slack Variable Extractor";

   private:
    model::Model<T_Variable, T_Expression> *m_model_ptr;

   public:
    /*************************************************************************/
    PureSlackVariableExtractor(void) {
        this->initialize();
    }

    /*************************************************************************/
    PureSlackVariableExtractor(
        model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->setup(a_model_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->m_model_ptr = nullptr;
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression> *a_model_ptr) {
        this->initialize();
        this->m_model_ptr = a_model_ptr;
    }

   private:
    /*************************************************************************/
    inline double worst_case_variable_value(
        const model_component::Variable<T_Variable, T_Expression>
                  *a_VARIABLE_PTR,
        const bool a_MAXIMIZE_TERM,
        const std::unordered_set<
            const model_component::Variable<T_Variable, T_Expression> *>
            *a_CANDIDATE_PURE_SLACKS_PTR) const noexcept {
        if (a_VARIABLE_PTR->is_fixed()) {
            return static_cast<double>(a_VARIABLE_PTR->value());
        }
        const bool IS_PURE_SLACK =
            (a_CANDIDATE_PURE_SLACKS_PTR != nullptr)
                ? (a_CANDIDATE_PURE_SLACKS_PTR->find(a_VARIABLE_PTR) !=
                   a_CANDIDATE_PURE_SLACKS_PTR->end())
                : a_VARIABLE_PTR->is_pure_slack();

        if (a_MAXIMIZE_TERM) {
            if (a_VARIABLE_PTR->upper_bound() == constant::INT_HALF_MAX &&
                IS_PURE_SLACK) {
                return static_cast<double>(
                    std::max<T_Variable>(0, a_VARIABLE_PTR->lower_bound()));
            }
            return static_cast<double>(a_VARIABLE_PTR->upper_bound());
        } else {
            if (a_VARIABLE_PTR->lower_bound() == constant::INT_HALF_MIN &&
                IS_PURE_SLACK) {
                return static_cast<double>(
                    std::min<T_Variable>(0, a_VARIABLE_PTR->upper_bound()));
            }
            return static_cast<double>(a_VARIABLE_PTR->lower_bound());
        }
    }

    /*************************************************************************/
    inline double compute_expression_upper_bound_without(
        const model_component::Expression<T_Variable, T_Expression>
            &a_EXPRESSION,
        const model_component::Variable<T_Variable, T_Expression>
            *a_EXCLUDED_VARIABLE_PTR,
        const std::unordered_set<
            const model_component::Variable<T_Variable, T_Expression> *>
            *a_CANDIDATE_PURE_SLACKS_PTR) const {
        double upper_bound = static_cast<double>(a_EXPRESSION.constant_value());
        for (const auto &SENSITIVITY : a_EXPRESSION.sensitivities()) {
            const auto *VARIABLE_PTR = SENSITIVITY.first;
            if (VARIABLE_PTR == a_EXCLUDED_VARIABLE_PTR) {
                continue;
            }
            const double COEFFICIENT = static_cast<double>(SENSITIVITY.second);
            upper_bound += COEFFICIENT * this->worst_case_variable_value(
                                             VARIABLE_PTR, COEFFICIENT > 0.0,
                                             a_CANDIDATE_PURE_SLACKS_PTR);
        }
        return upper_bound;
    }

    /*************************************************************************/
    inline double compute_expression_lower_bound_without(
        const model_component::Expression<T_Variable, T_Expression>
            &a_EXPRESSION,
        const model_component::Variable<T_Variable, T_Expression>
            *a_EXCLUDED_VARIABLE_PTR,
        const std::unordered_set<
            const model_component::Variable<T_Variable, T_Expression> *>
            *a_CANDIDATE_PURE_SLACKS_PTR) const {
        double lower_bound = static_cast<double>(a_EXPRESSION.constant_value());
        for (const auto &SENSITIVITY : a_EXPRESSION.sensitivities()) {
            const auto *VARIABLE_PTR = SENSITIVITY.first;
            if (VARIABLE_PTR == a_EXCLUDED_VARIABLE_PTR) {
                continue;
            }
            const double COEFFICIENT = static_cast<double>(SENSITIVITY.second);
            lower_bound += COEFFICIENT * this->worst_case_variable_value(
                                             VARIABLE_PTR, COEFFICIENT < 0.0,
                                             a_CANDIDATE_PURE_SLACKS_PTR);
        }
        return lower_bound;
    }

   public:
    /*************************************************************************/
    inline model_component::PureSlackType classify_pure_slack(
        model_component::Variable<T_Variable, T_Expression> *a_variable_ptr) {
        if (a_variable_ptr == nullptr || a_variable_ptr->is_fixed() ||
            a_variable_ptr->is_dependent()) {
            return model_component::PureSlackType::None;
        }

        /**
         * Pure slack variable extraction targets Integer variables to allow
         * solvers like CDCL (which requires all mutable decision variables to
         * be binary or selection) to execute. Binary variables are not treated
         * as pure slacks because they serve as direct decision variables.
         */
        if (a_variable_ptr->type() != model_component::VariableType::Integer) {
            return model_component::PureSlackType::None;
        }

        /**
         * Selection variables must never be considered pure slacks.
         */
        if (a_variable_ptr->selection_ptr() != nullptr) {
            return model_component::PureSlackType::None;
        }

        const auto &SENSITIVITIES = a_variable_ptr->constraint_sensitivities();
        if (SENSITIVITIES.empty()) {
            return model_component::PureSlackType::None;
        }

        bool can_be_upper_relaxation = true;
        bool can_be_lower_relaxation = true;
        int  active_inequality_count = 0;

        for (const auto &SENSITIVITY : SENSITIVITIES) {
            auto *constraint_ptr = SENSITIVITY.first;

            /**
             * If the variable is involved in ANY equality constraint (even if
             * disabled or defining a dependent variable), it cannot be a pure
             * slack variable.
             */
            if (constraint_ptr->sense() ==
                model_component::ConstraintSense::Equal) {
                return model_component::PureSlackType::None;
            }

            /**
             * If the constraint defines a dependent variable, modifying this
             * variable would affect the dependent variable.
             */
            if (constraint_ptr->is_defining_dependent_variable()) {
                return model_component::PureSlackType::None;
            }

            if (!constraint_ptr->is_enabled()) {
                continue;
            }

            active_inequality_count++;
            const auto COEFFICIENT = SENSITIVITY.second;

            if (constraint_ptr->sense() ==
                model_component::ConstraintSense::Less) {
                if (COEFFICIENT > 0) {
                    can_be_upper_relaxation = false;
                }
                if (COEFFICIENT < 0) {
                    can_be_lower_relaxation = false;
                }
            } else if (constraint_ptr->sense() ==
                       model_component::ConstraintSense::Greater) {
                if (COEFFICIENT < 0) {
                    can_be_upper_relaxation = false;
                }
                if (COEFFICIENT > 0) {
                    can_be_lower_relaxation = false;
                }
            }
        }

        if (active_inequality_count == 0) {
            return model_component::PureSlackType::None;
        }

        if (can_be_upper_relaxation) {
            return model_component::PureSlackType::UpperRelaxation;
        }
        if (can_be_lower_relaxation) {
            return model_component::PureSlackType::LowerRelaxation;
        }

        return model_component::PureSlackType::None;
    }

    /*************************************************************************/
    inline T_Variable compute_safe_value(
        model_component::Variable<T_Variable, T_Expression> *a_variable_ptr,
        const model_component::PureSlackType                 a_SLACK_TYPE,
        const std::unordered_set<
            const model_component::Variable<T_Variable, T_Expression> *>
            *a_CANDIDATE_PURE_SLACKS_PTR) {
        if (a_SLACK_TYPE == model_component::PureSlackType::UpperRelaxation) {
            const double LOWER_BOUND =
                static_cast<double>(a_variable_ptr->lower_bound());
            const double UPPER_BOUND =
                static_cast<double>(a_variable_ptr->upper_bound());

            double max_required_value = LOWER_BOUND;
            for (const auto &SENSITIVITY :
                 a_variable_ptr->constraint_sensitivities()) {
                auto *constraint_ptr = SENSITIVITY.first;
                if (!constraint_ptr->is_enabled() ||
                    constraint_ptr->is_defining_dependent_variable()) {
                    continue;
                }
                const double COEFFICIENT =
                    static_cast<double>(SENSITIVITY.second);
                const auto &EXPRESSION = constraint_ptr->expression();

                if (constraint_ptr->sense() ==
                        model_component::ConstraintSense::Less &&
                    COEFFICIENT < 0.0) {
                    const double EXPRESSION_UPPER_BOUND =
                        this->compute_expression_upper_bound_without(
                            EXPRESSION, a_variable_ptr,
                            a_CANDIDATE_PURE_SLACKS_PTR);
                    const double REQUIRED_VALUE =
                        std::ceil(EXPRESSION_UPPER_BOUND / (-COEFFICIENT));
                    max_required_value =
                        std::max(max_required_value, REQUIRED_VALUE);
                } else if (constraint_ptr->sense() ==
                               model_component::ConstraintSense::Greater &&
                           COEFFICIENT > 0.0) {
                    const double EXPRESSION_LOWER_BOUND =
                        this->compute_expression_lower_bound_without(
                            EXPRESSION, a_variable_ptr,
                            a_CANDIDATE_PURE_SLACKS_PTR);
                    const double REQUIRED_VALUE =
                        std::ceil((-EXPRESSION_LOWER_BOUND) / COEFFICIENT);
                    max_required_value =
                        std::max(max_required_value, REQUIRED_VALUE);
                }
            }
            const double CLAMPED_VALUE = std::max(
                LOWER_BOUND,
                std::min(max_required_value,
                         std::min(UPPER_BOUND, static_cast<double>(
                                                   constant::INT_HALF_MAX))));
            return static_cast<T_Variable>(CLAMPED_VALUE);
        } else if (a_SLACK_TYPE ==
                   model_component::PureSlackType::LowerRelaxation) {
            const double LOWER_BOUND =
                static_cast<double>(a_variable_ptr->lower_bound());
            const double UPPER_BOUND =
                static_cast<double>(a_variable_ptr->upper_bound());

            double min_required_value = UPPER_BOUND;
            for (const auto &SENSITIVITY :
                 a_variable_ptr->constraint_sensitivities()) {
                auto *constraint_ptr = SENSITIVITY.first;
                if (!constraint_ptr->is_enabled() ||
                    constraint_ptr->is_defining_dependent_variable()) {
                    continue;
                }
                const double COEFFICIENT =
                    static_cast<double>(SENSITIVITY.second);
                const auto &EXPRESSION = constraint_ptr->expression();

                if (constraint_ptr->sense() ==
                        model_component::ConstraintSense::Less &&
                    COEFFICIENT > 0.0) {
                    const double EXPRESSION_UPPER_BOUND =
                        this->compute_expression_upper_bound_without(
                            EXPRESSION, a_variable_ptr,
                            a_CANDIDATE_PURE_SLACKS_PTR);
                    const double REQUIRED_VALUE =
                        std::floor((-EXPRESSION_UPPER_BOUND) / COEFFICIENT);
                    min_required_value =
                        std::min(min_required_value, REQUIRED_VALUE);
                } else if (constraint_ptr->sense() ==
                               model_component::ConstraintSense::Greater &&
                           COEFFICIENT < 0.0) {
                    const double EXPRESSION_LOWER_BOUND =
                        this->compute_expression_lower_bound_without(
                            EXPRESSION, a_variable_ptr,
                            a_CANDIDATE_PURE_SLACKS_PTR);
                    const double REQUIRED_VALUE =
                        std::floor(EXPRESSION_LOWER_BOUND / (-COEFFICIENT));
                    min_required_value =
                        std::min(min_required_value, REQUIRED_VALUE);
                }
            }
            const double MODEL_SIGN = (this->m_model_ptr != nullptr)
                                          ? this->m_model_ptr->sign()
                                          : 1.0;
            const double SIGNED_OBJECTIVE_SENSITIVITY =
                static_cast<double>(a_variable_ptr->objective_sensitivity()) *
                MODEL_SIGN;

            double target_value = LOWER_BOUND;
            if (SIGNED_OBJECTIVE_SENSITIVITY < -constant::EPSILON_10) {
                // Larger values improve the objective; take the maximum
                // allowable value.
                target_value = min_required_value;
            } else {
                // Smaller values improve or maintain the objective and relax
                // constraints; prefer the lower bound if finite, otherwise
                // bounded by min_required_value.
                if (LOWER_BOUND > static_cast<double>(constant::INT_HALF_MIN)) {
                    target_value = LOWER_BOUND;
                } else {
                    target_value = min_required_value;
                }
            }

            const double CLAMPED_VALUE = std::min(
                UPPER_BOUND,
                std::min(min_required_value,
                         std::max(target_value, static_cast<double>(
                                                    constant::INT_HALF_MIN))));
            return static_cast<T_Variable>(CLAMPED_VALUE);
        }
        return a_variable_ptr->value();
    }

    /*************************************************************************/
    inline std::vector<
        model_component::PureSlackVariable<T_Variable, T_Expression>>
    extract(void) {
        std::vector<
            model_component::PureSlackVariable<T_Variable, T_Expression>>
            pure_slack_variables;

        if (this->m_model_ptr == nullptr) {
            return pure_slack_variables;
        }

        std::unordered_set<
            const model_component::Variable<T_Variable, T_Expression> *>
            candidate_slacks;

        for (auto &&proxy : m_model_ptr->variable_proxies()) {
            for (auto &&variable : proxy.flat_indexed_variables()) {
                const auto SLACK_TYPE = this->classify_pure_slack(&variable);
                if (SLACK_TYPE == model_component::PureSlackType::None) {
                    continue;
                }
                const auto INITIAL_SAFE_VALUE =
                    (SLACK_TYPE ==
                     model_component::PureSlackType::UpperRelaxation)
                        ? variable.upper_bound()
                        : variable.lower_bound();
                candidate_slacks.insert(&variable);
                pure_slack_variables.emplace_back(&variable, SLACK_TYPE,
                                                  INITIAL_SAFE_VALUE);
            }
        }

        for (auto &pure_slack_variable : pure_slack_variables) {
            const auto SAFE_VALUE = this->compute_safe_value(
                pure_slack_variable.variable_ptr,
                pure_slack_variable.slack_type, &candidate_slacks);
            pure_slack_variable.safe_value = SAFE_VALUE;
        }

        return pure_slack_variables;
    }

    /*************************************************************************/
    inline void apply(const std::vector<model_component::PureSlackVariable<
                          T_Variable, T_Expression>> &a_ACTIONS) {
        if (this->m_model_ptr == nullptr) {
            return;
        }
        for (const auto &action : a_ACTIONS) {
            action.variable_ptr->set_pure_slack(action.slack_type,
                                                action.safe_value);
        }
        m_model_ptr->pure_slack_variables() = a_ACTIONS;
    }

    /*************************************************************************/
    inline std::string format_message(
        const model_component::PureSlackVariable<T_Variable, T_Expression>
            &a_ACTION) const {
        if (a_ACTION.variable_ptr == nullptr) {
            return "";
        }
        const std::string TYPE_STR =
            (a_ACTION.slack_type ==
             model_component::PureSlackType::UpperRelaxation)
                ? "upper"
                : "lower";
        return "Identify pure slack: " + a_ACTION.variable_ptr->name() +
               " (safe_value: " + std::to_string(a_ACTION.safe_value) +
               ", type: " + TYPE_STR + ")";
    }

    /*************************************************************************/
    inline void print(
        const PureSlackVariableExtractorResult<T_Variable, T_Expression>
            &a_RESULT) const {
        for (const auto &action : a_RESULT.pure_slack_variables) {
            const auto MESSAGE = this->format_message(action);
            if (!MESSAGE.empty()) {
                utility::print_message(MESSAGE, true);
            }
        }
    }

    /*************************************************************************/
    inline void tighten(const bool a_IS_ENABLED_PRINT) {
        if (this->m_model_ptr == nullptr) {
            return;
        }

        auto &pure_slack_variables = m_model_ptr->pure_slack_variables();
        if (pure_slack_variables.empty()) {
            return;
        }

        /**
         * First initialize all pure slack variables to their safe values so
         * that constraints containing multiple pure slack variables are
         * evaluated in the relaxed state assumed by the solver.
         */
        for (auto &pure_slack_variable : pure_slack_variables) {
            *(pure_slack_variable.variable_ptr) =
                pure_slack_variable.safe_value;
        }

        const double MODEL_SIGN = m_model_ptr->sign();
        int          count      = 0;
        for (auto &pure_slack_variable : pure_slack_variables) {
            auto        *variable_ptr = pure_slack_variable.variable_ptr;
            const double SIGNED_OBJECTIVE_SENSITIVITY =
                static_cast<double>(variable_ptr->objective_sensitivity()) *
                MODEL_SIGN;

            if (pure_slack_variable.slack_type ==
                model_component::PureSlackType::UpperRelaxation) {
                if (SIGNED_OBJECTIVE_SENSITIVITY < -constant::EPSILON_10) {
                    /**
                     * Larger values both relax constraints and improve the
                     * objective; keep safe_value.
                     */
                    count++;
                    continue;
                }

                double minimum_slack_value =
                    static_cast<double>(variable_ptr->lower_bound());
                for (const auto &SENSITIVITY :
                     variable_ptr->constraint_sensitivities()) {
                    auto *constraint_ptr = SENSITIVITY.first;
                    if (!constraint_ptr->is_enabled() ||
                        constraint_ptr->is_defining_dependent_variable()) {
                        continue;
                    }
                    const double COEFFICIENT =
                        static_cast<double>(SENSITIVITY.second);
                    const double VALUE = static_cast<double>(
                        constraint_ptr->expression().evaluate());

                    if (constraint_ptr->sense() ==
                            model_component::ConstraintSense::Less &&
                        COEFFICIENT < 0.0) {
                        const double EXPRESSION_WITHOUT_SLACK =
                            VALUE - COEFFICIENT * static_cast<double>(
                                                      variable_ptr->value());
                        const double REQUIRED_VALUE = std::ceil(
                            EXPRESSION_WITHOUT_SLACK / (-COEFFICIENT));
                        minimum_slack_value =
                            std::max(minimum_slack_value, REQUIRED_VALUE);
                    } else if (constraint_ptr->sense() ==
                                   model_component::ConstraintSense::Greater &&
                               COEFFICIENT > 0.0) {
                        const double EXPRESSION_WITHOUT_SLACK =
                            VALUE - COEFFICIENT * static_cast<double>(
                                                      variable_ptr->value());
                        const double REQUIRED_VALUE = std::ceil(
                            (-EXPRESSION_WITHOUT_SLACK) / COEFFICIENT);
                        minimum_slack_value =
                            std::max(minimum_slack_value, REQUIRED_VALUE);
                    }
                }
                const auto TIGHTENED_VALUE = static_cast<T_Variable>(std::max(
                    static_cast<double>(variable_ptr->lower_bound()),
                    std::min(static_cast<double>(variable_ptr->upper_bound()),
                             minimum_slack_value)));
                *variable_ptr              = TIGHTENED_VALUE;
                count++;
            } else if (pure_slack_variable.slack_type ==
                       model_component::PureSlackType::LowerRelaxation) {
                if (SIGNED_OBJECTIVE_SENSITIVITY > constant::EPSILON_10) {
                    /**
                     * Smaller values both relax constraints and improve the
                     * objective; keep safe_value.
                     */
                    count++;
                    continue;
                }

                double maximum_slack_value =
                    static_cast<double>(variable_ptr->upper_bound());
                for (const auto &SENSITIVITY :
                     variable_ptr->constraint_sensitivities()) {
                    auto *constraint_ptr = SENSITIVITY.first;
                    if (!constraint_ptr->is_enabled() ||
                        constraint_ptr->is_defining_dependent_variable()) {
                        continue;
                    }
                    const double COEFFICIENT =
                        static_cast<double>(SENSITIVITY.second);
                    const double VALUE = static_cast<double>(
                        constraint_ptr->expression().evaluate());

                    if (constraint_ptr->sense() ==
                            model_component::ConstraintSense::Less &&
                        COEFFICIENT > 0.0) {
                        const double EXPRESSION_WITHOUT_SLACK =
                            VALUE - COEFFICIENT * static_cast<double>(
                                                      variable_ptr->value());
                        const double REQUIRED_VALUE = std::floor(
                            (-EXPRESSION_WITHOUT_SLACK) / COEFFICIENT);
                        maximum_slack_value =
                            std::min(maximum_slack_value, REQUIRED_VALUE);
                    } else if (constraint_ptr->sense() ==
                                   model_component::ConstraintSense::Greater &&
                               COEFFICIENT < 0.0) {
                        const double EXPRESSION_WITHOUT_SLACK =
                            VALUE - COEFFICIENT * static_cast<double>(
                                                      variable_ptr->value());
                        const double REQUIRED_VALUE = std::floor(
                            EXPRESSION_WITHOUT_SLACK / (-COEFFICIENT));
                        maximum_slack_value =
                            std::min(maximum_slack_value, REQUIRED_VALUE);
                    }
                }
                const auto TIGHTENED_VALUE = static_cast<T_Variable>(std::max(
                    static_cast<double>(variable_ptr->lower_bound()),
                    std::min(static_cast<double>(variable_ptr->upper_bound()),
                             maximum_slack_value)));
                *variable_ptr              = TIGHTENED_VALUE;
                count++;
            }
        }

        utility::print_info(
            "Tightened " + std::to_string(count) +
                " pure slack variable(s) to minimal valid values.",
            a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline PureSlackVariableExtractorResult<T_Variable, T_Expression> run(
        const bool a_IS_ENABLED_PRINT) {
        utility::print_single_line(a_IS_ENABLED_PRINT);
        utility::print_message("Extracting pure slack variables...",
                               a_IS_ENABLED_PRINT);

        const auto ACTIONS = this->extract();
        this->apply(ACTIONS);

        const PureSlackVariableExtractorResult<T_Variable, T_Expression> RESULT{
            ACTIONS};

        if (a_IS_ENABLED_PRINT) {
            this->print(RESULT);
            utility::print_message("Done.", true);
        }
        return RESULT;
    }
};

}  // namespace printemps::preprocess
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

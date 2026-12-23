/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MODEL_HANDLER_EVALUATOR_H__
#define PRINTEMPS_MODEL_HANDLER_EVALUATOR_H__

namespace printemps::model_handler {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Evaluator {
   private:
    const model::Model<T_Variable, T_Expression>* m_model_ptr;

    /*************************************************************************/
    inline solution::SolutionScore create_solution_score(
        const double a_OBJECTIVE, const double a_TOTAL_VIOLATION,
        const double a_LOCAL_PENALTY,
        const bool   a_IS_FEASIBILITY_IMPROVABLE) const noexcept {
        const auto&  MODEL = *m_model_ptr;
        const double OBJECTIVE_IMPROVEMENT =
            MODEL.m_objective.value() * MODEL.sign() - a_OBJECTIVE;

        const double GLOBAL_PENALTY =
            a_TOTAL_VIOLATION * MODEL.m_global_penalty_coefficient;

        solution::SolutionScore score;
        score.objective                  = a_OBJECTIVE;
        score.objective_improvement      = OBJECTIVE_IMPROVEMENT;
        score.total_violation            = a_TOTAL_VIOLATION;
        score.local_penalty              = a_LOCAL_PENALTY;
        score.global_penalty             = GLOBAL_PENALTY;
        score.local_augmented_objective  = a_OBJECTIVE + a_LOCAL_PENALTY;
        score.global_augmented_objective = a_OBJECTIVE + GLOBAL_PENALTY;
        score.is_feasible = !(a_TOTAL_VIOLATION > constant::EPSILON);
        score.is_objective_improvable =
            OBJECTIVE_IMPROVEMENT > constant::EPSILON;
        score.is_feasibility_improvable = a_IS_FEASIBILITY_IMPROVABLE;
        return score;
    }

    /*************************************************************************/
   public:
    /*************************************************************************/
    inline solution::EvaluationScore create_evaluation_score(
        const double a_OBJECTIVE, const double a_TOTAL_VIOLATION,
        const double a_LOCAL_PENALTY,
        const bool   a_IS_FEASIBILITY_IMPROVABLE) const noexcept {
        const auto&  MODEL = *m_model_ptr;
        const double OBJECTIVE_IMPROVEMENT =
            MODEL.m_objective.value() * MODEL.sign() - a_OBJECTIVE;

        solution::EvaluationScore score;
        score.local_augmented_objective = a_OBJECTIVE + a_LOCAL_PENALTY;
        score.global_augmented_objective =
            a_OBJECTIVE +
            a_TOTAL_VIOLATION * MODEL.m_global_penalty_coefficient;

        score.flags =
            ((a_TOTAL_VIOLATION <= constant::EPSILON)
                 ? solution::EvaluationScore::FLAG_FEASIBLE
                 : 0) |
            ((OBJECTIVE_IMPROVEMENT > constant::EPSILON)
                 ? solution::EvaluationScore::FLAG_OBJECTIVE_IMPROVABLE
                 : 0) |
            (a_IS_FEASIBILITY_IMPROVABLE
                 ? solution::EvaluationScore::FLAG_FEASIBILITY_IMPROVABLE
                 : 0);
        return score;
    }

   private:
    /*************************************************************************/
    template <class T_Score>
    inline T_Score create_score_dispatch(
        const double a_OBJECTIVE, const double a_TOTAL_VIOLATION,
        const double a_LOCAL_PENALTY,
        const bool   a_IS_FEASIBILITY_IMPROVABLE) const noexcept {
        if constexpr (std::is_same_v<T_Score, solution::EvaluationScore>) {
            return this->create_evaluation_score(a_OBJECTIVE, a_TOTAL_VIOLATION,
                                                 a_LOCAL_PENALTY,
                                                 a_IS_FEASIBILITY_IMPROVABLE);
        } else {
            return this->create_solution_score(a_OBJECTIVE, a_TOTAL_VIOLATION,
                                               a_LOCAL_PENALTY,
                                               a_IS_FEASIBILITY_IMPROVABLE);
        }
    }

   public:
    /*************************************************************************/
    Evaluator(void) {
        this->initialize();
    }

    /*************************************************************************/
    Evaluator(const model::Model<T_Variable, T_Expression>* a_MODEL_PTR) {
        this->setup(a_MODEL_PTR);
    }

    /*************************************************************************/
    inline void initialize(void) noexcept {
        m_model_ptr = nullptr;
    }

    /*************************************************************************/
    inline void setup(
        const model::Model<T_Variable, T_Expression>* a_MODEL_PTR) noexcept {
        this->initialize();
        m_model_ptr = a_MODEL_PTR;
    }

    /*************************************************************************/
    inline solution::SolutionScore evaluate(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE)
        const noexcept {
        const auto& MODEL = *m_model_ptr;

        double total_violation = 0.0;
        double local_penalty   = 0.0;

        const int CONSTRAINT_PROXIES_SIZE   = MODEL.m_constraint_proxies.size();
        bool      is_feasibility_improvable = false;

        for (int i = 0; i < CONSTRAINT_PROXIES_SIZE; i++) {
            auto& constraints =
                MODEL.m_constraint_proxies[i].flat_indexed_constraints();

            const int CONSTRAINTS_SIZE = constraints.size();
            for (int j = 0; j < CONSTRAINTS_SIZE; j++) {
                if (!constraints[j].is_enabled()) {
                    continue;
                }
                double constraint_value =
                    constraints[j].evaluate_constraint(a_MOVE);
                double positive_part = std::max(constraint_value, 0.0);
                double negative_part = std::max(-constraint_value, 0.0);
                double violation     = 0.0;

                if (constraints[j].is_less_or_equal()) {
                    violation = positive_part;
                    total_violation += violation;
                    if (violation + constant::EPSILON <
                        constraints[j].positive_part()) {
                        is_feasibility_improvable = true;
                    }
                    local_penalty +=
                        violation *
                        constraints[j].local_penalty_coefficient_less();
                }

                if (constraints[j].is_greater_or_equal()) {
                    violation = negative_part;
                    total_violation += violation;
                    if (violation + constant::EPSILON <
                        constraints[j].negative_part()) {
                        is_feasibility_improvable = true;
                    }
                    local_penalty +=
                        violation *
                        constraints[j].local_penalty_coefficient_greater();
                }
            }
        }

        const double OBJECTIVE =
            MODEL.m_is_defined_objective
                ? MODEL.m_objective.evaluate(a_MOVE) * MODEL.sign()
                : 0.0;

        return this->create_solution_score(OBJECTIVE, total_violation,
                                           local_penalty,
                                           is_feasibility_improvable);
    }

    /*************************************************************************/
    template <bool T_IgnoreEvaluation   = true,  //
              bool T_AllCoefficientsOne = false,
              class T_Score             = solution::SolutionScore>
    inline T_Score evaluate(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE,
        const solution::SolutionScore& a_CURRENT_SCORE) const noexcept {
        if (a_MOVE.is_binary_move) {
            return this->evaluate_binary<T_IgnoreEvaluation,
                                         T_AllCoefficientsOne, T_Score>(
                a_MOVE, a_CURRENT_SCORE);
        } else if (a_MOVE.is_univariable_move) {
            return this->evaluate_single<T_IgnoreEvaluation,
                                         T_AllCoefficientsOne, T_Score>(
                a_MOVE, a_CURRENT_SCORE);
        } else if (a_MOVE.is_selection_move) {
            return this->evaluate_selection<T_IgnoreEvaluation,
                                            T_AllCoefficientsOne, T_Score>(
                a_MOVE, a_CURRENT_SCORE);
        } else if (a_MOVE.is_bivariable_move ||
                   a_MOVE.general.alterations.size() == 2) {
            return this->evaluate_two_variables<false, T_IgnoreEvaluation,
                                                T_AllCoefficientsOne, T_Score>(
                a_MOVE, a_CURRENT_SCORE);
        } else {
            return this->evaluate_multi<T_AllCoefficientsOne, T_Score>(
                a_MOVE, a_CURRENT_SCORE);
        }
    }

    /*************************************************************************/
    template <bool T_IgnoreEvaluation   = true,  //
              bool T_AllCoefficientsOne = false,
              class T_Score             = solution::SolutionScore>
    inline T_Score evaluate_binary(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE,
        const solution::SolutionScore& a_CURRENT_SCORE) const noexcept {
        const auto& MODEL = *m_model_ptr;

        double diff_total_violation = 0.0;
        double diff_local_penalty   = 0.0;
        double constraint_value     = 0.0;
        double violation_diff       = 0.0;

        bool is_feasibility_improvable = false;

        const auto* VARIABLE_PTR   = a_MOVE.univariable.variable_ptr;
        const bool  IS_FLIP_TO_ONE = (VARIABLE_PTR->value() == 0);

        const bool IS_UNIT_COEFFICIENT =
            T_AllCoefficientsOne ||
            VARIABLE_PTR->is_all_one_constraint_coefficients();

        const int NUMBER_OF_CONSTRAINTS = VARIABLE_PTR->number_of_constraints();

        if (IS_UNIT_COEFFICIENT) {
            const auto* const* constraint_ptrs =
                VARIABLE_PTR->constraint_compact_ptrs_data();

            if (IS_FLIP_TO_ONE) {
                for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                    const auto& CONSTRAINT_COMPACT = *constraint_ptrs[i];

                    if constexpr (T_IgnoreEvaluation) {
                        if (CONSTRAINT_COMPACT.flags &
                            model_component::
                                CONSTRAINT_COMPACT_EVALUATION_IGNORABLE) {
                            continue;
                        }
                    } else {
                        if ((CONSTRAINT_COMPACT.flags &
                             model_component::CONSTRAINT_COMPACT_ENABLED) ==
                            0) {
                            continue;
                        }
                    }

                    constraint_value = CONSTRAINT_COMPACT.constraint_value + 1;

                    double violation_difference = 0.0;
                    if (CONSTRAINT_COMPACT.flags &
                        model_component::CONSTRAINT_COMPACT_LESS_OR_EQUAL) {
                        diff_total_violation +=
                            (violation_diff =
                                 std::max(constraint_value, 0.0) -
                                 std::max(CONSTRAINT_COMPACT.constraint_value,
                                          0.0));

                        diff_local_penalty +=
                            violation_diff *
                            CONSTRAINT_COMPACT.local_penalty_coefficient_less;
                        violation_difference += violation_diff;
                    }

                    if (CONSTRAINT_COMPACT.flags &
                        model_component::CONSTRAINT_COMPACT_GREATER_OR_EQUAL) {
                        diff_total_violation +=
                            (violation_diff =
                                 -(std::min(constraint_value, 0.0) -
                                   std::min(CONSTRAINT_COMPACT.constraint_value,
                                            0.0)));

                        diff_local_penalty +=
                            violation_diff *
                            CONSTRAINT_COMPACT
                                .local_penalty_coefficient_greater;
                        violation_difference += violation_diff;
                    }

                    is_feasibility_improvable |=
                        violation_difference < -constant::EPSILON;
                }
            } else {
                for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                    const auto& CONSTRAINT_COMPACT = *constraint_ptrs[i];

                    if constexpr (T_IgnoreEvaluation) {
                        if (CONSTRAINT_COMPACT.flags &
                            model_component::
                                CONSTRAINT_COMPACT_EVALUATION_IGNORABLE) {
                            continue;
                        }
                    } else {
                        if ((CONSTRAINT_COMPACT.flags &
                             model_component::CONSTRAINT_COMPACT_ENABLED) ==
                            0) {
                            continue;
                        }
                    }

                    constraint_value = CONSTRAINT_COMPACT.constraint_value - 1;

                    double violation_difference = 0.0;
                    if (CONSTRAINT_COMPACT.flags &
                        model_component::CONSTRAINT_COMPACT_LESS_OR_EQUAL) {
                        diff_total_violation +=
                            (violation_diff =
                                 std::max(constraint_value, 0.0) -
                                 std::max(CONSTRAINT_COMPACT.constraint_value,
                                          0.0));

                        diff_local_penalty +=
                            violation_diff *
                            CONSTRAINT_COMPACT.local_penalty_coefficient_less;
                        violation_difference += violation_diff;
                    }

                    if (CONSTRAINT_COMPACT.flags &
                        model_component::CONSTRAINT_COMPACT_GREATER_OR_EQUAL) {
                        diff_total_violation +=
                            (violation_diff =
                                 -(std::min(constraint_value, 0.0) -
                                   std::min(CONSTRAINT_COMPACT.constraint_value,
                                            0.0)));

                        diff_local_penalty +=
                            violation_diff *
                            CONSTRAINT_COMPACT
                                .local_penalty_coefficient_greater;
                        violation_difference += violation_diff;
                    }

                    is_feasibility_improvable |=
                        violation_difference < -constant::EPSILON;
                }
            }
        } else {
            const auto* SENSITIVITIES =
                VARIABLE_PTR->constraint_sensitivities_compact_data();

            if (IS_FLIP_TO_ONE) {
                for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                    const auto& SENSITIVITY        = SENSITIVITIES[i];
                    const auto& CONSTRAINT_COMPACT = *SENSITIVITY.first;

                    if constexpr (T_IgnoreEvaluation) {
                        if (CONSTRAINT_COMPACT.flags &
                            model_component::
                                CONSTRAINT_COMPACT_EVALUATION_IGNORABLE) {
                            continue;
                        }
                    } else {
                        if ((CONSTRAINT_COMPACT.flags &
                             model_component::CONSTRAINT_COMPACT_ENABLED) ==
                            0) {
                            continue;
                        }
                    }

                    constraint_value = CONSTRAINT_COMPACT.constraint_value +
                                       SENSITIVITY.second;

                    double violation_difference = 0.0;
                    if (CONSTRAINT_COMPACT.flags &
                        model_component::CONSTRAINT_COMPACT_LESS_OR_EQUAL) {
                        diff_total_violation +=
                            (violation_diff =
                                 std::max(constraint_value, 0.0) -
                                 std::max(CONSTRAINT_COMPACT.constraint_value,
                                          0.0));

                        diff_local_penalty +=
                            violation_diff *
                            CONSTRAINT_COMPACT.local_penalty_coefficient_less;
                        violation_difference += violation_diff;
                    }

                    if (CONSTRAINT_COMPACT.flags &
                        model_component::CONSTRAINT_COMPACT_GREATER_OR_EQUAL) {
                        diff_total_violation +=
                            (violation_diff =
                                 -(std::min(constraint_value, 0.0) -
                                   std::min(CONSTRAINT_COMPACT.constraint_value,
                                            0.0)));

                        diff_local_penalty +=
                            violation_diff *
                            CONSTRAINT_COMPACT
                                .local_penalty_coefficient_greater;
                        violation_difference += violation_diff;
                    }

                    is_feasibility_improvable |=
                        violation_difference < -constant::EPSILON;
                }
            } else {
                for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                    const auto& SENSITIVITY        = SENSITIVITIES[i];
                    const auto& CONSTRAINT_COMPACT = *SENSITIVITY.first;

                    if constexpr (T_IgnoreEvaluation) {
                        if (CONSTRAINT_COMPACT.flags &
                            model_component::
                                CONSTRAINT_COMPACT_EVALUATION_IGNORABLE) {
                            continue;
                        }
                    } else {
                        if ((CONSTRAINT_COMPACT.flags &
                             model_component::CONSTRAINT_COMPACT_ENABLED) ==
                            0) {
                            continue;
                        }
                    }

                    constraint_value = CONSTRAINT_COMPACT.constraint_value -
                                       SENSITIVITY.second;

                    double violation_difference = 0.0;
                    if (CONSTRAINT_COMPACT.flags &
                        model_component::CONSTRAINT_COMPACT_LESS_OR_EQUAL) {
                        diff_total_violation +=
                            (violation_diff =
                                 std::max(constraint_value, 0.0) -
                                 std::max(CONSTRAINT_COMPACT.constraint_value,
                                          0.0));

                        diff_local_penalty +=
                            violation_diff *
                            CONSTRAINT_COMPACT.local_penalty_coefficient_less;
                        violation_difference += violation_diff;
                    }

                    if (CONSTRAINT_COMPACT.flags &
                        model_component::CONSTRAINT_COMPACT_GREATER_OR_EQUAL) {
                        diff_total_violation +=
                            (violation_diff =
                                 -(std::min(constraint_value, 0.0) -
                                   std::min(CONSTRAINT_COMPACT.constraint_value,
                                            0.0)));

                        diff_local_penalty +=
                            violation_diff *
                            CONSTRAINT_COMPACT
                                .local_penalty_coefficient_greater;
                        violation_difference += violation_diff;
                    }

                    is_feasibility_improvable |=
                        violation_difference < -constant::EPSILON;
                }
            }
        }

        const double OBJECTIVE =
            MODEL.m_is_defined_objective
                ? (MODEL.m_objective.value() +
                   (IS_FLIP_TO_ONE ? VARIABLE_PTR->objective_sensitivity()
                                   : -VARIABLE_PTR->objective_sensitivity())) *
                      MODEL.sign()
                : 0.0;

        const double TOTAL_VIOLATION =
            a_CURRENT_SCORE.total_violation + diff_total_violation;
        const double LOCAL_PENALTY =
            a_CURRENT_SCORE.local_penalty + diff_local_penalty;

        return this->create_score_dispatch<T_Score>(OBJECTIVE, TOTAL_VIOLATION,
                                                    LOCAL_PENALTY,
                                                    is_feasibility_improvable);
    }

    /*************************************************************************/
    template <bool T_IgnoreEvaluation   = true,  //
              bool T_AllCoefficientsOne = false>
    inline solution::EvaluationScoreDiff evaluate_binary_diff(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE)
        const noexcept {
        const auto& MODEL = *m_model_ptr;

        solution::EvaluationScoreDiff diff;

        double diff_total_violation = 0.0;
        double diff_local_penalty   = 0.0;
        double constraint_value     = 0.0;
        double violation_diff       = 0.0;

        bool is_feasibility_improvable = false;

        const auto* VARIABLE_PTR   = a_MOVE.univariable.variable_ptr;
        const bool  IS_FLIP_TO_ONE = (VARIABLE_PTR->value() == 0);

        const bool IS_UNIT_COEFFICIENT =
            T_AllCoefficientsOne ||
            VARIABLE_PTR->is_all_one_constraint_coefficients();

        const int NUMBER_OF_CONSTRAINTS = VARIABLE_PTR->number_of_constraints();

        if (IS_UNIT_COEFFICIENT) {
            const auto* const* constraint_ptrs =
                VARIABLE_PTR->constraint_compact_ptrs_data();

            if (IS_FLIP_TO_ONE) {
                for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                    const auto& CONSTRAINT_COMPACT = *constraint_ptrs[i];

                    if constexpr (T_IgnoreEvaluation) {
                        if (CONSTRAINT_COMPACT.flags &
                            model_component::
                                CONSTRAINT_COMPACT_EVALUATION_IGNORABLE) {
                            continue;
                        }
                    } else {
                        if ((CONSTRAINT_COMPACT.flags &
                             model_component::CONSTRAINT_COMPACT_ENABLED) ==
                            0) {
                            continue;
                        }
                    }

                    constraint_value = CONSTRAINT_COMPACT.constraint_value + 1;

                    double violation_difference = 0.0;
                    if (CONSTRAINT_COMPACT.flags &
                        model_component::CONSTRAINT_COMPACT_LESS_OR_EQUAL) {
                        diff_total_violation +=
                            (violation_diff =
                                 std::max(constraint_value, 0.0) -
                                 std::max(CONSTRAINT_COMPACT.constraint_value,
                                          0.0));

                        diff_local_penalty +=
                            violation_diff *
                            CONSTRAINT_COMPACT.local_penalty_coefficient_less;
                        violation_difference += violation_diff;
                    }

                    if (CONSTRAINT_COMPACT.flags &
                        model_component::CONSTRAINT_COMPACT_GREATER_OR_EQUAL) {
                        diff_total_violation +=
                            (violation_diff =
                                 -(std::min(constraint_value, 0.0) -
                                   std::min(CONSTRAINT_COMPACT.constraint_value,
                                            0.0)));

                        diff_local_penalty +=
                            violation_diff *
                            CONSTRAINT_COMPACT
                                .local_penalty_coefficient_greater;
                        violation_difference += violation_diff;
                    }

                    is_feasibility_improvable |=
                        violation_difference < -constant::EPSILON;
                }
            } else {
                for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                    const auto& CONSTRAINT_COMPACT = *constraint_ptrs[i];

                    if constexpr (T_IgnoreEvaluation) {
                        if (CONSTRAINT_COMPACT.flags &
                            model_component::
                                CONSTRAINT_COMPACT_EVALUATION_IGNORABLE) {
                            continue;
                        }
                    } else {
                        if ((CONSTRAINT_COMPACT.flags &
                             model_component::CONSTRAINT_COMPACT_ENABLED) ==
                            0) {
                            continue;
                        }
                    }

                    constraint_value = CONSTRAINT_COMPACT.constraint_value - 1;

                    double violation_difference = 0.0;
                    if (CONSTRAINT_COMPACT.flags &
                        model_component::CONSTRAINT_COMPACT_LESS_OR_EQUAL) {
                        diff_total_violation +=
                            (violation_diff =
                                 std::max(constraint_value, 0.0) -
                                 std::max(CONSTRAINT_COMPACT.constraint_value,
                                          0.0));

                        diff_local_penalty +=
                            violation_diff *
                            CONSTRAINT_COMPACT.local_penalty_coefficient_less;
                        violation_difference += violation_diff;
                    }

                    if (CONSTRAINT_COMPACT.flags &
                        model_component::CONSTRAINT_COMPACT_GREATER_OR_EQUAL) {
                        diff_total_violation +=
                            (violation_diff =
                                 -(std::min(constraint_value, 0.0) -
                                   std::min(CONSTRAINT_COMPACT.constraint_value,
                                            0.0)));

                        diff_local_penalty +=
                            violation_diff *
                            CONSTRAINT_COMPACT
                                .local_penalty_coefficient_greater;
                        violation_difference += violation_diff;
                    }

                    is_feasibility_improvable |=
                        violation_difference < -constant::EPSILON;
                }
            }
        } else {
            const auto* SENSITIVITIES =
                VARIABLE_PTR->constraint_sensitivities_compact_data();

            for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                const auto& SENSITIVITY        = SENSITIVITIES[i];
                const auto& CONSTRAINT_COMPACT = *SENSITIVITY.first;

                if constexpr (T_IgnoreEvaluation) {
                    if (CONSTRAINT_COMPACT.flags &
                        model_component::
                            CONSTRAINT_COMPACT_EVALUATION_IGNORABLE) {
                        continue;
                    }
                } else {
                    if ((CONSTRAINT_COMPACT.flags &
                         model_component::CONSTRAINT_COMPACT_ENABLED) == 0) {
                        continue;
                    }
                }

                constraint_value =
                    CONSTRAINT_COMPACT.constraint_value +
                    (IS_FLIP_TO_ONE ? SENSITIVITY.second : -SENSITIVITY.second);

                double violation_difference = 0.0;
                if (CONSTRAINT_COMPACT.flags &
                    model_component::CONSTRAINT_COMPACT_LESS_OR_EQUAL) {
                    diff_total_violation +=
                        (violation_diff =
                             std::max(constraint_value, 0.0) -
                             std::max(CONSTRAINT_COMPACT.constraint_value,
                                      0.0));

                    diff_local_penalty +=
                        violation_diff *
                        CONSTRAINT_COMPACT.local_penalty_coefficient_less;
                    violation_difference += violation_diff;
                }

                if (CONSTRAINT_COMPACT.flags &
                    model_component::CONSTRAINT_COMPACT_GREATER_OR_EQUAL) {
                    diff_total_violation +=
                        (violation_diff =
                             -(std::min(constraint_value, 0.0) -
                               std::min(CONSTRAINT_COMPACT.constraint_value,
                                        0.0)));

                    diff_local_penalty +=
                        violation_diff *
                        CONSTRAINT_COMPACT.local_penalty_coefficient_greater;
                    violation_difference += violation_diff;
                }

                is_feasibility_improvable |=
                    violation_difference < -constant::EPSILON;
            }
        }

        const double DIFF_OBJECTIVE =
            MODEL.m_is_defined_objective
                ? ((IS_FLIP_TO_ONE ? VARIABLE_PTR->objective_sensitivity()
                                   : -VARIABLE_PTR->objective_sensitivity())) *
                      MODEL.sign()
                : 0.0;

        diff.diff_local_augmented_objective =
            DIFF_OBJECTIVE + diff_local_penalty;
        diff.diff_global_augmented_objective =
            DIFF_OBJECTIVE +
            diff_total_violation * MODEL.m_global_penalty_coefficient;
        diff.flags =
            ((DIFF_OBJECTIVE < -constant::EPSILON)
                 ? solution::EvaluationScoreDiff::FLAG_OBJECTIVE_IMPROVABLE
                 : 0) |
            (is_feasibility_improvable
                 ? solution::EvaluationScoreDiff::FLAG_FEASIBILITY_IMPROVABLE
                 : 0);
        return diff;
    }

    /*************************************************************************/
    template <bool T_IgnoreEvaluation   = true,  //
              bool T_AllCoefficientsOne = false>
    inline solution::EvaluationScoreDiff evaluate_integer_diff(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE)
        const noexcept {
        const auto& MODEL = *m_model_ptr;

        solution::EvaluationScoreDiff diff;

        double diff_total_violation = 0.0;
        double diff_local_penalty   = 0.0;
        double constraint_value     = 0.0;
        double violation_diff       = 0.0;

        bool is_feasibility_improvable = false;

        const auto* VARIABLE_PTR = a_MOVE.univariable.variable_ptr;
        const auto  VARIABLE_VALUE_DIFF =
            a_MOVE.univariable.target_value - VARIABLE_PTR->value();
        const T_Expression VALUE_DIFF =
            static_cast<T_Expression>(VARIABLE_VALUE_DIFF);

        const bool IS_UNIT_COEFFICIENT =
            T_AllCoefficientsOne ||
            VARIABLE_PTR->is_all_one_constraint_coefficients();

        const int NUMBER_OF_CONSTRAINTS = VARIABLE_PTR->number_of_constraints();

        if (IS_UNIT_COEFFICIENT) {
            const auto* const* constraint_ptrs =
                VARIABLE_PTR->constraint_compact_ptrs_data();

            for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                const auto& CONSTRAINT_COMPACT = *constraint_ptrs[i];

                if constexpr (T_IgnoreEvaluation) {
                    if (CONSTRAINT_COMPACT.flags &
                        model_component::
                            CONSTRAINT_COMPACT_EVALUATION_IGNORABLE) {
                        continue;
                    }
                } else {
                    if ((CONSTRAINT_COMPACT.flags &
                         model_component::CONSTRAINT_COMPACT_ENABLED) == 0) {
                        continue;
                    }
                }

                constraint_value =
                    CONSTRAINT_COMPACT.constraint_value + VALUE_DIFF;

                double violation_difference = 0.0;
                if (CONSTRAINT_COMPACT.flags &
                    model_component::CONSTRAINT_COMPACT_LESS_OR_EQUAL) {
                    diff_total_violation +=
                        (violation_diff =
                             std::max(constraint_value, 0.0) -
                             std::max(CONSTRAINT_COMPACT.constraint_value,
                                      0.0));

                    diff_local_penalty +=
                        violation_diff *
                        CONSTRAINT_COMPACT.local_penalty_coefficient_less;
                    violation_difference += violation_diff;
                }

                if (CONSTRAINT_COMPACT.flags &
                    model_component::CONSTRAINT_COMPACT_GREATER_OR_EQUAL) {
                    diff_total_violation +=
                        (violation_diff =
                             -(std::min(constraint_value, 0.0) -
                               std::min(CONSTRAINT_COMPACT.constraint_value,
                                        0.0)));

                    diff_local_penalty +=
                        violation_diff *
                        CONSTRAINT_COMPACT.local_penalty_coefficient_greater;
                    violation_difference += violation_diff;
                }

                is_feasibility_improvable |=
                    violation_difference < -constant::EPSILON;
            }
        } else {
            const auto* SENSITIVITIES =
                VARIABLE_PTR->constraint_sensitivities_compact_data();

            for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                const auto& SENSITIVITY        = SENSITIVITIES[i];
                const auto& CONSTRAINT_COMPACT = *SENSITIVITY.first;

                if constexpr (T_IgnoreEvaluation) {
                    if (CONSTRAINT_COMPACT.flags &
                        model_component::
                            CONSTRAINT_COMPACT_EVALUATION_IGNORABLE) {
                        continue;
                    }
                } else {
                    if ((CONSTRAINT_COMPACT.flags &
                         model_component::CONSTRAINT_COMPACT_ENABLED) == 0) {
                        continue;
                    }
                }

                constraint_value = CONSTRAINT_COMPACT.constraint_value +
                                   SENSITIVITY.second * VALUE_DIFF;

                double violation_difference = 0.0;
                if (CONSTRAINT_COMPACT.flags &
                    model_component::CONSTRAINT_COMPACT_LESS_OR_EQUAL) {
                    diff_total_violation +=
                        (violation_diff =
                             std::max(constraint_value, 0.0) -
                             std::max(CONSTRAINT_COMPACT.constraint_value,
                                      0.0));

                    diff_local_penalty +=
                        violation_diff *
                        CONSTRAINT_COMPACT.local_penalty_coefficient_less;
                    violation_difference += violation_diff;
                }

                if (CONSTRAINT_COMPACT.flags &
                    model_component::CONSTRAINT_COMPACT_GREATER_OR_EQUAL) {
                    diff_total_violation +=
                        (violation_diff =
                             -(std::min(constraint_value, 0.0) -
                               std::min(CONSTRAINT_COMPACT.constraint_value,
                                        0.0)));

                    diff_local_penalty +=
                        violation_diff *
                        CONSTRAINT_COMPACT.local_penalty_coefficient_greater;
                    violation_difference += violation_diff;
                }

                is_feasibility_improvable |=
                    violation_difference < -constant::EPSILON;
            }
        }

        const double DIFF_OBJECTIVE =
            MODEL.m_is_defined_objective
                ? (VARIABLE_PTR->objective_sensitivity() *
                   VARIABLE_VALUE_DIFF) *
                      MODEL.sign()
                : 0.0;

        diff.diff_local_augmented_objective =
            DIFF_OBJECTIVE + diff_local_penalty;
        diff.diff_global_augmented_objective =
            DIFF_OBJECTIVE +
            diff_total_violation * MODEL.m_global_penalty_coefficient;
        diff.flags =
            ((DIFF_OBJECTIVE < -constant::EPSILON)
                 ? solution::EvaluationScoreDiff::FLAG_OBJECTIVE_IMPROVABLE
                 : 0) |
            (is_feasibility_improvable
                 ? solution::EvaluationScoreDiff::FLAG_FEASIBILITY_IMPROVABLE
                 : 0);
        return diff;
    }

    /*************************************************************************/
    template <bool T_IgnoreEvaluation   = true,  //
              bool T_AllCoefficientsOne = false,
              class T_Score             = solution::SolutionScore>
    inline T_Score evaluate_integer(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE,
        const solution::SolutionScore& a_CURRENT_SCORE) const noexcept {
        return this->evaluate_single<T_IgnoreEvaluation, T_AllCoefficientsOne,
                                     T_Score>(a_MOVE, a_CURRENT_SCORE);
    }

    /*************************************************************************/
    template <bool T_IgnoreEvaluation   = true,  //
              bool T_AllCoefficientsOne = false,
              class T_Score             = solution::SolutionScore>
    inline T_Score evaluate_single(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE,
        const solution::SolutionScore& a_CURRENT_SCORE) const noexcept {
        const auto& MODEL = *m_model_ptr;

        double diff_total_violation = 0.0;
        double diff_local_penalty   = 0.0;
        double constraint_value     = 0.0;
        double violation_diff       = 0.0;

        bool is_feasibility_improvable = false;

        const auto* VARIABLE_PTR = a_MOVE.univariable.variable_ptr;
        const auto  VARIABLE_VALUE_DIFF =
            a_MOVE.univariable.target_value - VARIABLE_PTR->value();
        const T_Expression VALUE_DIFF =
            static_cast<T_Expression>(VARIABLE_VALUE_DIFF);

        const bool IS_UNIT_COEFFICIENT =
            T_AllCoefficientsOne ||
            VARIABLE_PTR->is_all_one_constraint_coefficients();

        const int NUMBER_OF_CONSTRAINTS = VARIABLE_PTR->number_of_constraints();

        if (IS_UNIT_COEFFICIENT) {
            const auto* const* constraint_ptrs =
                VARIABLE_PTR->constraint_compact_ptrs_data();

            for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                const auto& CONSTRAINT_COMPACT = *constraint_ptrs[i];

                if constexpr (T_IgnoreEvaluation) {
                    if (CONSTRAINT_COMPACT.flags &
                        model_component::
                            CONSTRAINT_COMPACT_EVALUATION_IGNORABLE) {
                        continue;
                    }
                } else {
                    if ((CONSTRAINT_COMPACT.flags &
                         model_component::CONSTRAINT_COMPACT_ENABLED) == 0) {
                        continue;
                    }
                }

                constraint_value =
                    CONSTRAINT_COMPACT.constraint_value + VALUE_DIFF;

                double violation_difference = 0.0;
                if (CONSTRAINT_COMPACT.flags &
                    model_component::CONSTRAINT_COMPACT_LESS_OR_EQUAL) {
                    diff_total_violation +=
                        (violation_diff =
                             std::max(constraint_value, 0.0) -
                             std::max(CONSTRAINT_COMPACT.constraint_value,
                                      0.0));

                    diff_local_penalty +=
                        violation_diff *
                        CONSTRAINT_COMPACT.local_penalty_coefficient_less;
                    violation_difference += violation_diff;
                }

                if (CONSTRAINT_COMPACT.flags &
                    model_component::CONSTRAINT_COMPACT_GREATER_OR_EQUAL) {
                    diff_total_violation +=
                        (violation_diff =
                             -(std::min(constraint_value, 0.0) -
                               std::min(CONSTRAINT_COMPACT.constraint_value,
                                        0.0)));

                    diff_local_penalty +=
                        violation_diff *
                        CONSTRAINT_COMPACT.local_penalty_coefficient_greater;
                    violation_difference += violation_diff;
                }

                is_feasibility_improvable |=
                    violation_difference < -constant::EPSILON;
            }
        } else {
            const auto* SENSITIVITIES =
                VARIABLE_PTR->constraint_sensitivities_compact_data();

            for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                const auto& SENSITIVITY        = SENSITIVITIES[i];
                const auto& CONSTRAINT_COMPACT = *SENSITIVITY.first;

                if constexpr (T_IgnoreEvaluation) {
                    if (CONSTRAINT_COMPACT.flags &
                        model_component::
                            CONSTRAINT_COMPACT_EVALUATION_IGNORABLE) {
                        continue;
                    }
                } else {
                    if ((CONSTRAINT_COMPACT.flags &
                         model_component::CONSTRAINT_COMPACT_ENABLED) == 0) {
                        continue;
                    }
                }

                constraint_value = CONSTRAINT_COMPACT.constraint_value +
                                   SENSITIVITY.second * VALUE_DIFF;

                double violation_difference = 0.0;
                if (CONSTRAINT_COMPACT.flags &
                    model_component::CONSTRAINT_COMPACT_LESS_OR_EQUAL) {
                    diff_total_violation +=
                        (violation_diff =
                             std::max(constraint_value, 0.0) -
                             std::max(CONSTRAINT_COMPACT.constraint_value,
                                      0.0));

                    diff_local_penalty +=
                        violation_diff *
                        CONSTRAINT_COMPACT.local_penalty_coefficient_less;
                    violation_difference += violation_diff;
                }

                if (CONSTRAINT_COMPACT.flags &
                    model_component::CONSTRAINT_COMPACT_GREATER_OR_EQUAL) {
                    diff_total_violation +=
                        (violation_diff =
                             -(std::min(constraint_value, 0.0) -
                               std::min(CONSTRAINT_COMPACT.constraint_value,
                                        0.0)));

                    diff_local_penalty +=
                        violation_diff *
                        CONSTRAINT_COMPACT.local_penalty_coefficient_greater;
                    violation_difference += violation_diff;
                }

                is_feasibility_improvable |=
                    violation_difference < -constant::EPSILON;
            }
        }

        const double OBJECTIVE = MODEL.m_is_defined_objective
                                     ? (MODEL.m_objective.value() +
                                        VARIABLE_PTR->objective_sensitivity() *
                                            VARIABLE_VALUE_DIFF) *
                                           MODEL.sign()
                                     : 0.0;

        const double TOTAL_VIOLATION =
            a_CURRENT_SCORE.total_violation + diff_total_violation;
        const double LOCAL_PENALTY =
            a_CURRENT_SCORE.local_penalty + diff_local_penalty;

        return this->create_score_dispatch<T_Score>(OBJECTIVE, TOTAL_VIOLATION,
                                                    LOCAL_PENALTY,
                                                    is_feasibility_improvable);
    }

    /*************************************************************************/
    template <bool T_IsSelectionMove = false, bool T_IgnoreEvaluation = true,
              bool T_AllCoefficientsOne = false,
              class T_Score             = solution::SolutionScore>
    inline T_Score evaluate_two_variables(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE,
        const solution::SolutionScore& a_CURRENT_SCORE) const noexcept {
        const auto& MODEL = *m_model_ptr;

        double diff_total_violation      = 0.0;
        double diff_local_penalty        = 0.0;
        bool   is_feasibility_improvable = false;

        const auto* VARIABLE_PTR_FIRST =
            a_MOVE.is_bivariable_move ? a_MOVE.bivariable.alterations[0].first
                                      : a_MOVE.general.alterations[0].first;
        const auto* VARIABLE_PTR_SECOND =
            a_MOVE.is_bivariable_move ? a_MOVE.bivariable.alterations[1].first
                                      : a_MOVE.general.alterations[1].first;

        if (VARIABLE_PTR_FIRST == nullptr || VARIABLE_PTR_SECOND == nullptr) {
            return this->create_score_dispatch<T_Score>(
                a_CURRENT_SCORE.objective, a_CURRENT_SCORE.total_violation,
                a_CURRENT_SCORE.local_penalty, false);
        }

        const auto TARGET_VALUE_FIRST =
            a_MOVE.is_bivariable_move ? a_MOVE.bivariable.alterations[0].second
                                      : a_MOVE.general.alterations[0].second;
        const auto TARGET_VALUE_SECOND =
            a_MOVE.is_bivariable_move ? a_MOVE.bivariable.alterations[1].second
                                      : a_MOVE.general.alterations[1].second;

        const auto VARIABLE_VALUE_DIFF_FIRST =
            TARGET_VALUE_FIRST - VARIABLE_PTR_FIRST->value();
        const auto VARIABLE_VALUE_DIFF_SECOND =
            TARGET_VALUE_SECOND - VARIABLE_PTR_SECOND->value();

        auto evaluate_compact_constraint =
            [&](const model_component::ConstraintCompact<
                    T_Variable, T_Expression>& a_CONSTRAINT_COMPACT,
                const T_Expression             a_CONSTRAINT_VALUE) {
                if ((a_CONSTRAINT_COMPACT.flags &
                     model_component::CONSTRAINT_COMPACT_ENABLED) == 0) {
                    return;
                }

                double violation_difference = 0.0;
                if (a_CONSTRAINT_COMPACT.flags &
                    model_component::CONSTRAINT_COMPACT_LESS_OR_EQUAL) {
                    const double VIOLATION_DIFF =
                        std::max(a_CONSTRAINT_VALUE, 0.0) -
                        std::max(a_CONSTRAINT_COMPACT.constraint_value, 0.0);
                    diff_total_violation += VIOLATION_DIFF;
                    diff_local_penalty +=
                        VIOLATION_DIFF *
                        a_CONSTRAINT_COMPACT.local_penalty_coefficient_less;
                    violation_difference += VIOLATION_DIFF;
                }

                if (a_CONSTRAINT_COMPACT.flags &
                    model_component::CONSTRAINT_COMPACT_GREATER_OR_EQUAL) {
                    const double VIOLATION_DIFF =
                        -(std::min(a_CONSTRAINT_VALUE, 0.0) -
                          std::min(a_CONSTRAINT_COMPACT.constraint_value, 0.0));
                    diff_total_violation += VIOLATION_DIFF;
                    diff_local_penalty +=
                        VIOLATION_DIFF *
                        a_CONSTRAINT_COMPACT.local_penalty_coefficient_greater;
                    violation_difference += VIOLATION_DIFF;
                }

                is_feasibility_improvable |=
                    violation_difference < -constant::EPSILON;
            };

        int first_index  = 0;
        int second_index = 0;

        const bool IS_BOTH_UNIT_COEFFICIENT =
            T_AllCoefficientsOne ||
            (VARIABLE_PTR_FIRST->is_all_one_constraint_coefficients() &&
             VARIABLE_PTR_SECOND->is_all_one_constraint_coefficients());

        if (IS_BOTH_UNIT_COEFFICIENT) {
            const auto& COMPACT_PTRS_FIRST =
                VARIABLE_PTR_FIRST->constraint_compact_ptrs();
            const auto& COMPACT_PTRS_SECOND =
                VARIABLE_PTR_SECOND->constraint_compact_ptrs();

            const int COMPACT_PTRS_FIRST_SIZE  = COMPACT_PTRS_FIRST.size();
            const int COMPACT_PTRS_SECOND_SIZE = COMPACT_PTRS_SECOND.size();

            const T_Expression VALUE_DIFF_FIRST =
                static_cast<T_Expression>(VARIABLE_VALUE_DIFF_FIRST);
            const T_Expression VALUE_DIFF_SECOND =
                static_cast<T_Expression>(VARIABLE_VALUE_DIFF_SECOND);
            const T_Expression VALUE_DIFF_SUM =
                VALUE_DIFF_FIRST + VALUE_DIFF_SECOND;

            while (first_index < COMPACT_PTRS_FIRST_SIZE &&
                   second_index < COMPACT_PTRS_SECOND_SIZE) {
                const auto* COMPACT_PTR_FIRST = COMPACT_PTRS_FIRST[first_index];
                const auto* COMPACT_PTR_SECOND =
                    COMPACT_PTRS_SECOND[second_index];

                const int FIRST_GLOBAL_INDEX = COMPACT_PTR_FIRST->global_index;
                const int SECOND_GLOBAL_INDEX =
                    COMPACT_PTR_SECOND->global_index;

                if (FIRST_GLOBAL_INDEX == SECOND_GLOBAL_INDEX) {
                    if constexpr (!T_IsSelectionMove) {
                        if (VALUE_DIFF_SUM != 0) {
                            const auto CONSTRAINT_VALUE =
                                COMPACT_PTR_FIRST->constraint_value +
                                VALUE_DIFF_SUM;
                            evaluate_compact_constraint(*COMPACT_PTR_FIRST,
                                                        CONSTRAINT_VALUE);
                        }
                    }
                    first_index++;
                    second_index++;
                } else if (FIRST_GLOBAL_INDEX < SECOND_GLOBAL_INDEX) {
                    const auto CONSTRAINT_VALUE =
                        COMPACT_PTR_FIRST->constraint_value + VALUE_DIFF_FIRST;
                    evaluate_compact_constraint(*COMPACT_PTR_FIRST,
                                                CONSTRAINT_VALUE);
                    first_index++;
                } else {
                    const auto CONSTRAINT_VALUE =
                        COMPACT_PTR_SECOND->constraint_value +
                        VALUE_DIFF_SECOND;
                    evaluate_compact_constraint(*COMPACT_PTR_SECOND,
                                                CONSTRAINT_VALUE);
                    second_index++;
                }
            }

            while (first_index < COMPACT_PTRS_FIRST_SIZE) {
                const auto* COMPACT_PTR_FIRST = COMPACT_PTRS_FIRST[first_index];
                const auto  CONSTRAINT_VALUE =
                    COMPACT_PTR_FIRST->constraint_value + VALUE_DIFF_FIRST;
                evaluate_compact_constraint(*COMPACT_PTR_FIRST,
                                            CONSTRAINT_VALUE);
                first_index++;
            }

            while (second_index < COMPACT_PTRS_SECOND_SIZE) {
                const auto* COMPACT_PTR_SECOND =
                    COMPACT_PTRS_SECOND[second_index];
                const auto CONSTRAINT_VALUE =
                    COMPACT_PTR_SECOND->constraint_value + VALUE_DIFF_SECOND;
                evaluate_compact_constraint(*COMPACT_PTR_SECOND,
                                            CONSTRAINT_VALUE);
                second_index++;
            }
        } else {
            const auto& SENSITIVITIES_FIRST =
                VARIABLE_PTR_FIRST->constraint_sensitivities_compact();
            const auto& SENSITIVITIES_SECOND =
                VARIABLE_PTR_SECOND->constraint_sensitivities_compact();

            const int SENSITIVITIES_FIRST_SIZE  = SENSITIVITIES_FIRST.size();
            const int SENSITIVITIES_SECOND_SIZE = SENSITIVITIES_SECOND.size();

            const T_Expression VALUE_DIFF_FIRST =
                static_cast<T_Expression>(VARIABLE_VALUE_DIFF_FIRST);
            const T_Expression VALUE_DIFF_SECOND =
                static_cast<T_Expression>(VARIABLE_VALUE_DIFF_SECOND);

            while (first_index < SENSITIVITIES_FIRST_SIZE &&
                   second_index < SENSITIVITIES_SECOND_SIZE) {
                const auto* COMPACT_PTR_FIRST =
                    SENSITIVITIES_FIRST[first_index].first;
                const auto* COMPACT_PTR_SECOND =
                    SENSITIVITIES_SECOND[second_index].first;

                const int FIRST_GLOBAL_INDEX = COMPACT_PTR_FIRST->global_index;
                const int SECOND_GLOBAL_INDEX =
                    COMPACT_PTR_SECOND->global_index;

                if (FIRST_GLOBAL_INDEX == SECOND_GLOBAL_INDEX) {
                    const auto CONSTRAINT_VALUE =
                        COMPACT_PTR_FIRST->constraint_value +
                        (T_IsSelectionMove
                             ? (SENSITIVITIES_SECOND[second_index].second -
                                SENSITIVITIES_FIRST[first_index].second)
                             : (SENSITIVITIES_FIRST[first_index].second *
                                    VALUE_DIFF_FIRST +
                                SENSITIVITIES_SECOND[second_index].second *
                                    VALUE_DIFF_SECOND));
                    evaluate_compact_constraint(*COMPACT_PTR_FIRST,
                                                CONSTRAINT_VALUE);
                    first_index++;
                    second_index++;
                } else if (FIRST_GLOBAL_INDEX < SECOND_GLOBAL_INDEX) {
                    const auto CONSTRAINT_VALUE =
                        COMPACT_PTR_FIRST->constraint_value +
                        (T_IsSelectionMove
                             ? -SENSITIVITIES_FIRST[first_index].second
                             : (SENSITIVITIES_FIRST[first_index].second *
                                VALUE_DIFF_FIRST));
                    evaluate_compact_constraint(*COMPACT_PTR_FIRST,
                                                CONSTRAINT_VALUE);
                    first_index++;
                } else {
                    const auto CONSTRAINT_VALUE =
                        COMPACT_PTR_SECOND->constraint_value +
                        (T_IsSelectionMove
                             ? SENSITIVITIES_SECOND[second_index].second
                             : (SENSITIVITIES_SECOND[second_index].second *
                                VALUE_DIFF_SECOND));
                    evaluate_compact_constraint(*COMPACT_PTR_SECOND,
                                                CONSTRAINT_VALUE);
                    second_index++;
                }
            }

            while (first_index < SENSITIVITIES_FIRST_SIZE) {
                const auto* COMPACT_PTR_FIRST =
                    SENSITIVITIES_FIRST[first_index].first;
                const auto CONSTRAINT_VALUE =
                    COMPACT_PTR_FIRST->constraint_value +
                    (T_IsSelectionMove
                         ? -SENSITIVITIES_FIRST[first_index].second
                         : (SENSITIVITIES_FIRST[first_index].second *
                            VALUE_DIFF_FIRST));
                evaluate_compact_constraint(*COMPACT_PTR_FIRST,
                                            CONSTRAINT_VALUE);
                first_index++;
            }

            while (second_index < SENSITIVITIES_SECOND_SIZE) {
                const auto* COMPACT_PTR_SECOND =
                    SENSITIVITIES_SECOND[second_index].first;
                const auto CONSTRAINT_VALUE =
                    COMPACT_PTR_SECOND->constraint_value +
                    (T_IsSelectionMove
                         ? SENSITIVITIES_SECOND[second_index].second
                         : (SENSITIVITIES_SECOND[second_index].second *
                            VALUE_DIFF_SECOND));
                evaluate_compact_constraint(*COMPACT_PTR_SECOND,
                                            CONSTRAINT_VALUE);
                second_index++;
            }
        }

        double objective_difference = 0.0;
        if (MODEL.m_is_defined_objective) {
            if constexpr (T_IsSelectionMove) {
                objective_difference =
                    VARIABLE_PTR_SECOND->objective_sensitivity() -
                    VARIABLE_PTR_FIRST->objective_sensitivity();
            } else {
                objective_difference =
                    VARIABLE_PTR_FIRST->objective_sensitivity() *
                        VARIABLE_VALUE_DIFF_FIRST +
                    VARIABLE_PTR_SECOND->objective_sensitivity() *
                        VARIABLE_VALUE_DIFF_SECOND;
            }
        }

        const double OBJECTIVE =
            MODEL.m_is_defined_objective
                ? (MODEL.m_objective.value() + objective_difference) *
                      MODEL.sign()
                : 0.0;

        const double TOTAL_VIOLATION =
            a_CURRENT_SCORE.total_violation + diff_total_violation;
        const double LOCAL_PENALTY =
            a_CURRENT_SCORE.local_penalty + diff_local_penalty;

        return this->create_score_dispatch<T_Score>(OBJECTIVE, TOTAL_VIOLATION,
                                                    LOCAL_PENALTY,
                                                    is_feasibility_improvable);
    }

    /*************************************************************************/
    template <bool T_IsSelectionMove    = false,  //
              bool T_IgnoreEvaluation   = true,   //
              bool T_AllCoefficientsOne = false>
    inline solution::EvaluationScoreDiff evaluate_bivariable_diff(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE)
        const noexcept {
        const auto& MODEL = *m_model_ptr;

        solution::EvaluationScoreDiff diff;

        double diff_total_violation      = 0.0;
        double diff_local_penalty        = 0.0;
        bool   is_feasibility_improvable = false;

        const auto* VARIABLE_PTR_FIRST =
            a_MOVE.is_bivariable_move ? a_MOVE.bivariable.alterations[0].first
                                      : a_MOVE.general.alterations[0].first;
        const auto* VARIABLE_PTR_SECOND =
            a_MOVE.is_bivariable_move ? a_MOVE.bivariable.alterations[1].first
                                      : a_MOVE.general.alterations[1].first;

        if (VARIABLE_PTR_FIRST == nullptr || VARIABLE_PTR_SECOND == nullptr) {
            return diff;
        }

        const auto TARGET_VALUE_FIRST =
            a_MOVE.is_bivariable_move ? a_MOVE.bivariable.alterations[0].second
                                      : a_MOVE.general.alterations[0].second;
        const auto TARGET_VALUE_SECOND =
            a_MOVE.is_bivariable_move ? a_MOVE.bivariable.alterations[1].second
                                      : a_MOVE.general.alterations[1].second;

        const auto VARIABLE_VALUE_DIFF_FIRST =
            TARGET_VALUE_FIRST - VARIABLE_PTR_FIRST->value();
        const auto VARIABLE_VALUE_DIFF_SECOND =
            TARGET_VALUE_SECOND - VARIABLE_PTR_SECOND->value();

        auto evaluate_compact_constraint =
            [&](const model_component::ConstraintCompact<
                    T_Variable, T_Expression>& a_CONSTRAINT_COMPACT,
                const T_Expression             a_CONSTRAINT_VALUE) {
                if ((a_CONSTRAINT_COMPACT.flags &
                     model_component::CONSTRAINT_COMPACT_ENABLED) == 0) {
                    return;
                }

                double violation_difference = 0.0;
                if (a_CONSTRAINT_COMPACT.flags &
                    model_component::CONSTRAINT_COMPACT_LESS_OR_EQUAL) {
                    const double VIOLATION_DIFF =
                        std::max(a_CONSTRAINT_VALUE, 0.0) -
                        std::max(a_CONSTRAINT_COMPACT.constraint_value, 0.0);
                    diff_total_violation += VIOLATION_DIFF;
                    diff_local_penalty +=
                        VIOLATION_DIFF *
                        a_CONSTRAINT_COMPACT.local_penalty_coefficient_less;
                    violation_difference += VIOLATION_DIFF;
                }

                if (a_CONSTRAINT_COMPACT.flags &
                    model_component::CONSTRAINT_COMPACT_GREATER_OR_EQUAL) {
                    const double VIOLATION_DIFF =
                        -(std::min(a_CONSTRAINT_VALUE, 0.0) -
                          std::min(a_CONSTRAINT_COMPACT.constraint_value, 0.0));
                    diff_total_violation += VIOLATION_DIFF;
                    diff_local_penalty +=
                        VIOLATION_DIFF *
                        a_CONSTRAINT_COMPACT.local_penalty_coefficient_greater;
                    violation_difference += VIOLATION_DIFF;
                }

                is_feasibility_improvable |=
                    violation_difference < -constant::EPSILON;
            };

        int first_index  = 0;
        int second_index = 0;

        const bool IS_BOTH_UNIT_COEFFICIENT =
            T_AllCoefficientsOne ||
            (VARIABLE_PTR_FIRST->is_all_one_constraint_coefficients() &&
             VARIABLE_PTR_SECOND->is_all_one_constraint_coefficients());

        if (IS_BOTH_UNIT_COEFFICIENT) {
            const auto& COMPACT_PTRS_FIRST =
                VARIABLE_PTR_FIRST->constraint_compact_ptrs();
            const auto& COMPACT_PTRS_SECOND =
                VARIABLE_PTR_SECOND->constraint_compact_ptrs();

            const int COMPACT_PTRS_FIRST_SIZE  = COMPACT_PTRS_FIRST.size();
            const int COMPACT_PTRS_SECOND_SIZE = COMPACT_PTRS_SECOND.size();

            const T_Expression VALUE_DIFF_FIRST =
                static_cast<T_Expression>(VARIABLE_VALUE_DIFF_FIRST);
            const T_Expression VALUE_DIFF_SECOND =
                static_cast<T_Expression>(VARIABLE_VALUE_DIFF_SECOND);
            const T_Expression VALUE_DIFF_SUM =
                VALUE_DIFF_FIRST + VALUE_DIFF_SECOND;

            while (first_index < COMPACT_PTRS_FIRST_SIZE &&
                   second_index < COMPACT_PTRS_SECOND_SIZE) {
                const auto* COMPACT_PTR_FIRST = COMPACT_PTRS_FIRST[first_index];
                const auto* COMPACT_PTR_SECOND =
                    COMPACT_PTRS_SECOND[second_index];

                const int FIRST_GLOBAL_INDEX = COMPACT_PTR_FIRST->global_index;
                const int SECOND_GLOBAL_INDEX =
                    COMPACT_PTR_SECOND->global_index;

                if (FIRST_GLOBAL_INDEX == SECOND_GLOBAL_INDEX) {
                    if constexpr (!T_IsSelectionMove) {
                        if (VALUE_DIFF_SUM != 0) {
                            const auto CONSTRAINT_VALUE =
                                COMPACT_PTR_FIRST->constraint_value +
                                VALUE_DIFF_SUM;
                            evaluate_compact_constraint(*COMPACT_PTR_FIRST,
                                                        CONSTRAINT_VALUE);
                        }
                    }
                    first_index++;
                    second_index++;
                } else if (FIRST_GLOBAL_INDEX < SECOND_GLOBAL_INDEX) {
                    const auto CONSTRAINT_VALUE =
                        COMPACT_PTR_FIRST->constraint_value + VALUE_DIFF_FIRST;
                    evaluate_compact_constraint(*COMPACT_PTR_FIRST,
                                                CONSTRAINT_VALUE);
                    first_index++;
                } else {
                    const auto CONSTRAINT_VALUE =
                        COMPACT_PTR_SECOND->constraint_value +
                        VALUE_DIFF_SECOND;
                    evaluate_compact_constraint(*COMPACT_PTR_SECOND,
                                                CONSTRAINT_VALUE);
                    second_index++;
                }
            }

            while (first_index < COMPACT_PTRS_FIRST_SIZE) {
                const auto* COMPACT_PTR_FIRST = COMPACT_PTRS_FIRST[first_index];
                const auto  CONSTRAINT_VALUE =
                    COMPACT_PTR_FIRST->constraint_value + VALUE_DIFF_FIRST;
                evaluate_compact_constraint(*COMPACT_PTR_FIRST,
                                            CONSTRAINT_VALUE);
                first_index++;
            }

            while (second_index < COMPACT_PTRS_SECOND_SIZE) {
                const auto* COMPACT_PTR_SECOND =
                    COMPACT_PTRS_SECOND[second_index];
                const auto CONSTRAINT_VALUE =
                    COMPACT_PTR_SECOND->constraint_value + VALUE_DIFF_SECOND;
                evaluate_compact_constraint(*COMPACT_PTR_SECOND,
                                            CONSTRAINT_VALUE);
                second_index++;
            }
        } else {
            const auto& SENSITIVITIES_FIRST =
                VARIABLE_PTR_FIRST->constraint_sensitivities_compact();
            const auto& SENSITIVITIES_SECOND =
                VARIABLE_PTR_SECOND->constraint_sensitivities_compact();

            const int SENSITIVITIES_FIRST_SIZE  = SENSITIVITIES_FIRST.size();
            const int SENSITIVITIES_SECOND_SIZE = SENSITIVITIES_SECOND.size();

            const T_Expression VALUE_DIFF_FIRST =
                static_cast<T_Expression>(VARIABLE_VALUE_DIFF_FIRST);
            const T_Expression VALUE_DIFF_SECOND =
                static_cast<T_Expression>(VARIABLE_VALUE_DIFF_SECOND);

            while (first_index < SENSITIVITIES_FIRST_SIZE &&
                   second_index < SENSITIVITIES_SECOND_SIZE) {
                const auto* COMPACT_PTR_FIRST =
                    SENSITIVITIES_FIRST[first_index].first;
                const auto* COMPACT_PTR_SECOND =
                    SENSITIVITIES_SECOND[second_index].first;

                const int FIRST_GLOBAL_INDEX = COMPACT_PTR_FIRST->global_index;
                const int SECOND_GLOBAL_INDEX =
                    COMPACT_PTR_SECOND->global_index;

                if (FIRST_GLOBAL_INDEX == SECOND_GLOBAL_INDEX) {
                    const auto CONSTRAINT_VALUE =
                        COMPACT_PTR_FIRST->constraint_value +
                        (T_IsSelectionMove
                             ? (SENSITIVITIES_SECOND[second_index].second -
                                SENSITIVITIES_FIRST[first_index].second)
                             : (SENSITIVITIES_FIRST[first_index].second *
                                    VALUE_DIFF_FIRST +
                                SENSITIVITIES_SECOND[second_index].second *
                                    VALUE_DIFF_SECOND));
                    evaluate_compact_constraint(*COMPACT_PTR_FIRST,
                                                CONSTRAINT_VALUE);
                    first_index++;
                    second_index++;
                } else if (FIRST_GLOBAL_INDEX < SECOND_GLOBAL_INDEX) {
                    const auto CONSTRAINT_VALUE =
                        COMPACT_PTR_FIRST->constraint_value +
                        (T_IsSelectionMove
                             ? -SENSITIVITIES_FIRST[first_index].second
                             : (SENSITIVITIES_FIRST[first_index].second *
                                VALUE_DIFF_FIRST));
                    evaluate_compact_constraint(*COMPACT_PTR_FIRST,
                                                CONSTRAINT_VALUE);
                    first_index++;
                } else {
                    const auto CONSTRAINT_VALUE =
                        COMPACT_PTR_SECOND->constraint_value +
                        (T_IsSelectionMove
                             ? SENSITIVITIES_SECOND[second_index].second
                             : (SENSITIVITIES_SECOND[second_index].second *
                                VALUE_DIFF_SECOND));
                    evaluate_compact_constraint(*COMPACT_PTR_SECOND,
                                                CONSTRAINT_VALUE);
                    second_index++;
                }
            }

            while (first_index < SENSITIVITIES_FIRST_SIZE) {
                const auto* COMPACT_PTR_FIRST =
                    SENSITIVITIES_FIRST[first_index].first;
                const auto CONSTRAINT_VALUE =
                    COMPACT_PTR_FIRST->constraint_value +
                    (T_IsSelectionMove
                         ? -SENSITIVITIES_FIRST[first_index].second
                         : (SENSITIVITIES_FIRST[first_index].second *
                            VALUE_DIFF_FIRST));
                evaluate_compact_constraint(*COMPACT_PTR_FIRST,
                                            CONSTRAINT_VALUE);
                first_index++;
            }

            while (second_index < SENSITIVITIES_SECOND_SIZE) {
                const auto* COMPACT_PTR_SECOND =
                    SENSITIVITIES_SECOND[second_index].first;
                const auto CONSTRAINT_VALUE =
                    COMPACT_PTR_SECOND->constraint_value +
                    (T_IsSelectionMove
                         ? SENSITIVITIES_SECOND[second_index].second
                         : (SENSITIVITIES_SECOND[second_index].second *
                            VALUE_DIFF_SECOND));
                evaluate_compact_constraint(*COMPACT_PTR_SECOND,
                                            CONSTRAINT_VALUE);
                second_index++;
            }
        }

        double objective_difference = 0.0;
        if (MODEL.m_is_defined_objective) {
            if constexpr (T_IsSelectionMove) {
                objective_difference =
                    VARIABLE_PTR_SECOND->objective_sensitivity() -
                    VARIABLE_PTR_FIRST->objective_sensitivity();
            } else {
                objective_difference =
                    VARIABLE_PTR_FIRST->objective_sensitivity() *
                        VARIABLE_VALUE_DIFF_FIRST +
                    VARIABLE_PTR_SECOND->objective_sensitivity() *
                        VARIABLE_VALUE_DIFF_SECOND;
            }
        }

        const double DIFF_OBJECTIVE = MODEL.m_is_defined_objective
                                          ? objective_difference * MODEL.sign()
                                          : 0.0;

        diff.diff_local_augmented_objective =
            DIFF_OBJECTIVE + diff_local_penalty;
        diff.diff_global_augmented_objective =
            DIFF_OBJECTIVE +
            diff_total_violation * MODEL.m_global_penalty_coefficient;
        diff.flags =
            ((DIFF_OBJECTIVE < -constant::EPSILON)
                 ? solution::EvaluationScoreDiff::FLAG_OBJECTIVE_IMPROVABLE
                 : 0) |
            (is_feasibility_improvable
                 ? solution::EvaluationScoreDiff::FLAG_FEASIBILITY_IMPROVABLE
                 : 0);
        return diff;
    }

    /*************************************************************************/
    template <bool T_IgnoreEvaluation   = true,  //
              bool T_AllCoefficientsOne = false>
    inline solution::EvaluationScoreDiff evaluate_selection_diff(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE)
        const noexcept {
        return this->template evaluate_bivariable_diff<true, T_IgnoreEvaluation,
                                                       T_AllCoefficientsOne>(
            a_MOVE);
    }

    /*************************************************************************/
    template <bool T_AllCoefficientsOne = false>
    inline solution::EvaluationScoreDiff evaluate_multi_diff(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE)
        const noexcept {
        const auto& MODEL = *m_model_ptr;

        solution::EvaluationScoreDiff diff;

        bool   is_feasibility_improvable = false;
        double diff_total_violation      = 0.0;
        double diff_local_penalty        = 0.0;

        double constraint_value        = 0.0;
        double violation_diff_negative = 0.0;
        double violation_diff_positive = 0.0;
        double violation_diff          = 0.0;

        for (const auto& constraint_ptr :
             a_MOVE.general.related_constraint_ptrs) {
            if (!constraint_ptr->is_enabled()) {
                continue;
            }

            constraint_value = constraint_ptr->evaluate_constraint(a_MOVE);

            if (std::fabs(constraint_value -
                          constraint_ptr->constraint_value()) <
                constant::EPSILON_10) {
                continue;
            }

            violation_diff_positive = constraint_ptr->is_less_or_equal()
                                          ? std::max(constraint_value, 0.0) -
                                                constraint_ptr->positive_part()
                                          : 0.0;

            violation_diff_negative = constraint_ptr->is_greater_or_equal()
                                          ? std::max(-constraint_value, 0.0) -
                                                constraint_ptr->negative_part()
                                          : 0.0;

            violation_diff = violation_diff_positive + violation_diff_negative;
            diff_local_penalty +=
                violation_diff_positive *
                    constraint_ptr->local_penalty_coefficient_less() +
                violation_diff_negative *
                    constraint_ptr->local_penalty_coefficient_greater();

            diff_total_violation += violation_diff;
            is_feasibility_improvable |= violation_diff < -constant::EPSILON;
        }

        double objective_difference = 0.0;
        if (MODEL.m_is_defined_objective) {
            for (const auto& alteration : a_MOVE.general.alterations) {
                objective_difference +=
                    alteration.first->objective_sensitivity() *
                    (alteration.second - alteration.first->value());
            }
        }

        const double DIFF_OBJECTIVE = MODEL.m_is_defined_objective
                                          ? objective_difference * MODEL.sign()
                                          : 0.0;

        diff.diff_local_augmented_objective =
            DIFF_OBJECTIVE + diff_local_penalty;
        diff.diff_global_augmented_objective =
            DIFF_OBJECTIVE +
            diff_total_violation * MODEL.m_global_penalty_coefficient;
        diff.flags =
            ((DIFF_OBJECTIVE < -constant::EPSILON)
                 ? solution::EvaluationScoreDiff::FLAG_OBJECTIVE_IMPROVABLE
                 : 0) |
            (is_feasibility_improvable
                 ? solution::EvaluationScoreDiff::FLAG_FEASIBILITY_IMPROVABLE
                 : 0);
        return diff;
    }

    /*************************************************************************/
    template <bool T_AllCoefficientsOne = false,
              class T_Score             = solution::SolutionScore>
    inline T_Score evaluate_multi(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE,
        const solution::SolutionScore& a_CURRENT_SCORE) const noexcept {
        const auto& MODEL = *m_model_ptr;

        bool   is_feasibility_improvable = false;
        double diff_total_violation      = 0.0;
        double diff_local_penalty        = 0.0;

        double constraint_value        = 0.0;
        double violation_diff_negative = 0.0;
        double violation_diff_positive = 0.0;
        double violation_diff          = 0.0;

        for (const auto& constraint_ptr :
             a_MOVE.general.related_constraint_ptrs) {
            if (!constraint_ptr->is_enabled()) {
                continue;
            }

            constraint_value = constraint_ptr->evaluate_constraint(a_MOVE);

            if (std::fabs(constraint_value -
                          constraint_ptr->constraint_value()) <
                constant::EPSILON_10) {
                continue;
            }

            violation_diff_positive = constraint_ptr->is_less_or_equal()
                                          ? std::max(constraint_value, 0.0) -
                                                constraint_ptr->positive_part()
                                          : 0.0;

            violation_diff_negative = constraint_ptr->is_greater_or_equal()
                                          ? std::max(-constraint_value, 0.0) -
                                                constraint_ptr->negative_part()
                                          : 0.0;

            violation_diff = violation_diff_positive + violation_diff_negative;
            diff_local_penalty +=
                violation_diff_positive *
                    constraint_ptr->local_penalty_coefficient_less() +
                violation_diff_negative *
                    constraint_ptr->local_penalty_coefficient_greater();

            diff_total_violation += violation_diff;
            is_feasibility_improvable |= violation_diff < -constant::EPSILON;
        }

        double objective_difference = 0.0;
        if (MODEL.m_is_defined_objective) {
            for (const auto& alteration : a_MOVE.general.alterations) {
                objective_difference +=
                    alteration.first->objective_sensitivity() *
                    (alteration.second - alteration.first->value());
            }
        }

        const double OBJECTIVE =
            MODEL.m_is_defined_objective
                ? (MODEL.m_objective.value() + objective_difference) *
                      MODEL.sign()
                : 0.0;

        const double TOTAL_VIOLATION =
            a_CURRENT_SCORE.total_violation + diff_total_violation;
        const double LOCAL_PENALTY =
            a_CURRENT_SCORE.local_penalty + diff_local_penalty;

        return this->create_score_dispatch<T_Score>(OBJECTIVE, TOTAL_VIOLATION,
                                                    LOCAL_PENALTY,
                                                    is_feasibility_improvable);
    }

    /*************************************************************************/
    template <bool T_IgnoreEvaluation = true, bool T_AllCoefficientsOne = false,
              class T_Score = solution::SolutionScore>
    inline T_Score evaluate_selection(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE,
        const solution::SolutionScore& a_CURRENT_SCORE) const noexcept {
        return this->evaluate_two_variables<true, T_IgnoreEvaluation,
                                            T_AllCoefficientsOne, T_Score>(
            a_MOVE, a_CURRENT_SCORE);
    }

    /*************************************************************************/
    template <bool T_AllCoefficientsOne = false,
              class T_Score             = solution::SolutionScore>
    inline T_Score evaluate_general(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE,
        const solution::SolutionScore& a_CURRENT_SCORE) const noexcept {
        return this->evaluate_multi<T_AllCoefficientsOne, T_Score>(
            a_MOVE, a_CURRENT_SCORE);
    }

    /*************************************************************************/
    template <bool T_IgnoreEvaluation   = true,  //
              bool T_AllCoefficientsOne = false>
    inline solution::EvaluationScoreDiff evaluate_diff(
        const neighborhood::Move<T_Variable, T_Expression>& a_MOVE)
        const noexcept {
        if (a_MOVE.is_binary_move) {
            return this->evaluate_binary_diff<T_IgnoreEvaluation,
                                              T_AllCoefficientsOne>(a_MOVE);
        } else if (a_MOVE.is_univariable_move) {
            return this->evaluate_integer_diff<T_IgnoreEvaluation,
                                               T_AllCoefficientsOne>(a_MOVE);
        } else if (a_MOVE.is_selection_move) {
            return this->evaluate_selection_diff<T_IgnoreEvaluation,
                                                 T_AllCoefficientsOne>(a_MOVE);
        } else if (a_MOVE.is_bivariable_move ||
                   a_MOVE.general.alterations.size() == 2) {
            return this->evaluate_bivariable_diff<false, T_IgnoreEvaluation,
                                                  T_AllCoefficientsOne>(a_MOVE);
        } else {
            return this->evaluate_multi_diff<T_AllCoefficientsOne>(a_MOVE);
        }
    }

    /*************************************************************************/
    inline double compute_lagrangian(
        const std::vector<multi_array::ValueProxy<double>>&
            a_LAGRANGE_MULTIPLIER_PROXIES) const noexcept {
        const auto& MODEL = *m_model_ptr;

        double lagrangian = MODEL.m_objective.value();

        for (auto&& constraint_ptr :
             MODEL.m_reference.constraint.constraint_ptrs) {
            const int PROXY_INDEX = constraint_ptr->proxy_index();
            const int FLAT_INDEX  = constraint_ptr->flat_index();

            lagrangian +=
                a_LAGRANGE_MULTIPLIER_PROXIES[PROXY_INDEX].flat_indexed_values(
                    FLAT_INDEX) *
                constraint_ptr->constraint_value();
        }
        return lagrangian;
    }

    /*************************************************************************/
    inline double compute_naive_dual_bound(void) const noexcept {
        const auto& MODEL      = *m_model_ptr;
        double      dual_bound = MODEL.m_is_minimization
                                     ? std::numeric_limits<double>::lowest()
                                     : std::numeric_limits<double>::max();

        dual_bound = MODEL.m_objective.expression().constant_value();
        for (auto&& sensitivity :
             MODEL.m_objective.expression().sensitivities()) {
            const auto VARIABLE_PTR = sensitivity.first;
            const auto COEFFICIENT  = sensitivity.second;
            if (VARIABLE_PTR->is_fixed()) {
                dual_bound += VARIABLE_PTR->value() * COEFFICIENT;
            } else {
                const auto LOWER_BOUND = VARIABLE_PTR->lower_bound();
                const auto UPPER_BOUND = VARIABLE_PTR->upper_bound();
                if (MODEL.m_is_minimization == (COEFFICIENT > 0)) {
                    dual_bound += LOWER_BOUND * COEFFICIENT;
                } else {
                    dual_bound += UPPER_BOUND * COEFFICIENT;
                }
            }
        }
        return dual_bound;
    }
};
}  // namespace printemps::model_handler
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

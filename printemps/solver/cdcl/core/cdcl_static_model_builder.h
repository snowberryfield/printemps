/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_STATIC_MODEL_BUILDER_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_STATIC_MODEL_BUILDER_H__

#include "cdcl_static_model.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
/**
 * Builds a CDCLStaticModel from a MatrixModel: normalizes linear constraints
 * into clauses, Cardinality constraints, and Pseudo-Boolean constraints,
 * constructs CSR adjacency lists, computes initial activities and phases, and
 * appends optional dual-bound constraints and implied binary clauses.
 */
class CDCLStaticModelBuilder {
   private:
    /*************************************************************************/
    static inline void register_cardinality_or_clause(
        CDCLStaticModel* a_static_model_ptr, const int64_t a_RIGHT_HAND_SIDE,
        std::vector<int>&& a_positive_variable_indices,
        std::vector<int>&& a_negative_variable_indices,
        const model_component::Constraint<int, double>*
            a_ORIGINAL_CONSTRAINT_PTR) {
        if (a_RIGHT_HAND_SIDE <= 0) {
            return;
        }
        const int CLAMPED_RIGHT_HAND_SIDE = static_cast<int>(std::min<int64_t>(
            a_RIGHT_HAND_SIDE, std::numeric_limits<int>::max()));
        const int TOTAL_LITERALS =
            static_cast<int>(a_positive_variable_indices.size() +
                             a_negative_variable_indices.size());

        if (CLAMPED_RIGHT_HAND_SIDE == 1 && TOTAL_LITERALS == 2) {
            int literals[2];
            int literal_index = 0;
            for (const int variable_index : a_positive_variable_indices) {
                literals[literal_index++] = make_literal(variable_index, 0);
            }
            for (const int variable_index : a_negative_variable_indices) {
                literals[literal_index++] = make_literal(variable_index, 1);
            }
            a_static_model_ptr->m_initial_binary_clauses.emplace_back(
                literals[0], literals[1]);
            return;
        }
        if (CLAMPED_RIGHT_HAND_SIDE == 1 && TOTAL_LITERALS >= 3) {
            std::vector<int> literals;
            literals.reserve(TOTAL_LITERALS);
            for (const int variable_index : a_positive_variable_indices) {
                literals.push_back(make_literal(variable_index, 0));
            }
            for (const int variable_index : a_negative_variable_indices) {
                literals.push_back(make_literal(variable_index, 1));
            }
            a_static_model_ptr->m_initial_clauses.push_back(
                std::move(literals));
            return;
        }

        const int INDEX = static_cast<int>(
            a_static_model_ptr->m_cardinality_constraints.size());
        a_static_model_ptr->m_cardinality_constraints.emplace_back(
            INDEX, CLAMPED_RIGHT_HAND_SIDE,
            std::move(a_positive_variable_indices),
            std::move(a_negative_variable_indices), a_ORIGINAL_CONSTRAINT_PTR);
    }

    /*************************************************************************/
    static inline void build_constraint(
        CDCLStaticModel*           a_static_model_ptr,
        const std::vector<int>&    a_VARIABLE_INDICES,
        const std::vector<double>& a_COEFFICIENTS,
        const double               a_RIGHT_HAND_SIDE,
        const model_component::Constraint<int, double>*
            a_ORIGINAL_CONSTRAINT_PTR = nullptr) {
        const int NUMBER_OF_NON_ZERO_ELEMENTS =
            static_cast<int>(a_VARIABLE_INDICES.size());

        if (NUMBER_OF_NON_ZERO_ELEMENTS == 0) {
            if (a_RIGHT_HAND_SIDE > constant::EPSILON_10) {
                const int INDEX = static_cast<int>(
                    a_static_model_ptr->m_cardinality_constraints.size());
                a_static_model_ptr->m_cardinality_constraints.emplace_back(
                    INDEX, 1, std::vector<int>{}, std::vector<int>{},
                    a_ORIGINAL_CONSTRAINT_PTR);
            }
            return;
        }

        // Fast path for pure +/- 1 coefficients and integer right-hand side:
        bool is_pure_cardinality = utility::is_integer(a_RIGHT_HAND_SIDE);
        if (is_pure_cardinality) {
            for (int element_index = 0;
                 element_index < NUMBER_OF_NON_ZERO_ELEMENTS; element_index++) {
                const double COEFFICIENT = a_COEFFICIENTS[element_index];
                if (COEFFICIENT != 1.0 && COEFFICIENT != -1.0) {
                    is_pure_cardinality = false;
                    break;
                }
            }
        }

        if (is_pure_cardinality) {
            std::vector<int> positive_variable_indices;
            std::vector<int> negative_variable_indices;
            positive_variable_indices.reserve(NUMBER_OF_NON_ZERO_ELEMENTS);
            negative_variable_indices.reserve(NUMBER_OF_NON_ZERO_ELEMENTS);
            for (int element_index = 0;
                 element_index < NUMBER_OF_NON_ZERO_ELEMENTS; element_index++) {
                if (a_COEFFICIENTS[element_index] > 0.0) {
                    positive_variable_indices.push_back(
                        a_VARIABLE_INDICES[element_index]);
                } else {
                    negative_variable_indices.push_back(
                        a_VARIABLE_INDICES[element_index]);
                }
            }
            int64_t right_hand_side =
                static_cast<int64_t>(std::round(a_RIGHT_HAND_SIDE));
            right_hand_side +=
                static_cast<int64_t>(negative_variable_indices.size());
            register_cardinality_or_clause(a_static_model_ptr, right_hand_side,
                                           std::move(positive_variable_indices),
                                           std::move(negative_variable_indices),
                                           a_ORIGINAL_CONSTRAINT_PTR);
            return;
        }

        // 1. Automatically calculate required decimal places
        int max_decimal_places = 0;
        for (int element_index = 0; element_index < NUMBER_OF_NON_ZERO_ELEMENTS;
             element_index++) {
            max_decimal_places = std::max(
                max_decimal_places,
                utility::decimal_places(a_COEFFICIENTS[element_index]));
        }
        max_decimal_places = std::max(
            max_decimal_places, utility::decimal_places(a_RIGHT_HAND_SIDE));

        std::vector<int64_t> integer_coefficients(NUMBER_OF_NON_ZERO_ELEMENTS);
        int64_t              integer_right_hand_side = 0;

        if (max_decimal_places > 0) {
            const double         SCALE = std::pow(10.0, max_decimal_places);
            std::vector<int64_t> scaled_values;
            scaled_values.reserve(NUMBER_OF_NON_ZERO_ELEMENTS + 1);

            for (int element_index = 0;
                 element_index < NUMBER_OF_NON_ZERO_ELEMENTS; element_index++) {
                const int64_t COEFFICIENT =
                    std::llround(a_COEFFICIENTS[element_index] * SCALE);
                integer_coefficients[element_index] = COEFFICIENT;
                if (COEFFICIENT != 0) {
                    scaled_values.push_back(std::abs(COEFFICIENT));
                }
            }

            const int64_t SCALED_RIGHT_HAND_SIDE =
                std::llround(a_RIGHT_HAND_SIDE * SCALE);
            integer_right_hand_side = SCALED_RIGHT_HAND_SIDE;
            if (SCALED_RIGHT_HAND_SIDE != 0) {
                scaled_values.push_back(std::abs(SCALED_RIGHT_HAND_SIDE));
            }

            if (!scaled_values.empty()) {
                int64_t   greatest_common_divisor = scaled_values.front();
                const int SCALED_VALUES_SIZE =
                    static_cast<int>(scaled_values.size());
                for (int value_index = 1; value_index < SCALED_VALUES_SIZE;
                     value_index++) {
                    greatest_common_divisor = std::gcd(
                        greatest_common_divisor, scaled_values[value_index]);
                }
                if (greatest_common_divisor > 1) {
                    for (int element_index = 0;
                         element_index < NUMBER_OF_NON_ZERO_ELEMENTS;
                         element_index++) {
                        integer_coefficients[element_index] /=
                            greatest_common_divisor;
                    }
                    integer_right_hand_side /= greatest_common_divisor;
                }
            }
        } else {
            for (int element_index = 0;
                 element_index < NUMBER_OF_NON_ZERO_ELEMENTS; element_index++) {
                integer_coefficients[element_index] = static_cast<int64_t>(
                    std::round(a_COEFFICIENTS[element_index]));
            }
            integer_right_hand_side =
                static_cast<int64_t>(std::round(a_RIGHT_HAND_SIDE));
        }

        // 2. Check if the constraint is Cardinality (all non-zero coefficients
        // are +/- 1)
        bool is_cardinality = true;
        for (int element_index = 0; element_index < NUMBER_OF_NON_ZERO_ELEMENTS;
             element_index++) {
            if (std::abs(integer_coefficients[element_index]) != 1) {
                is_cardinality = false;
                break;
            }
        }

        if (is_cardinality) {
            std::vector<int> positive_variable_indices;
            std::vector<int> negative_variable_indices;
            for (int element_index = 0;
                 element_index < NUMBER_OF_NON_ZERO_ELEMENTS; element_index++) {
                const int VARIABLE_INDEX  = a_VARIABLE_INDICES[element_index];
                const int64_t COEFFICIENT = integer_coefficients[element_index];

                if (COEFFICIENT > 0) {
                    positive_variable_indices.push_back(VARIABLE_INDEX);
                } else if (COEFFICIENT < 0) {
                    negative_variable_indices.push_back(VARIABLE_INDEX);
                }
            }

            int64_t right_hand_side = integer_right_hand_side;
            right_hand_side +=
                static_cast<int64_t>(negative_variable_indices.size());
            register_cardinality_or_clause(a_static_model_ptr, right_hand_side,
                                           std::move(positive_variable_indices),
                                           std::move(negative_variable_indices),
                                           a_ORIGINAL_CONSTRAINT_PTR);
        } else {
            std::vector<std::pair<int, int64_t>> positive_terms;
            std::vector<std::pair<int, int64_t>> negative_terms;

            int64_t total_positive_coefficient = 0;
            int64_t right_hand_side            = integer_right_hand_side;

            for (int element_index = 0;
                 element_index < NUMBER_OF_NON_ZERO_ELEMENTS; element_index++) {
                const int VARIABLE_INDEX  = a_VARIABLE_INDICES[element_index];
                const int64_t COEFFICIENT = integer_coefficients[element_index];

                if (COEFFICIENT == 0) {
                    continue;
                }

                if (COEFFICIENT > 0) {
                    positive_terms.push_back({VARIABLE_INDEX, COEFFICIENT});
                    total_positive_coefficient += COEFFICIENT;
                } else {
                    negative_terms.push_back({VARIABLE_INDEX, -COEFFICIENT});
                    total_positive_coefficient -= COEFFICIENT;
                    right_hand_side -= COEFFICIENT;
                }
            }

            if (right_hand_side <= 0) {
                return;
            }

            const int INDEX = static_cast<int>(
                a_static_model_ptr->m_pseudo_boolean_constraints.size());
            a_static_model_ptr->m_pseudo_boolean_constraints.emplace_back(
                INDEX, right_hand_side, total_positive_coefficient,
                positive_terms, negative_terms, a_ORIGINAL_CONSTRAINT_PTR);
        }
    }

    /*************************************************************************/
    static inline void setup_variables(CDCLStaticModel* a_static_model_ptr) {
        const int NUMBER_OF_VARIABLES =
            a_static_model_ptr->m_number_of_variables;
        a_static_model_ptr->m_pseudo_boolean_positive_offsets.assign(
            NUMBER_OF_VARIABLES + 1, 0);
        a_static_model_ptr->m_pseudo_boolean_positive_entries.clear();
        a_static_model_ptr->m_pseudo_boolean_negative_offsets.assign(
            NUMBER_OF_VARIABLES + 1, 0);
        a_static_model_ptr->m_pseudo_boolean_negative_entries.clear();
        a_static_model_ptr->m_cardinality_positive_offsets.assign(
            NUMBER_OF_VARIABLES + 1, 0);
        a_static_model_ptr->m_cardinality_positive_entries.clear();
        a_static_model_ptr->m_cardinality_negative_offsets.assign(
            NUMBER_OF_VARIABLES + 1, 0);
        a_static_model_ptr->m_cardinality_negative_entries.clear();
    }

    /*************************************************************************/
    static inline void build_compressed_adjacency(
        CDCLStaticModel* a_static_model_ptr) {
        const int NUMBER_OF_VARIABLES =
            a_static_model_ptr->m_number_of_variables;
        const int PSEUDO_BOOLEAN_SIZE = static_cast<int>(
            a_static_model_ptr->m_pseudo_boolean_constraints.size());
        const int CARDINALITY_SIZE = static_cast<int>(
            a_static_model_ptr->m_cardinality_constraints.size());

        // 1. Pseudo-Boolean positive and negative CSR adjacency
        auto& pseudo_boolean_positive_offsets =
            a_static_model_ptr->m_pseudo_boolean_positive_offsets;
        auto& pseudo_boolean_negative_offsets =
            a_static_model_ptr->m_pseudo_boolean_negative_offsets;
        auto& pseudo_boolean_positive_entries =
            a_static_model_ptr->m_pseudo_boolean_positive_entries;
        auto& pseudo_boolean_negative_entries =
            a_static_model_ptr->m_pseudo_boolean_negative_entries;

        pseudo_boolean_positive_offsets.assign(NUMBER_OF_VARIABLES + 1, 0);
        pseudo_boolean_negative_offsets.assign(NUMBER_OF_VARIABLES + 1, 0);
        for (int constraint_index = 0; constraint_index < PSEUDO_BOOLEAN_SIZE;
             constraint_index++) {
            const auto& PSEUDO_BOOLEAN_CONSTRAINT =
                a_static_model_ptr
                    ->m_pseudo_boolean_constraints[constraint_index];
            for (const auto& [variable_index, coefficient] :
                 PSEUDO_BOOLEAN_CONSTRAINT.positive_terms) {
                pseudo_boolean_positive_offsets[variable_index + 1]++;
            }
            for (const auto& [variable_index, coefficient] :
                 PSEUDO_BOOLEAN_CONSTRAINT.negative_terms) {
                pseudo_boolean_negative_offsets[variable_index + 1]++;
            }
        }
        for (int variable_index = 0; variable_index < NUMBER_OF_VARIABLES;
             variable_index++) {
            pseudo_boolean_positive_offsets[variable_index + 1] +=
                pseudo_boolean_positive_offsets[variable_index];
            pseudo_boolean_negative_offsets[variable_index + 1] +=
                pseudo_boolean_negative_offsets[variable_index];
        }
        pseudo_boolean_positive_entries.resize(
            pseudo_boolean_positive_offsets[NUMBER_OF_VARIABLES]);
        pseudo_boolean_negative_entries.resize(
            pseudo_boolean_negative_offsets[NUMBER_OF_VARIABLES]);
        {
            std::vector<int> positive_cursor(
                pseudo_boolean_positive_offsets.begin(),
                pseudo_boolean_positive_offsets.begin() + NUMBER_OF_VARIABLES);
            std::vector<int> negative_cursor(
                pseudo_boolean_negative_offsets.begin(),
                pseudo_boolean_negative_offsets.begin() + NUMBER_OF_VARIABLES);
            for (int constraint_index = 0;
                 constraint_index < PSEUDO_BOOLEAN_SIZE; constraint_index++) {
                const auto& PSEUDO_BOOLEAN_CONSTRAINT =
                    a_static_model_ptr
                        ->m_pseudo_boolean_constraints[constraint_index];
                for (const auto& [variable_index, coefficient] :
                     PSEUDO_BOOLEAN_CONSTRAINT.positive_terms) {
                    pseudo_boolean_positive_entries
                        [positive_cursor[variable_index]++] =
                            CDCLStaticModel::PseudoBooleanAdjacencyEntry{
                                constraint_index, coefficient};
                }
                for (const auto& [variable_index, coefficient] :
                     PSEUDO_BOOLEAN_CONSTRAINT.negative_terms) {
                    pseudo_boolean_negative_entries
                        [negative_cursor[variable_index]++] =
                            CDCLStaticModel::PseudoBooleanAdjacencyEntry{
                                constraint_index, coefficient};
                }
            }
        }

        // 2. Cardinality positive and negative CSR adjacency
        auto& cardinality_positive_offsets =
            a_static_model_ptr->m_cardinality_positive_offsets;
        auto& cardinality_negative_offsets =
            a_static_model_ptr->m_cardinality_negative_offsets;
        auto& cardinality_positive_entries =
            a_static_model_ptr->m_cardinality_positive_entries;
        auto& cardinality_negative_entries =
            a_static_model_ptr->m_cardinality_negative_entries;

        cardinality_positive_offsets.assign(NUMBER_OF_VARIABLES + 1, 0);
        cardinality_negative_offsets.assign(NUMBER_OF_VARIABLES + 1, 0);
        for (int constraint_index = 0; constraint_index < CARDINALITY_SIZE;
             constraint_index++) {
            const auto& CARDINALITY_CONSTRAINT =
                a_static_model_ptr->m_cardinality_constraints[constraint_index];
            for (const int variable_index :
                 CARDINALITY_CONSTRAINT.positive_variable_indices) {
                cardinality_positive_offsets[variable_index + 1]++;
            }
            for (const int variable_index :
                 CARDINALITY_CONSTRAINT.negative_variable_indices) {
                cardinality_negative_offsets[variable_index + 1]++;
            }
        }
        for (int variable_index = 0; variable_index < NUMBER_OF_VARIABLES;
             variable_index++) {
            cardinality_positive_offsets[variable_index + 1] +=
                cardinality_positive_offsets[variable_index];
            cardinality_negative_offsets[variable_index + 1] +=
                cardinality_negative_offsets[variable_index];
        }
        cardinality_positive_entries.resize(
            cardinality_positive_offsets[NUMBER_OF_VARIABLES]);
        cardinality_negative_entries.resize(
            cardinality_negative_offsets[NUMBER_OF_VARIABLES]);
        {
            std::vector<int> positive_cursor(
                cardinality_positive_offsets.begin(),
                cardinality_positive_offsets.begin() + NUMBER_OF_VARIABLES);
            std::vector<int> negative_cursor(
                cardinality_negative_offsets.begin(),
                cardinality_negative_offsets.begin() + NUMBER_OF_VARIABLES);
            for (int constraint_index = 0; constraint_index < CARDINALITY_SIZE;
                 constraint_index++) {
                const auto& CARDINALITY_CONSTRAINT =
                    a_static_model_ptr
                        ->m_cardinality_constraints[constraint_index];
                for (const int variable_index :
                     CARDINALITY_CONSTRAINT.positive_variable_indices) {
                    cardinality_positive_entries
                        [positive_cursor[variable_index]++] = constraint_index;
                }
                for (const int variable_index :
                     CARDINALITY_CONSTRAINT.negative_variable_indices) {
                    cardinality_negative_entries
                        [negative_cursor[variable_index]++] = constraint_index;
                }
            }
        }
    }

    /*************************************************************************/
    static inline void setup_selections(CDCLStaticModel* a_static_model_ptr) {
        a_static_model_ptr->m_selection_variable_indices.clear();
        auto* instance_ptr = a_static_model_ptr->m_instance_ptr;
        if (instance_ptr == nullptr ||
            instance_ptr->variable_index_map.empty()) {
            return;
        }
        std::unordered_map<void*, std::vector<int>> selection_map;
        const int                                   NUMBER_OF_VARIABLES =
            a_static_model_ptr->m_number_of_variables;
        for (int variable_index = 0; variable_index < NUMBER_OF_VARIABLES;
             variable_index++) {
            if (!instance_ptr->variable_index_map.contains_second(
                    variable_index)) {
                continue;
            }
            auto* variable_ptr =
                instance_ptr->variable_index_map.reverse_at(variable_index);
            if (variable_ptr != nullptr &&
                variable_ptr->selection_ptr() != nullptr) {
                selection_map[static_cast<void*>(variable_ptr->selection_ptr())]
                    .push_back(variable_index);
            }
        }
        a_static_model_ptr->m_selection_variable_indices.reserve(
            selection_map.size());
        for (auto& [selection_ptr, indices] : selection_map) {
            a_static_model_ptr->m_selection_variable_indices.push_back(
                std::move(indices));
        }
    }

    /*************************************************************************/
    static inline void setup_constraints(CDCLStaticModel* a_static_model_ptr) {
        auto*       instance_ptr          = a_static_model_ptr->m_instance_ptr;
        const int   NUMBER_OF_CONSTRAINTS = instance_ptr->number_of_constraints;
        const auto& MATRIX = instance_ptr->constraint_coefficients;

        std::vector<double> raw_coefficients;
        std::vector<double> negative_coefficients;
        std::vector<int>    variable_indices;

        for (int constraint_index = 0; constraint_index < NUMBER_OF_CONSTRAINTS;
             constraint_index++) {
            const int ROW_BEGIN = MATRIX.row_ptrs[constraint_index];
            const int ROW_END   = MATRIX.row_ptrs[constraint_index + 1];
            const int NUMBER_OF_NON_ZERO_ELEMENTS = ROW_END - ROW_BEGIN;

            raw_coefficients.resize(NUMBER_OF_NON_ZERO_ELEMENTS);
            variable_indices.resize(NUMBER_OF_NON_ZERO_ELEMENTS);
            for (int element_index = 0;
                 element_index < NUMBER_OF_NON_ZERO_ELEMENTS; element_index++) {
                raw_coefficients[element_index] =
                    MATRIX.values[ROW_BEGIN + element_index];
                variable_indices[element_index] =
                    MATRIX.column_indices[ROW_BEGIN + element_index];
            }

            const double LOWER_BOUND =
                instance_ptr->constraint_lower_bounds.values[constraint_index];
            const double UPPER_BOUND =
                instance_ptr->constraint_upper_bounds.values[constraint_index];

            const bool HAS_LOWER_BOUND =
                std::isfinite(LOWER_BOUND) &&
                (LOWER_BOUND > -constant::LARGE_VALUE_50);
            const bool HAS_UPPER_BOUND =
                std::isfinite(UPPER_BOUND) &&
                (UPPER_BOUND < constant::LARGE_VALUE_50);

            const model_component::Constraint<int, double>*
                ORIGINAL_CONSTRAINT_PTR =
                    instance_ptr->constraint_index_map.contains_second(
                        constraint_index)
                        ? instance_ptr->constraint_index_map.reverse_at(
                              constraint_index)
                        : nullptr;

            if (HAS_LOWER_BOUND) {
                build_constraint(a_static_model_ptr, variable_indices,
                                 raw_coefficients, LOWER_BOUND,
                                 ORIGINAL_CONSTRAINT_PTR);
            }

            if (HAS_UPPER_BOUND) {
                negative_coefficients.resize(NUMBER_OF_NON_ZERO_ELEMENTS);
                for (int element_index = 0;
                     element_index < NUMBER_OF_NON_ZERO_ELEMENTS;
                     element_index++) {
                    negative_coefficients[element_index] =
                        -raw_coefficients[element_index];
                }
                build_constraint(a_static_model_ptr, variable_indices,
                                 negative_coefficients, -UPPER_BOUND,
                                 ORIGINAL_CONSTRAINT_PTR);
            }
        }

        build_compressed_adjacency(a_static_model_ptr);
    }

    /*************************************************************************/
    static inline void setup_initial_activities(
        CDCLStaticModel* a_static_model_ptr) {
        auto*       instance_ptr          = a_static_model_ptr->m_instance_ptr;
        const int   NUMBER_OF_CONSTRAINTS = instance_ptr->number_of_constraints;
        const auto& MATRIX = instance_ptr->constraint_coefficients;

        std::vector<double> activity_scores(
            a_static_model_ptr->number_of_variables(), 0.0);

        for (int constraint_index = 0; constraint_index < NUMBER_OF_CONSTRAINTS;
             constraint_index++) {
            const int ROW_BEGIN = MATRIX.row_ptrs[constraint_index];
            const int ROW_END   = MATRIX.row_ptrs[constraint_index + 1];
            const int NUMBER_OF_NON_ZERO_ELEMENTS = ROW_END - ROW_BEGIN;
            if (NUMBER_OF_NON_ZERO_ELEMENTS == 0) {
                continue;
            }

            const double WEIGHT =
                1.0 / static_cast<double>(NUMBER_OF_NON_ZERO_ELEMENTS);

            for (int entry_index = ROW_BEGIN; entry_index < ROW_END;
                 entry_index++) {
                const int VARIABLE_INDEX = MATRIX.column_indices[entry_index];
                activity_scores[VARIABLE_INDEX] += WEIGHT;
            }
        }

        a_static_model_ptr->m_initial_activities = std::move(activity_scores);
    }

    /*************************************************************************/
    static inline void setup_initial_phases(
        CDCLStaticModel* a_static_model_ptr) {
        auto*       instance_ptr          = a_static_model_ptr->m_instance_ptr;
        const int   NUMBER_OF_CONSTRAINTS = instance_ptr->number_of_constraints;
        const auto& MATRIX = instance_ptr->constraint_coefficients;
        const int   NUMBER_OF_VARIABLES =
            a_static_model_ptr->number_of_variables();

        std::vector<int> must_cover_count(NUMBER_OF_VARIABLES, 0);
        std::vector<int> packing_count(NUMBER_OF_VARIABLES, 0);

        for (int constraint_index = 0; constraint_index < NUMBER_OF_CONSTRAINTS;
             constraint_index++) {
            const int ROW_BEGIN = MATRIX.row_ptrs[constraint_index];
            const int ROW_END   = MATRIX.row_ptrs[constraint_index + 1];
            if (ROW_BEGIN == ROW_END) {
                continue;
            }
            if (!instance_ptr->constraint_index_map.contains_second(
                    constraint_index)) {
                continue;
            }

            bool  is_must_cover = false;
            bool  is_packing    = false;
            auto* constraint_ptr =
                instance_ptr->constraint_index_map.reverse_at(constraint_index);
            switch (constraint_ptr->type()) {
                case model_component::ConstraintType::SetCovering:
                case model_component::ConstraintType::SetPartitioning:
                case model_component::ConstraintType::Cardinality:
                case model_component::ConstraintType::MultipleCovering:
                    is_must_cover = true;
                    break;
                case model_component::ConstraintType::SetPacking:
                case model_component::ConstraintType::InvariantKnapsack:
                    is_packing = true;
                    break;
                case model_component::ConstraintType::SoftSelection: {
                    auto* key_variable_ptr = constraint_ptr->key_variable_ptr();
                    int   key_variable_index = CDCLCoreConstant::NO_VARIABLE;
                    if (key_variable_ptr != nullptr &&
                        instance_ptr->variable_index_map.contains_first(
                            key_variable_ptr)) {
                        key_variable_index =
                            instance_ptr->variable_index_map.forward_at(
                                key_variable_ptr);
                    }
                    for (int entry_index = ROW_BEGIN; entry_index < ROW_END;
                         entry_index++) {
                        const int VARIABLE_INDEX =
                            MATRIX.column_indices[entry_index];
                        if (VARIABLE_INDEX == key_variable_index) {
                            must_cover_count[VARIABLE_INDEX]++;
                        } else {
                            packing_count[VARIABLE_INDEX]++;
                        }
                    }
                    continue;
                }
                default:
                    break;
            }

            for (int entry_index = ROW_BEGIN; entry_index < ROW_END;
                 entry_index++) {
                const int VARIABLE_INDEX = MATRIX.column_indices[entry_index];
                if (is_must_cover) {
                    must_cover_count[VARIABLE_INDEX]++;
                }
                if (is_packing) {
                    packing_count[VARIABLE_INDEX]++;
                }
            }
        }

        std::vector<double> polarity_scores(NUMBER_OF_VARIABLES, 0.0);

        auto compute_violation_probability =
            [](const double a_RIGHT_HAND_SIDE, const double a_TOTAL_WEIGHT,
               const double a_SUM_OF_SQUARED_WEIGHTS) -> double {
            if (a_SUM_OF_SQUARED_WEIGHTS <= 0.0) {
                return 0.0;
            }
            const double MEAN = 0.5 * a_TOTAL_WEIGHT;
            const double STANDARD_DEVIATION =
                0.5 * std::sqrt(a_SUM_OF_SQUARED_WEIGHTS);
            const double Z_SCORE =
                (a_RIGHT_HAND_SIDE - 0.5 - MEAN) / STANDARD_DEVIATION;
            constexpr double INVERSE_SQRT_TWO = 0.70710678118654752440;
            return 0.5 * std::erfc(-Z_SCORE * INVERSE_SQRT_TWO);
        };

        for (const auto& [first_literal, second_literal] :
             a_static_model_ptr->m_initial_binary_clauses) {
            constexpr double CONTRIBUTION = 0.125;  // (1/2) * (1/4)
            polarity_scores[literal_variable(first_literal)] +=
                (literal_sign(first_literal) == 0 ? CONTRIBUTION
                                                  : -CONTRIBUTION);
            polarity_scores[literal_variable(second_literal)] +=
                (literal_sign(second_literal) == 0 ? CONTRIBUTION
                                                   : -CONTRIBUTION);
        }

        for (const auto& literals : a_static_model_ptr->m_initial_clauses) {
            if (literals.empty()) {
                continue;
            }
            const double TOTAL_WEIGHT = static_cast<double>(literals.size());
            const double VIOLATION_PROBABILITY =
                compute_violation_probability(1.0, TOTAL_WEIGHT, TOTAL_WEIGHT);
            const double CONTRIBUTION = VIOLATION_PROBABILITY / TOTAL_WEIGHT;
            for (const int literal : literals) {
                polarity_scores[literal_variable(literal)] +=
                    (literal_sign(literal) == 0 ? CONTRIBUTION : -CONTRIBUTION);
            }
        }

        for (const auto& constraint :
             a_static_model_ptr->m_cardinality_constraints) {
            const double TOTAL_WEIGHT = static_cast<double>(
                constraint.positive_variable_indices.size() +
                constraint.negative_variable_indices.size());
            if (TOTAL_WEIGHT <= 0.0) {
                continue;
            }
            const double VIOLATION_PROBABILITY = compute_violation_probability(
                static_cast<double>(constraint.rhs), TOTAL_WEIGHT,
                TOTAL_WEIGHT);
            const double CONTRIBUTION = VIOLATION_PROBABILITY / TOTAL_WEIGHT;
            for (const int variable_index :
                 constraint.positive_variable_indices) {
                polarity_scores[variable_index] += CONTRIBUTION;
            }
            for (const int variable_index :
                 constraint.negative_variable_indices) {
                polarity_scores[variable_index] -= CONTRIBUTION;
            }
        }

        for (const auto& constraint :
             a_static_model_ptr->m_pseudo_boolean_constraints) {
            const double TOTAL_WEIGHT =
                static_cast<double>(constraint.unassigned_max_contribution);
            if (TOTAL_WEIGHT <= 0.0) {
                continue;
            }
            double sum_of_squared_weights = 0.0;
            for (const auto& term : constraint.terms) {
                const double COEFFICIENT =
                    static_cast<double>(term.coefficient);
                sum_of_squared_weights += COEFFICIENT * COEFFICIENT;
            }
            const double VIOLATION_PROBABILITY = compute_violation_probability(
                static_cast<double>(constraint.rhs), TOTAL_WEIGHT,
                sum_of_squared_weights);
            const double SCALE = VIOLATION_PROBABILITY / TOTAL_WEIGHT;
            for (const auto& [variable_index, coefficient] :
                 constraint.positive_terms) {
                polarity_scores[variable_index] +=
                    static_cast<double>(coefficient) * SCALE;
            }
            for (const auto& [variable_index, coefficient] :
                 constraint.negative_terms) {
                polarity_scores[variable_index] -=
                    static_cast<double>(coefficient) * SCALE;
            }
        }

        auto& initial_phases = a_static_model_ptr->m_initial_phases;
        initial_phases.assign(NUMBER_OF_VARIABLES, 0);

        const bool HAS_OBJECTIVE =
            instance_ptr->objective_coefficients.size() ==
            static_cast<std::size_t>(NUMBER_OF_VARIABLES);

        for (int variable_index = 0; variable_index < NUMBER_OF_VARIABLES;
             variable_index++) {
            const bool ANY_MUST_COVER = (must_cover_count[variable_index] > 0);
            const bool ANY_PACKING    = (packing_count[variable_index] > 0);

            if (ANY_MUST_COVER && !ANY_PACKING) {
                initial_phases[variable_index] = 1;
            } else if (!ANY_MUST_COVER && ANY_PACKING) {
                initial_phases[variable_index] = 0;
            } else {
                const double SCORE = polarity_scores[variable_index];
                if (SCORE > constant::EPSILON_10) {
                    initial_phases[variable_index] = 1;
                } else if (SCORE < -constant::EPSILON_10) {
                    initial_phases[variable_index] = 0;
                } else if (HAS_OBJECTIVE && instance_ptr->objective_coefficients
                                                    .values[variable_index] <
                                                -constant::EPSILON_10) {
                    initial_phases[variable_index] = 1;
                } else {
                    initial_phases[variable_index] = 0;
                }
            }
        }

        // Ensure that each Selection constraint has exactly one variable with
        // phase = 1
        const auto& INITIAL_ACTIVITIES =
            a_static_model_ptr->m_initial_activities;
        for (const auto& selection_variable_indices :
             a_static_model_ptr->m_selection_variable_indices) {
            if (selection_variable_indices.empty()) {
                continue;
            }
            int selected_index = CDCLCoreConstant::NO_VARIABLE;
            // 1. Try to find if one variable was already designated as
            // selected_variable_ptr
            for (const int variable_index : selection_variable_indices) {
                if (instance_ptr != nullptr &&
                    instance_ptr->variable_index_map.contains_second(
                        variable_index)) {
                    auto* variable_ptr =
                        instance_ptr->variable_index_map.reverse_at(
                            variable_index);
                    if (variable_ptr != nullptr &&
                        variable_ptr->selection_ptr() != nullptr &&
                        variable_ptr->selection_ptr()->selected_variable_ptr ==
                            variable_ptr) {
                        selected_index = variable_index;
                        break;
                    }
                }
            }
            // 2. If not found, check variable_initial_solution
            if (selected_index == CDCLCoreConstant::NO_VARIABLE &&
                instance_ptr->variable_initial_solution.size() ==
                    static_cast<std::size_t>(NUMBER_OF_VARIABLES)) {
                for (const int variable_index : selection_variable_indices) {
                    if (instance_ptr
                            ->variable_initial_solution[variable_index] == 1) {
                        selected_index = variable_index;
                        break;
                    }
                }
            }
            // 3. If still not found, pick variable with highest activity
            //    (breaking ties by smallest minimization objective coefficient)
            if (selected_index == CDCLCoreConstant::NO_VARIABLE) {
                selected_index = selection_variable_indices.front();
                for (const int variable_index : selection_variable_indices) {
                    const double CURRENT_ACTIVITY =
                        !INITIAL_ACTIVITIES.empty()
                            ? INITIAL_ACTIVITIES[variable_index]
                            : 0.0;
                    const double SELECTED_ACTIVITY =
                        !INITIAL_ACTIVITIES.empty()
                            ? INITIAL_ACTIVITIES[selected_index]
                            : 0.0;
                    if (CURRENT_ACTIVITY >
                        SELECTED_ACTIVITY + constant::EPSILON_10) {
                        selected_index = variable_index;
                    } else if (HAS_OBJECTIVE &&
                               std::abs(CURRENT_ACTIVITY - SELECTED_ACTIVITY) <=
                                   constant::EPSILON_10 &&
                               instance_ptr->objective_coefficients
                                       .values[variable_index] <
                                   instance_ptr->objective_coefficients
                                           .values[selected_index] -
                                       constant::EPSILON_10) {
                        selected_index = variable_index;
                    }
                }
            }
            // Set phase = 1 for selected_index, phase = 0 for others
            for (const int variable_index : selection_variable_indices) {
                initial_phases[variable_index] =
                    (variable_index == selected_index) ? 1 : 0;
            }
        }
    }

   public:
    /*************************************************************************/
    static inline CDCLStaticModel build(
        matrix_model::MatrixModel* a_instance_ptr) {
        CDCLStaticModel static_model;
        build(a_instance_ptr, &static_model);
        return static_model;
    }

    /*************************************************************************/
    static inline void build(matrix_model::MatrixModel* a_instance_ptr,
                             CDCLStaticModel*           a_static_model_ptr) {
        a_static_model_ptr->initialize();
        a_static_model_ptr->m_instance_ptr = a_instance_ptr;
        if (a_instance_ptr == nullptr) {
            return;
        }

        a_static_model_ptr->m_number_of_variables =
            a_instance_ptr->number_of_variables;
        a_static_model_ptr->m_number_of_constraints =
            a_instance_ptr->number_of_constraints;

        setup_variables(a_static_model_ptr);
        setup_selections(a_static_model_ptr);
        setup_constraints(a_static_model_ptr);
        setup_initial_activities(a_static_model_ptr);
        setup_initial_phases(a_static_model_ptr);
    }

    /*************************************************************************/
    static inline int add_initial_binary_clauses(
        CDCLStaticModel* a_static_model_ptr,
        const std::vector<model_component::ConstraintGroup<int, double>>&
            a_CONSTRAINT_GROUPS) {
        auto* instance_ptr = a_static_model_ptr->m_instance_ptr;
        if (instance_ptr == nullptr ||
            instance_ptr->variable_index_map.empty() ||
            a_CONSTRAINT_GROUPS.empty()) {
            return 0;
        }
        auto& initial_binary_clauses =
            a_static_model_ptr->m_initial_binary_clauses;
        const int BEFORE_SIZE = static_cast<int>(initial_binary_clauses.size());

        auto make_key = [](const int a_FIRST_LITERAL,
                           const int a_SECOND_LITERAL) -> uint64_t {
            const uint32_t LOWER_LITERAL = static_cast<uint32_t>(
                std::min(a_FIRST_LITERAL, a_SECOND_LITERAL));
            const uint32_t HIGHER_LITERAL = static_cast<uint32_t>(
                std::max(a_FIRST_LITERAL, a_SECOND_LITERAL));
            return (static_cast<uint64_t>(HIGHER_LITERAL) << 32) |
                   LOWER_LITERAL;
        };

        std::unordered_set<uint64_t> existing_clauses;
        existing_clauses.reserve(
            a_static_model_ptr->m_cardinality_constraints.size() +
            initial_binary_clauses.size());

        // Collect existing 2-literal clauses already present as cardinality
        // constraints (rhs == 1, total 2 variables).
        for (const auto& cardinality_constraint :
             a_static_model_ptr->m_cardinality_constraints) {
            if (cardinality_constraint.rhs != 1) {
                continue;
            }
            const size_t POSITIVE_SIZE =
                cardinality_constraint.positive_variable_indices.size();
            const size_t NEGATIVE_SIZE =
                cardinality_constraint.negative_variable_indices.size();
            if (POSITIVE_SIZE + NEGATIVE_SIZE != 2) {
                continue;
            }
            std::array<int, 2> literals;
            int                literal_index = 0;
            for (const int variable_index :
                 cardinality_constraint.positive_variable_indices) {
                literals[literal_index++] = make_literal(variable_index, 0);
            }
            for (const int variable_index :
                 cardinality_constraint.negative_variable_indices) {
                literals[literal_index++] = make_literal(variable_index, 1);
            }
            existing_clauses.insert(make_key(literals[0], literals[1]));
        }

        for (const auto& [first_literal, second_literal] :
             initial_binary_clauses) {
            existing_clauses.insert(make_key(first_literal, second_literal));
        }

        const auto& VARIABLE_INDEX_MAP = instance_ptr->variable_index_map;
        const int   NUMBER_OF_VARIABLES =
            a_static_model_ptr->m_number_of_variables;
        auto try_add_clause =
            [&](model_component::Variable<int, double>* a_first_variable_ptr,
                const bool                              a_IS_FIRST_NEGATED,
                model_component::Variable<int, double>* a_second_variable_ptr,
                const bool                              a_IS_SECOND_NEGATED) {
                if (a_first_variable_ptr == nullptr ||
                    a_second_variable_ptr == nullptr) {
                    return;
                }
                if (!VARIABLE_INDEX_MAP.contains_first(a_first_variable_ptr) ||
                    !VARIABLE_INDEX_MAP.contains_first(a_second_variable_ptr)) {
                    return;
                }
                const int FIRST_VARIABLE_INDEX =
                    VARIABLE_INDEX_MAP.forward_at(a_first_variable_ptr);
                const int SECOND_VARIABLE_INDEX =
                    VARIABLE_INDEX_MAP.forward_at(a_second_variable_ptr);
                if (FIRST_VARIABLE_INDEX == SECOND_VARIABLE_INDEX ||
                    FIRST_VARIABLE_INDEX < 0 || SECOND_VARIABLE_INDEX < 0 ||
                    FIRST_VARIABLE_INDEX >= NUMBER_OF_VARIABLES ||
                    SECOND_VARIABLE_INDEX >= NUMBER_OF_VARIABLES) {
                    return;
                }
                const int FIRST_LITERAL = make_literal(
                    FIRST_VARIABLE_INDEX, a_IS_FIRST_NEGATED ? 1 : 0);
                const int SECOND_LITERAL = make_literal(
                    SECOND_VARIABLE_INDEX, a_IS_SECOND_NEGATED ? 1 : 0);
                const uint64_t KEY = make_key(FIRST_LITERAL, SECOND_LITERAL);
                if (existing_clauses.insert(KEY).second) {
                    initial_binary_clauses.emplace_back(FIRST_LITERAL,
                                                        SECOND_LITERAL);
                }
            };

        for (const auto& constraint_group : a_CONSTRAINT_GROUPS) {
            for (const auto& clause : constraint_group.implied_binary_clauses) {
                try_add_clause(
                    clause.first_variable_ptr, clause.first_is_negated,
                    clause.second_variable_ptr, clause.second_is_negated);
            }
            for (const auto& equal_variable_pair :
                 constraint_group.equal_variable_pairs) {
                // x0 == x1  <=>  (~x0 v x1) and (x0 v ~x1)
                try_add_clause(equal_variable_pair.first, true,
                               equal_variable_pair.second, false);
                try_add_clause(equal_variable_pair.first, false,
                               equal_variable_pair.second, true);
            }
            for (const auto& not_equal_variable_pair :
                 constraint_group.not_equal_variable_pairs) {
                // x0 != x1  <=>  (x0 v x1) and (~x0 v ~x1)
                try_add_clause(not_equal_variable_pair.first, false,
                               not_equal_variable_pair.second, false);
                try_add_clause(not_equal_variable_pair.first, true,
                               not_equal_variable_pair.second, true);
            }
        }
        return static_cast<int>(initial_binary_clauses.size()) - BEFORE_SIZE;
    }

    /*************************************************************************/
    static inline bool add_dual_bound_constraint(
        CDCLStaticModel* a_static_model_ptr, const double a_DUAL_BOUND) {
        auto*     instance_ptr = a_static_model_ptr->m_instance_ptr;
        const int NUMBER_OF_VARIABLES =
            a_static_model_ptr->m_number_of_variables;
        if (instance_ptr == nullptr || !std::isfinite(a_DUAL_BOUND)) {
            return false;
        }
        if (instance_ptr->objective_coefficients.size() !=
            static_cast<std::size_t>(NUMBER_OF_VARIABLES)) {
            return false;
        }

        constexpr double MAX_SAFE_INTEGER = 1e15;
        const double     OBJECTIVE_SIGN =
            instance_ptr->is_minimization ? 1.0 : -1.0;
        const double MINIMIZATION_DUAL_BOUND = a_DUAL_BOUND * OBJECTIVE_SIGN;
        const double OBJECTIVE_OFFSET        = instance_ptr->objective_offset;

        if (!std::isfinite(MINIMIZATION_DUAL_BOUND) ||
            !utility::is_integer(MINIMIZATION_DUAL_BOUND) ||
            std::abs(MINIMIZATION_DUAL_BOUND) > MAX_SAFE_INTEGER) {
            return false;
        }

        if (!std::isfinite(OBJECTIVE_OFFSET) ||
            !utility::is_integer(OBJECTIVE_OFFSET) ||
            std::abs(OBJECTIVE_OFFSET) > MAX_SAFE_INTEGER) {
            return false;
        }

        const double RIGHT_HAND_SIDE =
            MINIMIZATION_DUAL_BOUND - OBJECTIVE_OFFSET;
        if (!std::isfinite(RIGHT_HAND_SIDE) ||
            !utility::is_integer(RIGHT_HAND_SIDE) ||
            std::abs(RIGHT_HAND_SIDE) > MAX_SAFE_INTEGER) {
            return false;
        }

        const double MAX_INTEGER_COEFFICIENT =
            static_cast<double>(std::numeric_limits<int>::max());
        constexpr int64_t MAX_TOTAL_ABSOLUTE_COEFFICIENT =
            std::numeric_limits<int64_t>::max() / 2;

        std::vector<int>    variable_indices;
        std::vector<double> coefficients;
        variable_indices.reserve(NUMBER_OF_VARIABLES);
        coefficients.reserve(NUMBER_OF_VARIABLES);

        int64_t total_absolute_coefficient = 0;
        for (int variable_index = 0; variable_index < NUMBER_OF_VARIABLES;
             variable_index++) {
            const double COEFFICIENT =
                instance_ptr->objective_coefficients.values[variable_index];
            if (!std::isfinite(COEFFICIENT) ||
                !utility::is_integer(COEFFICIENT) ||
                std::abs(COEFFICIENT) > MAX_INTEGER_COEFFICIENT) {
                return false;
            }
            const int64_t INTEGER_COEFFICIENT = std::llround(COEFFICIENT);
            if (INTEGER_COEFFICIENT == 0) {
                continue;
            }
            const int64_t ABSOLUTE_COEFFICIENT = std::abs(INTEGER_COEFFICIENT);
            if (total_absolute_coefficient >
                MAX_TOTAL_ABSOLUTE_COEFFICIENT - ABSOLUTE_COEFFICIENT) {
                return false;
            }
            total_absolute_coefficient += ABSOLUTE_COEFFICIENT;
            variable_indices.push_back(variable_index);
            coefficients.push_back(static_cast<double>(INTEGER_COEFFICIENT));
        }

        const int BEFORE_CARDINALITY_SIZE = static_cast<int>(
            a_static_model_ptr->m_cardinality_constraints.size());
        const int BEFORE_PSEUDO_BOOLEAN_SIZE = static_cast<int>(
            a_static_model_ptr->m_pseudo_boolean_constraints.size());
        const int BEFORE_BINARY_CLAUSE_SIZE = static_cast<int>(
            a_static_model_ptr->m_initial_binary_clauses.size());
        const int BEFORE_INITIAL_CLAUSE_SIZE =
            static_cast<int>(a_static_model_ptr->m_initial_clauses.size());

        build_constraint(a_static_model_ptr, variable_indices, coefficients,
                         RIGHT_HAND_SIDE, nullptr);

        if (static_cast<int>(
                a_static_model_ptr->m_initial_binary_clauses.size()) >
                BEFORE_BINARY_CLAUSE_SIZE ||
            static_cast<int>(a_static_model_ptr->m_initial_clauses.size()) >
                BEFORE_INITIAL_CLAUSE_SIZE) {
            return true;
        }

        const int AFTER_CARDINALITY_SIZE = static_cast<int>(
            a_static_model_ptr->m_cardinality_constraints.size());
        const int AFTER_PSEUDO_BOOLEAN_SIZE = static_cast<int>(
            a_static_model_ptr->m_pseudo_boolean_constraints.size());

        if (AFTER_CARDINALITY_SIZE > BEFORE_CARDINALITY_SIZE ||
            AFTER_PSEUDO_BOOLEAN_SIZE > BEFORE_PSEUDO_BOOLEAN_SIZE) {
            build_compressed_adjacency(a_static_model_ptr);
            return true;
        }

        return false;
    }
};
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

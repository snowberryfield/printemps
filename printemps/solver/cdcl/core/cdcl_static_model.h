/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
// CDCLStaticModel class definition
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_STATIC_MODEL_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_STATIC_MODEL_H__

#include "cdcl_core_constants.h"
#include "cdcl_constraint_reference.h"
#include "cdcl_constraint_type.h"
#include "cdcl_clause.h"
#include "cardinality_constraint.h"
#include "pseudo_boolean_constraint.h"

namespace printemps::solver::cdcl::core {

/*****************************************************************************/
class CDCLStaticModel {
   public:
    struct PBAdjacencyEntry {
        int     constraint_index;
        int64_t coefficient;
    };

   private:
    matrix_model::MatrixModel* m_instance_ptr;

    int m_number_of_variables;
    int m_number_of_constraints;

    std::vector<PseudoBooleanConstraint> m_pseudo_boolean_constraints;
    std::vector<CardinalityConstraint>   m_cardinality_constraints;

    // CSR flat adjacency lists for O(1) contiguous access in assign/rollback.
    std::vector<int>              m_pb_pos_offsets;
    std::vector<PBAdjacencyEntry> m_pb_pos_entries;
    std::vector<int>              m_pb_neg_offsets;
    std::vector<PBAdjacencyEntry> m_pb_neg_entries;

    std::vector<int> m_card_pos_offsets;
    std::vector<int> m_card_pos_entries;
    std::vector<int> m_card_neg_offsets;
    std::vector<int> m_card_neg_entries;

    std::vector<std::vector<int>>    m_selection_variable_indices;
    std::vector<double>              m_initial_activities;
    std::vector<int8_t>              m_initial_phases;
    std::vector<std::pair<int, int>> m_initial_binary_clauses;
    std::vector<std::vector<int>>    m_initial_clauses;

    /*************************************************************************/
    inline void build_constraint(const std::vector<int>&    a_VARIABLE_INDICES,
                                 const std::vector<double>& a_COEFFICIENTS,
                                 const double               a_RHS,
                                 const model_component::Constraint<int, double>*
                                     a_ORIGINAL_CONSTRAINT_PTR = nullptr) {
        const int NUMBER_OF_NON_ZERO_ELEMENTS =
            static_cast<int>(a_VARIABLE_INDICES.size());

        if (NUMBER_OF_NON_ZERO_ELEMENTS == 0) {
            if (a_RHS > constant::EPSILON_10) {
                const int INDEX =
                    static_cast<int>(m_cardinality_constraints.size());
                m_cardinality_constraints.emplace_back(
                    INDEX, 1, std::vector<int>{}, std::vector<int>{},
                    a_ORIGINAL_CONSTRAINT_PTR);
            }
            return;
        }

        // Fast path for pure +/- 1 coefficients and integer RHS:
        bool is_pure_cardinality = utility::is_integer(a_RHS);
        if (is_pure_cardinality) {
            for (int j = 0; j < NUMBER_OF_NON_ZERO_ELEMENTS; j++) {
                const double COEFFICIENT = a_COEFFICIENTS[j];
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
            for (int j = 0; j < NUMBER_OF_NON_ZERO_ELEMENTS; j++) {
                if (a_COEFFICIENTS[j] > 0.0) {
                    positive_variable_indices.push_back(a_VARIABLE_INDICES[j]);
                } else {
                    negative_variable_indices.push_back(a_VARIABLE_INDICES[j]);
                }
            }
            int64_t rhs = static_cast<int64_t>(std::round(a_RHS));
            rhs += static_cast<int64_t>(negative_variable_indices.size());
            if (rhs <= 0) {
                return;
            }
            const int CLAMPED_RHS = static_cast<int>(
                std::min<int64_t>(rhs, std::numeric_limits<int>::max()));
            const int TOTAL_LITS =
                static_cast<int>(positive_variable_indices.size() +
                                 negative_variable_indices.size());

            if (CLAMPED_RHS == 1 && TOTAL_LITS == 2) {
                int lits[2];
                int idx = 0;
                for (const int V : positive_variable_indices) {
                    lits[idx++] = make_literal(V, 0);
                }
                for (const int V : negative_variable_indices) {
                    lits[idx++] = make_literal(V, 1);
                }
                m_initial_binary_clauses.emplace_back(lits[0], lits[1]);
                return;
            }
            if (CLAMPED_RHS == 1 && TOTAL_LITS >= 3) {
                std::vector<int> lits;
                lits.reserve(TOTAL_LITS);
                for (const int V : positive_variable_indices) {
                    lits.push_back(make_literal(V, 0));
                }
                for (const int V : negative_variable_indices) {
                    lits.push_back(make_literal(V, 1));
                }
                m_initial_clauses.push_back(std::move(lits));
                return;
            }

            const int INDEX =
                static_cast<int>(m_cardinality_constraints.size());
            m_cardinality_constraints.emplace_back(
                INDEX, CLAMPED_RHS, std::move(positive_variable_indices),
                std::move(negative_variable_indices),
                a_ORIGINAL_CONSTRAINT_PTR);
            return;
        }

        // 1. Automatically calculate required decimal places
        // (max_decimal_places)
        int max_decimal_places = 0;
        for (int j = 0; j < NUMBER_OF_NON_ZERO_ELEMENTS; j++) {
            max_decimal_places = std::max(
                max_decimal_places, utility::decimal_places(a_COEFFICIENTS[j]));
        }
        max_decimal_places =
            std::max(max_decimal_places, utility::decimal_places(a_RHS));

        std::vector<int64_t> integer_coefficients(NUMBER_OF_NON_ZERO_ELEMENTS);
        int64_t              integer_rhs = 0;

        if (max_decimal_places > 0) {
            const double         SCALE = std::pow(10.0, max_decimal_places);
            std::vector<int64_t> scaled_values;
            scaled_values.reserve(NUMBER_OF_NON_ZERO_ELEMENTS + 1);

            for (int j = 0; j < NUMBER_OF_NON_ZERO_ELEMENTS; j++) {
                const int64_t COEFFICIENT =
                    std::llround(a_COEFFICIENTS[j] * SCALE);
                integer_coefficients[j] = COEFFICIENT;
                if (COEFFICIENT != 0) {
                    scaled_values.push_back(std::abs(COEFFICIENT));
                }
            }

            const int64_t RHS = std::llround(a_RHS * SCALE);
            integer_rhs       = RHS;
            if (RHS != 0) {
                scaled_values.push_back(std::abs(RHS));
            }

            if (!scaled_values.empty()) {
                int64_t   gcd = scaled_values.front();
                const int SCALED_VALUES_SIZE =
                    static_cast<int>(scaled_values.size());
                for (int i = 1; i < SCALED_VALUES_SIZE; i++) {
                    gcd = std::gcd(gcd, scaled_values[i]);
                }
                if (gcd > 1) {
                    for (int j = 0; j < NUMBER_OF_NON_ZERO_ELEMENTS; j++) {
                        integer_coefficients[j] /= gcd;
                    }
                    integer_rhs /= gcd;
                }
            }
        } else {
            for (int j = 0; j < NUMBER_OF_NON_ZERO_ELEMENTS; j++) {
                integer_coefficients[j] =
                    static_cast<int64_t>(std::round(a_COEFFICIENTS[j]));
            }
            integer_rhs = static_cast<int64_t>(std::round(a_RHS));
        }

        // 2. Check if the constraint is Cardinality (all non-zero coefficients
        // are +/- 1)
        bool is_cardinality = true;
        for (int j = 0; j < NUMBER_OF_NON_ZERO_ELEMENTS; j++) {
            if (std::abs(integer_coefficients[j]) != 1) {
                is_cardinality = false;
                break;
            }
        }

        if (is_cardinality) {
            std::vector<int> positive_variable_indices;
            std::vector<int> negative_variable_indices;
            for (int j = 0; j < NUMBER_OF_NON_ZERO_ELEMENTS; j++) {
                const int     VARIABLE_INDEX = a_VARIABLE_INDICES[j];
                const int64_t COEFFICIENT    = integer_coefficients[j];

                if (COEFFICIENT > 0) {
                    positive_variable_indices.push_back(VARIABLE_INDEX);
                } else if (COEFFICIENT < 0) {
                    negative_variable_indices.push_back(VARIABLE_INDEX);
                }
            }

            int64_t rhs = integer_rhs;
            rhs += static_cast<int64_t>(negative_variable_indices.size());
            if (rhs <= 0) {
                return;
            }
            const int CLAMPED_RHS = static_cast<int>(
                std::min<int64_t>(rhs, std::numeric_limits<int>::max()));
            const int TOTAL_LITS =
                static_cast<int>(positive_variable_indices.size() +
                                 negative_variable_indices.size());

            if (CLAMPED_RHS == 1 && TOTAL_LITS == 2) {
                int lits[2];
                int idx = 0;
                for (const int V : positive_variable_indices) {
                    lits[idx++] = make_literal(V, 0);
                }
                for (const int V : negative_variable_indices) {
                    lits[idx++] = make_literal(V, 1);
                }
                m_initial_binary_clauses.emplace_back(lits[0], lits[1]);
            } else if (CLAMPED_RHS == 1 && TOTAL_LITS >= 3) {
                std::vector<int> lits;
                lits.reserve(TOTAL_LITS);
                for (const int V : positive_variable_indices) {
                    lits.push_back(make_literal(V, 0));
                }
                for (const int V : negative_variable_indices) {
                    lits.push_back(make_literal(V, 1));
                }
                m_initial_clauses.push_back(std::move(lits));
            } else {
                const int INDEX =
                    static_cast<int>(m_cardinality_constraints.size());
                m_cardinality_constraints.emplace_back(
                    INDEX, CLAMPED_RHS, std::move(positive_variable_indices),
                    std::move(negative_variable_indices),
                    a_ORIGINAL_CONSTRAINT_PTR);
            }
        } else {
            std::vector<std::pair<int, int64_t>> positive_terms;
            std::vector<std::pair<int, int64_t>> negative_terms;

            int64_t total_positive_coefficient = 0;
            int64_t rhs                        = integer_rhs;

            for (int j = 0; j < NUMBER_OF_NON_ZERO_ELEMENTS; j++) {
                const int     VARIABLE_INDEX = a_VARIABLE_INDICES[j];
                const int64_t COEFFICIENT    = integer_coefficients[j];

                if (COEFFICIENT == 0) {
                    continue;
                }

                if (COEFFICIENT > 0) {
                    positive_terms.push_back({VARIABLE_INDEX, COEFFICIENT});
                    total_positive_coefficient += COEFFICIENT;

                } else {
                    negative_terms.push_back({VARIABLE_INDEX, -COEFFICIENT});
                    total_positive_coefficient -= COEFFICIENT;
                    rhs -= COEFFICIENT;
                }
            }

            if (rhs <= 0) {
                return;
            }

            const int INDEX =
                static_cast<int>(m_pseudo_boolean_constraints.size());
            m_pseudo_boolean_constraints.emplace_back(
                INDEX, rhs, total_positive_coefficient, positive_terms,
                negative_terms, a_ORIGINAL_CONSTRAINT_PTR);
        }
    }

   public:
    /*************************************************************************/
    CDCLStaticModel(void) {
        this->initialize();
    }

    /*************************************************************************/
    explicit CDCLStaticModel(matrix_model::MatrixModel* a_instance_ptr) {
        this->setup(a_instance_ptr);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_instance_ptr          = nullptr;
        m_number_of_variables   = 0;
        m_number_of_constraints = 0;

        m_pseudo_boolean_constraints.clear();
        m_cardinality_constraints.clear();

        m_pb_pos_offsets.clear();
        m_pb_pos_entries.clear();
        m_pb_neg_offsets.clear();
        m_pb_neg_entries.clear();

        m_card_pos_offsets.clear();
        m_card_pos_entries.clear();
        m_card_neg_offsets.clear();
        m_card_neg_entries.clear();

        m_selection_variable_indices.clear();
        m_initial_activities.clear();
        m_initial_phases.clear();
        m_initial_binary_clauses.clear();
        m_initial_clauses.clear();
    }

    /*************************************************************************/
    inline void setup(matrix_model::MatrixModel* a_instance_ptr) {
        this->initialize();
        m_instance_ptr = a_instance_ptr;
        if (m_instance_ptr == nullptr) {
            return;
        }

        m_number_of_variables   = m_instance_ptr->number_of_variables;
        m_number_of_constraints = m_instance_ptr->number_of_constraints;

        this->setup_variables();
        this->setup_selections();
        this->setup_constraints();
        this->setup_initial_activities();
        this->setup_initial_phases();
    }

    /*************************************************************************/
    inline void setup_variables(void) {
        const int N = m_number_of_variables;
        m_pb_pos_offsets.assign(N + 1, 0);
        m_pb_pos_entries.clear();
        m_pb_neg_offsets.assign(N + 1, 0);
        m_pb_neg_entries.clear();
        m_card_pos_offsets.assign(N + 1, 0);
        m_card_pos_entries.clear();
        m_card_neg_offsets.assign(N + 1, 0);
        m_card_neg_entries.clear();
    }

    /*************************************************************************/
    inline void build_csr_adjacency(void) {
        const int N = m_number_of_variables;
        const int PB_SIZE =
            static_cast<int>(m_pseudo_boolean_constraints.size());
        const int CARD_SIZE =
            static_cast<int>(m_cardinality_constraints.size());

        // 1. PB positive & negative CSR
        m_pb_pos_offsets.assign(N + 1, 0);
        m_pb_neg_offsets.assign(N + 1, 0);
        for (int ci = 0; ci < PB_SIZE; ci++) {
            const auto& PB = m_pseudo_boolean_constraints[ci];
            for (const auto& [v, coeff] : PB.positive_terms) {
                m_pb_pos_offsets[v + 1]++;
            }
            for (const auto& [v, coeff] : PB.negative_terms) {
                m_pb_neg_offsets[v + 1]++;
            }
        }
        for (int v = 0; v < N; v++) {
            m_pb_pos_offsets[v + 1] += m_pb_pos_offsets[v];
            m_pb_neg_offsets[v + 1] += m_pb_neg_offsets[v];
        }
        m_pb_pos_entries.resize(m_pb_pos_offsets[N]);
        m_pb_neg_entries.resize(m_pb_neg_offsets[N]);
        {
            std::vector<int> pos_cursor(m_pb_pos_offsets.begin(),
                                        m_pb_pos_offsets.begin() + N);
            std::vector<int> neg_cursor(m_pb_neg_offsets.begin(),
                                        m_pb_neg_offsets.begin() + N);
            for (int ci = 0; ci < PB_SIZE; ci++) {
                const auto& PB = m_pseudo_boolean_constraints[ci];
                for (const auto& [v, coeff] : PB.positive_terms) {
                    m_pb_pos_entries[pos_cursor[v]++] =
                        PBAdjacencyEntry{ci, coeff};
                }
                for (const auto& [v, coeff] : PB.negative_terms) {
                    m_pb_neg_entries[neg_cursor[v]++] =
                        PBAdjacencyEntry{ci, coeff};
                }
            }
        }

        // 2. Cardinality positive & negative CSR
        m_card_pos_offsets.assign(N + 1, 0);
        m_card_neg_offsets.assign(N + 1, 0);
        for (int ci = 0; ci < CARD_SIZE; ci++) {
            const auto& CARD = m_cardinality_constraints[ci];
            for (const int v : CARD.positive_variable_indices) {
                m_card_pos_offsets[v + 1]++;
            }
            for (const int v : CARD.negative_variable_indices) {
                m_card_neg_offsets[v + 1]++;
            }
        }
        for (int v = 0; v < N; v++) {
            m_card_pos_offsets[v + 1] += m_card_pos_offsets[v];
            m_card_neg_offsets[v + 1] += m_card_neg_offsets[v];
        }
        m_card_pos_entries.resize(m_card_pos_offsets[N]);
        m_card_neg_entries.resize(m_card_neg_offsets[N]);
        {
            std::vector<int> pos_cursor(m_card_pos_offsets.begin(),
                                        m_card_pos_offsets.begin() + N);
            std::vector<int> neg_cursor(m_card_neg_offsets.begin(),
                                        m_card_neg_offsets.begin() + N);
            for (int ci = 0; ci < CARD_SIZE; ci++) {
                const auto& CARD = m_cardinality_constraints[ci];
                for (const int v : CARD.positive_variable_indices) {
                    m_card_pos_entries[pos_cursor[v]++] = ci;
                }
                for (const int v : CARD.negative_variable_indices) {
                    m_card_neg_entries[neg_cursor[v]++] = ci;
                }
            }
        }
    }

    /*************************************************************************/
    inline void setup_selections(void) {
        m_selection_variable_indices.clear();
        if (m_instance_ptr == nullptr ||
            m_instance_ptr->variable_index_map.empty()) {
            return;
        }
        std::unordered_map<void*, std::vector<int>> selection_map;
        const int                                   N = m_number_of_variables;
        for (int i = 0; i < N; i++) {
            if (!m_instance_ptr->variable_index_map.contains_second(i)) {
                continue;
            }
            auto* variable_ptr =
                m_instance_ptr->variable_index_map.reverse_at(i);
            if (variable_ptr != nullptr &&
                variable_ptr->selection_ptr() != nullptr) {
                selection_map[static_cast<void*>(variable_ptr->selection_ptr())]
                    .push_back(i);
            }
        }
        m_selection_variable_indices.reserve(selection_map.size());
        for (auto& [ptr, indices] : selection_map) {
            m_selection_variable_indices.push_back(std::move(indices));
        }
    }

    /*************************************************************************/
    inline void setup_constraints(void) {
        const int NUMBER_OF_CONSTRAINTS = m_instance_ptr->number_of_constraints;
        const auto& MATRIX = m_instance_ptr->constraint_coefficients;

        std::vector<double> raw_coefficients;
        std::vector<double> negative_coefficients;
        std::vector<int>    variable_indices;

        for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
            const int PTR_BEGIN                   = MATRIX.row_ptrs[i];
            const int PTR_END                     = MATRIX.row_ptrs[i + 1];
            const int NUMBER_OF_NON_ZERO_ELEMENTS = PTR_END - PTR_BEGIN;

            raw_coefficients.resize(NUMBER_OF_NON_ZERO_ELEMENTS);
            variable_indices.resize(NUMBER_OF_NON_ZERO_ELEMENTS);
            for (int j = 0; j < NUMBER_OF_NON_ZERO_ELEMENTS; j++) {
                raw_coefficients[j] = MATRIX.values[PTR_BEGIN + j];
                variable_indices[j] = MATRIX.column_indices[PTR_BEGIN + j];
            }

            const double LOWER_BOUND =
                m_instance_ptr->constraint_lower_bounds.values[i];
            const double UPPER_BOUND =
                m_instance_ptr->constraint_upper_bounds.values[i];

            const bool HAS_LOWER_BOUND =
                std::isfinite(LOWER_BOUND) &&
                (LOWER_BOUND > -constant::LARGE_VALUE_50);
            const bool HAS_UPPER_BOUND =
                std::isfinite(UPPER_BOUND) &&
                (UPPER_BOUND < constant::LARGE_VALUE_50);

            const model_component::Constraint<int, double>*
                ORIGINAL_CONSTRAINT_PTR =
                    m_instance_ptr->constraint_index_map.contains_second(i)
                        ? m_instance_ptr->constraint_index_map.reverse_at(i)
                        : nullptr;

            if (HAS_LOWER_BOUND) {
                this->build_constraint(variable_indices, raw_coefficients,
                                       LOWER_BOUND, ORIGINAL_CONSTRAINT_PTR);
            }

            if (HAS_UPPER_BOUND) {
                negative_coefficients.resize(NUMBER_OF_NON_ZERO_ELEMENTS);
                for (int j = 0; j < NUMBER_OF_NON_ZERO_ELEMENTS; j++) {
                    negative_coefficients[j] = -raw_coefficients[j];
                }
                this->build_constraint(variable_indices, negative_coefficients,
                                       -UPPER_BOUND, ORIGINAL_CONSTRAINT_PTR);
            }
        }

        this->build_csr_adjacency();
    }

    /*************************************************************************/
    inline void setup_initial_activities(void) {
        const int NUMBER_OF_CONSTRAINTS = m_instance_ptr->number_of_constraints;
        const auto& MATRIX = m_instance_ptr->constraint_coefficients;

        std::vector<double> activity_scores(this->number_of_variables(), 0.0);

        for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
            const int PTR_BEGIN                   = MATRIX.row_ptrs[i];
            const int PTR_END                     = MATRIX.row_ptrs[i + 1];
            const int NUMBER_OF_NON_ZERO_ELEMENTS = PTR_END - PTR_BEGIN;
            if (NUMBER_OF_NON_ZERO_ELEMENTS == 0) {
                continue;
            }

            const double WEIGHT =
                1.0 / static_cast<double>(NUMBER_OF_NON_ZERO_ELEMENTS);

            for (int j = PTR_BEGIN; j < PTR_END; j++) {
                const int VARIABLE_INDEX = MATRIX.column_indices[j];
                activity_scores[VARIABLE_INDEX] += WEIGHT;
            }
        }

        m_initial_activities = activity_scores;
    }

    /*************************************************************************/
    inline void setup_initial_phases(void) {
        const int NUMBER_OF_CONSTRAINTS = m_instance_ptr->number_of_constraints;
        const auto& MATRIX = m_instance_ptr->constraint_coefficients;
        const int   NUMBER_OF_VARIABLES = this->number_of_variables();

        std::vector<int> must_cover_count(NUMBER_OF_VARIABLES, 0);
        std::vector<int> packing_count(NUMBER_OF_VARIABLES, 0);

        for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
            const int PTR_BEGIN = MATRIX.row_ptrs[i];
            const int PTR_END   = MATRIX.row_ptrs[i + 1];
            if (PTR_BEGIN == PTR_END) {
                continue;
            }

            bool IS_MUST_COVER = false;
            bool IS_PACKING    = false;

            if (!m_instance_ptr->constraint_index_map.contains_second(i)) {
                continue;
            }
            auto* constraint_ptr =
                m_instance_ptr->constraint_index_map.reverse_at(i);
            switch (constraint_ptr->type()) {
                case model_component::ConstraintType::SetCovering:
                case model_component::ConstraintType::SetPartitioning:
                case model_component::ConstraintType::Cardinality:
                case model_component::ConstraintType::MultipleCovering:
                    IS_MUST_COVER = true;
                    break;
                case model_component::ConstraintType::SetPacking:
                case model_component::ConstraintType::InvariantKnapsack:
                    IS_PACKING = true;
                    break;
                case model_component::ConstraintType::SoftSelection: {
                    auto* key_variable_ptr = constraint_ptr->key_variable_ptr();
                    int   key_variable_index = CDCLCoreConstant::NO_VARIABLE;
                    if (key_variable_ptr != nullptr &&
                        m_instance_ptr->variable_index_map.contains_first(
                            key_variable_ptr)) {
                        key_variable_index =
                            m_instance_ptr->variable_index_map.forward_at(
                                key_variable_ptr);
                    }

                    for (int j = PTR_BEGIN; j < PTR_END; j++) {
                        const int VARIABLE_INDEX = MATRIX.column_indices[j];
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

            for (int j = PTR_BEGIN; j < PTR_END; j++) {
                const int VARIABLE_INDEX = MATRIX.column_indices[j];
                if (IS_MUST_COVER) {
                    must_cover_count[VARIABLE_INDEX]++;
                }
                if (IS_PACKING) {
                    packing_count[VARIABLE_INDEX]++;
                }
            }
        }

        m_initial_phases.assign(NUMBER_OF_VARIABLES, 0);

        const bool HAS_OBJECTIVE =
            m_instance_ptr->objective_coefficients.size() ==
            static_cast<std::size_t>(NUMBER_OF_VARIABLES);

        for (int i = 0; i < NUMBER_OF_VARIABLES; i++) {
            const bool ANY_MUST_COVER = (must_cover_count[i] > 0);
            const bool ANY_PACKING    = (packing_count[i] > 0);

            if (ANY_MUST_COVER && !ANY_PACKING) {
                m_initial_phases[i] = 1;
            } else if (!ANY_MUST_COVER && !ANY_PACKING && HAS_OBJECTIVE &&
                       m_instance_ptr->objective_coefficients.values[i] <
                           -constant::EPSILON_10) {
                m_initial_phases[i] = 1;
            } else {
                m_initial_phases[i] = 0;
            }
        }

        // Ensure that each Selection constraint has exactly one variable with
        // phase = 1
        for (const auto& selection_variable_indices :
             m_selection_variable_indices) {
            if (selection_variable_indices.empty()) {
                continue;
            }
            int selected_index = CDCLCoreConstant::NO_VARIABLE;
            // 1. Try to find if one variable was already designated as
            // selected_variable_ptr
            for (int variable_index : selection_variable_indices) {
                if (m_instance_ptr != nullptr &&
                    m_instance_ptr->variable_index_map.contains_second(
                        variable_index)) {
                    auto* variable_ptr =
                        m_instance_ptr->variable_index_map.reverse_at(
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
                m_instance_ptr->variable_initial_solution.size() ==
                    static_cast<std::size_t>(NUMBER_OF_VARIABLES)) {
                for (int variable_index : selection_variable_indices) {
                    if (m_instance_ptr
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
                for (int variable_index : selection_variable_indices) {
                    const double CURRENT_ACTIVITY =
                        !m_initial_activities.empty()
                            ? m_initial_activities[variable_index]
                            : 0.0;
                    const double SELECTED_ACTIVITY =
                        !m_initial_activities.empty()
                            ? m_initial_activities[selected_index]
                            : 0.0;
                    if (CURRENT_ACTIVITY >
                        SELECTED_ACTIVITY + constant::EPSILON_10) {
                        selected_index = variable_index;
                    } else if (HAS_OBJECTIVE &&
                               std::abs(CURRENT_ACTIVITY - SELECTED_ACTIVITY) <=
                                   constant::EPSILON_10 &&
                               m_instance_ptr->objective_coefficients
                                       .values[variable_index] <
                                   m_instance_ptr->objective_coefficients
                                       .values[selected_index] -
                                       constant::EPSILON_10) {
                        selected_index = variable_index;
                    }
                }
            }
            // Set phase = 1 for selected_index, phase = 0 for others
            for (int variable_index : selection_variable_indices) {
                m_initial_phases[variable_index] =
                    (variable_index == selected_index) ? 1 : 0;
            }
        }
    }

    /*************************************************************************/
    inline int number_of_variables(void) const noexcept {
        return m_number_of_variables;
    }

    /*************************************************************************/
    inline int number_of_constraints(void) const noexcept {
        return static_cast<int>(m_cardinality_constraints.size() +
                                m_pseudo_boolean_constraints.size() +
                                m_initial_binary_clauses.size() +
                                m_initial_clauses.size());
    }

    /*************************************************************************/
    inline int number_of_cardinality_constraints(void) const noexcept {
        return static_cast<int>(m_cardinality_constraints.size());
    }

    /*************************************************************************/
    inline int number_of_pseudo_boolean_constraints(void) const noexcept {
        return static_cast<int>(m_pseudo_boolean_constraints.size());
    }

    /*************************************************************************/
    inline const std::vector<CardinalityConstraint>& cardinality_constraints(
        void) const noexcept {
        return m_cardinality_constraints;
    }

    /*************************************************************************/
    inline const std::vector<PseudoBooleanConstraint>&
    pseudo_boolean_constraints(void) const noexcept {
        return m_pseudo_boolean_constraints;
    }

    /*************************************************************************/
    inline const std::vector<int>& pb_pos_offsets(void) const noexcept {
        return m_pb_pos_offsets;
    }

    /*************************************************************************/
    inline const std::vector<PBAdjacencyEntry>& pb_pos_entries(
        void) const noexcept {
        return m_pb_pos_entries;
    }

    /*************************************************************************/
    inline const std::vector<int>& pb_neg_offsets(void) const noexcept {
        return m_pb_neg_offsets;
    }

    /*************************************************************************/
    inline const std::vector<PBAdjacencyEntry>& pb_neg_entries(
        void) const noexcept {
        return m_pb_neg_entries;
    }

    /*************************************************************************/
    inline const std::vector<int>& card_pos_offsets(void) const noexcept {
        return m_card_pos_offsets;
    }

    /*************************************************************************/
    inline const std::vector<int>& card_pos_entries(void) const noexcept {
        return m_card_pos_entries;
    }

    /*************************************************************************/
    inline const std::vector<int>& card_neg_offsets(void) const noexcept {
        return m_card_neg_offsets;
    }

    /*************************************************************************/
    inline const std::vector<int>& card_neg_entries(void) const noexcept {
        return m_card_neg_entries;
    }

    /*************************************************************************/
    inline const std::vector<std::vector<int>>& selection_variable_indices(
        void) const noexcept {
        return m_selection_variable_indices;
    }

    /*************************************************************************/
    inline const std::vector<double>& initial_activities(void) const noexcept {
        return m_initial_activities;
    }

    /*************************************************************************/
    inline const std::vector<int8_t>& initial_phases(void) const noexcept {
        return m_initial_phases;
    }

    /*************************************************************************/
    inline const std::vector<std::pair<int, int>>& initial_binary_clauses(
        void) const noexcept {
        return m_initial_binary_clauses;
    }

    /*************************************************************************/
    inline const std::vector<std::vector<int>>& initial_clauses(
        void) const noexcept {
        return m_initial_clauses;
    }

    /*************************************************************************/
    inline void add_initial_binary_clauses(
        const std::vector<model_component::ConstraintGroup<int, double>>&
            a_CONSTRAINT_GROUPS) {
        if (m_instance_ptr == nullptr ||
            m_instance_ptr->variable_index_map.empty() ||
            a_CONSTRAINT_GROUPS.empty()) {
            return;
        }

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
        existing_clauses.reserve(m_cardinality_constraints.size() +
                                 m_initial_binary_clauses.size());

        // Collect existing 2-literal clauses already present as cardinality
        // constraints (rhs == 1, total 2 variables).
        for (const auto& cardinality_constraint : m_cardinality_constraints) {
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
            for (const int VARIABLE_INDEX :
                 cardinality_constraint.positive_variable_indices) {
                literals[literal_index++] = make_literal(VARIABLE_INDEX, 0);
            }
            for (const int VARIABLE_INDEX :
                 cardinality_constraint.negative_variable_indices) {
                literals[literal_index++] = make_literal(VARIABLE_INDEX, 1);
            }
            existing_clauses.insert(make_key(literals[0], literals[1]));
        }

        for (const auto& [first_literal, second_literal] :
             m_initial_binary_clauses) {
            existing_clauses.insert(make_key(first_literal, second_literal));
        }

        const auto& VARIABLE_INDEX_MAP = m_instance_ptr->variable_index_map;
        auto        try_add_clause =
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
                    FIRST_VARIABLE_INDEX >= m_number_of_variables ||
                    SECOND_VARIABLE_INDEX >= m_number_of_variables) {
                    return;
                }
                const int FIRST_LITERAL = make_literal(
                    FIRST_VARIABLE_INDEX, a_IS_FIRST_NEGATED ? 1 : 0);
                const int SECOND_LITERAL = make_literal(
                    SECOND_VARIABLE_INDEX, a_IS_SECOND_NEGATED ? 1 : 0);
                const uint64_t KEY = make_key(FIRST_LITERAL, SECOND_LITERAL);
                if (existing_clauses.insert(KEY).second) {
                    m_initial_binary_clauses.emplace_back(FIRST_LITERAL,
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
    }

    /*************************************************************************/
    inline bool add_dual_bound_constraint(const double a_DUAL_BOUND) {
        if (m_instance_ptr == nullptr || !std::isfinite(a_DUAL_BOUND)) {
            return false;
        }
        if (m_instance_ptr->objective_coefficients.size() !=
            static_cast<std::size_t>(m_number_of_variables)) {
            return false;
        }

        constexpr double MAX_SAFE_INTEGER = 1e15;
        const double     OBJECTIVE_SIGN =
            m_instance_ptr->is_minimization ? 1.0 : -1.0;
        const double MINIMIZATION_DUAL_BOUND = a_DUAL_BOUND * OBJECTIVE_SIGN;
        const double OBJECTIVE_OFFSET        = m_instance_ptr->objective_offset;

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

        const double RHS = MINIMIZATION_DUAL_BOUND - OBJECTIVE_OFFSET;
        if (!std::isfinite(RHS) || !utility::is_integer(RHS) ||
            std::abs(RHS) > MAX_SAFE_INTEGER) {
            return false;
        }

        const double MAX_INT_COEFFICIENT =
            static_cast<double>(std::numeric_limits<int>::max());
        constexpr int64_t MAX_TOTAL_ABS_COEFFICIENT =
            std::numeric_limits<int64_t>::max() / 2;

        std::vector<int>    variable_indices;
        std::vector<double> coefficients;
        variable_indices.reserve(m_number_of_variables);
        coefficients.reserve(m_number_of_variables);

        int64_t total_abs_coefficient = 0;
        for (int i = 0; i < m_number_of_variables; i++) {
            const double COEFFICIENT =
                m_instance_ptr->objective_coefficients.values[i];
            if (!std::isfinite(COEFFICIENT) ||
                !utility::is_integer(COEFFICIENT) ||
                std::abs(COEFFICIENT) > MAX_INT_COEFFICIENT) {
                return false;
            }
            const int64_t INTEGER_COEFFICIENT = std::llround(COEFFICIENT);
            if (INTEGER_COEFFICIENT == 0) {
                continue;
            }
            const int64_t ABS_COEFFICIENT = std::abs(INTEGER_COEFFICIENT);
            if (total_abs_coefficient >
                MAX_TOTAL_ABS_COEFFICIENT - ABS_COEFFICIENT) {
                return false;
            }
            total_abs_coefficient += ABS_COEFFICIENT;
            variable_indices.push_back(i);
            coefficients.push_back(static_cast<double>(INTEGER_COEFFICIENT));
        }

        const int BEFORE_CARDINALITY_SIZE =
            static_cast<int>(m_cardinality_constraints.size());
        const int BEFORE_PSEUDO_BOOLEAN_SIZE =
            static_cast<int>(m_pseudo_boolean_constraints.size());
        const int BEFORE_BINARY_CLAUSE_SIZE =
            static_cast<int>(m_initial_binary_clauses.size());
        const int BEFORE_INITIAL_CLAUSE_SIZE =
            static_cast<int>(m_initial_clauses.size());

        this->build_constraint(variable_indices, coefficients, RHS, nullptr);

        if (static_cast<int>(m_initial_binary_clauses.size()) >
                BEFORE_BINARY_CLAUSE_SIZE ||
            static_cast<int>(m_initial_clauses.size()) >
                BEFORE_INITIAL_CLAUSE_SIZE) {
            return true;
        }

        const int AFTER_CARDINALITY_SIZE =
            static_cast<int>(m_cardinality_constraints.size());
        const int AFTER_PSEUDO_BOOLEAN_SIZE =
            static_cast<int>(m_pseudo_boolean_constraints.size());

        if (AFTER_CARDINALITY_SIZE > BEFORE_CARDINALITY_SIZE ||
            AFTER_PSEUDO_BOOLEAN_SIZE > BEFORE_PSEUDO_BOOLEAN_SIZE) {
            this->build_csr_adjacency();
            return true;
        }

        return false;
    }

    /*************************************************************************/
    inline matrix_model::MatrixModel* instance_ptr(void) const noexcept {
        return m_instance_ptr;
    }

    /*************************************************************************/
    inline const model_component::Constraint<int, double>*
    original_constraint_ptr(
        const CDCLConstraintReference& a_REFERENCE) const noexcept {
        if (a_REFERENCE.type == CDCLConstraintType::CARDINALITY) {
            if (a_REFERENCE.index >= 0 &&
                a_REFERENCE.index <
                    static_cast<int>(m_cardinality_constraints.size())) {
                return m_cardinality_constraints[a_REFERENCE.index]
                    .original_constraint_ptr;
            }
        } else if (a_REFERENCE.type == CDCLConstraintType::PSEUDO_BOOLEAN) {
            if (a_REFERENCE.index >= 0 &&
                a_REFERENCE.index <
                    static_cast<int>(m_pseudo_boolean_constraints.size())) {
                return m_pseudo_boolean_constraints[a_REFERENCE.index]
                    .original_constraint_ptr;
            }
        }
        return nullptr;
    }
};

}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

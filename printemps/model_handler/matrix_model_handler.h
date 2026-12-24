/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MODEL_HANDLER_MATRIX_MODEL_HANDLER_H__
#define PRINTEMPS_MODEL_HANDLER_MATRIX_MODEL_HANDLER_H__

#include "matrix_model/matrix_model.h"
#include "utility/string_utility.h"

namespace printemps::model_handler {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
class MatrixModelHandler {
   private:
    const model::Model<T_Variable, T_Expression>* m_model_ptr;

    utility::DenseIndexMap<model_component::Variable<T_Variable, T_Expression>>
        m_variable_index_map;
    utility::DenseIndexMap<
        model_component::Constraint<T_Variable, T_Expression>>
        m_constraint_index_map;

    /*************************************************************************/
    inline void setup_variable_index_map(
        std::pair<int, int>* a_binary_range_ptr,
        std::pair<int, int>* a_integer_range_ptr,
        std::pair<int, int>* a_selection_range_ptr,
        std::vector<int>*    a_selection_group_offsets_ptr,
        const bool           a_RELAX_PURE_SLACKS = false) {
        /**
         * Maps all active non-fixed variables to a flat index space [0, N-1],
         * partitioned contiguously into Binary, Integer, and Selection blocks.
         * Within the Selection block, active disjoint Selection groups are laid
         * out as contiguous slices recorded in a_selection_group_offsets_ptr.
         */
        const auto& REFERENCE = m_model_ptr->reference();

        m_variable_index_map.initialize(REFERENCE.number_of_variables());
        int variable_index = 0;
        int offset         = 0;

        for (auto&& variable_ptr :
             REFERENCE.variable_type.binary_variable_ptrs) {
            if (!variable_ptr->is_fixed()) {
                m_variable_index_map.insert(variable_ptr, variable_index++);
            }
        }
        *a_binary_range_ptr = {offset, variable_index};
        offset              = variable_index;

        for (auto&& variable_ptr :
             REFERENCE.variable_type.integer_variable_ptrs) {
            if (!variable_ptr->is_fixed()) {
                if (a_RELAX_PURE_SLACKS && variable_ptr->is_pure_slack()) {
                    continue;
                }
                m_variable_index_map.insert(variable_ptr, variable_index++);
            }
        }
        *a_integer_range_ptr = {offset, variable_index};
        offset               = variable_index;

        a_selection_group_offsets_ptr->clear();
        a_selection_group_offsets_ptr->push_back(variable_index);

        std::vector<model_component::Variable<T_Variable, T_Expression>*>
            group_variable_ptrs;
        for (const auto& selection : m_model_ptr->selections()) {
            bool has_fixed_one = false;
            group_variable_ptrs.clear();
            for (auto* variable_ptr : selection.variable_ptrs) {
                if (variable_ptr->is_fixed()) {
                    if (variable_ptr->value() != 0) {
                        has_fixed_one = true;
                        break;
                    }
                } else if (!m_variable_index_map.contains_first(variable_ptr)) {
                    group_variable_ptrs.push_back(variable_ptr);
                }
            }

            if (has_fixed_one || group_variable_ptrs.empty()) {
                continue;
            }

            std::sort(group_variable_ptrs.begin(), group_variable_ptrs.end(),
                      [](const auto* a_FIRST, const auto* a_SECOND) {
                          return a_FIRST->global_index() <
                                 a_SECOND->global_index();
                      });
            for (auto* variable_ptr : group_variable_ptrs) {
                m_variable_index_map.insert(variable_ptr, variable_index++);
            }
            a_selection_group_offsets_ptr->push_back(variable_index);
        }

        for (auto&& variable_ptr :
             REFERENCE.variable_type.selection_variable_ptrs) {
            if (!variable_ptr->is_fixed() &&
                !m_variable_index_map.contains_first(variable_ptr)) {
                m_variable_index_map.insert(variable_ptr, variable_index++);
            }
        }
        *a_selection_range_ptr = {offset, variable_index};
    }

    /*************************************************************************/
    inline void setup_constraint_index_map_and_ranges(
        std::pair<int, int>* a_less_range_ptr,
        std::pair<int, int>* a_equal_range_ptr,
        std::pair<int, int>* a_greater_range_ptr,
        const bool           a_INCLUDE_SELECTION_CONSTRAINTS = true) {
        /**
         * Maps active constraints (Less, Equal, Greater, and optionally
         * disabled Selections) to a flat index space [0, M-1] and computes
         * sense index ranges in a single pass.
         */
        const auto& REFERENCE = m_model_ptr->reference();
        m_constraint_index_map.initialize(REFERENCE.number_of_constraints());
        int constraint_index = 0;
        int offset           = 0;

        for (auto&& constraint_ptr : REFERENCE.constraint.less_ptrs) {
            if (constraint_ptr->is_enabled()) {
                m_constraint_index_map.insert(constraint_ptr,
                                              constraint_index++);
            }
        }
        *a_less_range_ptr = {offset, constraint_index};
        offset            = constraint_index;

        if (a_INCLUDE_SELECTION_CONSTRAINTS) {
            for (auto&& selection : m_model_ptr->selections()) {
                if (!selection.constraint_ptr->is_enabled()) {
                    m_constraint_index_map.insert(selection.constraint_ptr,
                                                  constraint_index++);
                }
            }
        }
        for (auto&& constraint_ptr : REFERENCE.constraint.equal_ptrs) {
            if (constraint_ptr->is_enabled()) {
                m_constraint_index_map.insert(constraint_ptr,
                                              constraint_index++);
            }
        }
        *a_equal_range_ptr = {offset, constraint_index};
        offset             = constraint_index;

        for (auto&& constraint_ptr : REFERENCE.constraint.greater_ptrs) {
            if (constraint_ptr->is_enabled()) {
                m_constraint_index_map.insert(constraint_ptr,
                                              constraint_index++);
            }
        }
        *a_greater_range_ptr = {offset, constraint_index};
    }

    /*************************************************************************/
    inline double compute_objective_offset(
        const bool a_RELAX_PURE_SLACKS = false) const {
        /**
         * Computes the objective constant offset resulting from the objective
         * expression's constant term and variables that are fixed to specific
         * values.
         */
        const auto& REFERENCE = m_model_ptr->reference();
        double      objective_offset =
            m_model_ptr->is_defined_objective()
                     ? m_model_ptr->objective().expression().constant_value()
                     : 0.0;
        for (const auto& variable_ptr :
             REFERENCE.variable.fixed_variable_ptrs) {
            objective_offset +=
                variable_ptr->value() * variable_ptr->objective_sensitivity();
        }
        if (a_RELAX_PURE_SLACKS) {
            for (const auto& pure_slack : m_model_ptr->pure_slack_variables()) {
                objective_offset +=
                    pure_slack.safe_value *
                    pure_slack.variable_ptr->objective_sensitivity();
            }
        }
        return objective_offset;
    }

    /*************************************************************************/
    inline void extract_dual_bounds(
        const std::pair<int, int>& a_LESS_RANGE,
        const std::pair<int, int>& a_GREATER_RANGE,
        utility::sparse::Vector*   a_dual_lower_bounds_ptr,
        utility::sparse::Vector*   a_dual_upper_bounds_ptr) const {
        /**
         * Sets bounds for dual variables.
         * Since all primal inequality constraints (Less/Greater) are normalized
         * into '>=' constraints, their corresponding dual variables are
         * constrained to be non-negative (lower bound is set to 0.0). Dual
         * variables for Equal constraints remain free (-infinity to +infinity).
         */
        const int ENABLED_CONSTRAINTS_SIZE = m_constraint_index_map.size();
        a_dual_lower_bounds_ptr->setup(ENABLED_CONSTRAINTS_SIZE,
                                       std::numeric_limits<double>::lowest());
        a_dual_upper_bounds_ptr->setup(ENABLED_CONSTRAINTS_SIZE,
                                       std::numeric_limits<double>::max());

        for (int i = a_LESS_RANGE.first; i < a_LESS_RANGE.second; i++) {
            (*a_dual_lower_bounds_ptr)[i] = 0.0;
        }

        for (int i = a_GREATER_RANGE.first; i < a_GREATER_RANGE.second; i++) {
            (*a_dual_lower_bounds_ptr)[i] = 0.0;
        }
    }

   public:
    /*************************************************************************/
    MatrixModelHandler(void) {
        this->initialize();
    }

    /*************************************************************************/
    MatrixModelHandler(
        const model::Model<T_Variable, T_Expression>* a_MODEL_PTR) {
        this->setup(a_MODEL_PTR);
    }

    /*************************************************************************/
    inline void initialize(void) noexcept {
        m_model_ptr = nullptr;
        m_variable_index_map.initialize();
        m_constraint_index_map.initialize();
    }

    /*************************************************************************/
    inline void setup(
        const model::Model<T_Variable, T_Expression>* a_MODEL_PTR) noexcept {
        this->initialize();
        m_model_ptr = a_MODEL_PTR;
    }

    /*************************************************************************/
    inline matrix_model::MatrixModel export_matrix_model(
        const bool a_RELAX_PURE_SLACKS             = false,
        const bool a_BUILD_TRANSPOSE               = true,
        const bool a_INCLUDE_SELECTION_CONSTRAINTS = true) {
        /**
         * Builds and exports the flat MatrixModel from m_model_ptr.
         */
        const auto&               MODEL = *m_model_ptr;
        matrix_model::MatrixModel matrix_model;

        // 1. Variable Mapping & Constraint Mapping + Ranges
        this->setup_variable_index_map(
            &matrix_model.binary_variable_index_range,
            &matrix_model.integer_variable_index_range,
            &matrix_model.selection_variable_index_range,
            &matrix_model.selection_group_offsets, a_RELAX_PURE_SLACKS);
        this->setup_constraint_index_map_and_ranges(
            &matrix_model.less_constraint_index_range,
            &matrix_model.equal_constraint_index_range,
            &matrix_model.greater_constraint_index_range,
            a_INCLUDE_SELECTION_CONSTRAINTS);

        const int MUTABLE_VARIABLES_SIZE   = m_variable_index_map.size();
        const int ENABLED_CONSTRAINTS_SIZE = m_constraint_index_map.size();

        matrix_model.number_of_variables   = MUTABLE_VARIABLES_SIZE;
        matrix_model.number_of_constraints = ENABLED_CONSTRAINTS_SIZE;
        matrix_model.is_minimization       = MODEL.is_minimization();

        const double OBJECTIVE_SIGN = matrix_model.is_minimization ? 1.0 : -1.0;

        // 2. Objective Offset
        matrix_model.objective_offset =
            this->compute_objective_offset(a_RELAX_PURE_SLACKS) *
            OBJECTIVE_SIGN;

        // 3. Single-pass Variable Extraction
        matrix_model.objective_coefficients.setup(MUTABLE_VARIABLES_SIZE, 0.0);
        matrix_model.variable_lower_bounds.setup(MUTABLE_VARIABLES_SIZE, 0.0);
        matrix_model.variable_upper_bounds.setup(MUTABLE_VARIABLES_SIZE, 0.0);
        matrix_model.variable_initial_solution.setup(MUTABLE_VARIABLES_SIZE,
                                                     0.0);
        matrix_model.is_variable_lower_unbounded.assign(MUTABLE_VARIABLES_SIZE,
                                                        0);
        matrix_model.is_variable_upper_unbounded.assign(MUTABLE_VARIABLES_SIZE,
                                                        0);

        const auto& VARIABLE_PTRS = m_variable_index_map.dense_to_ptrs();
        double* PRINTEMPS_RESTRICT objective_coefficients_ptr =
            matrix_model.objective_coefficients.values.data();
        double* PRINTEMPS_RESTRICT variable_lower_bounds_ptr =
            matrix_model.variable_lower_bounds.values.data();
        double* PRINTEMPS_RESTRICT variable_upper_bounds_ptr =
            matrix_model.variable_upper_bounds.values.data();
        double* PRINTEMPS_RESTRICT variable_initial_solution_ptr =
            matrix_model.variable_initial_solution.values.data();
        int* PRINTEMPS_RESTRICT is_variable_lower_unbounded_ptr =
            matrix_model.is_variable_lower_unbounded.data();
        int* PRINTEMPS_RESTRICT is_variable_upper_unbounded_ptr =
            matrix_model.is_variable_upper_unbounded.data();

        for (int i = 0; i < MUTABLE_VARIABLES_SIZE; i++) {
            const auto*  VARIABLE_PTR        = VARIABLE_PTRS[i];
            const int    INTEGER_LOWER_BOUND = VARIABLE_PTR->lower_bound();
            const int    INTEGER_UPPER_BOUND = VARIABLE_PTR->upper_bound();
            const double LOWER_BOUND = static_cast<double>(INTEGER_LOWER_BOUND);
            const double UPPER_BOUND = static_cast<double>(INTEGER_UPPER_BOUND);
            const double INITIAL_VALUE =
                static_cast<double>(VARIABLE_PTR->value());

            variable_lower_bounds_ptr[i] = LOWER_BOUND;
            variable_upper_bounds_ptr[i] = UPPER_BOUND;
            variable_initial_solution_ptr[i] =
                std::min(std::max(INITIAL_VALUE, LOWER_BOUND), UPPER_BOUND);
            objective_coefficients_ptr[i] =
                VARIABLE_PTR->objective_sensitivity() * OBJECTIVE_SIGN;

            if (INTEGER_LOWER_BOUND < (constant::INT_HALF_MIN >> 1)) {
                is_variable_lower_unbounded_ptr[i] = 1;
            }
            if (INTEGER_UPPER_BOUND > (constant::INT_HALF_MAX >> 1)) {
                is_variable_upper_unbounded_ptr[i] = 1;
            }
        }

        // 4. Dual Bounds & Initial Solution Setup
        matrix_model.dual_objective_coefficients.setup(ENABLED_CONSTRAINTS_SIZE,
                                                       0.0);
        this->extract_dual_bounds(matrix_model.less_constraint_index_range,
                                  matrix_model.greater_constraint_index_range,
                                  &matrix_model.dual_lower_bounds,
                                  &matrix_model.dual_upper_bounds);
        matrix_model.dual_initial_solution.setup(ENABLED_CONSTRAINTS_SIZE, 0.0);

        // 5. Single-pass Constraint Bounds, Dual Objective & Matrix Extraction
        matrix_model.constraint_lower_bounds.setup(ENABLED_CONSTRAINTS_SIZE,
                                                   0.0);
        matrix_model.constraint_upper_bounds.setup(ENABLED_CONSTRAINTS_SIZE,
                                                   0.0);

        const auto& CONSTRAINT_PTRS = m_constraint_index_map.dense_to_ptrs();
        std::size_t total_nonzero_upper_bound = 0;
        for (int i = 0; i < ENABLED_CONSTRAINTS_SIZE; i++) {
            total_nonzero_upper_bound +=
                CONSTRAINT_PTRS[i]->expression().sensitivities().size();
        }

        std::vector<int>          row_indices;
        std::vector<int>          column_indices;
        std::vector<T_Expression> values;
        std::vector<int>          row_ptrs(ENABLED_CONSTRAINTS_SIZE + 1, 0);

        row_indices.reserve(total_nonzero_upper_bound);
        column_indices.reserve(total_nonzero_upper_bound);
        values.reserve(total_nonzero_upper_bound);

        double* PRINTEMPS_RESTRICT dual_objective_coefficients_ptr =
            matrix_model.dual_objective_coefficients.values.data();
        double* PRINTEMPS_RESTRICT constraint_lower_bounds_ptr =
            matrix_model.constraint_lower_bounds.values.data();
        double* PRINTEMPS_RESTRICT constraint_upper_bounds_ptr =
            matrix_model.constraint_upper_bounds.values.data();

        std::vector<std::pair<int, T_Expression>> row_records;

        for (int i = 0; i < ENABLED_CONSTRAINTS_SIZE; i++) {
            const auto* CONSTRAINT_PTR = CONSTRAINT_PTRS[i];
            const auto& EXPRESSION     = CONSTRAINT_PTR->expression();
            const auto  SENSE          = CONSTRAINT_PTR->sense();
            const bool  IS_LESS =
                (SENSE == model_component::ConstraintSense::Less);

            row_records.clear();
            double constant_value = EXPRESSION.constant_value();

            for (const auto& sensitivity : EXPRESSION.sensitivities()) {
                auto*      variable_ptr = sensitivity.first;
                const auto COEFFICIENT  = sensitivity.second;
                if (variable_ptr->is_fixed()) {
                    constant_value += variable_ptr->value() * COEFFICIENT;
                } else if (a_RELAX_PURE_SLACKS &&
                           variable_ptr->is_pure_slack()) {
                    constant_value +=
                        variable_ptr->pure_slack_safe_value() * COEFFICIENT;
                } else {
                    const int COLUMN_INDEX =
                        m_variable_index_map.forward_at(variable_ptr);
                    row_records.emplace_back(
                        COLUMN_INDEX, IS_LESS ? -COEFFICIENT : COEFFICIENT);
                }
            }

            if (IS_LESS) {
                dual_objective_coefficients_ptr[i] = constant_value;
                constraint_lower_bounds_ptr[i]     = constant_value;
                constraint_upper_bounds_ptr[i]     = HUGE_VALF;
            } else if (SENSE == model_component::ConstraintSense::Equal) {
                dual_objective_coefficients_ptr[i] = -constant_value;
                constraint_lower_bounds_ptr[i]     = -constant_value;
                constraint_upper_bounds_ptr[i]     = -constant_value;
            } else {
                dual_objective_coefficients_ptr[i] = -constant_value;
                constraint_lower_bounds_ptr[i]     = -constant_value;
                if (SENSE == model_component::ConstraintSense::Greater) {
                    constraint_upper_bounds_ptr[i] = HUGE_VALF;
                }
            }

            const std::size_t ROW_NONZERO_SIZE = row_records.size();
            if (ROW_NONZERO_SIZE == 2) {
                if (row_records[1].first < row_records[0].first) {
                    std::swap(row_records[0], row_records[1]);
                }
            } else if (ROW_NONZERO_SIZE > 2) {
                std::sort(row_records.begin(), row_records.end(),
                          [](const auto& a_FIRST, const auto& a_SECOND) {
                              return a_FIRST.first < a_SECOND.first;
                          });
            }

            for (const auto& record : row_records) {
                row_indices.push_back(i);
                column_indices.push_back(record.first);
                values.push_back(record.second);
            }
            row_ptrs[i + 1] = static_cast<int>(values.size());
        }

        matrix_model.constraint_coefficients.setup_csr(
            std::move(values), std::move(row_indices),
            std::move(column_indices), std::move(row_ptrs),
            ENABLED_CONSTRAINTS_SIZE, MUTABLE_VARIABLES_SIZE);

        if (a_BUILD_TRANSPOSE) {
            matrix_model.dual_constraint_coefficients =
                matrix_model.constraint_coefficients.transpose();
        }

        /**
         * Set reference pointer and bidirectional index maps.
         */
        matrix_model.reference_ptr        = &m_model_ptr->reference();
        matrix_model.variable_index_map   = m_variable_index_map;
        matrix_model.constraint_index_map = m_constraint_index_map;

        return matrix_model;
    }

    /*************************************************************************/
    inline void import_solution(const std::vector<int>& a_SOLUTION) {
        /*
         * Imports flat solver solution back to high-level model variables.
         * Throws an exception if called before export or with a mismatched
         * size.
         */
        if (m_variable_index_map.size() == 0) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The matrix model has not been exported yet. Call "
                "export_matrix_model() before calling import_solution()."));
        }
        if (static_cast<int>(a_SOLUTION.size()) !=
            m_variable_index_map.size()) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The size of the solution vector does not match the number of "
                "variables in the matrix model. Expected: " +
                    std::to_string(m_variable_index_map.size()) +
                    ", Actual: " + std::to_string(a_SOLUTION.size())));
        }
        for (int i = 0; i < static_cast<int>(a_SOLUTION.size()); i++) {
            auto variable_ptr = m_variable_index_map.reverse_at(i);
            variable_ptr->set_value_if_mutable(a_SOLUTION[i]);
        }
    }
};
}  // namespace printemps::model_handler
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

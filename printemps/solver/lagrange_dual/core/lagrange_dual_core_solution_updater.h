/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_LAGRANGE_DUAL_CORE_LAGRANGE_DUAL_CORE_SOLUTION_UPDATER_H__
#define PRINTEMPS_SOLVER_LAGRANGE_DUAL_CORE_LAGRANGE_DUAL_CORE_SOLUTION_UPDATER_H__

#include "matrix_model/matrix_model.h"
#include "lagrange_dual_core_state.h"

namespace printemps::solver::lagrange_dual::core {
/*****************************************************************************/
class LagrangeDualCoreSolutionUpdater {
   private:
    matrix_model::MatrixModel* m_instance_ptr;

    int m_binary_begin;
    int m_binary_end;
    int m_integer_begin;
    int m_integer_end;
    int m_selection_begin;
    int m_selection_end;
    int m_number_of_selection_groups;

    /*************************************************************************/
    static inline int find_best_selection_variable(
        const double* __restrict__ a_REDUCED_COSTS_PTR, const int a_GROUP_BEGIN,
        const int a_GROUP_END) noexcept {
        int    best_variable_index = a_GROUP_BEGIN;
        double best_reduced_cost   = a_REDUCED_COSTS_PTR[a_GROUP_BEGIN];
        for (int j = a_GROUP_BEGIN + 1; j < a_GROUP_END; j++) {
            if (a_REDUCED_COSTS_PTR[j] < best_reduced_cost) {
                best_reduced_cost   = a_REDUCED_COSTS_PTR[j];
                best_variable_index = j;
            }
        }
        return best_variable_index;
    }

    /*************************************************************************/
    inline void update_dual(LagrangeDualCoreState* a_state_ptr) const {
        auto&       state                 = *a_state_ptr;
        const auto& INSTANCE              = *m_instance_ptr;
        const int   NUMBER_OF_CONSTRAINTS = INSTANCE.number_of_constraints;
        if (NUMBER_OF_CONSTRAINTS == 0) {
            return;
        }

        const double STEP_SIZE                 = state.step_size;
        double* __restrict__ dual_solution_ptr = state.dual.values.data();
        const double* __restrict__ dual_product_ptr =
            state.dual_product.values.data();
        const double* __restrict__ dual_objective_ptr =
            INSTANCE.dual_objective_coefficients.values.data();
        const double* __restrict__ dual_lower_bounds_ptr =
            INSTANCE.dual_lower_bounds.values.data();

        for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
            const double RESIDUAL = dual_objective_ptr[i] - dual_product_ptr[i];
            dual_solution_ptr[i]  = std::max(
                dual_solution_ptr[i] + STEP_SIZE * RESIDUAL,
                dual_lower_bounds_ptr[i]);
        }
    }

    /*************************************************************************/
    /// Compute reduced_costs[j] = objective[j] - (A^T * dual)_j.
    inline void compute_reduced_costs(
        const utility::sparse::Vector& a_DUAL,
        utility::sparse::Vector*       a_reduced_costs_ptr) const {
        const auto& INSTANCE              = *m_instance_ptr;
        const int   NUMBER_OF_VARIABLES   = INSTANCE.number_of_variables;
        const int   NUMBER_OF_CONSTRAINTS = INSTANCE.number_of_constraints;
        if (NUMBER_OF_VARIABLES == 0) {
            return;
        }

        double* __restrict__ reduced_costs_ptr =
            a_reduced_costs_ptr->values.data();
        const double* __restrict__ primal_objective_ptr =
            INSTANCE.objective_coefficients.values.data();

        if (NUMBER_OF_CONSTRAINTS == 0) {
            std::copy_n(primal_objective_ptr, NUMBER_OF_VARIABLES,
                        reduced_costs_ptr);
            return;
        }

        const int* __restrict__ transpose_row_ptrs =
            INSTANCE.dual_constraint_coefficients.row_ptrs.data();
        const int* __restrict__ transpose_column_indices_ptr =
            INSTANCE.dual_constraint_coefficients.column_indices.data();
        const double* __restrict__ transpose_values_ptr =
            INSTANCE.dual_constraint_coefficients.values.data();
        const double* __restrict__ dual_solution_ptr = a_DUAL.values.data();

        for (int j = 0; j < NUMBER_OF_VARIABLES; j++) {
            const int K_BEGIN = transpose_row_ptrs[j];
            const int K_END   = transpose_row_ptrs[j + 1];
            double    sum     = 0.0;
            for (int k = K_BEGIN; k < K_END; k++) {
                sum += transpose_values_ptr[k] *
                       dual_solution_ptr[transpose_column_indices_ptr[k]];
            }
            reduced_costs_ptr[j] = primal_objective_ptr[j] - sum;
        }
    }

    /*************************************************************************/
    /// Solve the Lagrangian primal subproblem given reduced costs and return
    /// the resulting primal objective value.
    inline double solve_primal_subproblem(
        const utility::sparse::Vector& a_REDUCED_COSTS,
        std::vector<int>*              a_primal_ptr) const {
        const auto& INSTANCE = *m_instance_ptr;

        int* __restrict__ primal_ptr = a_primal_ptr->data();
        const double* __restrict__ reduced_costs_ptr =
            a_REDUCED_COSTS.values.data();
        const double* __restrict__ primal_objective_ptr =
            INSTANCE.objective_coefficients.values.data();
        const double* __restrict__ primal_lower_bounds_ptr =
            INSTANCE.variable_lower_bounds.values.data();
        const double* __restrict__ primal_upper_bounds_ptr =
            INSTANCE.variable_upper_bounds.values.data();

        double primal_objective_sum = 0.0;

        for (int j = m_binary_begin; j < m_binary_end; j++) {
            const int PRIMAL_NEW = (reduced_costs_ptr[j] > 0.0) ? 0 : 1;
            primal_ptr[j]        = PRIMAL_NEW;
            primal_objective_sum += primal_objective_ptr[j] * PRIMAL_NEW;
        }

        for (int j = m_integer_begin; j < m_integer_end; j++) {
            const int PRIMAL_NEW = static_cast<int>(
                std::llround((reduced_costs_ptr[j] > 0.0)
                                 ? primal_lower_bounds_ptr[j]
                                 : primal_upper_bounds_ptr[j]));
            primal_ptr[j] = PRIMAL_NEW;
            primal_objective_sum += primal_objective_ptr[j] * PRIMAL_NEW;
        }

        if (m_selection_end > m_selection_begin) {
            if (m_number_of_selection_groups > 0) {
                const int* __restrict__ group_offsets_ptr =
                    INSTANCE.selection_group_offsets.data();
                for (int group = 0; group < m_number_of_selection_groups;
                     group++) {
                    const int GROUP_BEGIN = group_offsets_ptr[group];
                    const int GROUP_END   = group_offsets_ptr[group + 1];
                    const int BEST_VARIABLE_INDEX =
                        find_best_selection_variable(reduced_costs_ptr,
                                                     GROUP_BEGIN, GROUP_END);
                    for (int j = GROUP_BEGIN; j < GROUP_END; j++) {
                        primal_ptr[j] = (j == BEST_VARIABLE_INDEX) ? 1 : 0;
                    }
                    primal_objective_sum +=
                        primal_objective_ptr[BEST_VARIABLE_INDEX];
                }
            }

            const int TAIL_BEGIN =
                m_number_of_selection_groups > 0
                    ? INSTANCE
                          .selection_group_offsets[m_number_of_selection_groups]
                    : m_selection_begin;
            for (int j = TAIL_BEGIN; j < m_selection_end; j++) {
                primal_ptr[j] = 0;
            }
        }

        return INSTANCE.objective_offset + primal_objective_sum;
    }

    /*************************************************************************/
    /// Compute dual_product[i] = (A * primal)_i.
    inline void compute_constraint_product(
        LagrangeDualCoreState* a_state_ptr) const {
        auto&       state                 = *a_state_ptr;
        const auto& INSTANCE              = *m_instance_ptr;
        const int   NUMBER_OF_CONSTRAINTS = INSTANCE.number_of_constraints;
        if (NUMBER_OF_CONSTRAINTS == 0) {
            return;
        }

        const double* __restrict__ matrix_values_ptr =
            INSTANCE.constraint_coefficients.values.data();
        const int* __restrict__ matrix_row_ptrs =
            INSTANCE.constraint_coefficients.row_ptrs.data();
        const int* __restrict__ matrix_column_indices_ptr =
            INSTANCE.constraint_coefficients.column_indices.data();

        const int* __restrict__ primal_ptr = state.primal.data();
        double* __restrict__ dual_product_ptr =
            state.dual_product.values.data();

        for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
            const int K_BEGIN = matrix_row_ptrs[i];
            const int K_END   = matrix_row_ptrs[i + 1];
            double    sum     = 0.0;
            for (int k = K_BEGIN; k < K_END; k++) {
                sum += matrix_values_ptr[k] *
                       primal_ptr[matrix_column_indices_ptr[k]];
            }
            dual_product_ptr[i] = sum;
        }
    }

    /*************************************************************************/
    inline void compute_violation_and_dual_term(
        LagrangeDualCoreState* a_state_ptr, double* a_dual_term_ptr) const {
        auto&       state                 = *a_state_ptr;
        const auto& INSTANCE              = *m_instance_ptr;
        const int   NUMBER_OF_CONSTRAINTS = INSTANCE.number_of_constraints;
        if (NUMBER_OF_CONSTRAINTS == 0) {
            state.current_total_violation = 0.0;
            *a_dual_term_ptr              = 0.0;
            return;
        }

        const double* __restrict__ dual_solution_ptr = state.dual.values.data();
        const double* __restrict__ dual_product_ptr =
            state.dual_product.values.data();
        const double* __restrict__ dual_objective_ptr =
            INSTANCE.dual_objective_coefficients.values.data();
        const double* __restrict__ dual_lower_bounds_ptr =
            INSTANCE.dual_lower_bounds.values.data();

        const int LESS_BEGIN    = INSTANCE.less_constraint_index_range.first;
        const int LESS_END      = INSTANCE.less_constraint_index_range.second;
        const int EQUAL_BEGIN   = INSTANCE.equal_constraint_index_range.first;
        const int EQUAL_END     = INSTANCE.equal_constraint_index_range.second;
        const int GREATER_BEGIN = INSTANCE.greater_constraint_index_range.first;
        const int GREATER_END = INSTANCE.greater_constraint_index_range.second;

        double total_violation = 0.0;
        double dual_term       = 0.0;

        if (LESS_END == 0 && EQUAL_END == 0 && GREATER_END == 0) {
            for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                const double RESIDUAL =
                    dual_objective_ptr[i] - dual_product_ptr[i];
                total_violation += (dual_lower_bounds_ptr[i] >= 0.0)
                                       ? std::max(RESIDUAL, 0.0)
                                       : std::fabs(RESIDUAL);
                dual_term += dual_solution_ptr[i] * RESIDUAL;
            }
        } else {
            for (int i = LESS_BEGIN; i < LESS_END; i++) {
                const double RESIDUAL =
                    dual_objective_ptr[i] - dual_product_ptr[i];
                total_violation += std::max(RESIDUAL, 0.0);
                dual_term += dual_solution_ptr[i] * RESIDUAL;
            }

            for (int i = EQUAL_BEGIN; i < EQUAL_END; i++) {
                const double RESIDUAL =
                    dual_objective_ptr[i] - dual_product_ptr[i];
                total_violation += std::fabs(RESIDUAL);
                dual_term += dual_solution_ptr[i] * RESIDUAL;
            }

            for (int i = GREATER_BEGIN; i < GREATER_END; i++) {
                const double RESIDUAL =
                    dual_objective_ptr[i] - dual_product_ptr[i];
                total_violation += std::max(RESIDUAL, 0.0);
                dual_term += dual_solution_ptr[i] * RESIDUAL;
            }
        }

        state.current_total_violation = total_violation;
        *a_dual_term_ptr              = dual_term;
    }

   public:
    /*************************************************************************/
    LagrangeDualCoreSolutionUpdater(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_instance_ptr               = nullptr;
        m_binary_begin               = 0;
        m_binary_end                 = 0;
        m_integer_begin              = 0;
        m_integer_end                = 0;
        m_selection_begin            = 0;
        m_selection_end              = 0;
        m_number_of_selection_groups = 0;
    }

    /*************************************************************************/
    inline void setup(matrix_model::MatrixModel* a_instance_ptr,
                      LagrangeDualCoreState*     a_state_ptr) {
        this->initialize();
        m_instance_ptr = a_instance_ptr;

        auto&     state                 = *a_state_ptr;
        const int NUMBER_OF_VARIABLES   = m_instance_ptr->number_of_variables;
        const int NUMBER_OF_CONSTRAINTS = m_instance_ptr->number_of_constraints;

        m_binary_begin  = m_instance_ptr->binary_variable_index_range.first;
        m_binary_end    = m_instance_ptr->binary_variable_index_range.second;
        m_integer_begin = m_instance_ptr->integer_variable_index_range.first;
        m_integer_end   = m_instance_ptr->integer_variable_index_range.second;
        m_selection_begin =
            m_instance_ptr->selection_variable_index_range.first;
        m_selection_end = m_instance_ptr->selection_variable_index_range.second;

        if (m_binary_end == 0 && m_integer_end == 0 && m_selection_end == 0 &&
            NUMBER_OF_VARIABLES > 0) {
            m_integer_begin = 0;
            m_integer_end   = NUMBER_OF_VARIABLES;
        }

        m_number_of_selection_groups = std::max(
            0,
            static_cast<int>(m_instance_ptr->selection_group_offsets.size()) -
                1);

        state.primal.resize(NUMBER_OF_VARIABLES, 0);
        for (int j = 0; j < NUMBER_OF_VARIABLES; j++) {
            state.primal[j] = static_cast<int>(
                std::llround(m_instance_ptr->variable_initial_solution[j]));
        }
        state.primal_incumbent        = state.primal;
        state.reduced_costs           = m_instance_ptr->objective_coefficients;
        state.reduced_costs_incumbent = state.reduced_costs;

        state.dual = m_instance_ptr->dual_initial_solution;
        for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
            state.dual[i] =
                std::max(state.dual[i], m_instance_ptr->dual_lower_bounds[i]);
        }
        state.dual_product.setup(NUMBER_OF_CONSTRAINTS, 0.0);
        state.dual_incumbent = state.dual;

        this->compute_constraint_product(a_state_ptr);

        double initial_dual_term = 0.0;
        this->compute_violation_and_dual_term(a_state_ptr, &initial_dual_term);

        double initial_objective_sum = 0.0;
        for (int j = 0; j < NUMBER_OF_VARIABLES; j++) {
            initial_objective_sum +=
                m_instance_ptr->objective_coefficients[j] * state.primal[j];
        }
        state.current_primal_objective =
            m_instance_ptr->objective_offset + initial_objective_sum;
    }

    /*************************************************************************/
    inline void update(LagrangeDualCoreState* a_state_ptr,
                       double*                a_dual_term_ptr) const {
        auto& state = *a_state_ptr;

        PROFILE("update_dual") {
            this->update_dual(a_state_ptr);
        }

        PROFILE("compute_reduced_costs") {
            this->compute_reduced_costs(state.dual, &state.reduced_costs);
        }

        PROFILE("solve_primal_subproblem") {
            state.current_primal_objective = this->solve_primal_subproblem(
                state.reduced_costs, &state.primal);
        }

        PROFILE("compute_constraint_product") {
            this->compute_constraint_product(a_state_ptr);
        }

        PROFILE("compute_violation_and_dual_term") {
            this->compute_violation_and_dual_term(a_state_ptr, a_dual_term_ptr);
        }
    }

    /*************************************************************************/
    inline void materialize_lagrangian_incumbent(
        LagrangeDualCoreState* a_state_ptr) const {
        auto& state = *a_state_ptr;
        if (!state.has_lagrangian_incumbent) {
            return;
        }
        this->compute_reduced_costs(state.dual_incumbent,
                                    &state.reduced_costs_incumbent);
        this->solve_primal_subproblem(state.reduced_costs_incumbent,
                                      &state.primal_incumbent);
    }
};
}  // namespace printemps::solver::lagrange_dual::core
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

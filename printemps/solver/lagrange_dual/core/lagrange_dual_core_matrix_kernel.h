/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_LAGRANGE_DUAL_CORE_LAGRANGE_DUAL_CORE_MATRIX_KERNEL_H__
#define PRINTEMPS_SOLVER_LAGRANGE_DUAL_CORE_LAGRANGE_DUAL_CORE_MATRIX_KERNEL_H__

#include <algorithm>
#ifdef _OPENMP
#include <omp.h>
#endif

#include "matrix_model/matrix_model.h"

namespace printemps::solver::lagrange_dual::core {
/*****************************************************************************/
enum class LagrangeDualCoreCoefficientMode {
    GENERAL,
    ROW_UNIFORM_UNIT,
    MIXED_UNIT
};

/*****************************************************************************/
class LagrangeDualCoreMatrixKernel {
   private:
    const matrix_model::MatrixModel* m_instance_ptr;
    LagrangeDualCoreCoefficientMode  m_coefficient_mode;

    /// For ROW_UNIFORM_UNIT mode: sign (+1.0 or -1.0) of each constraint row.
    std::vector<double> m_row_signs;
    std::vector<double> m_dual_signed;

    /// For MIXED_UNIT mode: column indices reordered so +1 entries precede -1
    /// entries within each row of A (primal) and A^T (dual).
    std::vector<int> m_primal_column_indices;
    std::vector<int> m_primal_positive_end;
    std::vector<int> m_dual_column_indices;
    std::vector<int> m_dual_positive_end;

#ifdef _OPENMP
    /// Precomputed nonzero-balanced row partitions for OpenMP full SpMV.
    int              m_openmp_number_of_threads;
    std::vector<int> m_dual_row_partition;
    std::vector<int> m_primal_row_partition;

    /*************************************************************************/
    static inline void build_openmp_row_partition(
        const utility::sparse::SparseMatrix& a_MATRIX,
        const int a_NUMBER_OF_THREADS, std::vector<int>* a_partition_ptr) {
        const int NUMBER_OF_ROWS = a_MATRIX.number_of_rows;
        const int NONZERO_SIZE   = static_cast<int>(a_MATRIX.values.size());
        const int* PRINTEMPS_RESTRICT row_ptrs = a_MATRIX.row_ptrs.data();

        a_partition_ptr->resize(a_NUMBER_OF_THREADS + 1);
        (*a_partition_ptr)[0]                   = 0;
        (*a_partition_ptr)[a_NUMBER_OF_THREADS] = NUMBER_OF_ROWS;

        for (int thread_index = 1; thread_index < a_NUMBER_OF_THREADS;
             thread_index++) {
            const int TARGET =
                static_cast<int>(static_cast<long long>(thread_index) *
                                 NONZERO_SIZE / a_NUMBER_OF_THREADS);
            (*a_partition_ptr)[thread_index] = static_cast<int>(
                std::lower_bound(row_ptrs, row_ptrs + NUMBER_OF_ROWS, TARGET) -
                row_ptrs);
        }
    }

    /*************************************************************************/
    static inline void get_thread_row_range(
        const int a_THREAD_INDEX, const int a_NUMBER_OF_THREADS,
        const int a_PRECOMPUTED_THREADS, const std::vector<int>& a_PARTITION,
        const int* PRINTEMPS_RESTRICT a_ROW_PTRS, const int a_NUMBER_OF_ROWS,
        const int a_NONZERO_SIZE, int* a_row_begin_ptr,
        int* a_row_end_ptr) noexcept {
        if (a_NUMBER_OF_THREADS == a_PRECOMPUTED_THREADS) {
            *a_row_begin_ptr = a_PARTITION[a_THREAD_INDEX];
            *a_row_end_ptr   = a_PARTITION[a_THREAD_INDEX + 1];
            return;
        }
        const int TARGET_BEGIN =
            static_cast<int>(static_cast<long long>(a_THREAD_INDEX) *
                             a_NONZERO_SIZE / a_NUMBER_OF_THREADS);
        const int TARGET_END =
            static_cast<int>(static_cast<long long>(a_THREAD_INDEX + 1) *
                             a_NONZERO_SIZE / a_NUMBER_OF_THREADS);
        *a_row_begin_ptr =
            (a_THREAD_INDEX == 0)
                ? 0
                : static_cast<int>(
                      std::lower_bound(a_ROW_PTRS,
                                       a_ROW_PTRS + a_NUMBER_OF_ROWS,
                                       TARGET_BEGIN) -
                      a_ROW_PTRS);
        *a_row_end_ptr =
            (a_THREAD_INDEX == a_NUMBER_OF_THREADS - 1)
                ? a_NUMBER_OF_ROWS
                : static_cast<int>(
                      std::lower_bound(a_ROW_PTRS,
                                       a_ROW_PTRS + a_NUMBER_OF_ROWS,
                                       TARGET_END) -
                      a_ROW_PTRS);
    }
#endif

    /*************************************************************************/
    static inline void build_mixed_unit_index(
        const utility::sparse::SparseMatrix& a_MATRIX,
        std::vector<int>*                    a_column_indices_ptr,
        std::vector<int>*                    a_positive_end_ptr) {
        const int NUMBER_OF_ROWS = a_MATRIX.number_of_rows;
        const int NONZERO_SIZE   = static_cast<int>(a_MATRIX.values.size());
        a_column_indices_ptr->resize(NONZERO_SIZE);
        a_positive_end_ptr->resize(NUMBER_OF_ROWS);

        const int* PRINTEMPS_RESTRICT row_ptrs = a_MATRIX.row_ptrs.data();
        const int* PRINTEMPS_RESTRICT column_indices_ptr =
            a_MATRIX.column_indices.data();
        const double* PRINTEMPS_RESTRICT values_ptr = a_MATRIX.values.data();
        int* PRINTEMPS_RESTRICT          output_column_indices_ptr =
            a_column_indices_ptr->data();
        int* PRINTEMPS_RESTRICT output_positive_end_ptr =
            a_positive_end_ptr->data();

        for (int i = 0; i < NUMBER_OF_ROWS; i++) {
            const int K_BEGIN = row_ptrs[i];
            const int K_END   = row_ptrs[i + 1];
            int       cursor  = K_BEGIN;
            for (int k = K_BEGIN; k < K_END; k++) {
                if (values_ptr[k] > 0.0) {
                    output_column_indices_ptr[cursor++] = column_indices_ptr[k];
                }
            }
            output_positive_end_ptr[i] = cursor;
            for (int k = K_BEGIN; k < K_END; k++) {
                if (values_ptr[k] < 0.0) {
                    output_column_indices_ptr[cursor++] = column_indices_ptr[k];
                }
            }
        }
    }

    /*************************************************************************/
    inline void compute_reduced_costs_general_range(
        const int a_ROW_BEGIN, const int a_ROW_END,
        const double* PRINTEMPS_RESTRICT a_DUAL_PTR,
        double* PRINTEMPS_RESTRICT       a_reduced_costs_ptr) const {
        const auto& INSTANCE = *m_instance_ptr;

        const double* PRINTEMPS_RESTRICT primal_objective_ptr =
            INSTANCE.objective_coefficients.values.data();
        const int* PRINTEMPS_RESTRICT transpose_row_ptrs =
            INSTANCE.dual_constraint_coefficients.row_ptrs.data();
        const int* PRINTEMPS_RESTRICT transpose_column_indices_ptr =
            INSTANCE.dual_constraint_coefficients.column_indices.data();
        const double* PRINTEMPS_RESTRICT transpose_values_ptr =
            INSTANCE.dual_constraint_coefficients.values.data();

        for (int j = a_ROW_BEGIN; j < a_ROW_END; j++) {
            int       k              = transpose_row_ptrs[j];
            const int K_END          = transpose_row_ptrs[j + 1];
            const int K_UNROLLED_END = K_END - 3;
            double    sum_0          = 0.0;
            double    sum_1          = 0.0;
            double    sum_2          = 0.0;
            double    sum_3          = 0.0;
            for (; k < K_UNROLLED_END; k += 4) {
                sum_0 += transpose_values_ptr[k] *
                         a_DUAL_PTR[transpose_column_indices_ptr[k]];
                sum_1 += transpose_values_ptr[k + 1] *
                         a_DUAL_PTR[transpose_column_indices_ptr[k + 1]];
                sum_2 += transpose_values_ptr[k + 2] *
                         a_DUAL_PTR[transpose_column_indices_ptr[k + 2]];
                sum_3 += transpose_values_ptr[k + 3] *
                         a_DUAL_PTR[transpose_column_indices_ptr[k + 3]];
            }
            double sum = (sum_0 + sum_1) + (sum_2 + sum_3);
            for (; k < K_END; k++) {
                sum += transpose_values_ptr[k] *
                       a_DUAL_PTR[transpose_column_indices_ptr[k]];
            }
            a_reduced_costs_ptr[j] = primal_objective_ptr[j] - sum;
        }
    }

    /*************************************************************************/
    inline void compute_reduced_costs_row_uniform_unit_range(
        const int a_ROW_BEGIN, const int a_ROW_END,
        const double* PRINTEMPS_RESTRICT a_DUAL_SIGNED_PTR,
        double* PRINTEMPS_RESTRICT       a_reduced_costs_ptr) const {
        const auto& INSTANCE = *m_instance_ptr;

        const double* PRINTEMPS_RESTRICT primal_objective_ptr =
            INSTANCE.objective_coefficients.values.data();
        const int* PRINTEMPS_RESTRICT transpose_row_ptrs =
            INSTANCE.dual_constraint_coefficients.row_ptrs.data();
        const int* PRINTEMPS_RESTRICT transpose_column_indices_ptr =
            INSTANCE.dual_constraint_coefficients.column_indices.data();

        for (int j = a_ROW_BEGIN; j < a_ROW_END; j++) {
            int       k              = transpose_row_ptrs[j];
            const int K_END          = transpose_row_ptrs[j + 1];
            const int K_UNROLLED_END = K_END - 3;
            double    sum_0          = 0.0;
            double    sum_1          = 0.0;
            double    sum_2          = 0.0;
            double    sum_3          = 0.0;
            for (; k < K_UNROLLED_END; k += 4) {
                sum_0 += a_DUAL_SIGNED_PTR[transpose_column_indices_ptr[k]];
                sum_1 += a_DUAL_SIGNED_PTR[transpose_column_indices_ptr[k + 1]];
                sum_2 += a_DUAL_SIGNED_PTR[transpose_column_indices_ptr[k + 2]];
                sum_3 += a_DUAL_SIGNED_PTR[transpose_column_indices_ptr[k + 3]];
            }
            double sum = (sum_0 + sum_1) + (sum_2 + sum_3);
            for (; k < K_END; k++) {
                sum += a_DUAL_SIGNED_PTR[transpose_column_indices_ptr[k]];
            }
            a_reduced_costs_ptr[j] = primal_objective_ptr[j] - sum;
        }
    }

    /*************************************************************************/
    inline void compute_reduced_costs_mixed_unit_range(
        const int a_ROW_BEGIN, const int a_ROW_END,
        const double* PRINTEMPS_RESTRICT a_DUAL_PTR,
        double* PRINTEMPS_RESTRICT       a_reduced_costs_ptr) const {
        const auto& INSTANCE = *m_instance_ptr;

        const double* PRINTEMPS_RESTRICT primal_objective_ptr =
            INSTANCE.objective_coefficients.values.data();
        const int* PRINTEMPS_RESTRICT transpose_row_ptrs =
            INSTANCE.dual_constraint_coefficients.row_ptrs.data();
        const int* PRINTEMPS_RESTRICT dual_column_indices_ptr =
            m_dual_column_indices.data();
        const int* PRINTEMPS_RESTRICT dual_positive_end_ptr =
            m_dual_positive_end.data();

        for (int j = a_ROW_BEGIN; j < a_ROW_END; j++) {
            const int K_BEGIN        = transpose_row_ptrs[j];
            const int K_POSITIVE_END = dual_positive_end_ptr[j];
            const int K_END          = transpose_row_ptrs[j + 1];

            int       k                       = K_BEGIN;
            const int K_POSITIVE_UNROLLED_END = K_POSITIVE_END - 3;
            double    positive_sum_0          = 0.0;
            double    positive_sum_1          = 0.0;
            double    positive_sum_2          = 0.0;
            double    positive_sum_3          = 0.0;
            for (; k < K_POSITIVE_UNROLLED_END; k += 4) {
                positive_sum_0 += a_DUAL_PTR[dual_column_indices_ptr[k]];
                positive_sum_1 += a_DUAL_PTR[dual_column_indices_ptr[k + 1]];
                positive_sum_2 += a_DUAL_PTR[dual_column_indices_ptr[k + 2]];
                positive_sum_3 += a_DUAL_PTR[dual_column_indices_ptr[k + 3]];
            }
            double positive_sum = (positive_sum_0 + positive_sum_1) +
                                  (positive_sum_2 + positive_sum_3);
            for (; k < K_POSITIVE_END; k++) {
                positive_sum += a_DUAL_PTR[dual_column_indices_ptr[k]];
            }

            k                                 = K_POSITIVE_END;
            const int K_NEGATIVE_UNROLLED_END = K_END - 3;
            double    negative_sum_0          = 0.0;
            double    negative_sum_1          = 0.0;
            double    negative_sum_2          = 0.0;
            double    negative_sum_3          = 0.0;
            for (; k < K_NEGATIVE_UNROLLED_END; k += 4) {
                negative_sum_0 += a_DUAL_PTR[dual_column_indices_ptr[k]];
                negative_sum_1 += a_DUAL_PTR[dual_column_indices_ptr[k + 1]];
                negative_sum_2 += a_DUAL_PTR[dual_column_indices_ptr[k + 2]];
                negative_sum_3 += a_DUAL_PTR[dual_column_indices_ptr[k + 3]];
            }
            double negative_sum = (negative_sum_0 + negative_sum_1) +
                                  (negative_sum_2 + negative_sum_3);
            for (; k < K_END; k++) {
                negative_sum += a_DUAL_PTR[dual_column_indices_ptr[k]];
            }

            a_reduced_costs_ptr[j] =
                primal_objective_ptr[j] - (positive_sum - negative_sum);
        }
    }

    /*************************************************************************/
    inline void compute_constraint_product_general_range(
        const int a_ROW_BEGIN, const int a_ROW_END,
        const int* PRINTEMPS_RESTRICT a_PRIMAL_PTR,
        double* PRINTEMPS_RESTRICT    a_dual_product_ptr) const {
        const auto& INSTANCE = *m_instance_ptr;

        const double* PRINTEMPS_RESTRICT matrix_values_ptr =
            INSTANCE.constraint_coefficients.values.data();
        const int* PRINTEMPS_RESTRICT matrix_row_ptrs =
            INSTANCE.constraint_coefficients.row_ptrs.data();
        const int* PRINTEMPS_RESTRICT matrix_column_indices_ptr =
            INSTANCE.constraint_coefficients.column_indices.data();

        for (int i = a_ROW_BEGIN; i < a_ROW_END; i++) {
            int       k              = matrix_row_ptrs[i];
            const int K_END          = matrix_row_ptrs[i + 1];
            const int K_UNROLLED_END = K_END - 3;
            double    sum_0          = 0.0;
            double    sum_1          = 0.0;
            double    sum_2          = 0.0;
            double    sum_3          = 0.0;
            for (; k < K_UNROLLED_END; k += 4) {
                sum_0 += matrix_values_ptr[k] *
                         a_PRIMAL_PTR[matrix_column_indices_ptr[k]];
                sum_1 += matrix_values_ptr[k + 1] *
                         a_PRIMAL_PTR[matrix_column_indices_ptr[k + 1]];
                sum_2 += matrix_values_ptr[k + 2] *
                         a_PRIMAL_PTR[matrix_column_indices_ptr[k + 2]];
                sum_3 += matrix_values_ptr[k + 3] *
                         a_PRIMAL_PTR[matrix_column_indices_ptr[k + 3]];
            }
            double sum = (sum_0 + sum_1) + (sum_2 + sum_3);
            for (; k < K_END; k++) {
                sum += matrix_values_ptr[k] *
                       a_PRIMAL_PTR[matrix_column_indices_ptr[k]];
            }
            a_dual_product_ptr[i] = sum;
        }
    }

    /*************************************************************************/
    inline void compute_constraint_product_row_uniform_unit_range(
        const int a_ROW_BEGIN, const int a_ROW_END,
        const int* PRINTEMPS_RESTRICT a_PRIMAL_PTR,
        double* PRINTEMPS_RESTRICT    a_dual_product_ptr) const {
        const auto& INSTANCE = *m_instance_ptr;

        const int* PRINTEMPS_RESTRICT matrix_row_ptrs =
            INSTANCE.constraint_coefficients.row_ptrs.data();
        const int* PRINTEMPS_RESTRICT matrix_column_indices_ptr =
            INSTANCE.constraint_coefficients.column_indices.data();
        const double* PRINTEMPS_RESTRICT row_signs_ptr = m_row_signs.data();

        for (int i = a_ROW_BEGIN; i < a_ROW_END; i++) {
            int       k              = matrix_row_ptrs[i];
            const int K_END          = matrix_row_ptrs[i + 1];
            const int K_UNROLLED_END = K_END - 3;
            long long sum_0          = 0;
            long long sum_1          = 0;
            long long sum_2          = 0;
            long long sum_3          = 0;
            for (; k < K_UNROLLED_END; k += 4) {
                sum_0 += a_PRIMAL_PTR[matrix_column_indices_ptr[k]];
                sum_1 += a_PRIMAL_PTR[matrix_column_indices_ptr[k + 1]];
                sum_2 += a_PRIMAL_PTR[matrix_column_indices_ptr[k + 2]];
                sum_3 += a_PRIMAL_PTR[matrix_column_indices_ptr[k + 3]];
            }
            long long sum = (sum_0 + sum_1) + (sum_2 + sum_3);
            for (; k < K_END; k++) {
                sum += a_PRIMAL_PTR[matrix_column_indices_ptr[k]];
            }
            a_dual_product_ptr[i] = static_cast<double>(sum) * row_signs_ptr[i];
        }
    }

    /*************************************************************************/
    inline void compute_constraint_product_mixed_unit_range(
        const int a_ROW_BEGIN, const int a_ROW_END,
        const int* PRINTEMPS_RESTRICT a_PRIMAL_PTR,
        double* PRINTEMPS_RESTRICT    a_dual_product_ptr) const {
        const auto& INSTANCE = *m_instance_ptr;

        const int* PRINTEMPS_RESTRICT matrix_row_ptrs =
            INSTANCE.constraint_coefficients.row_ptrs.data();
        const int* PRINTEMPS_RESTRICT primal_column_indices_ptr =
            m_primal_column_indices.data();
        const int* PRINTEMPS_RESTRICT primal_positive_end_ptr =
            m_primal_positive_end.data();

        for (int i = a_ROW_BEGIN; i < a_ROW_END; i++) {
            const int K_BEGIN        = matrix_row_ptrs[i];
            const int K_POSITIVE_END = primal_positive_end_ptr[i];
            const int K_END          = matrix_row_ptrs[i + 1];

            int       k                       = K_BEGIN;
            const int K_POSITIVE_UNROLLED_END = K_POSITIVE_END - 3;
            long long positive_sum_0          = 0;
            long long positive_sum_1          = 0;
            long long positive_sum_2          = 0;
            long long positive_sum_3          = 0;
            for (; k < K_POSITIVE_UNROLLED_END; k += 4) {
                positive_sum_0 += a_PRIMAL_PTR[primal_column_indices_ptr[k]];
                positive_sum_1 +=
                    a_PRIMAL_PTR[primal_column_indices_ptr[k + 1]];
                positive_sum_2 +=
                    a_PRIMAL_PTR[primal_column_indices_ptr[k + 2]];
                positive_sum_3 +=
                    a_PRIMAL_PTR[primal_column_indices_ptr[k + 3]];
            }
            long long positive_sum = (positive_sum_0 + positive_sum_1) +
                                     (positive_sum_2 + positive_sum_3);
            for (; k < K_POSITIVE_END; k++) {
                positive_sum += a_PRIMAL_PTR[primal_column_indices_ptr[k]];
            }

            k                                 = K_POSITIVE_END;
            const int K_NEGATIVE_UNROLLED_END = K_END - 3;
            long long negative_sum_0          = 0;
            long long negative_sum_1          = 0;
            long long negative_sum_2          = 0;
            long long negative_sum_3          = 0;
            for (; k < K_NEGATIVE_UNROLLED_END; k += 4) {
                negative_sum_0 += a_PRIMAL_PTR[primal_column_indices_ptr[k]];
                negative_sum_1 +=
                    a_PRIMAL_PTR[primal_column_indices_ptr[k + 1]];
                negative_sum_2 +=
                    a_PRIMAL_PTR[primal_column_indices_ptr[k + 2]];
                negative_sum_3 +=
                    a_PRIMAL_PTR[primal_column_indices_ptr[k + 3]];
            }
            long long negative_sum = (negative_sum_0 + negative_sum_1) +
                                     (negative_sum_2 + negative_sum_3);
            for (; k < K_END; k++) {
                negative_sum += a_PRIMAL_PTR[primal_column_indices_ptr[k]];
            }

            a_dual_product_ptr[i] =
                static_cast<double>(positive_sum - negative_sum);
        }
    }

   public:
    /*************************************************************************/
    LagrangeDualCoreMatrixKernel(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_instance_ptr     = nullptr;
        m_coefficient_mode = LagrangeDualCoreCoefficientMode::GENERAL;
        m_row_signs.clear();
        m_dual_signed.clear();
        m_primal_column_indices.clear();
        m_primal_positive_end.clear();
        m_dual_column_indices.clear();
        m_dual_positive_end.clear();
#ifdef _OPENMP
        m_openmp_number_of_threads = 1;
        m_dual_row_partition.clear();
        m_primal_row_partition.clear();
#endif
    }

    /*************************************************************************/
    inline void setup(const matrix_model::MatrixModel* a_INSTANCE_PTR) {
        this->initialize();
        m_instance_ptr = a_INSTANCE_PTR;

        const auto& INSTANCE              = *m_instance_ptr;
        const int   NUMBER_OF_CONSTRAINTS = INSTANCE.number_of_constraints;
        const auto& MATRIX                = INSTANCE.constraint_coefficients;
        const int* PRINTEMPS_RESTRICT    row_ptrs   = MATRIX.row_ptrs.data();
        const double* PRINTEMPS_RESTRICT values_ptr = MATRIX.values.data();

        bool all_unit        = true;
        bool all_row_uniform = true;

        std::vector<double> row_signs(NUMBER_OF_CONSTRAINTS, 1.0);
        for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
            const int K_BEGIN      = row_ptrs[i];
            const int K_END        = row_ptrs[i + 1];
            bool      has_positive = false;
            bool      has_negative = false;
            for (int k = K_BEGIN; k < K_END; k++) {
                const double VALUE = values_ptr[k];
                if (VALUE == 1.0) {
                    has_positive = true;
                } else if (VALUE == -1.0) {
                    has_negative = true;
                } else {
                    all_unit = false;
                    break;
                }
            }
            if (!all_unit) {
                break;
            }
            if (has_positive && has_negative) {
                all_row_uniform = false;
            }
            row_signs[i] = has_negative ? -1.0 : 1.0;
        }

        if (!all_unit) {
            m_coefficient_mode = LagrangeDualCoreCoefficientMode::GENERAL;
        } else if (all_row_uniform) {
            m_coefficient_mode =
                LagrangeDualCoreCoefficientMode::ROW_UNIFORM_UNIT;
            m_row_signs = std::move(row_signs);
            m_dual_signed.resize(NUMBER_OF_CONSTRAINTS, 0.0);
        } else {
            m_coefficient_mode = LagrangeDualCoreCoefficientMode::MIXED_UNIT;
            build_mixed_unit_index(INSTANCE.constraint_coefficients,
                                   &m_primal_column_indices,
                                   &m_primal_positive_end);
            build_mixed_unit_index(INSTANCE.dual_constraint_coefficients,
                                   &m_dual_column_indices,
                                   &m_dual_positive_end);
        }

#ifdef _OPENMP
        m_openmp_number_of_threads = std::max(1, omp_get_max_threads());
        build_openmp_row_partition(INSTANCE.dual_constraint_coefficients,
                                   m_openmp_number_of_threads,
                                   &m_dual_row_partition);
        build_openmp_row_partition(INSTANCE.constraint_coefficients,
                                   m_openmp_number_of_threads,
                                   &m_primal_row_partition);
#endif
    }

    /*************************************************************************/
    /// Compute reduced_costs[j] = objective[j] - (A^T * dual)_j.
    inline void compute_reduced_costs(
        const utility::sparse::Vector& a_DUAL,
        utility::sparse::Vector*       a_reduced_costs_ptr) {
        const auto& INSTANCE              = *m_instance_ptr;
        const int   NUMBER_OF_VARIABLES   = INSTANCE.number_of_variables;
        const int   NUMBER_OF_CONSTRAINTS = INSTANCE.number_of_constraints;
        if (NUMBER_OF_VARIABLES == 0) {
            return;
        }

        double* PRINTEMPS_RESTRICT reduced_costs_ptr =
            a_reduced_costs_ptr->values.data();
        const double* PRINTEMPS_RESTRICT primal_objective_ptr =
            INSTANCE.objective_coefficients.values.data();

        if (NUMBER_OF_CONSTRAINTS == 0 ||
            INSTANCE.dual_constraint_coefficients.values.empty()) {
            std::copy_n(primal_objective_ptr, NUMBER_OF_VARIABLES,
                        reduced_costs_ptr);
            return;
        }

        const double* PRINTEMPS_RESTRICT dual_ptr = a_DUAL.values.data();

#ifdef _OPENMP
        const int* PRINTEMPS_RESTRICT transpose_row_ptrs =
            INSTANCE.dual_constraint_coefficients.row_ptrs.data();
        const int NONZERO_SIZE = static_cast<int>(
            INSTANCE.dual_constraint_coefficients.values.size());

        switch (m_coefficient_mode) {
            case LagrangeDualCoreCoefficientMode::ROW_UNIFORM_UNIT: {
                const double* PRINTEMPS_RESTRICT row_signs_ptr =
                    m_row_signs.data();
                double* PRINTEMPS_RESTRICT dual_signed_ptr =
                    m_dual_signed.data();
#pragma omp parallel
                {
#pragma omp for schedule(static)
                    for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                        dual_signed_ptr[i] = dual_ptr[i] * row_signs_ptr[i];
                    }

                    int row_begin = 0;
                    int row_end   = 0;
                    get_thread_row_range(
                        omp_get_thread_num(), omp_get_num_threads(),
                        m_openmp_number_of_threads, m_dual_row_partition,
                        transpose_row_ptrs, NUMBER_OF_VARIABLES, NONZERO_SIZE,
                        &row_begin, &row_end);
                    this->compute_reduced_costs_row_uniform_unit_range(
                        row_begin, row_end, dual_signed_ptr, reduced_costs_ptr);
                }
                break;
            }
            case LagrangeDualCoreCoefficientMode::MIXED_UNIT: {
#pragma omp parallel
                {
                    int row_begin = 0;
                    int row_end   = 0;
                    get_thread_row_range(
                        omp_get_thread_num(), omp_get_num_threads(),
                        m_openmp_number_of_threads, m_dual_row_partition,
                        transpose_row_ptrs, NUMBER_OF_VARIABLES, NONZERO_SIZE,
                        &row_begin, &row_end);
                    this->compute_reduced_costs_mixed_unit_range(
                        row_begin, row_end, dual_ptr, reduced_costs_ptr);
                }
                break;
            }
            case LagrangeDualCoreCoefficientMode::GENERAL:
            default: {
#pragma omp parallel
                {
                    int row_begin = 0;
                    int row_end   = 0;
                    get_thread_row_range(
                        omp_get_thread_num(), omp_get_num_threads(),
                        m_openmp_number_of_threads, m_dual_row_partition,
                        transpose_row_ptrs, NUMBER_OF_VARIABLES, NONZERO_SIZE,
                        &row_begin, &row_end);
                    this->compute_reduced_costs_general_range(
                        row_begin, row_end, dual_ptr, reduced_costs_ptr);
                }
                break;
            }
        }
#else
        switch (m_coefficient_mode) {
            case LagrangeDualCoreCoefficientMode::ROW_UNIFORM_UNIT: {
                const double* PRINTEMPS_RESTRICT row_signs_ptr =
                    m_row_signs.data();
                double* PRINTEMPS_RESTRICT dual_signed_ptr =
                    m_dual_signed.data();
                for (int i = 0; i < NUMBER_OF_CONSTRAINTS; i++) {
                    dual_signed_ptr[i] = dual_ptr[i] * row_signs_ptr[i];
                }
                this->compute_reduced_costs_row_uniform_unit_range(
                    0, NUMBER_OF_VARIABLES, dual_signed_ptr, reduced_costs_ptr);
                break;
            }
            case LagrangeDualCoreCoefficientMode::MIXED_UNIT:
                this->compute_reduced_costs_mixed_unit_range(
                    0, NUMBER_OF_VARIABLES, dual_ptr, reduced_costs_ptr);
                break;
            case LagrangeDualCoreCoefficientMode::GENERAL:
            default:
                this->compute_reduced_costs_general_range(
                    0, NUMBER_OF_VARIABLES, dual_ptr, reduced_costs_ptr);
                break;
        }
#endif
    }

    /*************************************************************************/
    /// Compute dual_product[i] = (A * primal)_i.
    inline void compute_constraint_product(
        const std::vector<int>&  a_PRIMAL,
        utility::sparse::Vector* a_dual_product_ptr) const {
        const auto& INSTANCE              = *m_instance_ptr;
        const int   NUMBER_OF_CONSTRAINTS = INSTANCE.number_of_constraints;
        if (NUMBER_OF_CONSTRAINTS == 0) {
            return;
        }

        double* PRINTEMPS_RESTRICT dual_product_ptr =
            a_dual_product_ptr->values.data();
        if (INSTANCE.constraint_coefficients.values.empty()) {
            std::fill_n(dual_product_ptr, NUMBER_OF_CONSTRAINTS, 0.0);
            return;
        }

        const int* PRINTEMPS_RESTRICT primal_ptr = a_PRIMAL.data();

#ifdef _OPENMP
        const int* PRINTEMPS_RESTRICT matrix_row_ptrs =
            INSTANCE.constraint_coefficients.row_ptrs.data();
        const int NONZERO_SIZE =
            static_cast<int>(INSTANCE.constraint_coefficients.values.size());

        switch (m_coefficient_mode) {
            case LagrangeDualCoreCoefficientMode::ROW_UNIFORM_UNIT: {
#pragma omp parallel
                {
                    int row_begin = 0;
                    int row_end   = 0;
                    get_thread_row_range(
                        omp_get_thread_num(), omp_get_num_threads(),
                        m_openmp_number_of_threads, m_primal_row_partition,
                        matrix_row_ptrs, NUMBER_OF_CONSTRAINTS, NONZERO_SIZE,
                        &row_begin, &row_end);
                    this->compute_constraint_product_row_uniform_unit_range(
                        row_begin, row_end, primal_ptr, dual_product_ptr);
                }
                break;
            }
            case LagrangeDualCoreCoefficientMode::MIXED_UNIT: {
#pragma omp parallel
                {
                    int row_begin = 0;
                    int row_end   = 0;
                    get_thread_row_range(
                        omp_get_thread_num(), omp_get_num_threads(),
                        m_openmp_number_of_threads, m_primal_row_partition,
                        matrix_row_ptrs, NUMBER_OF_CONSTRAINTS, NONZERO_SIZE,
                        &row_begin, &row_end);
                    this->compute_constraint_product_mixed_unit_range(
                        row_begin, row_end, primal_ptr, dual_product_ptr);
                }
                break;
            }
            case LagrangeDualCoreCoefficientMode::GENERAL:
            default: {
#pragma omp parallel
                {
                    int row_begin = 0;
                    int row_end   = 0;
                    get_thread_row_range(
                        omp_get_thread_num(), omp_get_num_threads(),
                        m_openmp_number_of_threads, m_primal_row_partition,
                        matrix_row_ptrs, NUMBER_OF_CONSTRAINTS, NONZERO_SIZE,
                        &row_begin, &row_end);
                    this->compute_constraint_product_general_range(
                        row_begin, row_end, primal_ptr, dual_product_ptr);
                }
                break;
            }
        }
#else
        switch (m_coefficient_mode) {
            case LagrangeDualCoreCoefficientMode::ROW_UNIFORM_UNIT:
                this->compute_constraint_product_row_uniform_unit_range(
                    0, NUMBER_OF_CONSTRAINTS, primal_ptr, dual_product_ptr);
                break;
            case LagrangeDualCoreCoefficientMode::MIXED_UNIT:
                this->compute_constraint_product_mixed_unit_range(
                    0, NUMBER_OF_CONSTRAINTS, primal_ptr, dual_product_ptr);
                break;
            case LagrangeDualCoreCoefficientMode::GENERAL:
            default:
                this->compute_constraint_product_general_range(
                    0, NUMBER_OF_CONSTRAINTS, primal_ptr, dual_product_ptr);
                break;
        }
#endif
    }

    /*************************************************************************/
    inline LagrangeDualCoreCoefficientMode coefficient_mode(
        void) const noexcept {
        return m_coefficient_mode;
    }
};
}  // namespace printemps::solver::lagrange_dual::core
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

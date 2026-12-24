/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_SPARSE_SPARSE_MATRIX_H__
#define PRINTEMPS_UTILITY_SPARSE_SPARSE_MATRIX_H__

namespace printemps::utility::sparse {
/*****************************************************************************/
struct SparseMatrix {
    std::vector<double> values;
    std::vector<int>    row_indices;
    std::vector<int>    column_indices;
    std::vector<int>    row_ptrs;

    Diagonal row_scaler;
    Diagonal column_scaler;

    int number_of_rows;
    int number_of_columns;

    double norm_one;
    double norm_infty;

    /*************************************************************************/
    SparseMatrix(void) {
        this->initialize();
    }

    /*************************************************************************/
    SparseMatrix(const std::vector<double>& a_VALUES,
                 const std::vector<int>&    a_ROW_INDICES,
                 const std::vector<int>&    a_COLUMN_INDICES,
                 const int a_NUMBER_OF_ROWS, const int a_NUMBER_OF_COLUMNS) {
        this->setup(a_VALUES, a_ROW_INDICES, a_COLUMN_INDICES, a_NUMBER_OF_ROWS,
                    a_NUMBER_OF_COLUMNS);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->values.clear();
        this->row_indices.clear();
        this->column_indices.clear();
        this->row_ptrs.clear();
        this->row_scaler.initialize();
        this->column_scaler.initialize();
        this->number_of_rows    = 0;
        this->number_of_columns = 0;
        this->norm_one          = 0.0;
        this->norm_infty        = 0.0;
    }

    /*************************************************************************/
    inline void setup(const std::vector<double>& a_VALUES,
                      const std::vector<int>&    a_ROW_INDICES,
                      const std::vector<int>&    a_COLUMN_INDICES,
                      const int                  a_NUMBER_OF_ROWS,
                      const int                  a_NUMBER_OF_COLUMNS) {
        this->values            = a_VALUES;
        this->row_indices       = a_ROW_INDICES;
        this->column_indices    = a_COLUMN_INDICES;
        this->number_of_rows    = a_NUMBER_OF_ROWS;
        this->number_of_columns = a_NUMBER_OF_COLUMNS;
        this->row_scaler        = Diagonal(this->number_of_rows);
        this->column_scaler     = Diagonal(this->number_of_columns);

        this->row_ptrs.resize(this->number_of_rows + 1, 0);

        const int NONZERO_SIZE = this->values.size();

        for (int i = 0; i < NONZERO_SIZE; i++) {
            this->row_ptrs[this->row_indices[i] + 1]++;
        }
        for (int i = 0; i < this->number_of_rows; i++) {
            this->row_ptrs[i + 1] += this->row_ptrs[i];
        }

        this->setup_norm();
    }

    /*************************************************************************/
    inline void setup_csr(std::vector<double>&& a_values,
                          std::vector<int>&&    a_row_indices,
                          std::vector<int>&&    a_column_indices,
                          std::vector<int>&&    a_row_ptrs,
                          const int             a_NUMBER_OF_ROWS,
                          const int             a_NUMBER_OF_COLUMNS) {
        this->values            = std::move(a_values);
        this->row_indices       = std::move(a_row_indices);
        this->column_indices    = std::move(a_column_indices);
        this->row_ptrs          = std::move(a_row_ptrs);
        this->number_of_rows    = a_NUMBER_OF_ROWS;
        this->number_of_columns = a_NUMBER_OF_COLUMNS;
        this->row_scaler        = Diagonal(this->number_of_rows);
        this->column_scaler     = Diagonal(this->number_of_columns);

        this->setup_norm();
    }

    /*************************************************************************/
    inline void setup_norm(void) {
        const int           NONZERO_SIZE = this->values.size();
        std::vector<double> column_sums(this->number_of_columns, 0.0);
        double              norm_infty = 0.0;

        const double* PRINTEMPS_RESTRICT values_ptr = this->values.data();
        const int* PRINTEMPS_RESTRICT    column_indices_ptr =
            this->column_indices.data();
        double* PRINTEMPS_RESTRICT column_sums_ptr = column_sums.data();

        for (int i = 0; i < NONZERO_SIZE; i++) {
            const double VALUE = std::fabs(values_ptr[i]);
            column_sums_ptr[column_indices_ptr[i]] += VALUE;
            norm_infty = std::max(norm_infty, VALUE);
        }
        if (this->number_of_columns > 0) {
            this->norm_one =
                *std::max_element(column_sums.begin(), column_sums.end());
        } else {
            this->norm_one = 0.0;
        }
        this->norm_infty = norm_infty;
    }

    /*************************************************************************/
    inline void pock_chambolle_scaling(void) {
        const int           NONZERO_SIZE = this->values.size();
        Diagonal            row_scaler(this->number_of_rows);
        Diagonal            column_scaler(this->number_of_columns);
        std::vector<double> inverse_row_scaler(this->number_of_rows);
        std::vector<double> inverse_column_scaler(this->number_of_columns);

        row_scaler.diagonal_vector.reset();
        column_scaler.diagonal_vector.reset();

        for (int i = 0; i < NONZERO_SIZE; i++) {
            const auto VALUE = std::fabs(this->values[i]);
            row_scaler[this->row_indices[i]] += VALUE;
            column_scaler[this->column_indices[i]] += VALUE;
        }
        for (int i = 0; i < this->number_of_rows; i++) {
            if (row_scaler[i] < constant::EPSILON_10) {
                row_scaler[i]         = 1.0;
                inverse_row_scaler[i] = 1.0;
            } else {
                row_scaler[i]         = std::sqrt(row_scaler[i]);
                inverse_row_scaler[i] = 1.0 / row_scaler[i];
            }
        }

        for (int i = 0; i < this->number_of_columns; i++) {
            if (column_scaler[i] < constant::EPSILON_10) {
                column_scaler[i]         = 1.0;
                inverse_column_scaler[i] = 1.0;
            } else {
                column_scaler[i]         = std::sqrt(column_scaler[i]);
                inverse_column_scaler[i] = 1.0 / column_scaler[i];
            }
        }
        for (int i = 0; i < NONZERO_SIZE; i++) {
            this->values[i] *= inverse_row_scaler[this->row_indices[i]] *
                               inverse_column_scaler[this->column_indices[i]];
        }

        this->row_scaler *= row_scaler;
        this->column_scaler *= column_scaler;
        this->setup_norm();
    }

    /*************************************************************************/
    inline void ruiz_scaling(const int a_NUMBER_OF_ITERATIONS) {
        const int           NONZERO_SIZE = this->values.size();
        Diagonal            row_scaler(this->number_of_rows);
        Diagonal            column_scaler(this->number_of_columns);
        std::vector<double> inverse_row_scaler(this->number_of_rows);
        std::vector<double> inverse_column_scaler(this->number_of_columns);

        for (int k = 0; k < a_NUMBER_OF_ITERATIONS; k++) {
            row_scaler.diagonal_vector.reset();
            column_scaler.diagonal_vector.reset();

            for (int i = 0; i < NONZERO_SIZE; i++) {
                const auto VALUE = std::fabs(this->values[i]);
                row_scaler[this->row_indices[i]] =
                    std::max(row_scaler[this->row_indices[i]], VALUE);
                column_scaler[this->column_indices[i]] =
                    std::max(column_scaler[this->column_indices[i]], VALUE);
            }

            for (int i = 0; i < this->number_of_rows; i++) {
                if (row_scaler[i] < constant::EPSILON_10) {
                    row_scaler[i]         = 1.0;
                    inverse_row_scaler[i] = 1.0;
                } else {
                    row_scaler[i]         = std::sqrt(row_scaler[i]);
                    inverse_row_scaler[i] = 1.0 / row_scaler[i];
                }
            }

            for (int i = 0; i < this->number_of_columns; i++) {
                if (column_scaler[i] < constant::EPSILON_10) {
                    column_scaler[i]         = 1.0;
                    inverse_column_scaler[i] = 1.0;
                } else {
                    column_scaler[i]         = std::sqrt(column_scaler[i]);
                    inverse_column_scaler[i] = 1.0 / column_scaler[i];
                }
            }

            for (int i = 0; i < NONZERO_SIZE; i++) {
                this->values[i] *=
                    inverse_row_scaler[this->row_indices[i]] *
                    inverse_column_scaler[this->column_indices[i]];
            }

            this->row_scaler *= row_scaler;
            this->column_scaler *= column_scaler;
        }
        this->setup_norm();
    }

    /*************************************************************************/
    inline SparseMatrix transpose(void) const noexcept {
        const int NONZERO_SIZE = this->values.size();

        SparseMatrix result;
        result.number_of_rows    = this->number_of_columns;
        result.number_of_columns = this->number_of_rows;
        result.row_scaler        = Diagonal(result.number_of_rows);
        result.column_scaler     = Diagonal(result.number_of_columns);
        result.values.resize(NONZERO_SIZE);
        result.row_indices.resize(NONZERO_SIZE);
        result.column_indices.resize(NONZERO_SIZE);
        result.row_ptrs.assign(result.number_of_rows + 1, 0);

        for (int i = 0; i < NONZERO_SIZE; i++) {
            result.row_ptrs[this->column_indices[i] + 1]++;
        }
        for (int i = 0; i < result.number_of_rows; i++) {
            result.row_ptrs[i + 1] += result.row_ptrs[i];
        }

        double           maximum_row_sum = 0.0;
        std::vector<int> cursor          = result.row_ptrs;
        for (int row_index = 0; row_index < this->number_of_rows; row_index++) {
            const int J_END   = this->row_ptrs[row_index + 1];
            double    row_sum = 0.0;
            for (int j = this->row_ptrs[row_index]; j < J_END; j++) {
                const int    COLUMN_INDEX       = this->column_indices[j];
                const int    POSITION           = cursor[COLUMN_INDEX]++;
                const double VALUE              = this->values[j];
                result.values[POSITION]         = VALUE;
                result.row_indices[POSITION]    = COLUMN_INDEX;
                result.column_indices[POSITION] = row_index;
                row_sum += std::fabs(VALUE);
            }
            maximum_row_sum = std::max(maximum_row_sum, row_sum);
        }

        result.norm_one =
            (result.number_of_columns > 0) ? maximum_row_sum : 0.0;
        result.norm_infty = this->norm_infty;
        return result;
    }

    /*************************************************************************/
    inline void dot(Vector* a_result_ptr, const Vector& a_X) const {
        if (this->number_of_columns != static_cast<int>(a_X.size())) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The matrix and vector sizes are inconsistent."));
        }

        const int                        NUMBER_OF_ROWS = this->number_of_rows;
        const double* PRINTEMPS_RESTRICT values_ptr     = this->values.data();
        const int* PRINTEMPS_RESTRICT    row_ptrs       = this->row_ptrs.data();
        const int* PRINTEMPS_RESTRICT    column_indices_ptr =
            this->column_indices.data();
        const double* PRINTEMPS_RESTRICT vector_ptr = a_X.values.data();
        double* PRINTEMPS_RESTRICT result_ptr = a_result_ptr->values.data();

        auto compute_rows = [&](const int a_ROW_BEGIN, const int a_ROW_END) {
            for (int i = a_ROW_BEGIN; i < a_ROW_END; i++) {
                double    sum_0          = 0.0;
                double    sum_1          = 0.0;
                double    sum_2          = 0.0;
                double    sum_3          = 0.0;
                int       j              = row_ptrs[i];
                const int J_END          = row_ptrs[i + 1];
                const int J_UNROLLED_END = J_END - 3;
                for (; j < J_UNROLLED_END; j += 4) {
                    sum_0 += values_ptr[j] * vector_ptr[column_indices_ptr[j]];
                    sum_1 += values_ptr[j + 1] *
                             vector_ptr[column_indices_ptr[j + 1]];
                    sum_2 += values_ptr[j + 2] *
                             vector_ptr[column_indices_ptr[j + 2]];
                    sum_3 += values_ptr[j + 3] *
                             vector_ptr[column_indices_ptr[j + 3]];
                }
                double sum = (sum_0 + sum_1) + (sum_2 + sum_3);
                for (; j < J_END; j++) {
                    sum += values_ptr[j] * vector_ptr[column_indices_ptr[j]];
                }
                result_ptr[i] = sum;
            }
        };

#ifdef _OPENMP
        const int NONZERO_SIZE = this->values.size();
#pragma omp parallel
        {
            const int NUMBER_OF_THREADS = omp_get_num_threads();
            const int THREAD_INDEX      = omp_get_thread_num();
            const int TARGET_BEGIN =
                static_cast<int>(static_cast<long long>(THREAD_INDEX) *
                                 NONZERO_SIZE / NUMBER_OF_THREADS);
            const int TARGET_END =
                static_cast<int>(static_cast<long long>(THREAD_INDEX + 1) *
                                 NONZERO_SIZE / NUMBER_OF_THREADS);
            const int ROW_BEGIN =
                (THREAD_INDEX == 0)
                    ? 0
                    : static_cast<int>(
                          std::lower_bound(row_ptrs, row_ptrs + NUMBER_OF_ROWS,
                                           TARGET_BEGIN) -
                          row_ptrs);
            const int ROW_END =
                (THREAD_INDEX == NUMBER_OF_THREADS - 1)
                    ? NUMBER_OF_ROWS
                    : static_cast<int>(
                          std::lower_bound(row_ptrs, row_ptrs + NUMBER_OF_ROWS,
                                           TARGET_END) -
                          row_ptrs);
            compute_rows(ROW_BEGIN, ROW_END);
        }
#else
        compute_rows(0, NUMBER_OF_ROWS);
#endif
    }

    /*************************************************************************/
    inline Vector dot(const Vector& a_X) const {
        Vector result(this->number_of_rows);
        this->dot(&result, a_X);
        return result;
    }

    /*************************************************************************/
    inline void scale_row(SparseMatrix*   a_result_ptr,
                          const Diagonal& a_DIAGONAL) const {
        if (this->number_of_rows != static_cast<int>(a_DIAGONAL.size())) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The matrix sizes are inconsistent."));
        }

        *a_result_ptr = *this;

        for (int i = 0; i < this->number_of_rows; i++) {
            for (int j = this->row_ptrs[i]; j < this->row_ptrs[i + 1]; j++) {
                a_result_ptr->values[j] *= a_DIAGONAL[i];
            }
        }
    }

    /*************************************************************************/
    inline SparseMatrix scale_row(const Diagonal& a_DIAGONAL) const {
        SparseMatrix result;
        this->scale_row(&result, a_DIAGONAL);
        return result;
    }

    /*************************************************************************/
    inline void scale_column(SparseMatrix*   a_result_ptr,
                             const Diagonal& a_DIAGONAL) const {
        if (this->number_of_columns != static_cast<int>(a_DIAGONAL.size())) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The matrix sizes are inconsistent."));
        }

        *a_result_ptr          = *this;
        const int NONZERO_SIZE = this->values.size();
        for (int i = 0; i < NONZERO_SIZE; i++) {
            a_result_ptr->values[i] *=
                a_DIAGONAL[a_result_ptr->column_indices[i]];
        }
    }

    /*************************************************************************/
    inline SparseMatrix scale_column(const Diagonal& a_DIAGONAL) const {
        SparseMatrix result;
        this->scale_column(&result, a_DIAGONAL);
        return result;
    }

    /*************************************************************************/
    inline void print_as_sparse(void) const {
        for (int i = 0; i < this->number_of_rows; i++) {
            for (int j = this->row_ptrs[i]; j < this->row_ptrs[i + 1]; j++) {
                std::cout << i << " " << this->column_indices[j] << " "
                          << this->values[j] << std::endl;
            }
        }
    }
    /*************************************************************************/
    inline void print_as_dense(void) const {
        std::vector<std::vector<double>> dense(
            this->number_of_rows,
            std::vector<double>(this->number_of_columns, 0));

        for (int i = 0; i < this->number_of_rows; i++) {
            for (int j = this->row_ptrs[i]; j < this->row_ptrs[i + 1]; j++) {
                dense[i][this->column_indices[j]] = this->values[j];
            }
        }

        for (int i = 0; i < this->number_of_rows; i++) {
            for (int j = 0; j < this->number_of_columns; j++) {
                std::cout << dense[i][j] << " ";
            }
            std::cout << std::endl;
        }
    }
};
}  // namespace printemps::utility::sparse

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

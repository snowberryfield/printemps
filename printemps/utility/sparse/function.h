/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_SPARSE_FUNCTION_H__
#define PRINTEMPS_UTILITY_SPARSE_FUNCTION_H__

namespace printemps::utility::sparse {
/*****************************************************************************/
inline double squared_distance(const Vector& a_FIRST_VECTOR,
                               const Vector& a_SECOND_VECTOR) {
    const int                        DIMENSION = a_FIRST_VECTOR.size();
    const double* PRINTEMPS_RESTRICT first_values_ptr =
        a_FIRST_VECTOR.values.data();
    const double* PRINTEMPS_RESTRICT second_values_ptr =
        a_SECOND_VECTOR.values.data();
    double sum = 0.0;

#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp parallel for simd schedule(static) reduction(+ : sum)
#elif defined(_OPENMP)
#pragma omp parallel for schedule(static) reduction(+ : sum)
#endif
    for (int i = 0; i < DIMENSION; i++) {
        const double VALUE_DIFFERENCE =
            first_values_ptr[i] - second_values_ptr[i];
        sum += VALUE_DIFFERENCE * VALUE_DIFFERENCE;
    }
    return sum;
}

/*****************************************************************************/
inline double distance(const Vector& a_FIRST_VECTOR,
                       const Vector& a_SECOND_VECTOR) {
    return std::sqrt(squared_distance(a_FIRST_VECTOR, a_SECOND_VECTOR));
}

/*****************************************************************************/
inline void sum(Vector* a_result_ptr, const Vector& a_FIRST,
                const Vector& a_SECOND) {
    const int                        SIZE       = a_FIRST.size();
    double* PRINTEMPS_RESTRICT       result_ptr = a_result_ptr->values.data();
    const double* PRINTEMPS_RESTRICT first_values_ptr  = a_FIRST.values.data();
    const double* PRINTEMPS_RESTRICT second_values_ptr = a_SECOND.values.data();

#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp parallel for simd schedule(static)
#elif defined(_OPENMP)
#pragma omp parallel for schedule(static)
#endif
    for (int i = 0; i < SIZE; i++) {
        result_ptr[i] = first_values_ptr[i] + second_values_ptr[i];
    }
}

/*****************************************************************************/
inline void subtract(Vector* a_result_ptr, const Vector& a_FIRST,
                     const Vector& a_SECOND) {
    const int                        SIZE       = a_FIRST.size();
    double* PRINTEMPS_RESTRICT       result_ptr = a_result_ptr->values.data();
    const double* PRINTEMPS_RESTRICT first_values_ptr  = a_FIRST.values.data();
    const double* PRINTEMPS_RESTRICT second_values_ptr = a_SECOND.values.data();

#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp parallel for simd schedule(static)
#elif defined(_OPENMP)
#pragma omp parallel for schedule(static)
#endif
    for (int i = 0; i < SIZE; i++) {
        result_ptr[i] = first_values_ptr[i] - second_values_ptr[i];
    }
}

/*****************************************************************************/
inline void linear_combination(Vector*       a_result_ptr,
                               const double  a_FIRST_COEFFICIENT,
                               const Vector& a_FIRST_VECTOR,
                               const double  a_SECOND_COEFFICIENT,
                               const Vector& a_SECOND_VECTOR) {
    const int                        SIZE       = a_FIRST_VECTOR.size();
    double* PRINTEMPS_RESTRICT       result_ptr = a_result_ptr->values.data();
    const double* PRINTEMPS_RESTRICT first_values_ptr =
        a_FIRST_VECTOR.values.data();
    const double* PRINTEMPS_RESTRICT second_values_ptr =
        a_SECOND_VECTOR.values.data();

#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp parallel for simd schedule(static)
#elif defined(_OPENMP)
#pragma omp parallel for schedule(static)
#endif
    for (int i = 0; i < SIZE; i++) {
        result_ptr[i] = a_FIRST_COEFFICIENT * first_values_ptr[i] +
                        a_SECOND_COEFFICIENT * second_values_ptr[i];
    }
}

/*****************************************************************************/
inline void linear_combination(Vector*       a_result_ptr,
                               const double  a_FIRST_COEFFICIENT,
                               const Vector& a_FIRST_VECTOR,
                               const double  a_SECOND_COEFFICIENT,
                               const Vector& a_SECOND_VECTOR,
                               const double  a_THIRD_COEFFICIENT,
                               const Vector& a_THIRD_VECTOR) {
    const int                        SIZE       = a_FIRST_VECTOR.size();
    double* PRINTEMPS_RESTRICT       result_ptr = a_result_ptr->values.data();
    const double* PRINTEMPS_RESTRICT first_values_ptr =
        a_FIRST_VECTOR.values.data();
    const double* PRINTEMPS_RESTRICT second_values_ptr =
        a_SECOND_VECTOR.values.data();
    const double* PRINTEMPS_RESTRICT third_values_ptr =
        a_THIRD_VECTOR.values.data();

#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp parallel for simd schedule(static)
#elif defined(_OPENMP)
#pragma omp parallel for schedule(static)
#endif
    for (int i = 0; i < SIZE; i++) {
        result_ptr[i] = a_FIRST_COEFFICIENT * first_values_ptr[i] +
                        a_SECOND_COEFFICIENT * second_values_ptr[i] +
                        a_THIRD_COEFFICIENT * third_values_ptr[i];
    }
}

/*****************************************************************************/
inline void linear_combination(Vector*                     a_result_ptr,
                               const std::vector<double>&  a_COEFFICIENTS,
                               const std::vector<Vector*>& a_VECTOR_PTRS) {
    const int NUMBER_OF_TERMS = a_VECTOR_PTRS.size();
    const int SIZE            = a_VECTOR_PTRS.front()->size();

#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (int i = 0; i < SIZE; i++) {
        double accumulator = 0.0;
        for (int j = 0; j < NUMBER_OF_TERMS; j++) {
            accumulator += a_COEFFICIENTS[j] * (*a_VECTOR_PTRS[j])[i];
        }
        (*a_result_ptr)[i] = accumulator;
    }
}

/*****************************************************************************/
inline void linear_combination(Vector*             a_result_ptr,
                               const double        a_FIRST_COEFFICIENT,
                               const SparseMatrix& a_FIRST_MATRIX,
                               const Vector&       a_FIRST_VECTOR,
                               const double        a_SECOND_COEFFICIENT,
                               const Vector&       a_SECOND_VECTOR) {
    const double* PRINTEMPS_RESTRICT values_ptr = a_FIRST_MATRIX.values.data();
    const int* PRINTEMPS_RESTRICT    row_ptrs = a_FIRST_MATRIX.row_ptrs.data();
    const int* PRINTEMPS_RESTRICT    column_indices_ptr =
        a_FIRST_MATRIX.column_indices.data();
    const double* PRINTEMPS_RESTRICT first_vector_ptr =
        a_FIRST_VECTOR.values.data();
    const double* PRINTEMPS_RESTRICT second_vector_ptr =
        a_SECOND_VECTOR.values.data();
    double* PRINTEMPS_RESTRICT result_ptr = a_result_ptr->values.data();
    const int                  SIZE       = a_FIRST_MATRIX.number_of_rows;

#ifdef _OPENMP
#pragma omp parallel for schedule(guided)
#endif
    for (int i = 0; i < SIZE; i++) {
        double    accumulator = 0.0;
        const int J_END       = row_ptrs[i + 1];
        for (int j = row_ptrs[i]; j < J_END; j++) {
            accumulator +=
                values_ptr[j] * first_vector_ptr[column_indices_ptr[j]];
        }
        result_ptr[i] = a_FIRST_COEFFICIENT * accumulator +
                        a_SECOND_COEFFICIENT * second_vector_ptr[i];
    }
}

/*****************************************************************************/
inline void linear_combination(
    Vector* a_result_ptr, const double a_FIRST_COEFFICIENT,
    const SparseMatrix& a_FIRST_MATRIX, const Vector& a_FIRST_VECTOR,
    const double a_SECOND_COEFFICIENT, const Vector& a_SECOND_VECTOR,
    const double a_THIRD_COEFFICIENT, const Vector& a_THIRD_VECTOR) {
    const double* PRINTEMPS_RESTRICT values_ptr = a_FIRST_MATRIX.values.data();
    const int* PRINTEMPS_RESTRICT    row_ptrs = a_FIRST_MATRIX.row_ptrs.data();
    const int* PRINTEMPS_RESTRICT    column_indices_ptr =
        a_FIRST_MATRIX.column_indices.data();
    const double* PRINTEMPS_RESTRICT first_vector_ptr =
        a_FIRST_VECTOR.values.data();
    const double* PRINTEMPS_RESTRICT second_vector_ptr =
        a_SECOND_VECTOR.values.data();
    const double* PRINTEMPS_RESTRICT third_vector_ptr =
        a_THIRD_VECTOR.values.data();
    double* PRINTEMPS_RESTRICT result_ptr = a_result_ptr->values.data();
    const int                  SIZE       = a_FIRST_MATRIX.number_of_rows;

#ifdef _OPENMP
#pragma omp parallel for schedule(guided)
#endif
    for (int i = 0; i < SIZE; i++) {
        double    accumulator = 0.0;
        const int J_END       = row_ptrs[i + 1];
        for (int j = row_ptrs[i]; j < J_END; j++) {
            accumulator +=
                values_ptr[j] * first_vector_ptr[column_indices_ptr[j]];
        }
        result_ptr[i] = a_FIRST_COEFFICIENT * accumulator +
                        a_SECOND_COEFFICIENT * second_vector_ptr[i] +
                        a_THIRD_COEFFICIENT * third_vector_ptr[i];
    }
}

/*****************************************************************************/
inline void linear_combination(Vector*                     a_result_ptr,
                               const double                a_FIRST_COEFFICIENT,
                               const SparseMatrix&         a_FIRST_MATRIX,
                               const Vector&               a_FIRST_VECTOR,
                               const std::vector<double>&  a_REST_COEFFICIENTS,
                               const std::vector<Vector*>& a_REST_VECTOR_PTRS) {
    const double* PRINTEMPS_RESTRICT values_ptr = a_FIRST_MATRIX.values.data();
    const int* PRINTEMPS_RESTRICT    row_ptrs = a_FIRST_MATRIX.row_ptrs.data();
    const int* PRINTEMPS_RESTRICT    column_indices_ptr =
        a_FIRST_MATRIX.column_indices.data();
    const double* PRINTEMPS_RESTRICT first_vector_ptr =
        a_FIRST_VECTOR.values.data();
    double* PRINTEMPS_RESTRICT result_ptr = a_result_ptr->values.data();

    const int NUMBER_OF_REST_TERMS = a_REST_VECTOR_PTRS.size();
    const int SIZE                 = a_REST_VECTOR_PTRS.front()->size();

#ifdef _OPENMP
#pragma omp parallel for schedule(guided)
#endif
    for (int i = 0; i < SIZE; i++) {
        double accumulator = 0.0;

        for (int j = 0; j < NUMBER_OF_REST_TERMS; j++) {
            accumulator += a_REST_COEFFICIENTS[j] * (*a_REST_VECTOR_PTRS[j])[i];
        }

        double    matrix_accumulator = 0.0;
        const int J_END              = row_ptrs[i + 1];
        for (int j = row_ptrs[i]; j < J_END; j++) {
            matrix_accumulator +=
                values_ptr[j] * first_vector_ptr[column_indices_ptr[j]];
        }
        result_ptr[i] = accumulator + a_FIRST_COEFFICIENT * matrix_accumulator;
    }
}

/*****************************************************************************/
inline double dot_dot(Vector* a_result_ptr, const Vector& a_COLUMN_VECTOR,
                      const SparseMatrix& a_MATRIX,
                      const Vector&       a_ROW_VECTOR) {
    a_MATRIX.dot(a_result_ptr, a_ROW_VECTOR);
    return a_COLUMN_VECTOR.dot(*a_result_ptr);
}

}  // namespace printemps::utility::sparse
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

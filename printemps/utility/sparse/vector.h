/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_SPARSE_VECTOR_H__
#define PRINTEMPS_UTILITY_SPARSE_VECTOR_H__

namespace printemps::utility::sparse {
struct Vector {
    std::vector<double> values;

    /*************************************************************************/
    Vector(void) {
        this->initialize();
    }

    /*************************************************************************/
    Vector(const int a_SIZE) {
        this->setup(a_SIZE, 0.0);
    }

    /*************************************************************************/
    Vector(const int a_SIZE, const double a_VALUE) {
        this->setup(a_SIZE, a_VALUE);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->values.clear();
    }

    /*************************************************************************/
    inline void setup(const int a_SIZE, const double a_VALUE) {
        this->values.resize(a_SIZE, a_VALUE);
    }

    /*************************************************************************/
    inline double& operator[](const int a_INDEX) noexcept {
        return this->values[a_INDEX];
    }

    /*************************************************************************/
    inline const double& operator[](const int a_INDEX) const noexcept {
        return this->values[a_INDEX];
    }

    /*************************************************************************/
    inline double max(void) const noexcept {
        return *std::max_element(this->values.begin(), this->values.end());
    }

    /*************************************************************************/
    inline double min(void) const noexcept {
        return *std::min_element(this->values.begin(), this->values.end());
    }

    /*************************************************************************/
    inline double square_sum(void) const noexcept {
        const int                        SIZE       = this->values.size();
        const double* PRINTEMPS_RESTRICT values_ptr = this->values.data();
        double                           sum        = 0.0;
#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp parallel for simd schedule(static) reduction(+ : sum)
#elif defined(_OPENMP)
#pragma omp parallel for schedule(static) reduction(+ : sum)
#endif
        for (int i = 0; i < SIZE; i++) {
            sum += values_ptr[i] * values_ptr[i];
        }
        return sum;
    }

    /*************************************************************************/
    inline double norm(void) const noexcept {
        return std::sqrt(this->square_sum());
    }

    /*************************************************************************/
    inline double norm(const double a_P) const noexcept {
        double result = 0.0;
        for (const auto& v : this->values) {
            result += std::pow(std::fabs(v), a_P);
        }
        return std::pow(result, 1.0 / a_P);
    }

    /*************************************************************************/
    inline std::size_t size(void) const noexcept {
        return this->values.size();
    }

    /*************************************************************************/
    inline void reset(void) noexcept {
        for (auto&& v : this->values) {
            v = 0.0;
        }
    }

    /*************************************************************************/
    inline Vector operator+(void) const noexcept {
        return *this;
    }

    /*************************************************************************/
    inline Vector operator-(void) const noexcept {
        auto result = *this;
        for (auto&& v : result.values) {
            v *= -1;
        }
        return result;
    }

    /*************************************************************************/
    inline Vector& operator+=(const double a_VALUE) noexcept {
        for (auto&& v : this->values) {
            v += a_VALUE;
        }
        return *this;
    }

    /*************************************************************************/
    inline Vector& operator+=(const Vector& a_VECTOR) {
        if (this->size() != a_VECTOR.size()) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Vector sizes are inconsistent."));
        }

        const int                        SIZE            = this->values.size();
        double* PRINTEMPS_RESTRICT       this_values_ptr = this->values.data();
        const double* PRINTEMPS_RESTRICT other_values_ptr =
            a_VECTOR.values.data();
#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp parallel for simd schedule(static)
#elif defined(_OPENMP)
#pragma omp parallel for schedule(static)
#endif
        for (int i = 0; i < SIZE; i++) {
            this_values_ptr[i] += other_values_ptr[i];
        }
        return *this;
    }

    /*************************************************************************/
    inline Vector& operator-=(const double a_VALUE) noexcept {
        for (auto&& v : this->values) {
            v -= a_VALUE;
        }
        return *this;
    }

    /*************************************************************************/
    inline Vector& operator-=(const Vector& a_VECTOR) {
        if (this->size() != a_VECTOR.size()) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Vector sizes are inconsistent."));
        }

        const int                        SIZE            = this->values.size();
        double* PRINTEMPS_RESTRICT       this_values_ptr = this->values.data();
        const double* PRINTEMPS_RESTRICT other_values_ptr =
            a_VECTOR.values.data();
#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp parallel for simd schedule(static)
#elif defined(_OPENMP)
#pragma omp parallel for schedule(static)
#endif
        for (int i = 0; i < SIZE; i++) {
            this_values_ptr[i] -= other_values_ptr[i];
        }
        return *this;
    }

    /*************************************************************************/
    inline Vector& operator*=(const double a_VALUE) noexcept {
        for (auto&& v : this->values) {
            v *= a_VALUE;
        }
        return *this;
    }

    /*************************************************************************/
    inline Vector& operator/=(const double a_VALUE) noexcept {
        const double INVERSE = 1.0 / a_VALUE;
        for (auto&& v : this->values) {
            v *= INVERSE;
        }
        return *this;
    }

    /*************************************************************************/
    inline void clamp(const Vector& a_LOWER_BOUNDS,
                      const Vector& a_UPPER_BOUNDS) {
        if (this->size() != a_LOWER_BOUNDS.size() ||
            this->size() != a_UPPER_BOUNDS.size()) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Vector sizes are inconsistent."));
        }
        const int SIZE = this->size();
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
        for (int i = 0; i < SIZE; i++) {
            this->values[i] = std::clamp(this->values[i], a_LOWER_BOUNDS[i],
                                         a_UPPER_BOUNDS[i]);
        }
    }

    /*************************************************************************/
    inline void clamp_positive(void) {
        const int SIZE = this->size();
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
        for (int i = 0; i < SIZE; i++) {
            this->values[i] = std::max(this->values[i], 0.0);
        }
    }

    /*************************************************************************/
    inline void clamp_negative(void) {
        const int SIZE = this->size();
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
        for (int i = 0; i < SIZE; i++) {
            this->values[i] = std::min(this->values[i], 0.0);
        }
    }

    /*************************************************************************/
    inline double dot(const Vector& a_VECTOR) const {
        if (this->size() != a_VECTOR.size()) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Vector sizes are inconsistent."));
        }

        const int                        SIZE            = this->values.size();
        const double* PRINTEMPS_RESTRICT this_values_ptr = this->values.data();
        const double* PRINTEMPS_RESTRICT other_values_ptr =
            a_VECTOR.values.data();
        double sum = 0.0;
#if defined(_OPENMP) && _OPENMP >= 201307
#pragma omp parallel for simd schedule(static) reduction(+ : sum)
#elif defined(_OPENMP)
#pragma omp parallel for schedule(static) reduction(+ : sum)
#endif
        for (int i = 0; i < SIZE; i++) {
            sum += this_values_ptr[i] * other_values_ptr[i];
        }
        return sum;
    }

    /*************************************************************************/
    inline Vector& extend(const Vector& a_VECTOR) {
        this->values.insert(this->values.end(), a_VECTOR.values.begin(),
                            a_VECTOR.values.end());
        return *this;
    }

    /*************************************************************************/
    inline void learn(const Vector& a_VECTOR, const double a_LEARNING_RATE) {
        if (this->size() != a_VECTOR.size()) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Vector sizes are inconsistent."));
        }
        const int    SIZE        = this->size();
        const double FORGET_RATE = 1.0 - a_LEARNING_RATE;
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
        for (int i = 0; i < SIZE; i++) {
            this->values[i] =
                FORGET_RATE * this->values[i] + a_LEARNING_RATE * a_VECTOR[i];
        }
    }
};

}  // namespace printemps::utility::sparse

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_PLATFORM_H__
#define PRINTEMPS_PLATFORM_H__

/**
 * Portable restrict pointer qualifier.
 */
#if defined(_MSC_VER)
#define PRINTEMPS_RESTRICT __restrict
#elif defined(__GNUC__) || defined(__clang__)
#define PRINTEMPS_RESTRICT __restrict__
#else
#define PRINTEMPS_RESTRICT
#endif

/**
 * OpenMP 4.0+ feature detection (simd, declare reduction, etc.).
 * MSVC's default /openmp reports _OPENMP == 200203 (OpenMP 2.0).
 */
#if defined(_OPENMP) && _OPENMP >= 201307
#define PRINTEMPS_HAS_OPENMP_4 1
#else
#define PRINTEMPS_HAS_OPENMP_4 0
#endif

/**
 * Portable wrapper for "#pragma omp parallel for simd ...".
 * Falls back to "#pragma omp parallel for ..." on OpenMP 2.0 (e.g. MSVC),
 * and expands to nothing when OpenMP is disabled.
 */
#define PRINTEMPS_STRINGIFY_IMPL(...) #__VA_ARGS__
#define PRINTEMPS_STRINGIFY(...) PRINTEMPS_STRINGIFY_IMPL(__VA_ARGS__)

#if PRINTEMPS_HAS_OPENMP_4
#if defined(_MSC_VER)
#define PRINTEMPS_OMP_PARALLEL_FOR_SIMD(...) \
    __pragma(omp parallel for simd __VA_ARGS__)
#else
#define PRINTEMPS_OMP_PARALLEL_FOR_SIMD(...) \
    _Pragma(PRINTEMPS_STRINGIFY(omp parallel for simd __VA_ARGS__))
#endif
#elif defined(_OPENMP)
#if defined(_MSC_VER)
#define PRINTEMPS_OMP_PARALLEL_FOR_SIMD(...) \
    __pragma(omp parallel for __VA_ARGS__)
#else
#define PRINTEMPS_OMP_PARALLEL_FOR_SIMD(...) \
    _Pragma(PRINTEMPS_STRINGIFY(omp parallel for __VA_ARGS__))
#endif
#else
#define PRINTEMPS_OMP_PARALLEL_FOR_SIMD(...)
#endif

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

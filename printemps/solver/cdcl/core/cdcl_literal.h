/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_LITERAL_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_LITERAL_H__

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
/**
 * Literal manipulation helpers:
 * A literal L encodes a variable index and polarity:
 * - L = 2 * v + 0: positive literal (x_v), satisfied when x_v == 1, falsified
 * when x_v == 0
 * - L = 2 * v + 1: negative literal (~x_v), satisfied when x_v == 0, falsified
 * when x_v == 1
 */
inline constexpr int literal_variable(const int a_LITERAL) noexcept {
    return a_LITERAL >> 1;
}

/*****************************************************************************/
inline constexpr int literal_sign(const int a_LITERAL) noexcept {
    return a_LITERAL & 1;
}

/*****************************************************************************/
inline constexpr int literal_negate(const int a_LITERAL) noexcept {
    return a_LITERAL ^ 1;
}

/*****************************************************************************/
inline constexpr int make_literal(const int a_VARIABLE,
                                  const int a_SIGN) noexcept {
    return (a_VARIABLE << 1) | a_SIGN;
}
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

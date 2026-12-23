/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_INTEGER_UTILITY_H__
#define PRINTEMPS_UTILITY_INTEGER_UTILITY_H__

namespace printemps::utility {
/******************************************************************************/
template <class T>
inline bool is_integer(const T a_VALUE) {
    const T FLOOR_VALUE = std::floor(a_VALUE);
    if (a_VALUE == FLOOR_VALUE) {
        return true;
    }
    return std::abs(a_VALUE - FLOOR_VALUE) < constant::EPSILON_10;
};

/******************************************************************************/
inline double ceil_with_offset(const double a_VALUE, const double a_OFFSET,
                               const double a_EPSILON) {
    if (!std::isfinite(a_VALUE)) {
        return a_VALUE;
    }
    double rounded = is_integer(a_OFFSET)
                         ? std::ceil(a_VALUE - a_EPSILON)
                         : a_OFFSET + std::ceil(a_VALUE - a_OFFSET - a_EPSILON);
    if (rounded == 0.0) {
        rounded = 0.0;
    }
    return rounded;
}

/******************************************************************************/
inline int decimal_places(const double a_VALUE,
                          const int    a_MAX_DECIMAL_PLACES = 6) {
    if (is_integer(a_VALUE)) {
        return 0;
    }
    static constexpr double POW10[] = {1.0,     10.0,     100.0,    1000.0,
                                       10000.0, 100000.0, 1000000.0};
    const int               LIMIT   = std::min(a_MAX_DECIMAL_PLACES, 6);
    for (int k = 1; k <= LIMIT; k++) {
        const double SCALED_VALUE = a_VALUE * POW10[k];
        if (is_integer(SCALED_VALUE)) {
            return k;
        }
    }
    for (int k = 7; k <= a_MAX_DECIMAL_PLACES; k++) {
        const double SCALED_VALUE = a_VALUE * std::pow(10.0, k);
        if (is_integer(SCALED_VALUE)) {
            return k;
        }
    }
    return a_MAX_DECIMAL_PLACES;
}

/******************************************************************************/
inline int luby_value(const int a_INDEX) noexcept {
    int x        = (a_INDEX > 0) ? (a_INDEX - 1) : 0;
    int size     = 1;
    int sequence = 0;
    while (size < x + 1) {
        size = (size << 1) + 1;
        sequence++;
    }
    while (size - 1 != x) {
        size = (size - 1) >> 1;
        sequence--;
        x = x % size;
    }
    if (sequence >= 30) {
        return 1 << 30;
    }
    return 1 << sequence;
}
}  // namespace printemps::utility

/******************************************************************************/
// END
/******************************************************************************/
#endif

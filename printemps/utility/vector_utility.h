/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_VECTOR_UTILITY_H__
#define PRINTEMPS_UTILITY_VECTOR_UTILITY_H__

namespace printemps::utility {
/*****************************************************************************/
template <class T, class A>
inline int count_duplicate(const std::vector<T, A>& a_ARRAY) {
    std::set<T> set(a_ARRAY.begin(), a_ARRAY.end());
    return a_ARRAY.size() - set.size();
}

/*****************************************************************************/
template <class T, class A>
inline int count(const std::vector<T, A>& a_ARRAY, const T a_VALUE) {
    return std::count(a_ARRAY.begin(), a_ARRAY.end(), a_VALUE);
}

/*****************************************************************************/
template <class T, class A>
inline T min(const std::vector<T, A>& a_ARRAY) {
    return *std::min_element(a_ARRAY.begin(), a_ARRAY.end());
}

/*****************************************************************************/
template <class T, class A>
inline T max(const std::vector<T, A>& a_ARRAY) {
    return *std::max_element(a_ARRAY.begin(), a_ARRAY.end());
}

/*****************************************************************************/
template <class T, class A>
inline T max_abs(const std::vector<T, A>& a_ARRAY) {
    return std::max(max(a_ARRAY), -min(a_ARRAY));
}

/*****************************************************************************/
template <class T, class A>
inline int argmin(const std::vector<T, A>& a_ARRAY) {
    return (std::distance(a_ARRAY.begin(),
                          std::min_element(a_ARRAY.begin(), a_ARRAY.end())));
}

/*****************************************************************************/
template <class T, class A>
inline int argmax(const std::vector<T, A>& a_ARRAY) {
    return (std::distance(a_ARRAY.begin(),
                          std::max_element(a_ARRAY.begin(), a_ARRAY.end())));
}

/*****************************************************************************/
inline std::vector<int> sequence(const int a_MIN, const int a_MAX) {
    if (a_MAX <= a_MIN) {
        throw std::logic_error(utility::format_error_location(
            __FILE__, __LINE__, __func__,
            "Invalid range: a_MAX must be greater than a_MIN."));
    }
    std::vector<int> result(a_MAX - a_MIN);
    std::iota(result.begin(), result.end(), a_MIN);
    return result;
}

/*****************************************************************************/
inline std::vector<int> sequence(const int a_MAX) {
    if (a_MAX <= 0) {
        throw std::logic_error(utility::format_error_location(
            __FILE__, __LINE__, __func__,
            "Invalid range: a_MAX must be greater than 0."));
    }
    std::vector<int> result(a_MAX);
    std::iota(result.begin(), result.end(), 0);
    return result;
}
}  // namespace printemps::utility

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

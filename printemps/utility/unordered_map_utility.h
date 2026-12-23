/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_UNORDERED_MAP_UTILITY_H__
#define PRINTEMPS_UTILITY_UNORDERED_MAP_UTILITY_H__

namespace printemps::utility {
/*****************************************************************************/
template <class T1, class T2>
inline std::pair<std::vector<T1>, std::vector<T2>> to_vector_pair(
    const std::unordered_map<T1, T2>& a_UNORDERED_MAP) {
    std::vector<T1> result_first;
    std::vector<T2> result_second;
    result_first.reserve(a_UNORDERED_MAP.size());
    result_second.reserve(a_UNORDERED_MAP.size());

    for (const auto& [key, value] : a_UNORDERED_MAP) {
        result_first.push_back(key);
        result_second.push_back(value);
    }
    return {result_first, result_second};
}

/*****************************************************************************/
template <class T1, class T2>
inline std::vector<std::pair<T1, T2>> to_pair_vector(
    const std::unordered_map<T1, T2>& a_UNORDERED_MAP) {
    std::vector<std::pair<T1, T2>> pair_vector;
    pair_vector.reserve(a_UNORDERED_MAP.size());
    for (const auto& [key, value] : a_UNORDERED_MAP) {
        pair_vector.emplace_back(key, value);
    }
    return pair_vector;
}

/*****************************************************************************/
template <class T1, class T2>
inline T2 distance_l1(const std::unordered_map<T1, T2>& a_FIRST,
                      const std::unordered_map<T1, T2>& a_SECOND) {
    T2 result = static_cast<T2>(0);

    if (a_FIRST.size() < a_SECOND.size()) {
        for (const auto& item : a_SECOND) {
            result += std::abs(item.second);
        }

        for (const auto& item : a_FIRST) {
            const auto SHORTER_VALUE = item.second;
            if (a_SECOND.find(item.first) != a_SECOND.end()) {
                const auto LONGER_VALUE = a_SECOND.at(item.first);
                result -= std::abs(LONGER_VALUE);
                result += std::abs(LONGER_VALUE - SHORTER_VALUE);
            } else {
                result += std::abs(SHORTER_VALUE);
            }
        }
        return result;
    } else {
        for (const auto& item : a_FIRST) {
            result += std::abs(item.second);
        }

        for (const auto& item : a_SECOND) {
            const auto SHORTER_VALUE = item.second;
            if (a_FIRST.find(item.first) != a_FIRST.end()) {
                const auto LONGER_VALUE = a_FIRST.at(item.first);
                result -= std::abs(LONGER_VALUE);
                result += std::abs(LONGER_VALUE - SHORTER_VALUE);
            } else {
                result += std::abs(SHORTER_VALUE);
            }
        }
        return result;
    }
}

/*****************************************************************************/
template <class T1, class T2>
inline int distance_l0(const std::unordered_map<T1, T2>& a_FIRST,
                       const std::unordered_map<T1, T2>& a_SECOND) {
    int result = 0;

    if (a_FIRST.size() < a_SECOND.size()) {
        result += a_SECOND.size();
        for (const auto& item : a_FIRST) {
            if (a_SECOND.find(item.first) == a_SECOND.end()) {
                result++;
                continue;
            }
            if (item.second == a_SECOND.at(item.first)) {
                result--;
            }
        }
        return result;
    } else {
        result += a_FIRST.size();
        for (const auto& item : a_SECOND) {
            if (a_FIRST.find(item.first) == a_FIRST.end()) {
                result++;
                continue;
            }
            if (item.second == a_FIRST.at(item.first)) {
                result--;
            }
        }
        return result;
    }
}
}  // namespace printemps::utility

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

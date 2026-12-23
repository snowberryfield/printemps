/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_CONSTRAINED_VALUE_H__
#define PRINTEMPS_UTILITY_CONSTRAINED_VALUE_H__

#include <algorithm>
#include <cmath>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace printemps::utility {
/*****************************************************************************/
template <class T_Value>
class ConstrainedValue {
    static_assert(
        std::is_arithmetic_v<T_Value> && !std::is_same_v<T_Value, bool>,
        "ConstrainedValue<T_Value> requires a numeric (non-bool arithmetic) "
        "type.");

   private:
    T_Value              m_value;
    T_Value              m_default_value;
    T_Value              m_lower_bound;
    T_Value              m_upper_bound;
    bool                 m_is_lower_inclusive;
    bool                 m_is_upper_inclusive;
    std::vector<T_Value> m_forbidden_values;
    std::string          m_name;
    std::string          m_prefix;

    /*************************************************************************/
    static inline std::string format_value(const T_Value a_VALUE) {
        std::ostringstream stream;
        stream << a_VALUE;
        return stream.str();
    }

    /*************************************************************************/
    inline std::string format_constraint(void) const {
        std::ostringstream stream;
        stream << (m_is_lower_inclusive ? "[" : "(") << m_lower_bound << ", "
               << m_upper_bound << (m_is_upper_inclusive ? "]" : ")");
        if (!m_forbidden_values.empty()) {
            stream << ", excluding {";
            for (std::size_t i = 0; i < m_forbidden_values.size(); i++) {
                if (i > 0) {
                    stream << ", ";
                }
                stream << m_forbidden_values[i];
            }
            stream << "}";
        }
        return stream.str();
    }

    /*************************************************************************/
    inline void validate_constraints(void) const {
        const std::string FULL_NAME = this->full_name();
        const std::string TARGET =
            FULL_NAME.empty() ? "" : (" for '" + FULL_NAME + "'");

        if constexpr (std::is_floating_point_v<T_Value>) {
            if (!std::isfinite(m_lower_bound)) {
                throw std::runtime_error(format_error_location(
                    __FILE__, __LINE__, __func__,
                    "Lower bound must be finite" + TARGET + "."));
            }
            if (!std::isfinite(m_upper_bound)) {
                throw std::runtime_error(format_error_location(
                    __FILE__, __LINE__, __func__,
                    "Upper bound must be finite" + TARGET + "."));
            }
        }

        if (m_lower_bound > m_upper_bound ||
            (m_lower_bound == m_upper_bound &&
             (!m_is_lower_inclusive || !m_is_upper_inclusive))) {
            throw std::runtime_error(format_error_location(
                __FILE__, __LINE__, __func__,
                "Invalid empty bound interval " + this->format_constraint() +
                    TARGET + "."));
        }
    }

    /*************************************************************************/
    inline void validate(const T_Value a_VALUE) const {
        if (this->is_valid(a_VALUE)) {
            return;
        }

        const std::string FULL_NAME = this->full_name();
        const std::string TARGET =
            FULL_NAME.empty() ? "" : (" for '" + FULL_NAME + "'");

        std::string expected_prefix = "Expected a value in ";
        if constexpr (std::is_floating_point_v<T_Value>) {
            expected_prefix = "Expected a finite value in ";
        }

        throw std::runtime_error(format_error_location(
            __FILE__, __LINE__, __func__,
            "Invalid value '" + format_value(a_VALUE) + "'" + TARGET + ". " +
                expected_prefix + this->format_constraint() + "."));
    }

    /*************************************************************************/
    ConstrainedValue(const T_Value a_DEFAULT_VALUE, const T_Value a_LOWER_BOUND,
                     const T_Value               a_UPPER_BOUND,
                     const bool                  a_IS_LOWER_INCLUSIVE,
                     const bool                  a_IS_UPPER_INCLUSIVE,
                     const std::vector<T_Value> &a_FORBIDDEN_VALUES,
                     const std::string &a_NAME, const std::string &a_PREFIX)
        : m_value(a_DEFAULT_VALUE),
          m_default_value(a_DEFAULT_VALUE),
          m_lower_bound(a_LOWER_BOUND),
          m_upper_bound(a_UPPER_BOUND),
          m_is_lower_inclusive(a_IS_LOWER_INCLUSIVE),
          m_is_upper_inclusive(a_IS_UPPER_INCLUSIVE),
          m_forbidden_values(a_FORBIDDEN_VALUES),
          m_name(a_NAME),
          m_prefix(a_PREFIX) {
        this->validate_constraints();
        this->validate(m_default_value);
    }

   public:
    /*************************************************************************/
    class Builder {
       private:
        T_Value              m_default_value;
        T_Value              m_lower_bound;
        T_Value              m_upper_bound;
        bool                 m_is_lower_inclusive;
        bool                 m_is_upper_inclusive;
        std::vector<T_Value> m_forbidden_values;
        std::string          m_name;
        std::string          m_prefix;

       public:
        /*********************************************************************/
        explicit Builder(const T_Value a_DEFAULT_VALUE)
            : m_default_value(a_DEFAULT_VALUE),
              m_lower_bound(std::numeric_limits<T_Value>::lowest()),
              m_upper_bound(std::numeric_limits<T_Value>::max()),
              m_is_lower_inclusive(true),
              m_is_upper_inclusive(true) {
        }

        /*********************************************************************/
        inline Builder &name(const std::string &a_NAME) {
            m_name = a_NAME;
            return *this;
        }

        /*********************************************************************/
        inline Builder &prefix(const std::string &a_PREFIX) {
            m_prefix = a_PREFIX;
            return *this;
        }

        /*********************************************************************/
        inline Builder &lower_bound(const T_Value a_VALUE,
                                    const bool    a_IS_INCLUSIVE = true) {
            m_lower_bound        = a_VALUE;
            m_is_lower_inclusive = a_IS_INCLUSIVE;
            return *this;
        }

        /*********************************************************************/
        inline Builder &upper_bound(const T_Value a_VALUE,
                                    const bool    a_IS_INCLUSIVE = true) {
            m_upper_bound        = a_VALUE;
            m_is_upper_inclusive = a_IS_INCLUSIVE;
            return *this;
        }

        /*********************************************************************/
        inline Builder &bounds(const T_Value a_LOWER, const T_Value a_UPPER,
                               const bool a_IS_LOWER_INCLUSIVE = true,
                               const bool a_IS_UPPER_INCLUSIVE = true) {
            m_lower_bound        = a_LOWER;
            m_upper_bound        = a_UPPER;
            m_is_lower_inclusive = a_IS_LOWER_INCLUSIVE;
            m_is_upper_inclusive = a_IS_UPPER_INCLUSIVE;
            return *this;
        }

        /*********************************************************************/
        inline Builder &forbidden_value(const T_Value a_VALUE) {
            if (std::find(m_forbidden_values.begin(), m_forbidden_values.end(),
                          a_VALUE) == m_forbidden_values.end()) {
                m_forbidden_values.push_back(a_VALUE);
            }
            return *this;
        }

        /*********************************************************************/
        inline Builder &forbidden_values(const std::vector<T_Value> &a_VALUES) {
            for (const auto &value : a_VALUES) {
                this->forbidden_value(value);
            }
            return *this;
        }

        /*********************************************************************/
        inline ConstrainedValue<T_Value> build(void) const {
            return ConstrainedValue<T_Value>(
                m_default_value, m_lower_bound, m_upper_bound,
                m_is_lower_inclusive, m_is_upper_inclusive, m_forbidden_values,
                m_name, m_prefix);
        }
    };

    /*************************************************************************/
    ConstrainedValue(void)
        : m_value(T_Value{}),
          m_default_value(T_Value{}),
          m_lower_bound(std::numeric_limits<T_Value>::lowest()),
          m_upper_bound(std::numeric_limits<T_Value>::max()),
          m_is_lower_inclusive(true),
          m_is_upper_inclusive(true) {
    }

    /*************************************************************************/
    ConstrainedValue(const ConstrainedValue &)                = default;
    ConstrainedValue(ConstrainedValue &&) noexcept            = default;
    ConstrainedValue &operator=(const ConstrainedValue &)     = default;
    ConstrainedValue &operator=(ConstrainedValue &&) noexcept = default;

    /*************************************************************************/
    inline ConstrainedValue &operator=(const T_Value a_VALUE) {
        this->validate(a_VALUE);
        m_value = a_VALUE;
        return *this;
    }

    /*************************************************************************/
    inline ConstrainedValue &operator+=(const T_Value a_VALUE) {
        return (*this = static_cast<T_Value>(m_value + a_VALUE));
    }

    /*************************************************************************/
    inline ConstrainedValue &operator-=(const T_Value a_VALUE) {
        return (*this = static_cast<T_Value>(m_value - a_VALUE));
    }

    /*************************************************************************/
    inline ConstrainedValue &operator*=(const T_Value a_VALUE) {
        return (*this = static_cast<T_Value>(m_value * a_VALUE));
    }

    /*************************************************************************/
    inline ConstrainedValue &operator/=(const T_Value a_VALUE) {
        if constexpr (std::is_integral_v<T_Value>) {
            if (a_VALUE == 0) {
                throw std::runtime_error(format_error_location(
                    __FILE__, __LINE__, __func__, "Division by zero."));
            }
        }
        return (*this = static_cast<T_Value>(m_value / a_VALUE));
    }

    /*************************************************************************/
    template <class T_Enable = T_Value,
              typename std::enable_if_t<std::is_integral_v<T_Enable>, int> = 0>
    inline ConstrainedValue &operator%=(const T_Value a_VALUE) {
        if (a_VALUE == 0) {
            throw std::runtime_error(format_error_location(
                __FILE__, __LINE__, __func__, "Modulo by zero."));
        }
        return (*this = static_cast<T_Value>(m_value % a_VALUE));
    }

    /*************************************************************************/
    template <class T_Enable = T_Value,
              typename std::enable_if_t<std::is_integral_v<T_Enable>, int> = 0>
    inline ConstrainedValue &operator++(void) {
        return (*this = static_cast<T_Value>(m_value + 1));
    }

    /*************************************************************************/
    template <class T_Enable = T_Value,
              typename std::enable_if_t<std::is_integral_v<T_Enable>, int> = 0>
    inline ConstrainedValue operator++(int) {
        const ConstrainedValue PREVIOUS = *this;
        ++(*this);
        return PREVIOUS;
    }

    /*************************************************************************/
    template <class T_Enable = T_Value,
              typename std::enable_if_t<std::is_integral_v<T_Enable>, int> = 0>
    inline ConstrainedValue &operator--(void) {
        return (*this = static_cast<T_Value>(m_value - 1));
    }

    /*************************************************************************/
    template <class T_Enable = T_Value,
              typename std::enable_if_t<std::is_integral_v<T_Enable>, int> = 0>
    inline ConstrainedValue operator--(int) {
        const ConstrainedValue PREVIOUS = *this;
        --(*this);
        return PREVIOUS;
    }

    /*************************************************************************/
    inline operator T_Value(void) const noexcept {
        return m_value;
    }

    /*************************************************************************/
    inline T_Value value(void) const noexcept {
        return m_value;
    }

    /*************************************************************************/
    inline T_Value default_value(void) const noexcept {
        return m_default_value;
    }

    /*************************************************************************/
    inline void reset(void) noexcept {
        m_value = m_default_value;
    }

    /*************************************************************************/
    inline bool is_valid(const T_Value a_VALUE) const noexcept {
        if constexpr (std::is_floating_point_v<T_Value>) {
            if (!std::isfinite(a_VALUE)) {
                return false;
            }
        }

        if (m_is_lower_inclusive) {
            if (a_VALUE < m_lower_bound) {
                return false;
            }
        } else {
            if (a_VALUE <= m_lower_bound) {
                return false;
            }
        }

        if (m_is_upper_inclusive) {
            if (a_VALUE > m_upper_bound) {
                return false;
            }
        } else {
            if (a_VALUE >= m_upper_bound) {
                return false;
            }
        }

        for (const auto &forbidden : m_forbidden_values) {
            if (a_VALUE == forbidden) {
                return false;
            }
        }

        return true;
    }

    /*************************************************************************/
    inline T_Value lower_bound(void) const noexcept {
        return m_lower_bound;
    }

    /*************************************************************************/
    inline T_Value upper_bound(void) const noexcept {
        return m_upper_bound;
    }

    /*************************************************************************/
    inline bool is_lower_inclusive(void) const noexcept {
        return m_is_lower_inclusive;
    }

    /*************************************************************************/
    inline bool is_upper_inclusive(void) const noexcept {
        return m_is_upper_inclusive;
    }

    /*************************************************************************/
    inline const std::vector<T_Value> &forbidden_values(void) const noexcept {
        return m_forbidden_values;
    }

    /*************************************************************************/
    inline const std::string &name(void) const noexcept {
        return m_name;
    }

    /*************************************************************************/
    inline const std::string &prefix(void) const noexcept {
        return m_prefix;
    }

    /*************************************************************************/
    inline std::string full_name(void) const {
        if (m_prefix.empty()) {
            return m_name;
        }
        if (m_name.empty()) {
            return m_prefix;
        }
        return m_prefix + "." + m_name;
    }
};
}  // namespace printemps::utility

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

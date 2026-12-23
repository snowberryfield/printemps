/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MULTI_ARRAY_VALUE_PROXY_H__
#define PRINTEMPS_MULTI_ARRAY_VALUE_PROXY_H__

#include <vector>
#include <string>
#include "multi_array_shape.h"

namespace printemps::multi_array {
/*****************************************************************************/
template <class T_Value>
class ValueProxy : public MultiArrayShape {
   private:
    std::vector<T_Value>     m_values;
    std::vector<std::string> m_names;

   public:
    /*************************************************************************/
    ValueProxy(void) : MultiArrayShape() {
        /// nothing to do
    }

    /*************************************************************************/
    ValueProxy(const int a_ID) : MultiArrayShape(a_ID) {
        m_values.resize(this->number_of_elements());
        m_names.resize(this->number_of_elements());
    }

    /*************************************************************************/
    ValueProxy(const int a_ID, const int a_NUMBER_OF_ELEMENTS)
        : MultiArrayShape(a_ID, a_NUMBER_OF_ELEMENTS) {
        m_values.resize(this->number_of_elements());
        m_names.resize(this->number_of_elements());
    }

    /*************************************************************************/
    ValueProxy(const int a_ID, const std::vector<int> &a_SHAPE)
        : MultiArrayShape(a_ID, a_SHAPE) {
        m_values.resize(this->number_of_elements());
        m_names.resize(this->number_of_elements());
    }

    /*************************************************************************/
    inline T_Value &flat_indexed_values(const int a_FLAT_INDEX) {
        return m_values[a_FLAT_INDEX];
    }

    /*************************************************************************/
    inline T_Value flat_indexed_values(const int a_FLAT_INDEX) const {
        return m_values[a_FLAT_INDEX];
    }

    /*************************************************************************/
    inline std::vector<T_Value> &flat_indexed_values(void) {
        return m_values;
    }

    /*************************************************************************/
    inline const std::vector<T_Value> &flat_indexed_values(void) const {
        return m_values;
    }

    /*************************************************************************/
    inline std::string &flat_indexed_names(const int a_FLAT_INDEX) {
        return m_names[a_FLAT_INDEX];
    }

    /*************************************************************************/
    inline const std::string &flat_indexed_names(const int a_FLAT_INDEX) const {
        return m_names[a_FLAT_INDEX];
    }

    /*************************************************************************/
    inline std::vector<std::string> &flat_indexed_names(void) {
        return m_names;
    }

    /*************************************************************************/
    inline const std::vector<std::string> &flat_indexed_names(void) const {
        return m_names;
    }

    /*************************************************************************/
    inline T_Value &value(void) {
        if (this->number_of_elements() != 1) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The number of elements is not one."));
        }
        return m_values[0];
    }

    /*************************************************************************/
    inline T_Value value(void) const {
        if (this->number_of_elements() != 1) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The number of elements is not one."));
        }
        return m_values[0];
    }

    /*************************************************************************/
    inline T_Value &values(const std::vector<int> &a_MULTI_DIMENSIONAL_INDEX) {
        const int MULTI_DIMENSIONAL_INDEX_SIZE =
            a_MULTI_DIMENSIONAL_INDEX.size();
        if (this->number_of_dimensions() != MULTI_DIMENSIONAL_INDEX_SIZE) {
            std::string message =
                "The number of dimensions does not match (expected " +
                std::to_string(this->number_of_dimensions()) + ", got " +
                std::to_string(MULTI_DIMENSIONAL_INDEX_SIZE) + ").";
            if (this->number_of_elements() == 1) {
                message += " Use value() for scalar components.";
            }
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__, message));
        }
        auto flat_index = this->flat_index(a_MULTI_DIMENSIONAL_INDEX);
        return m_values[flat_index];
    }

    /*************************************************************************/
    inline T_Value values(
        const std::vector<int> &a_MULTI_DIMENSIONAL_INDEX) const {
        const int MULTI_DIMENSIONAL_INDEX_SIZE =
            a_MULTI_DIMENSIONAL_INDEX.size();
        if (this->number_of_dimensions() != MULTI_DIMENSIONAL_INDEX_SIZE) {
            std::string message =
                "The number of dimensions does not match (expected " +
                std::to_string(this->number_of_dimensions()) + ", got " +
                std::to_string(MULTI_DIMENSIONAL_INDEX_SIZE) + ").";
            if (this->number_of_elements() == 1) {
                message += " Use value() for scalar components.";
            }
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__, message));
        }
        auto flat_index = this->flat_index(a_MULTI_DIMENSIONAL_INDEX);
        return m_values[flat_index];
    }

    /*************************************************************************/
    template <class... Args>
    inline T_Value &values(Args... args) {
        return this->values({args...});
    }

    /*************************************************************************/
    template <class... Args>
    inline T_Value values(Args... args) const {
        return this->values({args...});
    }

    /*************************************************************************/
    inline std::string &name(void) {
        if (this->number_of_elements() != 1) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The number of elements is not one."));
        }
        return m_names[0];
    }

    /*************************************************************************/
    inline const std::string &name(void) const {
        if (this->number_of_elements() != 1) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The number of elements is not one."));
        }
        return m_names[0];
    }

    /*************************************************************************/
    inline std::string &names(
        const std::vector<int> &a_MULTI_DIMENSIONAL_INDEX) {
        const int MULTI_DIMENSIONAL_INDEX_SIZE =
            a_MULTI_DIMENSIONAL_INDEX.size();
        if (this->number_of_dimensions() != MULTI_DIMENSIONAL_INDEX_SIZE) {
            std::string message =
                "The number of dimensions does not match (expected " +
                std::to_string(this->number_of_dimensions()) + ", got " +
                std::to_string(MULTI_DIMENSIONAL_INDEX_SIZE) + ").";
            if (this->number_of_elements() == 1) {
                message += " Use value() for scalar components.";
            }
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__, message));
        }
        auto flat_index = this->flat_index(a_MULTI_DIMENSIONAL_INDEX);
        return m_names[flat_index];
    }

    /*************************************************************************/
    inline const std::string &names(
        const std::vector<int> &a_MULTI_DIMENSIONAL_INDEX) const {
        const int MULTI_DIMENSIONAL_INDEX_SIZE =
            a_MULTI_DIMENSIONAL_INDEX.size();
        if (this->number_of_dimensions() != MULTI_DIMENSIONAL_INDEX_SIZE) {
            std::string message =
                "The number of dimensions does not match (expected " +
                std::to_string(this->number_of_dimensions()) + ", got " +
                std::to_string(MULTI_DIMENSIONAL_INDEX_SIZE) + ").";
            if (this->number_of_elements() == 1) {
                message += " Use value() for scalar components.";
            }
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__, message));
        }
        auto flat_index = this->flat_index(a_MULTI_DIMENSIONAL_INDEX);
        return m_names[flat_index];
    }

    /*************************************************************************/
    template <class... Args>
    inline std::string &names(Args... args) {
        return this->names({args...});
    }

    /*************************************************************************/
    template <class... Args>
    inline const std::string &names(Args... args) const {
        return this->names({args...});
    }

    /*************************************************************************/
    inline void fill(const T_Value a_VALUE) {
        for (auto &&value : m_values) {
            value = a_VALUE;
        }
    }

    /*************************************************************************/
    inline ValueProxy<T_Value> operator=(const T_Value a_VALUE) {
        if (this->number_of_elements() != 1) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The number of elements is not one."));
        }
        m_values[0] = a_VALUE;
        return *this;
    }

    /*************************************************************************/
    inline T_Value &operator[](const int a_FLAT_INDEX) {
        return m_values[a_FLAT_INDEX];
    }

    /*************************************************************************/
    inline T_Value operator[](const int a_FLAT_INDEX) const {
        return m_values[a_FLAT_INDEX];
    }

    /*************************************************************************/
    template <class... Args>
    inline T_Value &operator()(Args... args) {
        return this->values({args...});
    }

    /*************************************************************************/
    template <class... Args>
    inline T_Value operator()(Args... args) const {
        return this->values({args...});
    }
};

/*****************************************************************************/
template <class T_Value>
inline bool operator==(const ValueProxy<T_Value> &a_LEFT,
                       const ValueProxy<T_Value> &a_RIGHT) {
    return a_LEFT.flat_indexed_values() == a_RIGHT.flat_indexed_values();
}

/*****************************************************************************/
template <class T_Value>
inline bool operator!=(const ValueProxy<T_Value> &a_LEFT,
                       const ValueProxy<T_Value> &a_RIGHT) {
    return !(a_LEFT == a_RIGHT);
}

/*****************************************************************************/
template <class T_Value>
inline void print_values(
    const std::unordered_map<std::string, ValueProxy<T_Value>> a_VALUE_PROXIES,
    const std::string                                         &a_CATEGORY) {
    for (const auto &item : a_VALUE_PROXIES) {
        auto &proxy              = item.second;
        int   number_of_elements = proxy.number_of_elements();
        for (int i = 0; i < number_of_elements; i++) {
            auto value = proxy.flat_indexed_values(i);
            if constexpr (std::is_floating_point_v<T_Value>) {
                if (value == static_cast<T_Value>(0)) {
                    value = static_cast<T_Value>(0);
                }
            }
            utility::print(a_CATEGORY + "." + proxy.flat_indexed_names(i) +
                           " = " + std::to_string(value));
        }
    }
}

/*****************************************************************************/
template <class T_Value>
inline utility::json::JSONObject create_json_object(
    const std::unordered_map<std::string, ValueProxy<T_Value>>
        &a_VALUE_PROXIES) {
    utility::json::JSONObject object;

    for (const auto &item : a_VALUE_PROXIES) {
        auto     &proxy              = item.second;
        const int NUMBER_OF_ELEMENTS = proxy.number_of_elements();
        for (int i = 0; i < NUMBER_OF_ELEMENTS; i++) {
            object.emplace_back(proxy.flat_indexed_names(i),
                                proxy.flat_indexed_values(i));
        }
    }
    return object;
}

/*****************************************************************************/
template <class T_Value>
inline utility::json::JSONObject create_json_array(
    const std::unordered_map<std::string, ValueProxy<T_Value>>
        &a_VALUE_PROXIES) {
    /**
     * NOTE: This method creates a JSON object that contains the values in
     * a_VALUE_PROXY as arrays by following steps:
     * (1) Create a JSON format string.
     * (2) Parse the string with utility::json::parse_json_object().
     */
    std::string str           = "{ ";
    bool        is_first_item = true;
    for (const auto &item : a_VALUE_PROXIES) {
        if (!is_first_item) {
            str += ", ";
        }
        is_first_item                  = false;
        auto     &proxy                = item.second;
        const int NUMBER_OF_ELEMENTS   = proxy.number_of_elements();
        const int NUMBER_OF_DIMENSIONS = proxy.number_of_dimensions();
        int       dimension            = 0;
        str += "\"" + item.first + "\": ";
        str += "[ ";
        for (int i = 0; i < NUMBER_OF_ELEMENTS; i++) {
            const auto INDEX = proxy.multi_dimensional_index(i);
            for (int j = dimension; j < NUMBER_OF_DIMENSIONS - 1; j++) {
                if (INDEX[j + 1] == 0) {
                    str += "[ ";
                    dimension++;
                } else {
                    break;
                }
            }

            const T_Value VALUE = proxy.flat_indexed_values(i);
            if constexpr (std::is_floating_point_v<T_Value>) {
                if (std::isfinite(VALUE)) {
                    str += std::to_string(VALUE) + " ";
                } else {
                    str += "null ";
                }
            } else {
                str += std::to_string(VALUE) + " ";
            }

            for (int j = dimension; j > 0; j--) {
                if (INDEX[j] == proxy.shape()[j] - 1) {
                    str += "] ";
                    dimension--;
                } else {
                    break;
                }
            }

            if (i + 1 < NUMBER_OF_ELEMENTS) {
                str += ", ";
            }
        }
        str += "] ";
    }
    str += "}";
    return utility::json::parse_json_object(str);
}
}  // namespace printemps::multi_array
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_JSON_JSON_ARRAY_H__
#define PRINTEMPS_UTILITY_JSON_JSON_ARRAY_H__

#include "json_object.h"

namespace printemps::utility::json {
/*****************************************************************************/
using JSONArrayBody = std::vector<std::any>;

/*****************************************************************************/
struct JSONArray {
    JSONArrayBody body;
    int           indent_level;

    /*************************************************************************/
    JSONArray(void) {
        this->initialize();
    }

    /*************************************************************************/
    template <class T_Container>
    JSONArray(const T_Container& a_ARRAY) {
        this->setup(a_ARRAY);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->body.clear();
        this->indent_level = 0;
    }

    /*************************************************************************/
    template <class T_Container>
    inline void setup(const T_Container& a_ARRAY) {
        for (const auto& value : a_ARRAY) {
            this->body.emplace_back(value);
        }
    }

    /*************************************************************************/
    template <class T>
    inline void emplace_back(const T& a_VALUE) {
        this->body.emplace_back(a_VALUE);
    }

    /*************************************************************************/
    template <class T>
    inline void emplace_back(T&& a_value) {
        this->body.emplace_back(std::forward<T>(a_value));
    }

    /*************************************************************************/
    template <class T>
    inline void emplace_back(const std::string& a_KEY, const T& a_VALUE) {
        JSONObject object(a_KEY, a_VALUE);
        this->body.emplace_back(object);
    }

    /*************************************************************************/
    inline std::any& operator[](const std::size_t a_INDEX) {
        return this->body[a_INDEX];
    }

    /*************************************************************************/
    inline const std::any& operator[](const std::size_t a_INDEX) const {
        return this->body[a_INDEX];
    }

    /*************************************************************************/
    template <class T>
    inline T get(const std::size_t a_INDEX) const {
        if (this->body[a_INDEX].type() == typeid(T)) {
            return std::any_cast<T>(this->body[a_INDEX]);
        } else {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__, "A cast error has occurred."));
        }
    }
};
}  // namespace printemps::utility::json
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_JSON_JSON_OBJECT_H__
#define PRINTEMPS_UTILITY_JSON_JSON_OBJECT_H__

namespace printemps::utility::json {
/*****************************************************************************/
struct JSONArray;

/*****************************************************************************/
using JSONObjectBody = std::vector<std::pair<std::string, std::any>>;

/*****************************************************************************/
struct JSONObject {
    JSONObjectBody                               body;
    std::unordered_map<std::string, std::size_t> map;
    int                                          indent_level;

    /*************************************************************************/
    JSONObject(void) {
        this->initialize();
    }

    /*************************************************************************/
    template <class T>
    JSONObject(const std::string& a_KEY, const T& a_VALUE) {
        this->initialize();
        this->emplace_back(a_KEY, a_VALUE);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->body.clear();
        this->map.clear();
        this->indent_level = 0;
    }

    /*************************************************************************/
    template <class T>
    inline void emplace_back(const std::string& a_KEY, const T& a_VALUE) {
        this->map[a_KEY] = this->body.size();
        this->body.emplace_back(a_KEY, a_VALUE);
    }

    /*************************************************************************/
    template <class T>
    inline void emplace_back(std::string&& a_KEY, T&& a_VALUE) {
        this->map[a_KEY] = this->body.size();
        this->body.emplace_back(std::move(a_KEY), std::forward<T>(a_VALUE));
    }

    /*************************************************************************/
    inline std::any& operator[](const std::string& a_KEY) {
        const std::size_t INDEX = this->map.at(a_KEY);
        return this->body[INDEX].second;
    }

    /*************************************************************************/
    inline const std::any& at(const std::string& a_KEY) const {
        const std::size_t INDEX = this->map.at(a_KEY);
        return this->body[INDEX].second;
    }

    /*************************************************************************/
    inline bool find(const std::string& a_KEY) const {
        return (this->map.find(a_KEY) != this->map.end());
    }

    /*************************************************************************/
    template <class T>
    inline T get(const std::string& a_KEY) const {
        const std::size_t INDEX = this->map.at(a_KEY);
        if (this->body[INDEX].second.type() == typeid(T)) {
            return std::any_cast<T>(this->body[INDEX].second);
        } else {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The type of " + this->body[INDEX].first + " is wrong."));
        }
    }
};
}  // namespace printemps::utility::json
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

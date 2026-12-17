/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_JSON_JSON_H__
#define PRINTEMPS_UTILITY_JSON_JSON_H__

#include "json_object.h"
#include "json_array.h"
#include "json_parser.h"

namespace printemps::utility::json {
/*****************************************************************************/
inline void write_indent(std::ostream& os, const int a_INDENT_LEVEL) {
    static constexpr const char INDENT_SPACES[] =
        "                                                             "
        "   ";  // 64 spaces
    int spaces = a_INDENT_LEVEL * 4;
    while (spaces > 64) {
        os.write(INDENT_SPACES, 64);
        spaces -= 64;
    }
    if (spaces > 0) {
        os.write(INDENT_SPACES, spaces);
    }
}

/*****************************************************************************/
inline void serialize_json_object(std::ostream& os, const JsonObject& a_JSON,
                                  int a_INDENT_LEVEL);

inline void serialize_json_array(std::ostream& os, const JsonArray& a_ARRAY,
                                 int a_INDENT_LEVEL);

/*****************************************************************************/
inline void write_escaped_json_string(std::ostream&      os,
                                      const std::string& a_VALUE) {
    static constexpr char HEX_DIGITS[] = "0123456789abcdef";
    os << '\"';
    for (const unsigned char C : a_VALUE) {
        switch (C) {
            case '\"':
                os << "\\\"";
                break;
            case '\\':
                os << "\\\\";
                break;
            case '\b':
                os << "\\b";
                break;
            case '\f':
                os << "\\f";
                break;
            case '\n':
                os << "\\n";
                break;
            case '\r':
                os << "\\r";
                break;
            case '\t':
                os << "\\t";
                break;
            default:
                if (C < 0x20) {
                    os << "\\u00" << HEX_DIGITS[(C >> 4) & 0x0F]
                       << HEX_DIGITS[C & 0x0F];
                } else {
                    os << static_cast<char>(C);
                }
                break;
        }
    }
    os << '\"';
}

/*****************************************************************************/
template <class T>
inline bool try_serialize_value(std::ostream& os, const std::any& a_ANY) {
    if (a_ANY.type() == typeid(T)) {
        if constexpr (std::is_floating_point_v<T>) {
            const T VALUE = std::any_cast<T>(a_ANY);
            if (std::isfinite(VALUE)) {
                os << std::scientific << VALUE;
            } else {
                os << "null";
            }
        } else if constexpr (std::is_same_v<T, bool>) {
            os << (std::any_cast<bool>(a_ANY) ? "true" : "false");
        } else if constexpr (std::is_same_v<T, std::string>) {
            write_escaped_json_string(os,
                                      std::any_cast<const std::string&>(a_ANY));
        } else {
            os << std::any_cast<T>(a_ANY);
        }
        return true;
    }
    return false;
}

/*****************************************************************************/
template <class... Ts>
inline bool try_serialize_any(std::ostream& os, const std::any& a_ANY) {
    return (try_serialize_value<Ts>(os, a_ANY) || ...);
}

/*****************************************************************************/
inline void serialize_value(std::ostream& os, const std::any& a_ANY,
                            const int a_INDENT_LEVEL) {
    if (a_ANY.type() == typeid(void) ||
        a_ANY.type() == typeid(std::nullptr_t)) {
        os << "null";
    } else if (try_serialize_any<short, unsigned short, int, unsigned int, long,
                                 unsigned long, long long, unsigned long long,
                                 float, double, long double, bool, std::string>(
                   os, a_ANY)) {
        // successfully serialized
    } else if (a_ANY.type() == typeid(JsonObject)) {
        const auto& object = std::any_cast<const JsonObject&>(a_ANY);
        serialize_json_object(os, object, a_INDENT_LEVEL);
    } else if (a_ANY.type() == typeid(JsonArray)) {
        const auto& array = std::any_cast<const JsonArray&>(a_ANY);
        serialize_json_array(os, array, a_INDENT_LEVEL);
    } else {
        os << "null";
    }
}

/*****************************************************************************/
inline void serialize_json_object(std::ostream& os, const JsonObject& a_JSON,
                                  int a_INDENT_LEVEL) {
    if (a_JSON.body.empty()) {
        os << "{}";
        return;
    }

    os << "{ ";
    int         indent_level = a_INDENT_LEVEL + 1;
    const char* separator    = "";
    for (const auto& element : a_JSON.body) {
        os << separator << '\n';
        write_indent(os, indent_level);
        write_escaped_json_string(os, element.first);
        os << ": ";
        serialize_value(os, element.second, indent_level);
        separator = ", ";
    }
    os << '\n';
    indent_level--;
    write_indent(os, indent_level);
    os << "}";
}

/*****************************************************************************/
inline void serialize_json_array(std::ostream& os, const JsonArray& a_ARRAY,
                                 int a_INDENT_LEVEL) {
    if (a_ARRAY.body.empty()) {
        os << "[]";
        return;
    }

    os << "[ ";
    int         indent_level = a_INDENT_LEVEL + 1;
    const char* separator    = "";
    for (const auto& element : a_ARRAY.body) {
        os << separator << '\n';
        write_indent(os, indent_level);
        serialize_value(os, element, indent_level);
        separator = ", ";
    }
    os << '\n';
    indent_level--;
    write_indent(os, indent_level);
    os << "]";
}

/*****************************************************************************/
inline std::ostream& operator<<(std::ostream& os, const JsonObject& a_JSON) {
    serialize_json_object(os, a_JSON, a_JSON.indent_level);
    return os;
}

/*****************************************************************************/
inline std::ostream& operator<<(std::ostream& os, const JsonArray& a_ARRAY) {
    serialize_json_array(os, a_ARRAY, a_ARRAY.indent_level);
    return os;
}

/*****************************************************************************/
inline JsonObject parse_json_object(const std::string& a_ARG) {
    JsonParser parser(a_ARG.data(), a_ARG.data() + a_ARG.size());
    std::any       val = parser.parse_value();
    if (val.type() == typeid(JsonObject)) {
        return std::any_cast<JsonObject>(val);
    }
    throw std::runtime_error("Specified JSON is not an object.");
}

/*****************************************************************************/
inline JsonArray parse_json_array(const std::string& a_ARG) {
    JsonParser parser(a_ARG.data(), a_ARG.data() + a_ARG.size());
    std::any       val = parser.parse_value();
    if (val.type() == typeid(JsonArray)) {
        return std::any_cast<JsonArray>(val);
    }
    throw std::runtime_error("Specified JSON is not an array.");
}

/*****************************************************************************/
inline void write_json_object(const JsonObject&  a_OBJECT,
                              const std::string& a_FILE_NAME) {
    std::ofstream ofs(a_FILE_NAME);
    serialize_json_object(ofs, a_OBJECT, a_OBJECT.indent_level);
    ofs.close();
}

/*****************************************************************************/
inline void write_json_array(const JsonArray&   a_ARRAY,
                             const std::string& a_FILE_NAME) {
    std::ofstream ofs(a_FILE_NAME);
    serialize_json_array(ofs, a_ARRAY, a_ARRAY.indent_level);
    ofs.close();
}

/*****************************************************************************/
inline JsonObject read_json_object(const std::string& a_FILE_NAME) {
    std::ifstream ifs(a_FILE_NAME, std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) {
        throw std::runtime_error("Cannot open the specified file: " +
                                 a_FILE_NAME);
    }
    const auto file_size = ifs.tellg();
    ifs.seekg(0, std::ios::beg);
    std::string str;
    str.resize(static_cast<std::size_t>(file_size));
    ifs.read(&str[0], file_size);
    ifs.close();

    return parse_json_object(str);
}

/*****************************************************************************/
inline JsonArray read_json_array(const std::string& a_FILE_NAME) {
    std::ifstream ifs(a_FILE_NAME, std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) {
        throw std::runtime_error("Cannot open the specified file: " +
                                 a_FILE_NAME);
    }
    const auto file_size = ifs.tellg();
    ifs.seekg(0, std::ios::beg);
    std::string str;
    str.resize(static_cast<std::size_t>(file_size));
    ifs.read(&str[0], file_size);
    ifs.close();

    return parse_json_array(str);
}
}  // namespace printemps::utility::json
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

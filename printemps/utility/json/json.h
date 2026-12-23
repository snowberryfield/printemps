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
inline void serialize_json_object(std::ostream& os, const JSONObject& a_JSON,
                                  const int a_INDENT_LEVEL);

inline void serialize_json_array(std::ostream& os, const JSONArray& a_ARRAY,
                                 const int a_INDENT_LEVEL);

/*****************************************************************************/
inline void write_escaped_json_string(std::ostream&      a_output_stream,
                                      const std::string& a_VALUE) {
    static constexpr char HEXADECIMAL_DIGITS[] = "0123456789abcdef";
    a_output_stream << '\"';
    for (const unsigned char CHARACTER : a_VALUE) {
        switch (CHARACTER) {
            case '\"':
                a_output_stream << "\\\"";
                break;
            case '\\':
                a_output_stream << "\\\\";
                break;
            case '\b':
                a_output_stream << "\\b";
                break;
            case '\f':
                a_output_stream << "\\f";
                break;
            case '\n':
                a_output_stream << "\\n";
                break;
            case '\r':
                a_output_stream << "\\r";
                break;
            case '\t':
                a_output_stream << "\\t";
                break;
            default:
                if (CHARACTER < 0x20) {
                    a_output_stream
                        << "\\u00"
                        << HEXADECIMAL_DIGITS[(CHARACTER >> 4) & 0x0F]
                        << HEXADECIMAL_DIGITS[CHARACTER & 0x0F];
                } else {
                    a_output_stream << static_cast<char>(CHARACTER);
                }
                break;
        }
    }
    a_output_stream << '\"';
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
    } else if (a_ANY.type() == typeid(JSONObject)) {
        const auto& OBJECT = std::any_cast<const JSONObject&>(a_ANY);
        serialize_json_object(os, OBJECT, a_INDENT_LEVEL);
    } else if (a_ANY.type() == typeid(JSONArray)) {
        const auto& ARRAY = std::any_cast<const JSONArray&>(a_ANY);
        serialize_json_array(os, ARRAY, a_INDENT_LEVEL);
    } else {
        os << "null";
    }
}

/*****************************************************************************/
inline void serialize_json_object(std::ostream& os, const JSONObject& a_JSON,
                                  const int a_INDENT_LEVEL) {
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
inline void serialize_json_array(std::ostream& os, const JSONArray& a_ARRAY,
                                 const int a_INDENT_LEVEL) {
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
inline std::ostream& operator<<(std::ostream& os, const JSONObject& a_JSON) {
    serialize_json_object(os, a_JSON, a_JSON.indent_level);
    return os;
}

/*****************************************************************************/
inline std::ostream& operator<<(std::ostream& os, const JSONArray& a_ARRAY) {
    serialize_json_array(os, a_ARRAY, a_ARRAY.indent_level);
    return os;
}

/*****************************************************************************/
inline JSONObject parse_json_object(const std::string& a_ARG) {
    JSONParser parser(a_ARG.data(), a_ARG.data() + a_ARG.size());
    std::any   value = parser.parse_value();
    if (value.type() == typeid(JSONObject)) {
        return std::any_cast<JSONObject>(value);
    }
    throw std::runtime_error("Specified JSON is not an object.");
}

/*****************************************************************************/
inline JSONArray parse_json_array(const std::string& a_ARG) {
    JSONParser parser(a_ARG.data(), a_ARG.data() + a_ARG.size());
    std::any   value = parser.parse_value();
    if (value.type() == typeid(JSONArray)) {
        return std::any_cast<JSONArray>(value);
    }
    throw std::runtime_error("Specified JSON is not an array.");
}

/*****************************************************************************/
inline void write_json_object(const JSONObject&  a_OBJECT,
                              const std::string& a_FILE_NAME) {
    std::ofstream output_file_stream(a_FILE_NAME);
    serialize_json_object(output_file_stream, a_OBJECT, a_OBJECT.indent_level);
    output_file_stream.close();
}

/*****************************************************************************/
inline void write_json_array(const JSONArray&   a_ARRAY,
                             const std::string& a_FILE_NAME) {
    std::ofstream output_file_stream(a_FILE_NAME);
    serialize_json_array(output_file_stream, a_ARRAY, a_ARRAY.indent_level);
    output_file_stream.close();
}

/*****************************************************************************/
inline JSONObject read_json_object(const std::string& a_FILE_NAME) {
    std::ifstream input_file_stream(a_FILE_NAME,
                                    std::ios::binary | std::ios::ate);
    if (!input_file_stream.is_open()) {
        throw std::runtime_error("Cannot open the specified file: " +
                                 a_FILE_NAME);
    }
    const auto FILE_SIZE = input_file_stream.tellg();
    input_file_stream.seekg(0, std::ios::beg);
    std::string str;
    str.resize(static_cast<std::size_t>(FILE_SIZE));
    input_file_stream.read(&str[0], FILE_SIZE);
    input_file_stream.close();

    return parse_json_object(str);
}

/*****************************************************************************/
inline JSONArray read_json_array(const std::string& a_FILE_NAME) {
    std::ifstream input_file_stream(a_FILE_NAME,
                                    std::ios::binary | std::ios::ate);
    if (!input_file_stream.is_open()) {
        throw std::runtime_error("Cannot open the specified file: " +
                                 a_FILE_NAME);
    }
    const auto FILE_SIZE = input_file_stream.tellg();
    input_file_stream.seekg(0, std::ios::beg);
    std::string str;
    str.resize(static_cast<std::size_t>(FILE_SIZE));
    input_file_stream.read(&str[0], FILE_SIZE);
    input_file_stream.close();

    return parse_json_array(str);
}
}  // namespace printemps::utility::json
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

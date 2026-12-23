/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_JSON_JSON_PARSER_H__
#define PRINTEMPS_UTILITY_JSON_JSON_PARSER_H__

#include "json_object.h"
#include "json_array.h"

namespace printemps::utility::json {
/*****************************************************************************/
class JSONParser {
   public:
    static constexpr int MAX_RECURSION_DEPTH = 256;

   private:
    const char* m_current_position;
    const char* m_end_position;
    int         m_depth;

    struct DepthGuard {
        int& depth;

        /*********************************************************************/
        explicit DepthGuard(int& a_depth) : depth(a_depth) {
            if (++depth > MAX_RECURSION_DEPTH) {
                throw std::runtime_error(
                    "JSON parser error: Maximum nesting depth exceeded");
            }
        }

        /*********************************************************************/
        ~DepthGuard(void) {
            --depth;
        }
    };

    /*************************************************************************/
    inline void skip_whitespace(void) noexcept {
        auto&       current_position = this->m_current_position;
        const auto& end_position     = this->m_end_position;
        while (current_position < end_position &&
               (static_cast<unsigned char>(*current_position) <= ' ')) {
            current_position++;
        }
    }

    /*************************************************************************/
    inline std::string parse_string(void) {
        auto&       current_position = this->m_current_position;
        const auto& end_position     = this->m_end_position;

        current_position++;  // skip opening '"'
        const char* start_position = current_position;
        bool        has_escapes    = false;
        while (current_position < end_position && *current_position != '\"') {
            if (*current_position == '\\') {
                has_escapes = true;
                current_position++;
                if (current_position < end_position) {
                    current_position++;
                }
            } else {
                current_position++;
            }
        }
        if (current_position >= end_position) {
            throw std::runtime_error("JSON parser error: Unterminated string");
        }
        const char* token_end_position = current_position;
        current_position++;  // skip closing '"'

        if (!has_escapes) {
            return std::string(start_position,
                               token_end_position - start_position);
        }

        std::string result;
        result.reserve(token_end_position - start_position);
        for (const char* p = start_position; p < token_end_position; p++) {
            if (*p == '\\' && p + 1 < token_end_position) {
                p++;
                switch (*p) {
                    case '\"':
                        result += '\"';
                        break;
                    case '\\':
                        result += '\\';
                        break;
                    case '/':
                        result += '/';
                        break;
                    case 'b':
                        result += '\b';
                        break;
                    case 'f':
                        result += '\f';
                        break;
                    case 'n':
                        result += '\n';
                        break;
                    case 'r':
                        result += '\r';
                        break;
                    case 't':
                        result += '\t';
                        break;
                    default:
                        result += *p;
                        break;
                }
            } else {
                result += *p;
            }
        }
        return result;
    }

    /*************************************************************************/
    inline std::any parse_number(void) {
        auto&       current_position = this->m_current_position;
        const auto& end_position     = this->m_end_position;

        const char* start_position = current_position;
        bool        is_float       = false;
        if (*current_position == '-' || *current_position == '+') {
            current_position++;
        }
        while (current_position < end_position &&
               ((*current_position >= '0' && *current_position <= '9') ||
                *current_position == '.' || *current_position == 'e' ||
                *current_position == 'E' || *current_position == '+' ||
                *current_position == '-')) {
            if (*current_position == '.' || *current_position == 'e' ||
                *current_position == 'E') {
                is_float = true;
            }
            current_position++;
        }

        if (!is_float) {
            long long val = 0;
            auto [p, ec] =
                std::from_chars(start_position, current_position, val);
            if (ec == std::errc() && p == current_position) {
                if (val >= std::numeric_limits<int>::min() &&
                    val <= std::numeric_limits<int>::max()) {
                    return static_cast<int>(val);
                } else {
                    return val;
                }
            }
        }

        const std::size_t LENGTH =
            static_cast<std::size_t>(current_position - start_position);
        char        stack_buffer[64];
        const char* buffer_begin = nullptr;
        std::string heap_buffer;
        if (LENGTH < sizeof(stack_buffer)) {
            std::memcpy(stack_buffer, start_position, LENGTH);
            stack_buffer[LENGTH] = '\0';
            buffer_begin         = stack_buffer;
        } else {
            heap_buffer.assign(start_position, LENGTH);
            buffer_begin = heap_buffer.c_str();
        }

        char*  end_ptr      = nullptr;
        double double_value = std::strtod(buffer_begin, &end_ptr);
        if (end_ptr != buffer_begin + LENGTH || end_ptr == buffer_begin ||
            !std::isfinite(double_value)) {
            throw std::runtime_error("JSON parser error: Invalid number");
        }
        return double_value;
    }

   public:
    /*************************************************************************/
    JSONParser(const char* a_start_position, const char* a_end_position)
        : m_current_position(a_start_position),
          m_end_position(a_end_position),
          m_depth(0) {
        if (m_end_position - m_current_position >= 3 &&
            static_cast<unsigned char>(m_current_position[0]) == 0xEF &&
            static_cast<unsigned char>(m_current_position[1]) == 0xBB &&
            static_cast<unsigned char>(m_current_position[2]) == 0xBF) {
            m_current_position += 3;
        }
    }

    /*************************************************************************/
    inline std::any parse_value(void) {
        this->skip_whitespace();
        auto&       current_position = this->m_current_position;
        const auto& end_position     = this->m_end_position;

        if (current_position >= end_position) {
            throw std::runtime_error(
                "JSON parser error: Unexpected end of input");
        }
        const char c = *current_position;
        if (c == '{') {
            return this->parse_object();
        } else if (c == '[') {
            return this->parse_array();
        } else if (c == '\"') {
            return this->parse_string();
        } else if (c == 't') {
            if (current_position + 4 <= end_position &&
                std::strncmp(current_position, "true", 4) == 0) {
                current_position += 4;
                return true;
            }
            throw std::runtime_error("JSON parser error: Expected 'true'");
        } else if (c == 'f') {
            if (current_position + 5 <= end_position &&
                std::strncmp(current_position, "false", 5) == 0) {
                current_position += 5;
                return false;
            }
            throw std::runtime_error("JSON parser error: Expected 'false'");
        } else if (c == 'n') {
            if (current_position + 4 <= end_position &&
                std::strncmp(current_position, "null", 4) == 0) {
                current_position += 4;
                return nullptr;
            }
            throw std::runtime_error("JSON parser error: Expected 'null'");
        } else if (c == '-' || c == '+' || (c >= '0' && c <= '9')) {
            return this->parse_number();
        } else {
            const unsigned char BYTE_VALUE = static_cast<unsigned char>(c);
            if (BYTE_VALUE >= 0x20 && BYTE_VALUE < 0x7F) {
                throw std::runtime_error(
                    std::string("JSON parser error: Unexpected character '") +
                    c + "'");
            }
            static constexpr char HEXADECIMAL_DIGITS[] = "0123456789abcdef";
            std::string           hexadecimal          = "0x";
            hexadecimal += HEXADECIMAL_DIGITS[(BYTE_VALUE >> 4) & 0x0F];
            hexadecimal += HEXADECIMAL_DIGITS[BYTE_VALUE & 0x0F];
            throw std::runtime_error("JSON parser error: Unexpected byte " +
                                     hexadecimal);
        }
    }

    /*************************************************************************/
    inline JSONObject parse_object(void) {
        DepthGuard  depth_guard(this->m_depth);
        auto&       current_position = this->m_current_position;
        const auto& end_position     = this->m_end_position;

        current_position++;  // skip '{'
        JSONObject object;
        this->skip_whitespace();
        if (current_position < end_position && *current_position == '}') {
            current_position++;
            return object;
        }

        bool closed = false;
        while (current_position < end_position) {
            this->skip_whitespace();
            if (current_position >= end_position || *current_position != '\"') {
                throw std::runtime_error(
                    "JSON parser error: Expected string key");
            }
            std::string key = this->parse_string();
            this->skip_whitespace();
            if (current_position >= end_position || *current_position != ':') {
                throw std::runtime_error("JSON parser error: Expected ':'");
            }
            current_position++;  // skip ':'
            std::any value = this->parse_value();
            object.emplace_back(std::move(key), std::move(value));

            this->skip_whitespace();
            if (current_position < end_position && *current_position == ',') {
                current_position++;  // skip ','
                continue;
            } else if (current_position < end_position &&
                       *current_position == '}') {
                current_position++;  // skip '}'
                closed = true;
                break;
            } else {
                throw std::runtime_error(
                    "JSON parser error: Expected ',' or '}'");
            }
        }
        if (!closed) {
            throw std::runtime_error("JSON parser error: Unterminated object");
        }
        return object;
    }

    /*************************************************************************/
    inline JSONArray parse_array(void) {
        DepthGuard  depth_guard(this->m_depth);
        auto&       current_position = this->m_current_position;
        const auto& end_position     = this->m_end_position;

        current_position++;  // skip '['
        JSONArray array;
        this->skip_whitespace();
        if (current_position < end_position && *current_position == ']') {
            current_position++;
            return array;
        }

        bool closed = false;
        while (current_position < end_position) {
            std::any value = this->parse_value();
            array.emplace_back(std::move(value));

            this->skip_whitespace();
            if (current_position < end_position && *current_position == ',') {
                current_position++;  // skip ','
                continue;
            } else if (current_position < end_position &&
                       *current_position == ']') {
                current_position++;  // skip ']'
                closed = true;
                break;
            } else {
                throw std::runtime_error(
                    "JSON parser error: Expected ',' or ']'");
            }
        }
        if (!closed) {
            throw std::runtime_error("JSON parser error: Unterminated array");
        }
        return array;
    }
};
}  // namespace printemps::utility::json
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

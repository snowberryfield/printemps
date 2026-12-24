/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_STRING_UTILITY_H__
#define PRINTEMPS_UTILITY_STRING_UTILITY_H__

namespace printemps::utility {
/******************************************************************************/
inline std::string trim(const std::string& a_ORIGINAL) {
    int start_position = 0;
    int end_position   = a_ORIGINAL.size() - 1;

    int size = a_ORIGINAL.size();
    for (int i_pos = 0; i_pos < size; i_pos++) {
        if (a_ORIGINAL[i_pos] == ' ') {
            start_position++;
        } else {
            break;
        }
    }

    for (int i_pos = 0; i_pos < size; i_pos++) {
        if (a_ORIGINAL[a_ORIGINAL.size() - 1 - i_pos] == ' ') {
            end_position--;
        } else {
            break;
        }
    }

    if (end_position >= start_position) {
        return a_ORIGINAL.substr(start_position,
                                 end_position - start_position + 1);
    } else {
        return "";
    }
}

/******************************************************************************/
inline bool has_space(const std::string& a_ORIGINAL) {
    for (std::string::const_iterator it = a_ORIGINAL.begin();
         it != a_ORIGINAL.end(); ++it) {
        if (*it == ' ') {
            return true;
        }
    }
    return false;
}

/******************************************************************************/
inline std::string delete_space(const std::string& a_ORIGINAL) {
    std::string result;
    for (std::string::const_iterator it = a_ORIGINAL.begin();
         it != a_ORIGINAL.end(); ++it) {
        if (*it != ' ') {
            result += *it;
        }
    }
    return result;
}

/******************************************************************************/
template <class T_Value>
inline std::string to_string(const T_Value      a_VALUE,
                             const std::string& a_FORMAT) {
    char result[256];
    std::snprintf(result, sizeof(result), a_FORMAT.c_str(), a_VALUE);
    return std::string(result);
}

/******************************************************************************/
inline std::string int_format(const int64_t a_VALUE, const int a_WIDTH = 5) {
    const std::string RAW_STR = std::to_string(a_VALUE);
    if (static_cast<int>(RAW_STR.size()) <= a_WIDTH) {
        if (static_cast<int>(RAW_STR.size()) < a_WIDTH) {
            return std::string(a_WIDTH - RAW_STR.size(), ' ') + RAW_STR;
        }
        return RAW_STR;
    }

    if (a_WIDTH >= 2) {
        const std::string K_STR = std::to_string(a_VALUE / 1000) + "k";
        if (static_cast<int>(K_STR.size()) <= a_WIDTH) {
            if (static_cast<int>(K_STR.size()) < a_WIDTH) {
                return std::string(a_WIDTH - K_STR.size(), ' ') + K_STR;
            }
            return K_STR;
        }
    }

    if (a_WIDTH >= 2) {
        const std::string M_STR = std::to_string(a_VALUE / 1000000) + "M";
        if (static_cast<int>(M_STR.size()) <= a_WIDTH) {
            if (static_cast<int>(M_STR.size()) < a_WIDTH) {
                return std::string(a_WIDTH - M_STR.size(), ' ') + M_STR;
            }
            return M_STR;
        }
    }

    return RAW_STR;
}

/******************************************************************************/
inline std::string to_true_or_false(const bool a_VALUE) {
    return a_VALUE != 0 ? "True" : "False";
}

/******************************************************************************/
inline std::string format_error_location(const std::string& a_FILE_NAME,
                                         const int          a_LINE,
                                         const std::string& a_FUNCTION_NAME,
                                         const std::string& a_MESSAGE) {
    std::stringstream string_stream;
    string_stream << a_FILE_NAME << ", line " << a_LINE << ", function "
                  << a_FUNCTION_NAME << ": " << a_MESSAGE;
    return string_stream.str();
}

/******************************************************************************/
inline std::string delete_crlf(const std::string& a_ORIGINAL) {
    const char  CR = '\r';
    const char  LF = '\n';
    std::string result;
    for (std::string::const_iterator it = a_ORIGINAL.begin();
         it != a_ORIGINAL.end(); ++it) {
        if (*it != CR && *it != LF) {
            result += *it;
        }
    }
    return result;
}

/*****************************************************************************/
inline std::string indent_spaces(const int a_INDENT_LEVEL) {
    std::string indent_width  = "    ";
    std::string indent_spaces = "";
    for (int i = 0; i < a_INDENT_LEVEL; i++) {
        indent_spaces += indent_width;
    }
    return indent_spaces;
}

/*****************************************************************************/
inline std::string remove_extension(const std::string& a_ORIGINAL) {
    auto position = a_ORIGINAL.find_last_of(".");
    return a_ORIGINAL.substr(0, position);
}

/*****************************************************************************/
inline std::string extract_extension(const std::string& a_ORIGINAL) {
    auto position = a_ORIGINAL.find_last_of('.');
    if (position == std::string::npos || position == a_ORIGINAL.size() - 1) {
        return "";
    }
    return a_ORIGINAL.substr(position + 1);
}

/*****************************************************************************/
inline std::string remove_path(const std::string& a_ORIGINAL) {
    auto position = a_ORIGINAL.find_last_of("/\\");
    return a_ORIGINAL.substr(position + 1);
}

/*****************************************************************************/
inline std::string base_name(const std::string& a_ORIGINAL) {
    return remove_path(remove_extension(a_ORIGINAL));
}

/*****************************************************************************/
inline std::string bold(const std::string& a_ORIGINAL) {
    if (is_styling_enabled()) {
        return "\x1b[1m" + a_ORIGINAL + "\x1b[0m";
    }
    return a_ORIGINAL;
}

/*****************************************************************************/
inline bool is_space_or_tab(unsigned char c) noexcept {
    constexpr uint64_t MASK = (1ull << ' ') | (1ull << '\t');
    return c < 64 && (MASK & (1ull << c));
}

/*****************************************************************************/
inline void split_items(const std::string_view&        a_LINE_SV,
                        std::vector<std::string_view>* a_items_ptr) noexcept {
    a_items_ptr->clear();

    const char*       DATA   = a_LINE_SV.data();
    const std::size_t LENGTH = a_LINE_SV.size();
    std::size_t       start  = 0;
    std::size_t       end    = 0;

    while (start < LENGTH) {
        while (
            start < LENGTH &&  //
            utility::is_space_or_tab(static_cast<unsigned char>(DATA[start]))) {
            start++;
        }
        if (start >= LENGTH) {
            break;
        }

        end = start;
        while (
            end < LENGTH &&  //
            !utility::is_space_or_tab(static_cast<unsigned char>(DATA[end]))) {
            end++;
        }

        a_items_ptr->emplace_back(DATA + start, end - start);
        start = end;
    }
}

/******************************************************************************/
template <typename T>
inline std::string to_uppercase(const T& a_STRING_LIKE) {
    static_assert(
        std::is_same_v<T, std::string> || std::is_same_v<T, std::string_view>,
        "T must be std::string or std::string_view");

    std::string result(a_STRING_LIKE);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return std::toupper(c); });
    return result;
}

/******************************************************************************/
template <typename T>
inline std::string to_lowercase(const T& a_STRING_LIKE) {
    static_assert(
        std::is_same_v<T, std::string> || std::is_same_v<T, std::string_view>,
        "T must be std::string or std::string_view");

    std::string result(a_STRING_LIKE);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return result;
}
}  // namespace printemps::utility

/******************************************************************************/
// END
/******************************************************************************/
#endif

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MIP_MIP_UTILITY_H__
#define PRINTEMPS_MIP_MIP_UTILITY_H__

namespace printemps::mip {
/*****************************************************************************/
inline double parse_double(const std::string_view &a_VALUE_SV,
                           const std::string      &a_FORMAT_NAME) {
    switch (a_VALUE_SV.size()) {
        case 1: {
            if (a_VALUE_SV[0] == '1') {
                return 1.0;
            } else if (a_VALUE_SV[0] == '0') {
                return 0.0;
            }
            break;
        }
        case 2: {
            if (a_VALUE_SV[0] == '-' && a_VALUE_SV[1] == '1') {
                return -1.0;
            }
            break;
        }
        default: {
            break;
        }
    }

    /**
     * std::strtod requires a null-terminated string. Since string_view may
     * point into a larger buffer without null termination right at the end,
     * copy into a small stack buffer when short or std::string otherwise.
     */
    char        stack_buffer[64];
    const char *begin = nullptr;
    std::string heap_buffer;
    if (a_VALUE_SV.size() < sizeof(stack_buffer)) {
        std::memcpy(stack_buffer, a_VALUE_SV.data(), a_VALUE_SV.size());
        stack_buffer[a_VALUE_SV.size()] = '\0';
        begin                           = stack_buffer;
    } else {
        heap_buffer.assign(a_VALUE_SV.data(), a_VALUE_SV.size());
        begin = heap_buffer.c_str();
    }

    char  *end   = nullptr;
    double value = std::strtod(begin, &end);

    if (end == begin + a_VALUE_SV.size() && end != begin &&
        std::isfinite(value)) {
        return value;
    }

    throw std::runtime_error(utility::format_error_location(
        __FILE__, __LINE__, __func__,
        "The " + a_FORMAT_NAME +
            " file has something wrong in a numeric value: " +
            std::string(a_VALUE_SV)));
}

/*****************************************************************************/
inline std::string read_file_to_string(const std::string &a_FILE_NAME,
                                       const std::string &a_FORMAT_NAME) {
    std::ifstream ifs(a_FILE_NAME, std::ios::binary | std::ios::in);
    if (!ifs) {
        throw std::runtime_error(utility::format_error_location(
            __FILE__, __LINE__, __func__,
            "Cannot open the specified " + a_FORMAT_NAME +
                " file: " + a_FILE_NAME));
    }

    ifs.seekg(0, std::ios::end);
    const std::streamsize FILE_SIZE = ifs.tellg();
    ifs.seekg(0, std::ios::beg);

    std::string buffer(static_cast<std::size_t>(FILE_SIZE), '\0');
    if (FILE_SIZE > 0 && !ifs.read(buffer.data(), FILE_SIZE)) {
        throw std::runtime_error(utility::format_error_location(
            __FILE__, __LINE__, __func__,
            "Failed to read the " + a_FORMAT_NAME + " file into buffer."));
    }
    ifs.close();
    return buffer;
}

/*****************************************************************************/
inline std::string format_number(const double a_VALUE) {
    if (std::fabs(a_VALUE) < constant::EPSILON_10) {
        return "0";
    }
    const double ROUNDED = std::round(a_VALUE);
    if (std::fabs(a_VALUE - ROUNDED) < constant::EPSILON_10 &&
        std::fabs(ROUNDED) < 1e15) {
        return std::to_string(static_cast<long long>(ROUNDED));
    }
    std::ostringstream oss;
    oss << std::setprecision(15) << a_VALUE;
    return oss.str();
}
}  // namespace printemps::mip
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

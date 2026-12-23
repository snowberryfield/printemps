/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_HELPER_AUXILIARY_FILE_READER_H__
#define PRINTEMPS_HELPER_AUXILIARY_FILE_READER_H__

namespace printemps::helper {
/*****************************************************************************/
inline std::vector<std::vector<std::string>> read_tokenized_lines(
    const std::string& a_FILE_NAME) {
    std::ifstream input_stream(a_FILE_NAME.c_str());
    if (input_stream.fail()) {
        throw std::runtime_error(utility::format_error_location(
            __FILE__, __LINE__, __func__,
            "Cannot open the specified file: " + a_FILE_NAME));
    }

    std::vector<std::vector<std::string>> tokenized_lines;
    std::string                           buffer;
    std::string                           item;
    while (std::getline(input_stream, buffer)) {
        std::stringstream        stream(buffer);
        std::vector<std::string> items;
        while (stream >> item) {
            items.push_back(item);
        }
        tokenized_lines.push_back(std::move(items));
    }
    return tokenized_lines;
}

/*****************************************************************************/
inline std::unordered_map<std::string, int> read_names_and_values(
    const std::string& a_FILE_NAME) {
    std::unordered_map<std::string, int> names_and_values;
    const auto TOKENIZED_LINES = read_tokenized_lines(a_FILE_NAME);

    for (const auto& items : TOKENIZED_LINES) {
        if (items.size() < 2) {
            continue;
        }
        names_and_values[items[0]] =
            static_cast<int>(floor(0.5 + atof(items[1].c_str())));
    }

    return names_and_values;
}

/*****************************************************************************/
inline std::unordered_set<std::string> read_names(
    const std::string& a_FILE_NAME) {
    std::unordered_set<std::string> names;
    const auto TOKENIZED_LINES = read_tokenized_lines(a_FILE_NAME);

    for (const auto& items : TOKENIZED_LINES) {
        if (items.empty()) {
            continue;
        }
        names.insert(items[0]);
    }

    return names;
}

/*****************************************************************************/
inline std::vector<std::pair<std::string, std::string>> read_name_pairs(
    const std::string& a_FILE_NAME) {
    std::vector<std::pair<std::string, std::string>> name_pairs;
    const auto TOKENIZED_LINES = read_tokenized_lines(a_FILE_NAME);

    for (const auto& items : TOKENIZED_LINES) {
        if (items.size() < 2) {
            continue;
        }
        name_pairs.emplace_back(items[0], items[1]);
    }

    return name_pairs;
}
}  // namespace printemps::helper
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

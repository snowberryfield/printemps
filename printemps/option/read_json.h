/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_READ_JSON_H__
#define PRINTEMPS_OPTION_READ_JSON_H__

namespace printemps::option {
/*****************************************************************************/
template <class T>
inline const auto &get_enum_map(void) {
    if constexpr (  //
        std::is_same_v<T, tabu_search_restart_mode::TabuSearchRestartMode>) {
        return tabu_search_restart_mode::TabuSearchRestartModeMap;
    } else if constexpr (  //
        std::is_same_v<T, chain_move_reduce_mode::ChainMoveReduceMode>) {
        return chain_move_reduce_mode::ChainMoveReduceModeMap;
    } else if constexpr (  //
        std::is_same_v<T, selection_mode::SelectionMode>) {
        return selection_mode::SelectionModeMap;
    } else if constexpr (  //
        std::is_same_v<
            T, improvability_screening_mode::ImprovabilityScreeningMode>) {
        return improvability_screening_mode::ImprovabilityScreeningModeMap;
    } else if constexpr (  //
        std::is_same_v<T, verbose::Verbose>) {
        return verbose::VerboseMap;
    } else if constexpr (  //
        std::is_same_v<T, tabu_mode::TabuMode>) {
        return tabu_mode::TabuModeMap;
    } else if constexpr (  //
        std::is_same_v<T, cdcl_restart_mode::CDCLRestartMode>) {
        return cdcl_restart_mode::CDCLRestartModeMap;
    } else if constexpr (  //
        std::is_same_v<T, algorithm_type::AlgorithmType>) {
        return algorithm_type::AlgorithmTypeMap;
    } else if constexpr (  //
        std::is_same_v<T, pdlp_target::PDLPTarget>) {
        return pdlp_target::PDLPTargetMap;
    }
}

/*****************************************************************************/
template <class T>
inline T parse_enum_value(const std::string &a_NAME,
                          const std::string &a_VALUE) {
    const auto &ENUM_MAP = get_enum_map<T>();
    const auto  ITERATOR = ENUM_MAP.find(a_VALUE);
    if (ITERATOR != ENUM_MAP.end()) {
        return ITERATOR->second;
    }

    std::vector<std::string> valid_names;
    valid_names.reserve(ENUM_MAP.size());
    for (const auto &entry : ENUM_MAP) {
        valid_names.push_back(entry.first);
    }
    std::sort(valid_names.begin(), valid_names.end());

    std::string valid_list;
    for (std::size_t i = 0; i < valid_names.size(); i++) {
        if (i > 0) {
            valid_list += ", ";
        }
        valid_list += valid_names[i];
    }

    throw std::runtime_error(utility::format_error_location(
        __FILE__, __LINE__, __func__,
        "Invalid value '" + a_VALUE + "' for option '" + a_NAME +
            "'. Valid values are: " + valid_list + "."));
}

/*****************************************************************************/
template <class T>
inline bool read_json(T *a_parameter_ptr, const std::string &a_NAME,
                      const utility::json::JSONObject &a_JSON) {
    if (!a_JSON.find(a_NAME)) {
        return false;
    }

    if constexpr (std::is_same_v<T, double>) {
        if (a_JSON.at(a_NAME).type() == typeid(int)) {
            *a_parameter_ptr = a_JSON.get<int>(a_NAME);
        } else {
            *a_parameter_ptr = a_JSON.get<double>(a_NAME);
        }
        return true;
    } else if constexpr (std::is_same_v<T, int64_t>) {
        if (a_JSON.at(a_NAME).type() == typeid(int)) {
            *a_parameter_ptr = a_JSON.get<int>(a_NAME);
        } else if (a_JSON.at(a_NAME).type() == typeid(int64_t)) {
            *a_parameter_ptr = a_JSON.get<int64_t>(a_NAME);
        } else {
            *a_parameter_ptr = static_cast<int64_t>(a_JSON.get<double>(a_NAME));
        }
        return true;
    } else if constexpr (std::is_enum_v<T>) {
        if (a_JSON.at(a_NAME).type() == typeid(int)) {
            *a_parameter_ptr = static_cast<T>(a_JSON.get<int>(a_NAME));
            return true;
        }

        if (a_JSON.at(a_NAME).type() == typeid(std::string)) {
            *a_parameter_ptr =
                parse_enum_value<T>(a_NAME, a_JSON.get<std::string>(a_NAME));
            return true;
        }

        return false;
    } else {
        *a_parameter_ptr = a_JSON.get<T>(a_NAME);
        return true;
    }
}

/*****************************************************************************/
template <class T>
inline bool read_json(std::vector<T>                  *a_parameter_ptr,
                      const std::string               &a_NAME,
                      const utility::json::JSONObject &a_JSON) {
    if (!a_JSON.find(a_NAME)) {
        return false;
    }

    const auto &ARRAY =
        std::any_cast<const utility::json::JSONArray &>(a_JSON.at(a_NAME));
    std::vector<T> result;
    result.reserve(ARRAY.body.size());

    for (std::size_t i = 0; i < ARRAY.body.size(); i++) {
        const auto &ELEMENT = ARRAY.body[i];
        if constexpr (std::is_enum_v<T>) {
            if (ELEMENT.type() == typeid(int)) {
                result.push_back(static_cast<T>(std::any_cast<int>(ELEMENT)));
            } else if (ELEMENT.type() == typeid(std::string)) {
                result.push_back(parse_enum_value<T>(
                    a_NAME, std::any_cast<std::string>(ELEMENT)));
            } else {
                throw std::runtime_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "Unsupported array element type for '" + a_NAME + "'."));
            }
        } else {
            result.push_back(ARRAY.get<T>(i));
        }
    }

    *a_parameter_ptr = std::move(result);
    return true;
}

/*****************************************************************************/
template <class T_Value>
inline bool read_json(utility::ConstrainedValue<T_Value> *a_parameter_ptr,
                      const std::string                  &a_NAME,
                      const utility::json::JSONObject    &a_JSON) {
    T_Value value{};
    if (!read_json(&value, a_NAME, a_JSON)) {
        return false;
    }
    *a_parameter_ptr = value;
    return true;
}

/*****************************************************************************/
template <class T_Value>
inline bool read_json(utility::ConstrainedValue<T_Value> *a_parameter_ptr,
                      const utility::json::JSONObject    &a_JSON) {
    return read_json(a_parameter_ptr, a_parameter_ptr->name(), a_JSON);
}

}  // namespace printemps::option
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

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
    }
}

/*****************************************************************************/
template <class T>
inline bool read_json(T *a_parameter, const std::string &a_NAME,
                      const utility::json::JsonObject &a_JSON) {
    if (!a_JSON.find(a_NAME)) {
        return false;
    }

    if constexpr (std::is_same_v<T, double>) {
        if (a_JSON.at(a_NAME).type() == typeid(int)) {
            *a_parameter = a_JSON.get<int>(a_NAME);
        } else {
            *a_parameter = a_JSON.get<double>(a_NAME);
        }
        return true;
    } else if constexpr (std::is_same_v<T, int64_t>) {
        if (a_JSON.at(a_NAME).type() == typeid(int)) {
            *a_parameter = a_JSON.get<int>(a_NAME);
        } else if (a_JSON.at(a_NAME).type() == typeid(int64_t)) {
            *a_parameter = a_JSON.get<int64_t>(a_NAME);
        } else {
            *a_parameter = static_cast<int64_t>(a_JSON.get<double>(a_NAME));
        }
        return true;
    } else if constexpr (std::is_enum_v<T>) {
        if (a_JSON.at(a_NAME).type() == typeid(int)) {
            *a_parameter = static_cast<T>(a_JSON.get<int>(a_NAME));
            return true;
        }

        if (a_JSON.at(a_NAME).type() == typeid(std::string)) {
            *a_parameter =
                get_enum_map<T>().at(a_JSON.get<std::string>(a_NAME));
            return true;
        }

        return false;
    } else {
        *a_parameter = a_JSON.get<T>(a_NAME);
        return true;
    }
}

}  // namespace printemps::option
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

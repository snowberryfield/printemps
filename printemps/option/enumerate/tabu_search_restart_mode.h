/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_ENUMERATE_TABU_SEARCH_RESTART_MODE_H__
#define PRINTEMPS_OPTION_ENUMERATE_TABU_SEARCH_RESTART_MODE_H__

namespace printemps::option::tabu_search_restart_mode {
/*****************************************************************************/
enum TabuSearchRestartMode : int {  //
    Simple,
    Smart
};

/*****************************************************************************/
inline const std::unordered_map<std::string, TabuSearchRestartMode>
    TabuSearchRestartModeMap = {{"Simple", TabuSearchRestartMode::Simple},  //
                                {"Smart", TabuSearchRestartMode::Smart}};

/*****************************************************************************/
inline const std::unordered_map<TabuSearchRestartMode, std::string>
    TabuSearchRestartModeInverseMap = {
        {TabuSearchRestartMode::Simple, "Simple"},  //
        {TabuSearchRestartMode::Smart, "Smart"}};

}  // namespace printemps::option::tabu_search_restart_mode

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

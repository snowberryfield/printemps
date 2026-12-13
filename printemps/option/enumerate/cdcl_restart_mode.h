/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_ENUMERATE_CDCL_RESTART_MODE_H__
#define PRINTEMPS_OPTION_ENUMERATE_CDCL_RESTART_MODE_H__

namespace printemps::option::cdcl_restart_mode {
/*****************************************************************************/
enum CDCLRestartMode : int {  //
    Geometric,
    Luby,
    Adaptive
};

/*****************************************************************************/
inline const std::unordered_map<std::string, CDCLRestartMode>
    CDCLRestartModeMap = {{"Geometric", CDCLRestartMode::Geometric},  //
                          {"Luby", CDCLRestartMode::Luby},            //
                          {"Adaptive", CDCLRestartMode::Adaptive}};

/*****************************************************************************/
inline const std::unordered_map<CDCLRestartMode, std::string>
    CDCLRestartModeInverseMap = {{CDCLRestartMode::Geometric, "Geometric"},  //
                                 {CDCLRestartMode::Luby, "Luby"},            //
                                 {CDCLRestartMode::Adaptive, "Adaptive"}};

}  // namespace printemps::option::cdcl_restart_mode

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_PENALTY_COEFFICIENT_UPDATE_MODE_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_PENALTY_COEFFICIENT_UPDATE_MODE_H__

namespace printemps::solver::tabu_search::controller::component {
/*****************************************************************************/
enum class PenaltyCoefficientUpdateMode { Keep, Relax, Tighten, Reset };

/*****************************************************************************/
inline const std::unordered_map<std::string, PenaltyCoefficientUpdateMode>
    PenaltyCoefficientUpdateModeMap = {
        {"Keep", PenaltyCoefficientUpdateMode::Keep},        //
        {"Relax", PenaltyCoefficientUpdateMode::Relax},      //
        {"Tighten", PenaltyCoefficientUpdateMode::Tighten},  //
        {"Reset", PenaltyCoefficientUpdateMode::Reset}       //
};

/*****************************************************************************/
inline const std::unordered_map<PenaltyCoefficientUpdateMode, std::string>
    PenaltyCoefficientUpdateModeInverseMap = {
        {PenaltyCoefficientUpdateMode::Keep, "Keep"},        //
        {PenaltyCoefficientUpdateMode::Relax, "Relax"},      //
        {PenaltyCoefficientUpdateMode::Tighten, "Tighten"},  //
        {PenaltyCoefficientUpdateMode::Reset, "Reset"}       //
};
}  // namespace printemps::solver::tabu_search::controller::component

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

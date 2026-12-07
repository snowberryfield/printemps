/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_ENUMERATE_ALGORITHM_TYPE_H__
#define PRINTEMPS_OPTION_ENUMERATE_ALGORITHM_TYPE_H__

namespace printemps::option::algorithm_type {
/*****************************************************************************/
enum AlgorithmType : int {  //
    PDLP,
    CDCL,
    LagrangeDual,
    LocalSearch,
    TabuSearch
};

/*****************************************************************************/
inline const std::unordered_map<std::string, AlgorithmType> AlgorithmTypeMap = {
    {"PDLP", AlgorithmType::PDLP},                  //
    {"CDCL", AlgorithmType::CDCL},                  //
    {"LagrangeDual", AlgorithmType::LagrangeDual},  //
    {"LocalSearch", AlgorithmType::LocalSearch},    //
    {"TabuSearch", AlgorithmType::TabuSearch}       //
};

/*****************************************************************************/
inline const std::unordered_map<AlgorithmType, std::string>
    AlgorithmTypeInverseMap = {
        {AlgorithmType::PDLP, "PDLP"},                  //
        {AlgorithmType::CDCL, "CDCL"},                  //
        {AlgorithmType::LagrangeDual, "LagrangeDual"},  //
        {AlgorithmType::LocalSearch, "LocalSearch"},    //
        {AlgorithmType::TabuSearch, "TabuSearch"}       //
};

}  // namespace printemps::option::algorithm_type

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

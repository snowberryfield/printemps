/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MODEL_COMPONENT_VARIABLE_TYPE_H__
#define PRINTEMPS_MODEL_COMPONENT_VARIABLE_TYPE_H__

namespace printemps::model_component {
/*****************************************************************************/
enum class VariableType {
    Binary,           //
    Integer,          //
    Selection,        //
    DependentBinary,  //
    DependentInteger  //
};

/*****************************************************************************/
inline const std::unordered_map<std::string, VariableType> VariableTypeMap = {
    {"Binary", VariableType::Binary},
    {"Integer", VariableType::Integer},
    {"Selection", VariableType::Selection},
    {"Dependent Binary", VariableType::DependentBinary},
    {"Dependent Integer", VariableType::DependentInteger},

};

/*****************************************************************************/
inline const std::unordered_map<VariableType, std::string>
    VariableTypeInverseMap = {
        {VariableType::Binary, "Binary"},
        {VariableType::Integer, "Integer"},
        {VariableType::Selection, "Selection"},
        {VariableType::DependentBinary, "Dependent Binary"},
        {VariableType::DependentInteger, "Dependent Integer"},
};

/*****************************************************************************/
inline const std::unordered_map<VariableType, std::string>
    VariableTypeShortInverseMap = {
        {VariableType::Binary, "Binary"},
        {VariableType::Integer, "Int"},
        {VariableType::Selection, "Select"},
        {VariableType::DependentBinary, "DepBin"},
        {VariableType::DependentInteger, "DepInt"},
};

}  // namespace printemps::model_component
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

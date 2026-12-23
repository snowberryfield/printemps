/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_ENUMERATE_VERBOSE_H__
#define PRINTEMPS_OPTION_ENUMERATE_VERBOSE_H__

namespace printemps::option::verbose {
/*****************************************************************************/
enum Verbose : int {  //
    Off,
    Warning,
    Minimal,
    Outer,
    Inner,
    Full,
    Debug
};

/*****************************************************************************/
inline const std::unordered_map<std::string, Verbose> VerboseMap = {
    {"Off", Verbose::Off},          //
    {"Warning", Verbose::Warning},  //
    {"Minimal", Verbose::Minimal},  //
    {"Outer", Verbose::Outer},      //
    {"Inner", Verbose::Inner},      //
    {"Full", Verbose::Full},        //
    {"Debug", Verbose::Debug}       //
};

/*****************************************************************************/
inline const std::unordered_map<Verbose, std::string> VerboseInverseMap = {
    {Verbose::Off, "Off"},          //
    {Verbose::Warning, "Warning"},  //
    {Verbose::Minimal, "Minimal"},  //
    {Verbose::Outer, "Outer"},      //
    {Verbose::Inner, "Inner"},      //
    {Verbose::Full, "Full"},        //
    {Verbose::Debug, "Debug"}};

}  // namespace printemps::option::verbose

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

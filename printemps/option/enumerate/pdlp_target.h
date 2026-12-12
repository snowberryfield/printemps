/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_ENUMERATE_PDLP_TARGET_H__
#define PRINTEMPS_OPTION_ENUMERATE_PDLP_TARGET_H__

namespace printemps::option::pdlp_target {
/*****************************************************************************/
enum PDLPTarget : int {  //
    Binary,
    All
};

/*****************************************************************************/
inline const std::unordered_map<std::string, PDLPTarget> PDLPTargetMap = {
    {"Binary", PDLPTarget::Binary},  //
    {"All", PDLPTarget::All}};

/*****************************************************************************/
inline const std::unordered_map<PDLPTarget, std::string> PDLPTargetInverseMap =
    {{PDLPTarget::Binary, "Binary"},  //
     {PDLPTarget::All, "All"}};

}  // namespace printemps::option::pdlp_target

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

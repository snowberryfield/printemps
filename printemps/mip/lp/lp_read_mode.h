/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MIP_LP_LP_READ_MODE_H__
#define PRINTEMPS_MIP_LP_LP_READ_MODE_H__

namespace printemps::mip::lp {
/*****************************************************************************/
enum class LPReadMode {
    Initial,
    Objective,
    Constraints,
    Bounds,
    Generals,
    Binaries,
    End
};
}  // namespace printemps::mip::lp
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

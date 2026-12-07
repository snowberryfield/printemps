/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MIP_MIP_CONSTRAINT_H__
#define PRINTEMPS_MIP_MIP_CONSTRAINT_H__

#include "mip_constraint_sense.h"

namespace printemps::mip {
/*****************************************************************************/
struct MIPConstraint {
    MIPConstraintSense                  sense;
    std::string                         name;
    std::vector<std::pair<int, double>> sensitivities;
    double                              rhs;

    /*************************************************************************/
    MIPConstraint(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->sense = MIPConstraintSense::Less;
        this->name  = "";
        this->sensitivities.clear();
        this->rhs = 0.0;
    }
};
}  // namespace printemps::mip
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

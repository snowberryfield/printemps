/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MIP_MIP_OBJECTIVE_H__
#define PRINTEMPS_MIP_MIP_OBJECTIVE_H__

namespace printemps::mip {
/*****************************************************************************/
struct MIPObjective {
    bool                                is_minimization;
    std::string                         name;
    std::vector<std::pair<int, double>> sensitivities;
    double                              constant;

    /*************************************************************************/
    MIPObjective(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->is_minimization = true;
        this->name            = "";
        this->sensitivities.clear();
        this->constant = 0.0;
    }
};
}  // namespace printemps::mip
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

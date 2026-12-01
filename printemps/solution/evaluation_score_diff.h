/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLUTION_EVALUATION_SCORE_DIFF_H__
#define PRINTEMPS_SOLUTION_EVALUATION_SCORE_DIFF_H__

#include <cstdint>
#include "../constant/constant.h"

namespace printemps::solution {
/*****************************************************************************/
struct alignas(8) EvaluationScoreDiff {
    static constexpr std::uint8_t FLAG_FEASIBLE               = 1u << 0;
    static constexpr std::uint8_t FLAG_OBJECTIVE_IMPROVABLE   = 1u << 1;
    static constexpr std::uint8_t FLAG_FEASIBILITY_IMPROVABLE = 1u << 2;
    static constexpr std::uint8_t FLAG_IMPROVABLE =
        FLAG_OBJECTIVE_IMPROVABLE | FLAG_FEASIBILITY_IMPROVABLE;

    double       diff_local_augmented_objective  = 0.0;
    double       diff_global_augmented_objective = 0.0;
    std::uint8_t flags                           = 0;

    /*************************************************************************/
    inline bool is_objective_improvable(void) const noexcept {
        return (flags & FLAG_OBJECTIVE_IMPROVABLE) != 0;
    }

    /*************************************************************************/
    inline bool is_feasibility_improvable(void) const noexcept {
        return (flags & FLAG_FEASIBILITY_IMPROVABLE) != 0;
    }

    /*************************************************************************/
    inline bool is_improvable(void) const noexcept {
        return (flags & FLAG_IMPROVABLE) != 0;
    }
};

static_assert(sizeof(EvaluationScoreDiff) == 24,
              "EvaluationScoreDiff must be exactly 24 bytes");

}  // namespace printemps::solution
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

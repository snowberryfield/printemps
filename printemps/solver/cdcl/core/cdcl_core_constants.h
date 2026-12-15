/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_CONSTANTS_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_CONSTANTS_H__

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
struct CDCLCoreConstant {
    static constexpr int UNASSIGNED             = -1;
    static constexpr int UNASSIGNED_LEVEL       = -1;
    static constexpr int UNASSIGNED_TRAIL_INDEX = -1;
    static constexpr int NOT_IN_HEAP            = -1;
    static constexpr int DECISION               = -1;
    static constexpr int NO_VARIABLE            = -1;
    static constexpr int NO_CONSTRAINT          = -1;
    static constexpr int NO_CONFLICT            = -1;
    static constexpr int NO_PHASE               = -1;
    static constexpr int NO_VALUE               = -1;
    static constexpr int MINIMIZATION_SEEN_ID   = -1;

    static constexpr int    CLAUSE_MINIMIZATION_MAX_STEPS          = 50;
    static constexpr int    RANDOM_VARIABLE_SELECTION_MAX_ATTEMPTS = 10;
    static constexpr int    TIME_CHECK_ITERATION_MASK              = 1023;
    static constexpr double ACTIVITY_RESCALE_THRESHOLD             = 1e100;
    static constexpr double ACTIVITY_RESCALE_FACTOR                = 1e-100;
    static constexpr double INITIAL_ACTIVITY_NOISE_EPSILON         = 1e-6;
    static constexpr double RESTART_ADAPTIVE_SLOW_EMA_ALPHA        = 1e-4;
    static constexpr int    SHARED_CLAUSE_MAX_LENGTH               = 8;
    static constexpr size_t SHARED_CLAUSE_BUFFER_CAPACITY          = 4096;
    static constexpr size_t DEFAULT_MAX_CONSTRAINT_NAME_LENGTH     = 20;
    static constexpr size_t TABLE_CONSTRAINT_NAME_LENGTH           = 8;
    static constexpr size_t SUMMARY_TOP_CONFLICT_CONSTRAINTS_COUNT = 5;
};
}  // namespace printemps::solver::cdcl::core
#endif
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_SOLVER_UTILITY_H__
#define PRINTEMPS_SOLVER_SOLVER_UTILITY_H__

namespace printemps::solver {
/*****************************************************************************/
inline void print_total_elapsed_time(const utility::TimeKeeper& a_TIME_KEEPER,
                                     const double               a_TIME_MAX,
                                     const bool a_IS_ENABLED_PRINT) {
    utility::print_info(  //
        " -- Total elapsed time: " +
            utility::to_string(a_TIME_KEEPER.elapsed_time(), "%.3fsec") +
            utility::to_string(a_TIME_MAX, " (Limit: %.3fsec)"),
        a_IS_ENABLED_PRINT);
}

/*****************************************************************************/
inline void print_memory_usage(const bool a_IS_ENABLED_PRINT) {
    utility::print_info(  //
        " -- Memory usage: " +
            utility::to_string(utility::get_current_rss_mb(), "%.3fMB"),
        a_IS_ENABLED_PRINT);
}
}  // namespace printemps::solver

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

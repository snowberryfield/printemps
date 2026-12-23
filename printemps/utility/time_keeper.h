/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/

#ifndef PRINTEMPS_UTILITY_TIME_KEEPER_H__
#define PRINTEMPS_UTILITY_TIME_KEEPER_H__

#include <chrono>

namespace printemps::utility {
/*****************************************************************************/
class TimeKeeper {
   private:
    double m_start_time;
    double m_elapsed_time;
    bool   m_is_started;

   public:
    /*************************************************************************/
    inline static double get_time(void) noexcept {
#ifdef _OPENMP
        return omp_get_wtime();
#else
        return std::chrono::duration<double>(
                   std::chrono::steady_clock::now().time_since_epoch())
            .count();
#endif
    }

    /*************************************************************************/
    TimeKeeper(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void set_start_time(void) {
        m_start_time = this->get_time();
        m_is_started = true;
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_start_time   = 0.0;
        m_elapsed_time = 0.0;
        m_is_started   = false;
    }

    /*************************************************************************/
    inline double clock(void) {
        double now     = this->get_time();
        m_elapsed_time = now - m_start_time;
        return m_elapsed_time;
    }

    /*************************************************************************/
    inline double start_time(void) const {
        return m_start_time;
    }

    /*************************************************************************/
    inline double elapsed_time(void) const {
        if (!m_is_started) {
            return 0.0;
        }
        return this->get_time() - m_start_time;
    }

    /*************************************************************************/
    inline bool is_started(void) const {
        return m_is_started;
    }
};
}  // namespace printemps::utility

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

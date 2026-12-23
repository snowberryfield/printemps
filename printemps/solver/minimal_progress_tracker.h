/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_MINIMAL_PROGRESS_TRACKER_H__
#define PRINTEMPS_SOLVER_MINIMAL_PROGRESS_TRACKER_H__

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace printemps::solver {
/*****************************************************************************/
template <class T_Variable, class T_Expression>
struct GlobalState;

/*****************************************************************************/
class MinimalProgressTracker {
   private:
    bool   m_is_found_feasible;
    double m_best_violation;
    double m_best_feasible_objective;

    std::thread                m_spinner_thread;
    std::mutex                 m_mutex;
    std::condition_variable    m_condition_variable;
    std::atomic<bool>          m_is_running_spinner;
    std::atomic<bool>          m_is_active;
    bool                       m_is_running_status_displayed;
    int                        m_running_status_tick;
    std::string                m_current_algorithm_name;
    std::string                m_current_status_message;
    const utility::TimeKeeper *m_time_keeper_ptr;

    /*************************************************************************/
    inline void spinner_loop(void) {
        while (m_is_running_spinner) {
            {
                std::unique_lock<std::mutex> lock(m_mutex);
                while (m_is_running_spinner && !m_is_active) {
                    m_condition_variable.wait(lock);
                }
                if (!m_is_running_spinner) {
                    break;
                }

                if (m_is_active && m_time_keeper_ptr != nullptr) {
                    const double ELAPSED_TIME =
                        m_time_keeper_ptr->elapsed_time();
                    const char SPINNER[] = {'|', '/', '-', '\\'};
                    const char SPINNER_CHARACTER =
                        SPINNER[m_running_status_tick++ % 4];

                    char algorithm_buffer[32];
                    std::snprintf(algorithm_buffer, sizeof(algorithm_buffer),
                                  "%-12s", m_current_algorithm_name.c_str());

                    std::string content =
                        "[" + format_elapsed_time(ELAPSED_TIME) + "] " +
                        std::string(algorithm_buffer) + " | " +
                        m_current_status_message + " " + SPINNER_CHARACTER;

                    constexpr int MAX_CONTENT_LENGTH = 65;
                    if (static_cast<int>(content.size()) < MAX_CONTENT_LENGTH) {
                        content += std::string(
                            MAX_CONTENT_LENGTH - content.size(), ' ');
                    } else if (static_cast<int>(content.size()) >
                               MAX_CONTENT_LENGTH) {
                        content = content.substr(0, MAX_CONTENT_LENGTH);
                    }

                    std::cout << "\rINFO    : " << content << std::flush;
                    m_is_running_status_displayed = true;
                }
            }

            std::unique_lock<std::mutex> lock(m_mutex);
            m_condition_variable.wait_for(
                lock, std::chrono::milliseconds(100),
                [this] { return !m_is_running_spinner || !m_is_active; });
        }
    }

   public:
    MinimalProgressTracker(const MinimalProgressTracker &)            = delete;
    MinimalProgressTracker &operator=(const MinimalProgressTracker &) = delete;

    /*************************************************************************/
    inline void stop_spinner(void) {
        {
            std::unique_lock<std::mutex> lock(m_mutex);
            if (!m_is_running_spinner) {
                return;
            }
            m_is_running_spinner = false;
            m_is_active          = false;
            m_condition_variable.notify_all();
        }
        if (m_spinner_thread.joinable()) {
            m_spinner_thread.join();
        }
    }

    /*************************************************************************/
    static inline std::string format_elapsed_time(const double a_SECONDS) {
        if (a_SECONDS < 1000.0) {
            return utility::to_string(a_SECONDS, "%6.2fs");
        } else if (a_SECONDS < 10000.0) {
            return utility::to_string(a_SECONDS, "%6.1fs");
        } else if (a_SECONDS < 1000000.0) {
            return utility::to_string(static_cast<long>(std::round(a_SECONDS)),
                                      "%6lds");
        } else {
            const double HOURS = a_SECONDS / 3600.0;
            return utility::to_string(HOURS, "%6.1fh");
        }
    }

    /*************************************************************************/
    static inline std::string format_memory(const double a_MEMORY_MEGABYTES) {
        if (a_MEMORY_MEGABYTES < 1000.0) {
            return utility::to_string(a_MEMORY_MEGABYTES, "%5.1fMB");
        } else if (a_MEMORY_MEGABYTES < 1000000.0) {
            const double GIGABYTES = a_MEMORY_MEGABYTES / 1024.0;
            return utility::to_string(GIGABYTES, "%5.1fGB");
        } else {
            const double TERABYTES = a_MEMORY_MEGABYTES / (1024.0 * 1024.0);
            return utility::to_string(TERABYTES, "%5.1fTB");
        }
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->stop_spinner();
        std::unique_lock<std::mutex> lock(m_mutex);
        m_is_found_feasible           = false;
        m_best_violation              = HUGE_VALF;
        m_best_feasible_objective     = HUGE_VALF;
        m_is_running_spinner          = false;
        m_is_active                   = false;
        m_is_running_status_displayed = false;
        m_running_status_tick         = 0;
        m_current_algorithm_name      = "";
        m_current_status_message      = "";
        m_time_keeper_ptr             = nullptr;
    }

    /*************************************************************************/
    MinimalProgressTracker(void) {
        m_is_running_spinner = false;
        m_is_active          = false;
        this->initialize();
    }

    /*************************************************************************/
    ~MinimalProgressTracker(void) {
        this->stop_spinner();
    }

    /*************************************************************************/
    inline bool is_improved(const bool   a_HAS_FEASIBLE,
                            const double a_NORMALIZED_OBJECTIVE,
                            const double a_VIOLATION) const {
        if (a_HAS_FEASIBLE) {
            if (!m_is_found_feasible) {
                return true;
            }
            if (a_NORMALIZED_OBJECTIVE <
                m_best_feasible_objective - constant::EPSILON) {
                return true;
            }
        } else {
            if (a_VIOLATION < m_best_violation - constant::EPSILON) {
                return true;
            }
        }
        return false;
    }

    /*************************************************************************/
    inline void update_state(const bool   a_HAS_FEASIBLE,
                             const double a_NORMALIZED_OBJECTIVE,
                             const double a_VIOLATION) {
        if (a_HAS_FEASIBLE) {
            m_is_found_feasible       = true;
            m_best_feasible_objective = a_NORMALIZED_OBJECTIVE;
            m_best_violation          = 0.0;
        } else {
            m_best_violation = a_VIOLATION;
        }
    }

    /*************************************************************************/
    inline void update_running_status(const std::string &a_ALGORITHM_NAME,
                                      const std::string &a_STATUS_MESSAGE,
                                      const utility::TimeKeeper &a_TIME_KEEPER,
                                      const bool a_IS_ENABLED_PRINT) {
        if (!a_IS_ENABLED_PRINT || !utility::is_terminal()) {
            return;
        }

        std::unique_lock<std::mutex> lock(m_mutex);
        m_current_algorithm_name = a_ALGORITHM_NAME;
        m_current_status_message = a_STATUS_MESSAGE;
        m_time_keeper_ptr        = &a_TIME_KEEPER;
        m_is_active              = true;

        if (!m_is_running_spinner) {
            m_is_running_spinner = true;
            m_spinner_thread =
                std::thread(&MinimalProgressTracker::spinner_loop, this);
        } else {
            m_condition_variable.notify_all();
        }
    }

    /*************************************************************************/
    inline void update_running_status(const std::string &a_ALGORITHM_NAME,
                                      const utility::TimeKeeper &a_TIME_KEEPER,
                                      const bool a_IS_ENABLED_PRINT) {
        this->update_running_status(a_ALGORITHM_NAME, "Running...",
                                    a_TIME_KEEPER, a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline void clear_running_status(const bool a_IS_ENABLED_PRINT) {
        if (!a_IS_ENABLED_PRINT || !utility::is_terminal()) {
            return;
        }
        std::unique_lock<std::mutex> lock(m_mutex);
        m_is_active = false;
        m_condition_variable.notify_all();
        if (m_is_running_status_displayed) {
            std::cout << "\r" << std::string(80, ' ') << "\r" << std::flush;
            m_is_running_status_displayed = false;
        }
    }

    /*************************************************************************/
    template <class T_Variable, class T_Expression>
    inline bool check_and_print(
        const std::string                            &a_ALGORITHM_NAME,
        const model::Model<T_Variable, T_Expression> *a_MODEL_PTR,
        const GlobalState<T_Variable, T_Expression>  *a_GLOBAL_STATE_PTR,
        const utility::TimeKeeper &a_TIME_KEEPER, const bool a_IS_ENABLED_PRINT,
        const bool a_FORCE_PRINT = false) {
        if (!a_IS_ENABLED_PRINT || a_MODEL_PTR == nullptr ||
            a_GLOBAL_STATE_PTR == nullptr) {
            return false;
        }

        const auto &INCUMBENT_HOLDER = a_GLOBAL_STATE_PTR->incumbent_holder;
        const bool HAS_FEASIBLE = INCUMBENT_HOLDER.is_found_feasible_solution();

        double current_normalized_objective = 0.0;
        double current_violation            = 0.0;

        if (HAS_FEASIBLE) {
            current_normalized_objective =
                INCUMBENT_HOLDER.feasible_incumbent_objective();
            current_violation = 0.0;
        } else {
            const auto &SCORE =
                INCUMBENT_HOLDER.global_augmented_incumbent_score();
            current_normalized_objective = SCORE.objective;
            current_violation            = SCORE.total_violation;
        }

        const bool IS_IMPROVED = this->is_improved(
            HAS_FEASIBLE, current_normalized_objective, current_violation);
        if (!a_FORCE_PRINT && !IS_IMPROVED) {
            return false;
        }

        if (IS_IMPROVED) {
            this->update_state(HAS_FEASIBLE, current_normalized_objective,
                               current_violation);
        }

        const double DISPLAY_OBJECTIVE =
            current_normalized_objective * a_MODEL_PTR->sign();
        const double ELAPSED_TIME     = a_TIME_KEEPER.elapsed_time();
        const double MEMORY_MEGABYTES = utility::get_current_rss_mb();

        std::string violation_string;
        if (HAS_FEASIBLE || current_violation <= constant::EPSILON) {
            if (utility::is_styling_enabled()) {
                violation_string = constant::CYAN +
                                   utility::to_string(0.0, "%9.3e") +
                                   constant::NO_COLOR;
            } else {
                violation_string = utility::to_string(0.0, "%9.3e");
            }
        } else {
            violation_string = utility::to_string(current_violation, "%9.3e");
        }

        char algorithm_buffer[32];
        std::snprintf(algorithm_buffer, sizeof(algorithm_buffer), "%-12s",
                      a_ALGORITHM_NAME.c_str());

        const std::string MESSAGE =
            "[" + format_elapsed_time(ELAPSED_TIME) + "] " +
            std::string(algorithm_buffer) + " | " +
            "Obj.: " + utility::to_string(DISPLAY_OBJECTIVE, "%+10.3e") +
            " | " + "Viol.: " + violation_string + " | " +
            format_memory(MEMORY_MEGABYTES);

        {
            std::unique_lock<std::mutex> lock(m_mutex);
            if (a_FORCE_PRINT) {
                m_is_active = false;
                m_condition_variable.notify_all();
            }
            if (m_is_running_status_displayed) {
                std::cout << "\r" << std::string(80, ' ') << "\r" << std::flush;
                m_is_running_status_displayed = false;
            }
            utility::print_info(MESSAGE, true);
        }
        return true;
    }
};
}  // namespace printemps::solver

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

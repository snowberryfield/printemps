/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_BRANCHER_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CORE_BRANCHER_H__

#include "cdcl_core_constants.h"
#include "cdcl_model.h"
#include "cdcl_variable_heap.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
/**
 * Manages VSIDS variable activities and the indexed max-heap for selecting
 * the next unassigned branching variable.
 */
class CDCLCoreBrancher {
   private:
    std::vector<double> m_activities;
    double              m_activity_increment;
    CDCLVariableHeap    m_heap;

   public:
    /*************************************************************************/
    CDCLCoreBrancher(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_activities.clear();
        m_activity_increment = 1.0;
        m_heap.initialize();
    }

    /*************************************************************************/
    inline void setup(const std::vector<double>& a_INITIAL_ACTIVITIES,
                      const double  a_INITIAL_ACTIVITY_NOISE_RATIO = 0.0,
                      std::mt19937* a_random_engine_ptr            = nullptr) {
        this->initialize();
        m_activities                  = a_INITIAL_ACTIVITIES;
        const int NUMBER_OF_VARIABLES = static_cast<int>(m_activities.size());

        if (a_INITIAL_ACTIVITY_NOISE_RATIO > 0.0 &&
            a_random_engine_ptr != nullptr) {
            std::uniform_real_distribution<double> distribution_real(0.0, 1.0);
            for (int variable_index = 0; variable_index < NUMBER_OF_VARIABLES;
                 variable_index++) {
                m_activities[variable_index] +=
                    m_activities[variable_index] *
                        a_INITIAL_ACTIVITY_NOISE_RATIO *
                        distribution_real(*a_random_engine_ptr) +
                    CDCLCoreConstant::INITIAL_ACTIVITY_NOISE_EPSILON *
                        distribution_real(*a_random_engine_ptr);
            }
        }

        m_heap.setup(NUMBER_OF_VARIABLES, m_activities);
    }

    /*************************************************************************/
    inline double activity_of(const int a_VARIABLE_INDEX) const noexcept {
        return m_activities[a_VARIABLE_INDEX];
    }

    /*************************************************************************/
    inline double activity_increment(void) const noexcept {
        return m_activity_increment;
    }

    /*************************************************************************/
    inline const CDCLVariableHeap& heap(void) const noexcept {
        return m_heap;
    }

    /*************************************************************************/
    inline void rescale_activities(void) noexcept {
        for (auto& activity : m_activities) {
            activity *= CDCLCoreConstant::ACTIVITY_RESCALE_FACTOR;
        }
        m_activity_increment *= CDCLCoreConstant::ACTIVITY_RESCALE_FACTOR;
    }

    /*************************************************************************/
    inline void bump_activity(const int    a_VARIABLE_INDEX,
                              const double a_INCREMENT) {
        m_activities[a_VARIABLE_INDEX] += a_INCREMENT;
        if (m_activities[a_VARIABLE_INDEX] >
            CDCLCoreConstant::ACTIVITY_RESCALE_THRESHOLD) {
            this->rescale_activities();
        }
        m_heap.update_after_bump(a_VARIABLE_INDEX, m_activities);
    }

    /*************************************************************************/
    inline void bump_activity(const int a_VARIABLE_INDEX) {
        this->bump_activity(a_VARIABLE_INDEX, m_activity_increment);
    }

    /*************************************************************************/
    inline void decay_activity_increment(const double a_DECAY_RATE) {
        if (a_DECAY_RATE <= 0.0 || a_DECAY_RATE >= 1.0) {
            throw std::logic_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The variable activity decay rate must be in the range (0, "
                "1)."));
        }
        m_activity_increment *= (1.0 / a_DECAY_RATE);
        if (m_activity_increment >
            CDCLCoreConstant::ACTIVITY_RESCALE_THRESHOLD) {
            this->rescale_activities();
        }
    }

    /*************************************************************************/
    inline void on_variable_unassigned(const int a_VARIABLE_INDEX) noexcept {
        m_heap.push(a_VARIABLE_INDEX, m_activities);
    }

    /*************************************************************************/
    inline bool is_higher_priority(
        const int a_FIRST_VARIABLE_INDEX,
        const int a_SECOND_VARIABLE_INDEX) const noexcept {
        return m_activities[a_FIRST_VARIABLE_INDEX] >
                   m_activities[a_SECOND_VARIABLE_INDEX] ||
               (m_activities[a_FIRST_VARIABLE_INDEX] ==
                    m_activities[a_SECOND_VARIABLE_INDEX] &&
                a_FIRST_VARIABLE_INDEX < a_SECOND_VARIABLE_INDEX);
    }

    /*************************************************************************/
    inline int peek_max_unassigned_variable(const CDCLModel& a_MODEL) {
        while (!m_heap.empty()) {
            const int VARIABLE_INDEX = m_heap.heap_array()[0];
            if (a_MODEL.value(VARIABLE_INDEX) == CDCLCoreConstant::UNASSIGNED) {
                return VARIABLE_INDEX;
            }
            m_heap.pop(m_activities);
        }
        return CDCLCoreConstant::NO_VARIABLE;
    }

    /*************************************************************************/
    inline int pop_max_unassigned_variable(const CDCLModel& a_MODEL) {
        while (!m_heap.empty()) {
            const int VARIABLE_INDEX = m_heap.pop(m_activities);
            if (a_MODEL.value(VARIABLE_INDEX) == CDCLCoreConstant::UNASSIGNED) {
                return VARIABLE_INDEX;
            }
        }
        return CDCLCoreConstant::NO_VARIABLE;
    }

    /*************************************************************************/
    template <class T_Engine>
    inline int pop_random_unassigned_variable(const CDCLModel& a_MODEL,
                                              T_Engine&        a_engine) {
        int attempts = 0;
        while (!m_heap.empty() &&
               attempts <
                   CDCLCoreConstant::RANDOM_VARIABLE_SELECTION_MAX_ATTEMPTS) {
            std::uniform_int_distribution<int> distribution(0,
                                                            m_heap.size() - 1);
            const int POSITION       = distribution(a_engine);
            const int VARIABLE_INDEX = m_heap.heap_array()[POSITION];
            if (!a_MODEL.variable(VARIABLE_INDEX).is_assigned()) {
                m_heap.remove(VARIABLE_INDEX, m_activities);
                return VARIABLE_INDEX;
            } else {
                // Lazily purge already-assigned variable
                m_heap.remove(VARIABLE_INDEX, m_activities);
            }
            attempts++;
        }
        return CDCLCoreConstant::NO_VARIABLE;
    }

    /*************************************************************************/
    template <class T_Engine>
    inline int select_branching_variable(
        const CDCLModel& a_MODEL, const double a_RANDOM_VARIABLE_SELECTION_RATE,
        T_Engine& a_engine) {
        if (a_RANDOM_VARIABLE_SELECTION_RATE > 0.0) {
            std::uniform_real_distribution<double> distribution_real(0.0, 1.0);
            if (distribution_real(a_engine) <
                a_RANDOM_VARIABLE_SELECTION_RATE) {
                const int RANDOM_VARIABLE_INDEX =
                    this->pop_random_unassigned_variable(a_MODEL, a_engine);
                if (RANDOM_VARIABLE_INDEX != CDCLCoreConstant::NO_VARIABLE) {
                    return RANDOM_VARIABLE_INDEX;
                }
            }
        }
        return this->pop_max_unassigned_variable(a_MODEL);
    }
};
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

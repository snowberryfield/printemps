/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_VARIABLE_HEAP_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_VARIABLE_HEAP_H__

#include "cdcl_core_constants.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
class CDCLVariableHeap {
   private:
    std::vector<int> m_heap_array;
    std::vector<int> m_positions;

   public:
    /*************************************************************************/
    inline bool greater_than(
        const int a_VARIABLE_INDEX_FIRST, const int a_VARIABLE_INDEX_SECOND,
        const std::vector<double>& a_ACTIVITY) const noexcept {
        if (a_ACTIVITY[a_VARIABLE_INDEX_FIRST] !=
            a_ACTIVITY[a_VARIABLE_INDEX_SECOND]) {
            return a_ACTIVITY[a_VARIABLE_INDEX_FIRST] >
                   a_ACTIVITY[a_VARIABLE_INDEX_SECOND];
        }
        return a_VARIABLE_INDEX_FIRST < a_VARIABLE_INDEX_SECOND;
    }

    /*************************************************************************/
    CDCLVariableHeap(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) noexcept {
        m_heap_array.clear();
        m_positions.clear();
    }

    /*************************************************************************/
    inline void setup(const int                  a_NUMBER_OF_VARIABLES,
                      const std::vector<double>& a_ACTIVITY) {
        this->initialize();
        m_heap_array.resize(a_NUMBER_OF_VARIABLES);
        m_positions.assign(a_NUMBER_OF_VARIABLES,
                           CDCLCoreConstant::NOT_IN_HEAP);

        for (int i = 0; i < a_NUMBER_OF_VARIABLES; i++) {
            m_heap_array[i] = i;
            m_positions[i]  = i;
        }

        // Heapify (build 4-ary heap in O(N) via sift-down from last parent).
        if (a_NUMBER_OF_VARIABLES > 1) {
            for (int i = (a_NUMBER_OF_VARIABLES - 2) >> 2; i >= 0; i--) {
                this->sift_down(i, a_ACTIVITY);
            }
        }
    }

    /*************************************************************************/
    inline bool empty(void) const noexcept {
        return m_heap_array.empty();
    }

    /*************************************************************************/
    inline int size(void) const noexcept {
        return static_cast<int>(m_heap_array.size());
    }

    /*************************************************************************/
    inline bool contains(const int a_VARIABLE_INDEX) const noexcept {
        if (a_VARIABLE_INDEX < 0 ||
            a_VARIABLE_INDEX >= static_cast<int>(m_positions.size())) {
            return false;
        }
        return m_positions[a_VARIABLE_INDEX] != CDCLCoreConstant::NOT_IN_HEAP;
    }

    /*************************************************************************/
    inline int position_of(const int a_VARIABLE_INDEX) const noexcept {
        if (a_VARIABLE_INDEX < 0 ||
            a_VARIABLE_INDEX >= static_cast<int>(m_positions.size())) {
            return CDCLCoreConstant::NOT_IN_HEAP;
        }
        return m_positions[a_VARIABLE_INDEX];
    }

    /*************************************************************************/
    inline const std::vector<int>& heap_array(void) const noexcept {
        return m_heap_array;
    }

    /*************************************************************************/
    inline const std::vector<int>& heap_positions(void) const noexcept {
        return m_positions;
    }

    /*************************************************************************/
    inline void sift_up(const int                  a_POSITION,
                        const std::vector<double>& a_ACTIVITY) noexcept {
        int          position        = a_POSITION;
        const int    TARGET_VARIABLE = m_heap_array[position];
        const double TARGET_ACTIVITY = a_ACTIVITY[TARGET_VARIABLE];
        while (position > 0) {
            const int    PARENT          = (position - 1) >> 2;
            const int    PARENT_VARIABLE = m_heap_array[PARENT];
            const double PARENT_ACTIVITY = a_ACTIVITY[PARENT_VARIABLE];
            if (TARGET_ACTIVITY > PARENT_ACTIVITY ||
                (TARGET_ACTIVITY == PARENT_ACTIVITY &&
                 TARGET_VARIABLE < PARENT_VARIABLE)) {
                m_heap_array[position]       = PARENT_VARIABLE;
                m_positions[PARENT_VARIABLE] = position;
                position                     = PARENT;
            } else {
                break;
            }
        }
        m_heap_array[position]       = TARGET_VARIABLE;
        m_positions[TARGET_VARIABLE] = position;
    }

    /*************************************************************************/
    inline void sift_down(const int                  a_POSITION,
                          const std::vector<double>& a_ACTIVITY) noexcept {
        int       position            = a_POSITION;
        const int NUMBER_OF_VARIABLES = static_cast<int>(m_heap_array.size());
        const int TARGET_VARIABLE     = m_heap_array[position];
        const double TARGET_ACTIVITY  = a_ACTIVITY[TARGET_VARIABLE];
        while (true) {
            const int FIRST_CHILD = (position << 2) + 1;
            if (FIRST_CHILD >= NUMBER_OF_VARIABLES) {
                break;
            }
            const int LAST_CHILD =
                std::min(FIRST_CHILD + 4, NUMBER_OF_VARIABLES);
            int    best_position       = FIRST_CHILD;
            int    best_variable_index = m_heap_array[FIRST_CHILD];
            double best_activity       = a_ACTIVITY[best_variable_index];
            for (int child_position = FIRST_CHILD + 1;
                 child_position < LAST_CHILD; child_position++) {
                const int CHILD_VARIABLE_INDEX = m_heap_array[child_position];
                const double CHILD_ACTIVITY = a_ACTIVITY[CHILD_VARIABLE_INDEX];
                if (CHILD_ACTIVITY > best_activity ||
                    (CHILD_ACTIVITY == best_activity &&
                     CHILD_VARIABLE_INDEX < best_variable_index)) {
                    best_position       = child_position;
                    best_variable_index = CHILD_VARIABLE_INDEX;
                    best_activity       = CHILD_ACTIVITY;
                }
            }
            if (best_activity > TARGET_ACTIVITY ||
                (best_activity == TARGET_ACTIVITY &&
                 best_variable_index < TARGET_VARIABLE)) {
                m_heap_array[position]           = best_variable_index;
                m_positions[best_variable_index] = position;
                position                         = best_position;
            } else {
                break;
            }
        }
        m_heap_array[position]       = TARGET_VARIABLE;
        m_positions[TARGET_VARIABLE] = position;
    }

    /*************************************************************************/
    inline void push(const int                  a_VARIABLE_INDEX,
                     const std::vector<double>& a_ACTIVITY) noexcept {
        if (a_VARIABLE_INDEX < 0 ||
            a_VARIABLE_INDEX >= static_cast<int>(m_positions.size()) ||
            this->contains(a_VARIABLE_INDEX)) {
            return;
        }
        const int POSITION = static_cast<int>(m_heap_array.size());
        m_heap_array.push_back(a_VARIABLE_INDEX);
        m_positions[a_VARIABLE_INDEX] = POSITION;
        this->sift_up(POSITION, a_ACTIVITY);
    }

    /*************************************************************************/
    inline void update_after_bump(
        const int                  a_VARIABLE_INDEX,
        const std::vector<double>& a_ACTIVITY) noexcept {
        const int POSITION = this->position_of(a_VARIABLE_INDEX);
        if (POSITION != CDCLCoreConstant::NOT_IN_HEAP) {
            this->sift_up(POSITION, a_ACTIVITY);
        }
    }

    /*************************************************************************/
    inline int pop(const std::vector<double>& a_ACTIVITY) noexcept {
        if (m_heap_array.empty()) {
            return CDCLCoreConstant::NO_VARIABLE;
        }
        const int VARIABLE_INDEX    = m_heap_array[0];
        m_positions[VARIABLE_INDEX] = CDCLCoreConstant::NOT_IN_HEAP;
        if (m_heap_array.size() == 1) {
            m_heap_array.pop_back();
            return VARIABLE_INDEX;
        }
        const int LAST_VARIABLE = m_heap_array.back();
        m_heap_array.pop_back();
        m_heap_array[0]            = LAST_VARIABLE;
        m_positions[LAST_VARIABLE] = 0;
        this->sift_down(0, a_ACTIVITY);
        return VARIABLE_INDEX;
    }

    /*************************************************************************/
    inline void remove(const int                  a_VARIABLE_INDEX,
                       const std::vector<double>& a_ACTIVITY) noexcept {
        const int POSITION = this->position_of(a_VARIABLE_INDEX);
        if (POSITION == CDCLCoreConstant::NOT_IN_HEAP) {
            return;
        }
        const int LAST_POSITION = static_cast<int>(m_heap_array.size()) - 1;
        if (POSITION == LAST_POSITION) {
            m_positions[a_VARIABLE_INDEX] = CDCLCoreConstant::NOT_IN_HEAP;
            m_heap_array.pop_back();
            return;
        }
        const int LAST_VARIABLE = m_heap_array.back();
        m_heap_array.pop_back();
        m_positions[a_VARIABLE_INDEX] = CDCLCoreConstant::NOT_IN_HEAP;
        m_heap_array[POSITION]        = LAST_VARIABLE;
        m_positions[LAST_VARIABLE]    = POSITION;
        this->sift_down(POSITION, a_ACTIVITY);
        this->sift_up(POSITION, a_ACTIVITY);
    }
};

}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_FIXED_SIZE_QUEUE_H__
#define PRINTEMPS_UTILITY_FIXED_SIZE_QUEUE_H__

namespace printemps::utility {
/*****************************************************************************/
template <class T_Value>
class FixedSizeQueue {
   private:
    static constexpr int LINEAR_SCAN_THRESHOLD = 256;

    int                  m_max_size;
    int                  m_count;
    int                  m_head;
    long long            m_step;
    std::vector<T_Value> m_buffer;

    double  m_sum;
    T_Value m_min;
    T_Value m_max;

    /// Monotonic deques (used when m_max_size > LINEAR_SCAN_THRESHOLD for
    /// amortized O(1) extrema queries)
    std::vector<std::pair<long long, T_Value>> m_max_deque;
    int                                        m_max_head;
    int                                        m_max_tail;

    std::vector<std::pair<long long, T_Value>> m_min_deque;
    int                                        m_min_head;
    int                                        m_min_tail;

    /*************************************************************************/
    template <bool T_IsMax>
    inline T_Value push_monotonic_deque(
        std::vector<std::pair<long long, T_Value>>* a_deque_ptr,
        int* a_head_ptr, int* a_tail_ptr, const long long a_CURRENT_STEP,
        const long long a_EXPIRE_STEP, const T_Value a_VALUE) noexcept {
        auto&     deque    = *a_deque_ptr;
        int       head     = *a_head_ptr;
        int       tail     = *a_tail_ptr;
        const int CAPACITY = static_cast<int>(deque.size());

        if (head != tail && deque[head].first <= a_EXPIRE_STEP) {
            head++;
            if (head == CAPACITY) {
                head = 0;
            }
        }
        while (head != tail) {
            const int  PREVIOUS   = (tail == 0) ? (CAPACITY - 1) : (tail - 1);
            const bool SHOULD_POP = T_IsMax
                                        ? (deque[PREVIOUS].second <= a_VALUE)
                                        : (deque[PREVIOUS].second >= a_VALUE);
            if (SHOULD_POP) {
                tail = PREVIOUS;
            } else {
                break;
            }
        }
        deque[tail] = {a_CURRENT_STEP, a_VALUE};
        tail++;
        if (tail == CAPACITY) {
            tail = 0;
        }
        *a_head_ptr = head;
        *a_tail_ptr = tail;
        return deque[head].second;
    }

   public:
    /*************************************************************************/
    FixedSizeQueue(void) {
        this->initialize();
    }

    /*************************************************************************/
    FixedSizeQueue(const int a_MAX_SIZE) {
        this->setup(a_MAX_SIZE);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_max_size = 0;
        m_count    = 0;
        m_head     = 0;
        m_step     = 0;
        m_buffer.clear();
        m_sum = 0.0;
        m_min = T_Value{};
        m_max = T_Value{};
        m_max_deque.clear();
        m_max_head = 0;
        m_max_tail = 0;
        m_min_deque.clear();
        m_min_head = 0;
        m_min_tail = 0;
    }

    /*************************************************************************/
    inline void setup(const int a_MAX_SIZE) {
        this->initialize();
        m_max_size = std::max(0, a_MAX_SIZE);
        if (m_max_size > 0) {
            m_buffer.assign(m_max_size, T_Value{});
            if (m_max_size > LINEAR_SCAN_THRESHOLD) {
                m_max_deque.resize(m_max_size + 1);
                m_min_deque.resize(m_max_size + 1);
            }
        }
    }

    /*************************************************************************/
    inline void clear(void) noexcept {
        m_count    = 0;
        m_head     = 0;
        m_step     = 0;
        m_sum      = 0.0;
        m_min      = T_Value{};
        m_max      = T_Value{};
        m_max_head = 0;
        m_max_tail = 0;
        m_min_head = 0;
        m_min_tail = 0;
    }

    /*************************************************************************/
    inline void push(const T_Value a_DATA) noexcept {
        if (m_max_size <= 0) {
            return;
        }

        const T_Value OLD_VALUE = m_buffer[m_head];
        m_buffer[m_head]        = a_DATA;
        m_head++;
        if (m_head == m_max_size) {
            m_head = 0;
        }

        const bool WAS_FULL = (m_count == m_max_size);
        if (!WAS_FULL) {
            m_count++;
        }

        if (m_max_size <= LINEAR_SCAN_THRESHOLD) {
            /// Single-pass contiguous L1 scan for sum, min, and max
            const T_Value* PRINTEMPS_RESTRICT buffer_ptr = m_buffer.data();
            double  sum       = static_cast<double>(buffer_ptr[0]);
            T_Value min_value = buffer_ptr[0];
            T_Value max_value = buffer_ptr[0];
            for (int i = 1; i < m_count; i++) {
                const T_Value VALUE = buffer_ptr[i];
                sum += static_cast<double>(VALUE);
                min_value = std::min(min_value, VALUE);
                max_value = std::max(max_value, VALUE);
            }
            m_sum = sum;
            m_min = min_value;
            m_max = max_value;
        } else {
            /// Amortized O(1) sliding window via ring-buffer monotonic deques
            const long long CURRENT_STEP = m_step++;
            if (WAS_FULL) {
                if (m_head == 0) {
                    /// Periodic exact sum refresh every full wrap
                    double sum = 0.0;
                    for (int i = 0; i < m_max_size; i++) {
                        sum += static_cast<double>(m_buffer[i]);
                    }
                    m_sum = sum;
                } else {
                    m_sum += static_cast<double>(a_DATA) -
                             static_cast<double>(OLD_VALUE);
                }
            } else {
                m_sum += static_cast<double>(a_DATA);
            }

            const long long EXPIRE_STEP = CURRENT_STEP - m_max_size;
            m_max = this->push_monotonic_deque<true>(&m_max_deque, &m_max_head,
                                                     &m_max_tail, CURRENT_STEP,
                                                     EXPIRE_STEP, a_DATA);
            m_min = this->push_monotonic_deque<false>(&m_min_deque, &m_min_head,
                                                      &m_min_tail, CURRENT_STEP,
                                                      EXPIRE_STEP, a_DATA);
        }
    }

    /*************************************************************************/
    inline int size(void) const noexcept {
        return m_count;
    }

    /*************************************************************************/
    inline int max_size(void) const noexcept {
        return m_max_size;
    }

    /*************************************************************************/
    inline T_Value min(void) const {
        if (m_count == 0) {
            throw std::logic_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Cannot compute min of an empty queue."));
        }
        return m_min;
    }

    /*************************************************************************/
    inline T_Value max(void) const {
        if (m_count == 0) {
            throw std::logic_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Cannot compute max of an empty queue."));
        }
        return m_max;
    }

    /*************************************************************************/
    inline double average(void) const {
        if (m_count == 0) {
            throw std::logic_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Cannot compute average of an empty queue."));
        }
        return m_sum / static_cast<double>(m_count);
    }
};
}  // namespace printemps::utility

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

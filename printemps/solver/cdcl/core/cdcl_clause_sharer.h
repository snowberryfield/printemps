/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CLAUSE_SHARER_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CLAUSE_SHARER_H__

#include <atomic>
#include <mutex>
#include <unordered_set>
#include <vector>

#include "cdcl_core_constants.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
/**
 * Thread-safe bounded ring buffer for sharing unit, binary, and short glue
 * learned clauses across parallel CDCLCore workers. Owned by CDCLController.
 */
class CDCLClauseSharer {
   public:
    struct SharedClause {
        int              source_thread_id;
        int              literal_block_distance;
        std::vector<int> literals;
    };

   private:
    std::mutex                   m_mutex;
    std::atomic<uint64_t>        m_total_exported;
    std::vector<SharedClause>    m_ring_buffer;
    std::unordered_set<int>      m_exported_unit_literals;
    std::unordered_set<uint64_t> m_exported_binary_keys;

    /*************************************************************************/
    static inline uint64_t make_binary_key(
        const int a_FIRST_LITERAL, const int a_SECOND_LITERAL) noexcept {
        const uint32_t LOWER_LITERAL =
            static_cast<uint32_t>(std::min(a_FIRST_LITERAL, a_SECOND_LITERAL));
        const uint32_t HIGHER_LITERAL =
            static_cast<uint32_t>(std::max(a_FIRST_LITERAL, a_SECOND_LITERAL));
        return (static_cast<uint64_t>(HIGHER_LITERAL) << 32) | LOWER_LITERAL;
    }

   public:
    /*************************************************************************/
    CDCLClauseSharer(void) : m_total_exported(0) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_total_exported.store(0, std::memory_order_relaxed);
        m_ring_buffer.assign(CDCLCoreConstant::SHARED_CLAUSE_BUFFER_CAPACITY,
                             SharedClause{-1, 0, {}});
        m_exported_unit_literals.clear();
        m_exported_binary_keys.clear();
    }

    /*************************************************************************/
    inline bool has_pending_clauses(const uint64_t a_CURSOR) const noexcept {
        return m_total_exported.load(std::memory_order_acquire) > a_CURSOR;
    }

    /*************************************************************************/
    inline void export_clause(const int               a_SOURCE_THREAD_ID,
                              const std::vector<int>& a_LITERALS,
                              const int a_LITERAL_BLOCK_DISTANCE) {
        if (a_LITERALS.empty()) {
            return;
        }
        std::lock_guard<std::mutex> lock(m_mutex);

        if (a_LITERALS.size() == 1) {
            if (!m_exported_unit_literals.insert(a_LITERALS[0]).second) {
                return;
            }
        } else if (a_LITERALS.size() == 2) {
            const uint64_t KEY = make_binary_key(a_LITERALS[0], a_LITERALS[1]);
            if (!m_exported_binary_keys.insert(KEY).second) {
                return;
            }
        }

        const uint64_t SEQUENCE =
            m_total_exported.load(std::memory_order_relaxed);
        m_ring_buffer[SEQUENCE %
                      CDCLCoreConstant::SHARED_CLAUSE_BUFFER_CAPACITY] =
            SharedClause{a_SOURCE_THREAD_ID, a_LITERAL_BLOCK_DISTANCE,
                         a_LITERALS};
        m_total_exported.store(SEQUENCE + 1, std::memory_order_release);
    }

    /*************************************************************************/
    inline void import_clauses(const int                  a_TARGET_THREAD_ID,
                               uint64_t*                  a_cursor_ptr,
                               std::vector<SharedClause>* a_out_clauses_ptr) {
        a_out_clauses_ptr->clear();
        if (!this->has_pending_clauses(*a_cursor_ptr)) {
            return;
        }

        std::lock_guard<std::mutex> lock(m_mutex);
        const uint64_t TOTAL = m_total_exported.load(std::memory_order_relaxed);
        const uint64_t CAPACITY =
            CDCLCoreConstant::SHARED_CLAUSE_BUFFER_CAPACITY;

        uint64_t start_sequence = *a_cursor_ptr;
        if (TOTAL > CAPACITY && start_sequence < TOTAL - CAPACITY) {
            start_sequence = TOTAL - CAPACITY;
        }

        for (uint64_t sequence = start_sequence; sequence < TOTAL; sequence++) {
            const auto& ENTRY = m_ring_buffer[sequence % CAPACITY];
            if (ENTRY.source_thread_id != a_TARGET_THREAD_ID) {
                a_out_clauses_ptr->push_back(ENTRY);
            }
        }
        *a_cursor_ptr = TOTAL;
    }

    /*************************************************************************/
    inline uint64_t total_exported(void) const noexcept {
        return m_total_exported.load(std::memory_order_acquire);
    }
};
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

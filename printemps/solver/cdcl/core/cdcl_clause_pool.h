/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CLAUSE_POOL_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CLAUSE_POOL_H__

#include <cstring>

#include "cdcl_core_constants.h"
#include "cdcl_literal.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
/**
 * Compact 16-byte clause metadata header referencing a contiguous slice
 * [offset, offset + size) inside CDCLClausePool.
 */
struct CDCLClauseHeader {
    int      offset                 = 0;
    int      size                   = 0;
    int      search_position        = 2;
    uint16_t literal_block_distance = 0;
    uint8_t  is_deleted             = 0;
    uint8_t  is_learned             = 1;
};
static_assert(sizeof(CDCLClauseHeader) == 16,
              "CDCLClauseHeader must be exactly 16 bytes");
/*****************************************************************************/
/**
 * Flat contiguous pool storing original and learned clauses together with
 * compact 16-byte headers. Original clauses form an immutable prefix
 * [0, m_number_of_original_clauses) and learned clauses occupy the suffix
 * that can be compacted in-place during clause reduction.
 */
class CDCLClausePool {
   private:
    std::vector<CDCLClauseHeader> m_headers;
    std::vector<int>              m_literals;
    int                           m_number_of_original_clauses;
    int                           m_original_literals_size;
    int                           m_number_of_learned_clauses;
    int                           m_number_of_learned_binary_clauses;

   public:
    /*************************************************************************/
    CDCLClausePool(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_headers.clear();
        m_literals.clear();
        m_number_of_original_clauses       = 0;
        m_original_literals_size           = 0;
        m_number_of_learned_clauses        = 0;
        m_number_of_learned_binary_clauses = 0;
    }

    /*************************************************************************/
    inline void mark_original_clauses_end(void) noexcept {
        m_number_of_original_clauses = static_cast<int>(m_headers.size());
        m_original_literals_size     = static_cast<int>(m_literals.size());
    }

    /*************************************************************************/
    inline int append(const int* a_LITERALS_PTR, const int a_SIZE,
                      const int  a_LITERAL_BLOCK_DISTANCE,
                      const bool a_IS_LEARNED) {
        const int CLAUSE_INDEX = static_cast<int>(m_headers.size());
        const int OFFSET       = static_cast<int>(m_literals.size());

        m_literals.insert(m_literals.end(), a_LITERALS_PTR,
                          a_LITERALS_PTR + a_SIZE);

        const uint16_t CLAMPED_LITERAL_BLOCK_DISTANCE = static_cast<uint16_t>(
            std::min<int>(std::max<int>(a_LITERAL_BLOCK_DISTANCE, 0),
                          std::numeric_limits<uint16_t>::max()));
        m_headers.push_back(
            CDCLClauseHeader{OFFSET, a_SIZE, 2, CLAMPED_LITERAL_BLOCK_DISTANCE,
                             0, static_cast<uint8_t>(a_IS_LEARNED ? 1 : 0)});

        if (a_IS_LEARNED) {
            m_number_of_learned_clauses++;
            if (a_SIZE == 2) {
                m_number_of_learned_binary_clauses++;
            }
        }

        return CLAUSE_INDEX;
    }

    /*************************************************************************/
    inline void mark_deleted(const int a_CLAUSE_INDEX) noexcept {
        m_headers[a_CLAUSE_INDEX].is_deleted = 1;
    }

    /*************************************************************************/
    /**
     * Compacts the learned clause suffix [m_number_of_original_clauses, total)
     * in-place without touching original clauses, and writes the old-to-new
     * index mapping (offset by m_number_of_original_clauses) into
     * a_old_to_new_ptr.
     */
    inline void compact_learned_clauses(std::vector<int>* a_old_to_new_ptr) {
        const int TOTAL_CLAUSES         = static_cast<int>(m_headers.size());
        const int ORIGINAL_CLAUSE_COUNT = m_number_of_original_clauses;
        const int LEARNED_SLOT_COUNT    = TOTAL_CLAUSES - ORIGINAL_CLAUSE_COUNT;

        a_old_to_new_ptr->assign(LEARNED_SLOT_COUNT,
                                 CDCLCoreConstant::NO_CONSTRAINT);

        int write_header_index       = ORIGINAL_CLAUSE_COUNT;
        int write_literal_offset     = m_original_literals_size;
        int new_learned_count        = 0;
        int new_learned_binary_count = 0;

        for (int clause_index = ORIGINAL_CLAUSE_COUNT;
             clause_index < TOTAL_CLAUSES; clause_index++) {
            const CDCLClauseHeader HEADER = m_headers[clause_index];
            if (!HEADER.is_deleted) {
                (*a_old_to_new_ptr)[clause_index - ORIGINAL_CLAUSE_COUNT] =
                    write_header_index;
                if (write_literal_offset != HEADER.offset) {
                    std::memmove(
                        m_literals.data() + write_literal_offset,
                        m_literals.data() + HEADER.offset,
                        static_cast<size_t>(HEADER.size) * sizeof(int));
                }
                CDCLClauseHeader new_header     = HEADER;
                new_header.offset               = write_literal_offset;
                m_headers[write_header_index++] = new_header;
                write_literal_offset += HEADER.size;
                if (HEADER.is_learned) {
                    new_learned_count++;
                    if (HEADER.size == 2) {
                        new_learned_binary_count++;
                    }
                }
            }
        }

        m_headers.resize(write_header_index);
        m_literals.resize(write_literal_offset);
        m_number_of_learned_clauses        = new_learned_count;
        m_number_of_learned_binary_clauses = new_learned_binary_count;
    }

    /*************************************************************************/
    inline const int* literals_data(const int a_CLAUSE_INDEX) const noexcept {
        return m_literals.data() + m_headers[a_CLAUSE_INDEX].offset;
    }

    /*************************************************************************/
    inline int* mutable_literals_data(const int a_CLAUSE_INDEX) noexcept {
        return m_literals.data() + m_headers[a_CLAUSE_INDEX].offset;
    }

    /*************************************************************************/
    inline int size(const int a_CLAUSE_INDEX) const noexcept {
        return m_headers[a_CLAUSE_INDEX].size;
    }

    /*************************************************************************/
    inline const CDCLClauseHeader& header(
        const int a_CLAUSE_INDEX) const noexcept {
        return m_headers[a_CLAUSE_INDEX];
    }

    /*************************************************************************/
    inline CDCLClauseHeader& mutable_header(const int a_CLAUSE_INDEX) noexcept {
        return m_headers[a_CLAUSE_INDEX];
    }

    /*************************************************************************/
    inline CDCLClauseHeader* mutable_headers_data(void) noexcept {
        return m_headers.data();
    }

    /*************************************************************************/
    inline int* mutable_literals_buffer_data(void) noexcept {
        return m_literals.data();
    }

    /*************************************************************************/
    inline int number_of_clauses(void) const noexcept {
        return static_cast<int>(m_headers.size());
    }

    /*************************************************************************/
    inline int number_of_original_clauses(void) const noexcept {
        return m_number_of_original_clauses;
    }

    /*************************************************************************/
    inline int number_of_learned_clauses(void) const noexcept {
        return m_number_of_learned_clauses;
    }

    /*************************************************************************/
    inline bool has_learned_binary_clauses(void) const noexcept {
        return m_number_of_learned_binary_clauses > 0;
    }
};
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

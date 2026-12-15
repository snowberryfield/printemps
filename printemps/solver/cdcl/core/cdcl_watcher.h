/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_WATCHER_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_WATCHER_H__

#include "cdcl_core_constants.h"
#include "cdcl_constraint_reference.h"
#include "cdcl_literal.h"
#include "cdcl_clause_pool.h"
#include "cdcl_variable.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
/**
 * Watch entry: represents a clause watching a literal.
 * blocker_literal is another literal in the clause that is frequently already
 * satisfied. If blocker_literal is satisfied, we can skip fetching the full
 * clause from memory.
 */
struct CDCLWatchEntry {
    int constraint_index;
    int blocker_literal;
};

/*****************************************************************************/
/**
 * Watches literals for binary clauses and Two-Watched-Literal (2WL) clauses
 * and executes clause-level unit propagation (inline binary clauses and
 * watched clauses with blocking literals and circular watch search).
 */
class CDCLWatcher {
   private:
    std::vector<std::vector<CDCLWatchEntry>> m_binary_watches;
    std::vector<std::vector<CDCLWatchEntry>> m_watches;

    /*************************************************************************/
    static inline bool is_literal_satisfied(
        const int a_LITERAL, const int8_t* a_VALUES_PTR) noexcept {
        return a_VALUES_PTR[literal_variable(a_LITERAL)] ==
               (literal_sign(a_LITERAL) ^ 1);
    }

    /*************************************************************************/
    static inline bool is_literal_falsified(
        const int a_LITERAL, const int8_t* a_VALUES_PTR) noexcept {
        return a_VALUES_PTR[literal_variable(a_LITERAL)] ==
               literal_sign(a_LITERAL);
    }

    /*************************************************************************/
    static inline void remap_watch_lists(
        std::vector<std::vector<CDCLWatchEntry>>* a_watch_lists_ptr,
        const int                                 a_ORIGINAL_CLAUSE_COUNT,
        const std::vector<int>&                   a_OLD_TO_NEW) {
        for (auto& watch_list : *a_watch_lists_ptr) {
            size_t       write_index = 0;
            const size_t WATCH_SIZE  = watch_list.size();
            for (size_t read_index = 0; read_index < WATCH_SIZE; read_index++) {
                CDCLWatchEntry entry = watch_list[read_index];
                if (entry.constraint_index < a_ORIGINAL_CLAUSE_COUNT) {
                    watch_list[write_index++] = entry;
                } else {
                    const int NEW_INDEX = a_OLD_TO_NEW[entry.constraint_index -
                                                       a_ORIGINAL_CLAUSE_COUNT];
                    if (NEW_INDEX != CDCLCoreConstant::NO_CONSTRAINT) {
                        entry.constraint_index    = NEW_INDEX;
                        watch_list[write_index++] = entry;
                    }
                }
            }
            watch_list.resize(write_index);
        }
    }

   public:
    /*************************************************************************/
    CDCLWatcher(void) {
        this->initialize();
    }

    /*************************************************************************/
    explicit CDCLWatcher(const int a_NUMBER_OF_VARIABLES) {
        this->setup(a_NUMBER_OF_VARIABLES);
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_binary_watches.clear();
        m_watches.clear();
    }

    /*************************************************************************/
    inline void setup(const int a_NUMBER_OF_VARIABLES) {
        this->initialize();
        m_binary_watches.assign(2 * a_NUMBER_OF_VARIABLES, {});
        m_watches.assign(2 * a_NUMBER_OF_VARIABLES, {});
    }

    /*************************************************************************/
    /**
     * Attaches a clause to the binary watch lists (size == 2) or 2WL watch
     * lists (size >= 3). When a_IS_WATCHES_ORDERED is false and size >= 3,
     * moves the two highest-decision-level (or unassigned) literals into
     * positions 0 and 1 before registering watches.
     */
    inline void attach(const int a_CLAUSE_INDEX, int* a_literals_ptr,
                       const int                        a_SIZE,
                       const std::vector<CDCLVariable>& a_VARIABLES,
                       const bool a_IS_WATCHES_ORDERED = false) {
        if (a_SIZE == 2) {
            m_binary_watches[a_literals_ptr[0]].push_back(
                CDCLWatchEntry{a_CLAUSE_INDEX, a_literals_ptr[1]});
            m_binary_watches[a_literals_ptr[1]].push_back(
                CDCLWatchEntry{a_CLAUSE_INDEX, a_literals_ptr[0]});
            return;
        }

        if (a_SIZE >= 3) {
            if (!a_IS_WATCHES_ORDERED) {
                int max_index_first = 0;
                int max_level_first = CDCLCoreConstant::UNASSIGNED_LEVEL;
                for (int literal_index = 0; literal_index < a_SIZE;
                     literal_index++) {
                    const auto& VARIABLE = a_VARIABLES[literal_variable(
                        a_literals_ptr[literal_index])];
                    const int   LEVEL    = VARIABLE.is_assigned()
                                               ? VARIABLE.decision_level
                                               : std::numeric_limits<int>::max();
                    if (LEVEL > max_level_first) {
                        max_level_first = LEVEL;
                        max_index_first = literal_index;
                    }
                }
                std::swap(a_literals_ptr[0], a_literals_ptr[max_index_first]);

                int max_index_second = 1;
                int max_level_second = CDCLCoreConstant::UNASSIGNED_LEVEL;
                for (int literal_index = 1; literal_index < a_SIZE;
                     literal_index++) {
                    const auto& VARIABLE = a_VARIABLES[literal_variable(
                        a_literals_ptr[literal_index])];
                    const int   LEVEL    = VARIABLE.is_assigned()
                                               ? VARIABLE.decision_level
                                               : std::numeric_limits<int>::max();
                    if (LEVEL > max_level_second) {
                        max_level_second = LEVEL;
                        max_index_second = literal_index;
                    }
                }
                std::swap(a_literals_ptr[1], a_literals_ptr[max_index_second]);
            }

            m_watches[a_literals_ptr[0]].push_back(
                CDCLWatchEntry{a_CLAUSE_INDEX, a_literals_ptr[1]});
            m_watches[a_literals_ptr[1]].push_back(
                CDCLWatchEntry{a_CLAUSE_INDEX, a_literals_ptr[0]});
        }
    }

    /*************************************************************************/
    inline void remap(const int               a_ORIGINAL_CLAUSE_COUNT,
                      const std::vector<int>& a_OLD_TO_NEW,
                      const bool              a_HAS_LEARNED_BINARY_CLAUSES) {
        remap_watch_lists(&m_watches, a_ORIGINAL_CLAUSE_COUNT, a_OLD_TO_NEW);
        if (a_HAS_LEARNED_BINARY_CLAUSES) {
            remap_watch_lists(&m_binary_watches, a_ORIGINAL_CLAUSE_COUNT,
                              a_OLD_TO_NEW);
        }
    }

    /*************************************************************************/
    /**
     * Propagates inline binary clauses watching a_FALSIFIED_LITERAL without
     * touching the clause pool.
     */
    template <typename T_AssignCallback>
    inline CDCLConstraintReference propagate_binary(
        const int a_FALSIFIED_LITERAL, const std::vector<int8_t>& a_VALUES,
        const T_AssignCallback& a_ASSIGN_CALLBACK) const {
        const int8_t* VALUES_PTR     = a_VALUES.data();
        const auto&   BINARY_WATCHES = m_binary_watches[a_FALSIFIED_LITERAL];
        for (const auto& entry : BINARY_WATCHES) {
            const int    OTHER_LITERAL  = entry.blocker_literal;
            const int    OTHER_VARIABLE = literal_variable(OTHER_LITERAL);
            const int    OTHER_SIGN     = literal_sign(OTHER_LITERAL);
            const int8_t OTHER_VALUE    = VALUES_PTR[OTHER_VARIABLE];
            if (OTHER_VALUE == (OTHER_SIGN ^ 1)) {
                continue;
            }
            if (OTHER_VALUE == OTHER_SIGN) {
                return CDCLConstraintReference{CDCLConstraintType::CLAUSE,
                                               entry.constraint_index};
            }
            a_ASSIGN_CALLBACK(
                OTHER_VARIABLE, OTHER_SIGN ^ 1,
                CDCLConstraintReference{CDCLConstraintType::CLAUSE,
                                        entry.constraint_index});
        }
        return CDCLConstraintReference{CDCLConstraintType::NONE,
                                       CDCLCoreConstant::NO_CONSTRAINT};
    }

    /*************************************************************************/
    /**
     * Propagates Two-Watched-Literal clauses (size >= 3) watching
     * a_FALSIFIED_LITERAL using blocking literals and circular watch search.
     */
    template <typename T_AssignCallback>
    inline CDCLConstraintReference propagate_watched(
        const int a_FALSIFIED_LITERAL, const std::vector<int8_t>& a_VALUES,
        CDCLClausePool*         a_clause_pool_ptr,
        const T_AssignCallback& a_ASSIGN_CALLBACK) {
        const int8_t*     VALUES_PTR = a_VALUES.data();
        CDCLClauseHeader* headers_ptr =
            a_clause_pool_ptr->mutable_headers_data();
        int* pool_literals_ptr =
            a_clause_pool_ptr->mutable_literals_buffer_data();

        auto&        watch_list  = m_watches[a_FALSIFIED_LITERAL];
        size_t       read_index  = 0;
        size_t       write_index = 0;
        const size_t WATCH_SIZE  = watch_list.size();

        while (read_index < WATCH_SIZE) {
            const auto ENTRY   = watch_list[read_index];
            const int  BLOCKER = ENTRY.blocker_literal;
            if (is_literal_satisfied(BLOCKER, VALUES_PTR)) {
                watch_list[write_index++] = ENTRY;
                read_index++;
                continue;
            }

            const int         CONSTRAINT_INDEX = ENTRY.constraint_index;
            CDCLClauseHeader& header           = headers_ptr[CONSTRAINT_INDEX];
            int*              literals_ptr = pool_literals_ptr + header.offset;
            const int         CLAUSE_SIZE  = header.size;

            if (literals_ptr[0] == a_FALSIFIED_LITERAL) {
                std::swap(literals_ptr[0], literals_ptr[1]);
            }
            const int FIRST_LITERAL  = literals_ptr[0];
            const int SECOND_LITERAL = literals_ptr[1];

            if (is_literal_satisfied(FIRST_LITERAL, VALUES_PTR)) {
                watch_list[write_index++] =
                    CDCLWatchEntry{CONSTRAINT_INDEX, FIRST_LITERAL};
                read_index++;
                continue;
            }

            const int START_POSITION    = (header.search_position >= 2 &&
                                        header.search_position < CLAUSE_SIZE)
                                              ? header.search_position
                                              : 2;
            int       replacement_index = -1;
            for (int literal_index = START_POSITION;
                 literal_index < CLAUSE_SIZE; literal_index++) {
                if (!is_literal_falsified(literals_ptr[literal_index],
                                          VALUES_PTR)) {
                    replacement_index = literal_index;
                    break;
                }
            }
            if (replacement_index < 0) {
                for (int literal_index = 2; literal_index < START_POSITION;
                     literal_index++) {
                    if (!is_literal_falsified(literals_ptr[literal_index],
                                              VALUES_PTR)) {
                        replacement_index = literal_index;
                        break;
                    }
                }
            }

            if (replacement_index >= 0) {
                const int CANDIDATE_LITERAL = literals_ptr[replacement_index];
                literals_ptr[1]             = CANDIDATE_LITERAL;
                literals_ptr[replacement_index] = SECOND_LITERAL;
                header.search_position          = replacement_index + 1;
                m_watches[CANDIDATE_LITERAL].push_back(
                    CDCLWatchEntry{CONSTRAINT_INDEX, FIRST_LITERAL});
                read_index++;
                continue;
            }

            watch_list[write_index++] =
                CDCLWatchEntry{CONSTRAINT_INDEX, FIRST_LITERAL};
            read_index++;

            if (is_literal_falsified(FIRST_LITERAL, VALUES_PTR)) {
                while (read_index < WATCH_SIZE) {
                    watch_list[write_index++] = watch_list[read_index++];
                }
                watch_list.resize(write_index);
                return CDCLConstraintReference{CDCLConstraintType::CLAUSE,
                                               CONSTRAINT_INDEX};
            } else {
                const int FORCED_VALUE =
                    (literal_sign(FIRST_LITERAL) == 0 ? 1 : 0);
                a_ASSIGN_CALLBACK(
                    literal_variable(FIRST_LITERAL), FORCED_VALUE,
                    CDCLConstraintReference{CDCLConstraintType::CLAUSE,
                                            CONSTRAINT_INDEX});
            }
        }
        watch_list.resize(write_index);
        return CDCLConstraintReference{CDCLConstraintType::NONE,
                                       CDCLCoreConstant::NO_CONSTRAINT};
    }
};
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

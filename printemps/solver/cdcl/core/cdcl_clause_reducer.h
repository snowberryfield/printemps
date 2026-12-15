/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CLAUSE_REDUCER_H__
#define PRINTEMPS_SOLVER_CDCL_CORE_CDCL_CLAUSE_REDUCER_H__

#include "cdcl_core_constants.h"
#include "cdcl_clause_pool.h"
#include "cdcl_watcher.h"
#include "cdcl_variable.h"

namespace printemps::solver::cdcl::core {
/*****************************************************************************/
/**
 * Performs learned clause reduction (garbage collection): identifies locked
 * reason clauses, selects high-LBD deletion candidates via nth_element,
 * compacts the learned suffix of CDCLClausePool, and remaps variable reasons
 * and watch lists.
 */
class CDCLClauseReducer {
   private:
    /*************************************************************************/
    static inline void mark_locked_clauses(
        const int a_ORIGINAL_CLAUSE_COUNT, const int a_TOTAL_CLAUSES,
        const std::vector<CDCLVariable>& a_VARIABLES,
        const std::vector<int>*          a_trail_ptr,
        std::vector<uint8_t>*            a_is_locked_ptr) {
        if (a_trail_ptr != nullptr) {
            for (const int variable_index : *a_trail_ptr) {
                const auto& REASON =
                    a_VARIABLES[variable_index].reason_constraint;
                if (REASON.type == CDCLConstraintType::CLAUSE &&
                    REASON.index >= a_ORIGINAL_CLAUSE_COUNT &&
                    REASON.index < a_TOTAL_CLAUSES) {
                    (*a_is_locked_ptr)[REASON.index - a_ORIGINAL_CLAUSE_COUNT] =
                        1;
                }
            }
        } else {
            for (const auto& variable : a_VARIABLES) {
                if (variable.is_assigned() && variable.reason_constraint.type ==
                                                  CDCLConstraintType::CLAUSE) {
                    const int INDEX = variable.reason_constraint.index;
                    if (INDEX >= a_ORIGINAL_CLAUSE_COUNT &&
                        INDEX < a_TOTAL_CLAUSES) {
                        (*a_is_locked_ptr)[INDEX - a_ORIGINAL_CLAUSE_COUNT] = 1;
                    }
                }
            }
        }
    }

    /*************************************************************************/
    static inline void remap_variable_reasons(
        const int a_ORIGINAL_CLAUSE_COUNT, const int a_TOTAL_CLAUSES,
        const std::vector<int>&    a_OLD_TO_NEW,
        std::vector<CDCLVariable>* a_variables_ptr,
        const std::vector<int>*    a_trail_ptr) {
        auto remap_single = [&](CDCLVariable* a_variable_ptr) {
            if (a_variable_ptr->reason_constraint.type ==
                CDCLConstraintType::CLAUSE) {
                const int OLD_INDEX = a_variable_ptr->reason_constraint.index;
                if (OLD_INDEX >= a_ORIGINAL_CLAUSE_COUNT &&
                    OLD_INDEX < a_TOTAL_CLAUSES) {
                    const int NEW_INDEX =
                        a_OLD_TO_NEW[OLD_INDEX - a_ORIGINAL_CLAUSE_COUNT];
                    if (NEW_INDEX >= 0) {
                        a_variable_ptr->reason_constraint.index = NEW_INDEX;
                    } else {
                        a_variable_ptr->reason_constraint.type =
                            CDCLConstraintType::NONE;
                        a_variable_ptr->reason_constraint.index =
                            CDCLCoreConstant::NO_CONSTRAINT;
                    }
                }
            }
        };

        if (a_trail_ptr != nullptr) {
            for (const int variable_index : *a_trail_ptr) {
                remap_single(&(*a_variables_ptr)[variable_index]);
            }
        } else {
            for (auto& variable : *a_variables_ptr) {
                remap_single(&variable);
            }
        }
    }

   public:
    /*************************************************************************/
    static inline int reduce(
        const double    a_REDUCTION_RATE,
        const int       a_LITERAL_BLOCK_DISTANCE_PROTECTION_THRESHOLD,
        CDCLClausePool* a_clause_pool_ptr, CDCLWatcher* a_watcher_ptr,
        std::vector<CDCLVariable>* a_variables_ptr,
        const std::vector<int>*    a_trail_ptr = nullptr) {
        const int TOTAL_CLAUSES = a_clause_pool_ptr->number_of_clauses();
        const int ORIGINAL_CLAUSE_COUNT =
            a_clause_pool_ptr->number_of_original_clauses();
        const int LEARNED_SLOT_COUNT = TOTAL_CLAUSES - ORIGINAL_CLAUSE_COUNT;
        if (LEARNED_SLOT_COUNT <= 0) {
            return 0;
        }

        std::vector<uint8_t> is_locked(LEARNED_SLOT_COUNT, 0);
        mark_locked_clauses(ORIGINAL_CLAUSE_COUNT, TOTAL_CLAUSES,
                            *a_variables_ptr, a_trail_ptr, &is_locked);

        std::vector<std::pair<int, int>> candidates;
        candidates.reserve(LEARNED_SLOT_COUNT);
        for (int clause_index = ORIGINAL_CLAUSE_COUNT;
             clause_index < TOTAL_CLAUSES; clause_index++) {
            const auto& HEADER = a_clause_pool_ptr->header(clause_index);
            if (!is_locked[clause_index - ORIGINAL_CLAUSE_COUNT] &&
                HEADER.is_learned && !HEADER.is_deleted &&
                HEADER.literal_block_distance >
                    a_LITERAL_BLOCK_DISTANCE_PROTECTION_THRESHOLD) {
                candidates.emplace_back(HEADER.literal_block_distance,
                                        clause_index);
            }
        }

        const int NUMBER_OF_CONSTRAINTS_TO_REMOVE =
            static_cast<int>(candidates.size() * a_REDUCTION_RATE);
        if (NUMBER_OF_CONSTRAINTS_TO_REMOVE <= 0) {
            return 0;
        }

        std::nth_element(candidates.begin(),
                         candidates.begin() + NUMBER_OF_CONSTRAINTS_TO_REMOVE,
                         candidates.end(),
                         [](const std::pair<int, int>& a_LHS,
                            const std::pair<int, int>& a_RHS) {
                             if (a_LHS.first != a_RHS.first) {
                                 return a_LHS.first > a_RHS.first;
                             }
                             return a_LHS.second > a_RHS.second;
                         });

        for (int candidate_index = 0;
             candidate_index < NUMBER_OF_CONSTRAINTS_TO_REMOVE;
             candidate_index++) {
            a_clause_pool_ptr->mark_deleted(candidates[candidate_index].second);
        }

        const bool HAS_LEARNED_BINARY_CLAUSES =
            a_clause_pool_ptr->has_learned_binary_clauses();

        std::vector<int> old_to_new;
        a_clause_pool_ptr->compact_learned_clauses(&old_to_new);

        remap_variable_reasons(ORIGINAL_CLAUSE_COUNT, TOTAL_CLAUSES, old_to_new,
                               a_variables_ptr, a_trail_ptr);
        a_watcher_ptr->remap(ORIGINAL_CLAUSE_COUNT, old_to_new,
                             HAS_LEARNED_BINARY_CLAUSES);

        return NUMBER_OF_CONSTRAINTS_TO_REMOVE;
    }
};
}  // namespace printemps::solver::cdcl::core

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

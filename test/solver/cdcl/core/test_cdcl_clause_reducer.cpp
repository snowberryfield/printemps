/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;
using namespace printemps::solver::cdcl::core;

/*****************************************************************************/
TEST(TestCDCLClauseReducer, reduce) {
    CDCLClausePool            pool;
    CDCLWatcher               watcher(4);
    std::vector<CDCLVariable> variables(4);

    // Original clause (index 0)
    const int ORIGINAL[3] = {make_literal(0, 0), make_literal(1, 0),
                             make_literal(2, 0)};
    pool.append(ORIGINAL, 3, 0, false);
    watcher.attach(0, pool.mutable_literals_data(0), 3, variables, true);
    pool.mark_original_clauses_end();

    // Learned clause 1: high LBD (8), unlocked -> removed (precedes locked!)
    const int LEARNED_REMOVABLE_FIRST[3] = {
        make_literal(1, 1), make_literal(2, 0), make_literal(3, 0)};
    const int REMOVABLE_FIRST_INDEX =
        pool.append(LEARNED_REMOVABLE_FIRST, 3, 8, true);
    watcher.attach(REMOVABLE_FIRST_INDEX,
                   pool.mutable_literals_data(REMOVABLE_FIRST_INDEX), 3,
                   variables, true);

    // Learned clause 2: low LBD (2) -> protected
    const int LEARNED_PROTECTED[3] = {make_literal(0, 1), make_literal(1, 0),
                                      make_literal(3, 0)};
    const int PROTECTED_INDEX      = pool.append(LEARNED_PROTECTED, 3, 2, true);
    watcher.attach(PROTECTED_INDEX, pool.mutable_literals_data(PROTECTED_INDEX),
                   3, variables, true);

    // Learned clause 3: high LBD (6), locked as reason for variable 0
    // Placed AFTER removable clause so compaction shifts its index from 3 -> 2
    const int LEARNED_LOCKED[3] = {make_literal(0, 0), make_literal(2, 1),
                                   make_literal(3, 1)};
    const int LOCKED_INDEX      = pool.append(LEARNED_LOCKED, 3, 6, true);
    watcher.attach(LOCKED_INDEX, pool.mutable_literals_data(LOCKED_INDEX), 3,
                   variables, true);
    variables[0].value          = 1;
    variables[0].decision_level = 1;
    variables[0].reason_constraint =
        CDCLConstraintReference{CDCLConstraintType::CLAUSE, LOCKED_INDEX};

    // Learned clause 4: high LBD (5), unlocked -> candidate for removal
    const int LEARNED_REMOVABLE_SECOND[3] = {
        make_literal(1, 0), make_literal(2, 1), make_literal(3, 0)};
    const int REMOVABLE_SECOND_INDEX =
        pool.append(LEARNED_REMOVABLE_SECOND, 3, 5, true);
    watcher.attach(REMOVABLE_SECOND_INDEX,
                   pool.mutable_literals_data(REMOVABLE_SECOND_INDEX), 3,
                   variables, true);

    const std::vector<int> TRAIL = {0};
    const int              REMOVED_COUNT =
        CDCLClauseReducer::reduce(0.5, 2, &pool, &watcher, &variables, &TRAIL);

    // Among 2 unlocked high-LBD candidates, 50% (= 1, the LBD=8 clause at
    // index 1) is removed, shifting locked clause from index 3 to index 2.
    EXPECT_EQ(1, REMOVED_COUNT);
    EXPECT_EQ(4, pool.number_of_clauses());
    EXPECT_EQ(1, pool.number_of_original_clauses());
    EXPECT_EQ(3, pool.number_of_learned_clauses());
    EXPECT_EQ(CDCLConstraintType::CLAUSE, variables[0].reason_constraint.type);
    EXPECT_EQ(LOCKED_INDEX - 1, variables[0].reason_constraint.index);

    // Fallback path with a_trail_ptr == nullptr scans all variables
    const int SECOND_REMOVED_COUNT =
        CDCLClauseReducer::reduce(1.0, 2, &pool, &watcher, &variables, nullptr);
    EXPECT_EQ(1, SECOND_REMOVED_COUNT);
    EXPECT_EQ(3, pool.number_of_clauses());
    EXPECT_EQ(CDCLConstraintType::CLAUSE, variables[0].reason_constraint.type);
    EXPECT_EQ(2, variables[0].reason_constraint.index);

    // No removable candidates remaining -> returns 0
    EXPECT_EQ(0, CDCLClauseReducer::reduce(1.0, 2, &pool, &watcher, &variables,
                                           nullptr));
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

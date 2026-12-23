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
/// Covers: constructor, setup(), attach(), propagate_binary()
TEST(TestCDCLWatcher, propagate_binary) {
    CDCLWatcher               watcher(3);
    std::vector<CDCLVariable> variables(3);
    int binary_literals[2] = {make_literal(0, 0), make_literal(1, 0)};
    watcher.attach(0, binary_literals, 2, variables);

    // Case 1: Falsifying x0 forces x1 = 1
    {
        std::vector<int8_t> values            = {0, CDCLCoreConstant::NO_VALUE,
                                                 CDCLCoreConstant::NO_VALUE};
        int                 assigned_variable = CDCLCoreConstant::NO_VARIABLE;
        int                 assigned_value    = CDCLCoreConstant::NO_VALUE;
        CDCLConstraintReference assigned_reason;

        const auto CONFLICT = watcher.propagate_binary(
            make_literal(0, 0), values,
            [&](const int a_VARIABLE_INDEX, const int a_VALUE,
                const CDCLConstraintReference& a_REASON) {
                assigned_variable = a_VARIABLE_INDEX;
                assigned_value    = a_VALUE;
                assigned_reason   = a_REASON;
            });

        EXPECT_EQ(CDCLConstraintType::NONE, CONFLICT.type);
        EXPECT_EQ(1, assigned_variable);
        EXPECT_EQ(1, assigned_value);
        EXPECT_EQ(CDCLConstraintType::CLAUSE, assigned_reason.type);
        EXPECT_EQ(0, assigned_reason.index);
    }

    // Case 2: Both literals falsified -> conflict
    {
        std::vector<int8_t> values   = {0, 0, CDCLCoreConstant::NO_VALUE};
        const auto          CONFLICT = watcher.propagate_binary(
            make_literal(0, 0), values,
            [](const int, const int, const CDCLConstraintReference&) {});

        EXPECT_EQ(CDCLConstraintType::CLAUSE, CONFLICT.type);
        EXPECT_EQ(0, CONFLICT.index);
    }
}

/*****************************************************************************/
/// Covers: attach() (size >= 3), propagate_watched(), remap()
TEST(TestCDCLWatcher, propagate_watched) {
    CDCLClausePool            pool;
    CDCLWatcher               watcher(3);
    std::vector<CDCLVariable> variables(3);

    const int CLAUSE_LITERALS[3] = {make_literal(0, 0), make_literal(1, 0),
                                    make_literal(2, 0)};
    const int CLAUSE_INDEX       = pool.append(CLAUSE_LITERALS, 3, 0, false);
    pool.mark_original_clauses_end();

    watcher.attach(CLAUSE_INDEX, pool.mutable_literals_data(CLAUSE_INDEX), 3,
                   variables, true);

    // Case 1: x0 = 0 moves watch to x2 (unassigned), no propagation
    {
        std::vector<int8_t> values    = {0, CDCLCoreConstant::NO_VALUE,
                                         CDCLCoreConstant::NO_VALUE};
        bool                is_called = false;
        const auto          CONFLICT  = watcher.propagate_watched(
            make_literal(0, 0), values, &pool,
            [&](const int, const int, const CDCLConstraintReference&) {
                is_called = true;
            });
        EXPECT_EQ(CDCLConstraintType::NONE, CONFLICT.type);
        EXPECT_FALSE(is_called);
    }

    // Case 2: x0 = 0, x2 = 0 -> unit propagation forces x1 = 1
    {
        std::vector<int8_t> values = {0, CDCLCoreConstant::NO_VALUE, 0};
        int                 assigned_variable = CDCLCoreConstant::NO_VARIABLE;
        int                 assigned_value    = CDCLCoreConstant::NO_VALUE;

        const auto CONFLICT = watcher.propagate_watched(
            make_literal(2, 0), values, &pool,
            [&](const int a_VARIABLE_INDEX, const int a_VALUE,
                const CDCLConstraintReference&) {
                assigned_variable = a_VARIABLE_INDEX;
                assigned_value    = a_VALUE;
            });
        EXPECT_EQ(CDCLConstraintType::NONE, CONFLICT.type);
        EXPECT_EQ(1, assigned_variable);
        EXPECT_EQ(1, assigned_value);
    }

    // Case 3: x0 = 0, x1 = 0, x2 = 0 -> conflict
    {
        std::vector<int8_t> values   = {0, 0, 0};
        const auto          CONFLICT = watcher.propagate_watched(
            make_literal(2, 0), values, &pool,
            [](const int, const int, const CDCLConstraintReference&) {});
        EXPECT_EQ(CDCLConstraintType::CLAUSE, CONFLICT.type);
        EXPECT_EQ(CLAUSE_INDEX, CONFLICT.index);
    }

    // Case 4: remap() drops deleted clauses and remaps surviving watched and
    // binary clauses
    {
        const int LEARNED_THREE[3]    = {make_literal(0, 1), make_literal(1, 1),
                                         make_literal(2, 1)};
        const int LEARNED_THREE_INDEX = pool.append(LEARNED_THREE, 3, 4, true);
        watcher.attach(LEARNED_THREE_INDEX,
                       pool.mutable_literals_data(LEARNED_THREE_INDEX), 3,
                       variables, true);

        const int LEARNED_BINARY[2] = {make_literal(0, 1), make_literal(2, 0)};
        const int LEARNED_BINARY_INDEX =
            pool.append(LEARNED_BINARY, 2, 2, true);
        watcher.attach(LEARNED_BINARY_INDEX,
                       pool.mutable_literals_data(LEARNED_BINARY_INDEX), 2,
                       variables, true);

        pool.mark_deleted(LEARNED_THREE_INDEX);
        std::vector<int> old_to_new;
        pool.compact_learned_clauses(&old_to_new);
        watcher.remap(pool.number_of_original_clauses(), old_to_new, true);

        // Surviving binary clause was remapped from index 2 to index 1
        std::vector<int8_t>     values = {1, 1, CDCLCoreConstant::NO_VALUE};
        CDCLConstraintReference reason;
        const auto              CONFLICT = watcher.propagate_binary(
            make_literal(0, 1), values,
            [&](const int, const int, const CDCLConstraintReference& a_REASON) {
                reason = a_REASON;
            });
        EXPECT_EQ(CDCLConstraintType::NONE, CONFLICT.type);
        EXPECT_EQ(CDCLConstraintType::CLAUSE, reason.type);
        EXPECT_EQ(1, reason.index);
    }
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

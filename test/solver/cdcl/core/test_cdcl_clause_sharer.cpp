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
TEST(TestCDCLClauseSharer, export_import_and_deduplicate) {
    CDCLClauseSharer sharer;
    uint64_t         cursor_thread_0 = 0;
    uint64_t         cursor_thread_1 = 0;

    EXPECT_FALSE(sharer.has_pending_clauses(cursor_thread_0));

    // Export unit clause from thread 0 (duplicate must be ignored)
    sharer.export_clause(0, {make_literal(2, 0)}, 1);
    sharer.export_clause(0, {make_literal(2, 0)}, 1);
    EXPECT_EQ(sharer.total_exported(), 1U);

    // Export binary clause from thread 0 (reversed duplicate must be ignored)
    sharer.export_clause(0, {make_literal(0, 0), make_literal(1, 1)}, 2);
    sharer.export_clause(0, {make_literal(1, 1), make_literal(0, 0)}, 2);
    EXPECT_EQ(sharer.total_exported(), 2U);

    // Thread 0 ignores its own exported clauses
    std::vector<CDCLClauseSharer::SharedClause> imported;
    sharer.import_clauses(0, &cursor_thread_0, &imported);
    EXPECT_TRUE(imported.empty());
    EXPECT_EQ(cursor_thread_0, 2U);

    // Thread 1 receives both clauses from thread 0
    EXPECT_TRUE(sharer.has_pending_clauses(cursor_thread_1));
    sharer.import_clauses(1, &cursor_thread_1, &imported);
    ASSERT_EQ(imported.size(), 2U);
    EXPECT_EQ(imported[0].literals.size(), 1U);
    EXPECT_EQ(imported[1].literals.size(), 2U);
    EXPECT_FALSE(sharer.has_pending_clauses(cursor_thread_1));
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

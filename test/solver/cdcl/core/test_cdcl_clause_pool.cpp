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
/// Covers: constructor, initialize(), append(), mark_original_clauses_end(),
/// literals_data(), size(), header(), number_of_clauses(),
/// number_of_original_clauses(), number_of_learned_clauses(),
/// has_learned_binary_clauses()
TEST(TestCDCLClausePool, append) {
    CDCLClausePool pool;
    EXPECT_EQ(0, pool.number_of_clauses());
    EXPECT_EQ(0, pool.number_of_original_clauses());
    EXPECT_EQ(0, pool.number_of_learned_clauses());
    EXPECT_FALSE(pool.has_learned_binary_clauses());

    const int ORIGINAL_LITERALS[3] = {make_literal(0, 0), make_literal(1, 1),
                                      make_literal(2, 0)};
    const int ORIGINAL_INDEX = pool.append(ORIGINAL_LITERALS, 3, 0, false);
    pool.mark_original_clauses_end();

    EXPECT_EQ(0, ORIGINAL_INDEX);
    EXPECT_EQ(1, pool.number_of_clauses());
    EXPECT_EQ(1, pool.number_of_original_clauses());
    EXPECT_EQ(0, pool.number_of_learned_clauses());
    EXPECT_EQ(3, pool.size(ORIGINAL_INDEX));
    EXPECT_EQ(ORIGINAL_LITERALS[1], pool.literals_data(ORIGINAL_INDEX)[1]);

    const int LEARNED_BINARY[2] = {make_literal(0, 1), make_literal(1, 0)};
    const int LEARNED_INDEX     = pool.append(LEARNED_BINARY, 2, 2, true);
    EXPECT_EQ(1, LEARNED_INDEX);
    EXPECT_EQ(2, pool.number_of_clauses());
    EXPECT_EQ(1, pool.number_of_learned_clauses());
    EXPECT_TRUE(pool.has_learned_binary_clauses());
    EXPECT_EQ(2U, pool.header(LEARNED_INDEX).literal_block_distance);
    EXPECT_EQ(1U, pool.header(LEARNED_INDEX).is_learned);

    pool.initialize();
    EXPECT_EQ(0, pool.number_of_clauses());
    EXPECT_FALSE(pool.has_learned_binary_clauses());
}

/*****************************************************************************/
/// Covers: mark_deleted(), compact_learned_clauses()
TEST(TestCDCLClausePool, compact_learned_clauses) {
    CDCLClausePool pool;

    const int ORIGINAL_LITERALS[3] = {make_literal(0, 0), make_literal(1, 0),
                                      make_literal(2, 0)};
    pool.append(ORIGINAL_LITERALS, 3, 0, false);
    pool.mark_original_clauses_end();

    const int LEARNED_FIRST[3]  = {make_literal(0, 1), make_literal(1, 1),
                                   make_literal(2, 1)};
    const int LEARNED_SECOND[2] = {make_literal(1, 0), make_literal(2, 1)};
    const int FIRST_INDEX       = pool.append(LEARNED_FIRST, 3, 4, true);
    const int SECOND_INDEX      = pool.append(LEARNED_SECOND, 2, 2, true);

    pool.mark_deleted(FIRST_INDEX);

    std::vector<int> old_to_new;
    pool.compact_learned_clauses(&old_to_new);

    ASSERT_EQ(2U, old_to_new.size());
    EXPECT_EQ(CDCLCoreConstant::NO_CONSTRAINT, old_to_new[0]);
    EXPECT_EQ(1, old_to_new[1]);
    EXPECT_EQ(2, pool.number_of_clauses());
    EXPECT_EQ(1, pool.number_of_original_clauses());
    EXPECT_EQ(1, pool.number_of_learned_clauses());
    EXPECT_TRUE(pool.has_learned_binary_clauses());
    EXPECT_EQ(2, pool.size(1));
    EXPECT_EQ(LEARNED_SECOND[0], pool.literals_data(1)[0]);
    EXPECT_EQ(LEARNED_SECOND[1], pool.literals_data(1)[1]);
    (void)SECOND_INDEX;
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

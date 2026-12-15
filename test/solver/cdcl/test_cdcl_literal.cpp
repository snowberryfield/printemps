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
TEST(TestCDCLLiteral, make_literal) {
    // Variable index 3, positive polarity (sign = 0)
    const int LITERAL_POSITIVE = make_literal(3, 0);
    EXPECT_EQ(literal_variable(LITERAL_POSITIVE), 3);
    EXPECT_EQ(literal_sign(LITERAL_POSITIVE), 0);

    // Variable index 3, negative polarity (sign = 1)
    const int LITERAL_NEGATIVE = make_literal(3, 1);
    EXPECT_EQ(literal_variable(LITERAL_NEGATIVE), 3);
    EXPECT_EQ(literal_sign(LITERAL_NEGATIVE), 1);

    // Literal negate
    EXPECT_EQ(literal_negate(LITERAL_POSITIVE), LITERAL_NEGATIVE);
    EXPECT_EQ(literal_negate(LITERAL_NEGATIVE), LITERAL_POSITIVE);
}

/*****************************************************************************/
TEST(TestCDCLClausePool, append_and_compact) {
    CDCLClausePool pool;
    EXPECT_EQ(pool.number_of_clauses(), 0);
    EXPECT_EQ(pool.number_of_original_clauses(), 0);
    EXPECT_EQ(pool.number_of_learned_clauses(), 0);

    const int ORIGINAL_LITERALS[2] = {make_literal(0, 0), make_literal(1, 1)};
    const int ORIGINAL_INDEX = pool.append(ORIGINAL_LITERALS, 2, 0, false);
    EXPECT_EQ(ORIGINAL_INDEX, 0);
    pool.mark_original_clauses_end();
    EXPECT_EQ(pool.number_of_original_clauses(), 1);
    EXPECT_EQ(pool.number_of_learned_clauses(), 0);

    const int LEARNED_FIRST[3]  = {make_literal(0, 1), make_literal(1, 0),
                                   make_literal(2, 0)};
    const int LEARNED_SECOND[2] = {make_literal(1, 1), make_literal(2, 1)};
    const int FIRST_INDEX       = pool.append(LEARNED_FIRST, 3, 3, true);
    const int SECOND_INDEX      = pool.append(LEARNED_SECOND, 2, 2, true);
    EXPECT_EQ(FIRST_INDEX, 1);
    EXPECT_EQ(SECOND_INDEX, 2);
    EXPECT_EQ(pool.number_of_learned_clauses(), 2);
    EXPECT_TRUE(pool.has_learned_binary_clauses());

    pool.mark_deleted(FIRST_INDEX);
    std::vector<int> old_to_new;
    pool.compact_learned_clauses(&old_to_new);
    EXPECT_EQ(pool.number_of_clauses(), 2);
    EXPECT_EQ(pool.number_of_original_clauses(), 1);
    EXPECT_EQ(pool.number_of_learned_clauses(), 1);
    EXPECT_EQ(old_to_new[0], CDCLCoreConstant::NO_CONSTRAINT);
    EXPECT_EQ(old_to_new[1], 1);
    EXPECT_EQ(pool.size(1), 2);
    EXPECT_EQ(pool.literals_data(1)[0], LEARNED_SECOND[0]);
    EXPECT_EQ(pool.literals_data(1)[1], LEARNED_SECOND[1]);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

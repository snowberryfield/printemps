/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;

class TestReductionMessage : public ::testing::Test {};

/*****************************************************************************/
TEST_F(TestReductionMessage, variable_fixed) {
    const auto MESSAGE_WITHOUT_CONSTRAINT =
        preprocess::reduction_message::variable_fixed("x", 0,
                                                      "insensitive variable");
    EXPECT_EQ("Fix variable: x = 0 (insensitive variable)",
              MESSAGE_WITHOUT_CONSTRAINT);

    const auto MESSAGE_WITH_CONSTRAINT =
        preprocess::reduction_message::variable_fixed(
            "x", 5, "implicit fixed variable", "c0");
    EXPECT_EQ("Fix variable: x = 5 (implicit fixed variable, constraint: c0)",
              MESSAGE_WITH_CONSTRAINT);
}

/*****************************************************************************/
TEST_F(TestReductionMessage, constraint_removed) {
    const auto MESSAGE = preprocess::reduction_message::constraint_removed(
        "c0", "duplicated constraint");
    EXPECT_EQ("Remove constraint: c0 (duplicated constraint)", MESSAGE);
}

/*****************************************************************************/
TEST_F(TestReductionMessage, constraints_removed) {
    const auto MESSAGE = preprocess::reduction_message::constraints_removed(
        "c0", "c1", "implicit equality constraint");
    EXPECT_EQ("Remove constraints: c0, c1 (implicit equality constraint)",
              MESSAGE);
}

/*****************************************************************************/
TEST_F(TestReductionMessage, bound_tightened) {
    const auto MESSAGE_LOWER = preprocess::reduction_message::bound_tightened(
        "x", true, 0, 5, "bound tightening", "c0");
    EXPECT_EQ(
        "Tighten variable lower bound: x from 0 to 5 (bound tightening, "
        "constraint: c0)",
        MESSAGE_LOWER);

    const auto MESSAGE_UPPER = preprocess::reduction_message::bound_tightened(
        "x", false, 10, 5, "bound tightening", "c0");
    EXPECT_EQ(
        "Tighten variable upper bound: x from 10 to 5 (bound tightening, "
        "constraint: c0)",
        MESSAGE_UPPER);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

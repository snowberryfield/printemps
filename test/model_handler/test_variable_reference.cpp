/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#include <gtest/gtest.h>
#include <printemps.h>

namespace {
using namespace printemps;

/*****************************************************************************/
TEST(TestVariableReference, initialize) {
    model_handler::VariableReference<int, double> reference;

    EXPECT_TRUE(reference.variable_ptrs.empty());
    EXPECT_TRUE(reference.mutable_variable_ptrs.empty());
    EXPECT_TRUE(reference.fixed_variable_ptrs.empty());
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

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
TEST(TestVariableTypeReference, initialize) {
    model_handler::VariableTypeReference<int, double> reference;

    EXPECT_TRUE(reference.binary_variable_ptrs.empty());
    EXPECT_TRUE(reference.integer_variable_ptrs.empty());
    EXPECT_TRUE(reference.selection_variable_ptrs.empty());
    EXPECT_TRUE(reference.dependent_binary_variable_ptrs.empty());
    EXPECT_TRUE(reference.dependent_integer_variable_ptrs.empty());
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

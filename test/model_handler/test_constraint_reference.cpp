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
TEST(TestConstraintReference, initialize) {
    model_handler::ConstraintReference<int, double> reference;

    EXPECT_TRUE(reference.constraint_ptrs.empty());
    EXPECT_TRUE(reference.enabled_constraint_ptrs.empty());
    EXPECT_TRUE(reference.disabled_constraint_ptrs.empty());
}
}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

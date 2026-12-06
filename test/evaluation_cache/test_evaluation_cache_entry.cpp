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
TEST(TestEvaluationCacheEntry, set_cached_iteration) {
    using namespace printemps::evaluation_cache;
    EvaluationCacheTag entry;
    EXPECT_EQ(0, entry.cached_iteration);
    EXPECT_EQ(0, entry.direct_invalidated_iteration);

    entry.set_cached_iteration(42);
    EXPECT_EQ(42, entry.cached_iteration);
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

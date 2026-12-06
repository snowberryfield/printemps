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
TEST(TestMemoryUtility, get_current_rss_bytes) {
    const std::size_t rss_bytes = utility::get_current_rss_bytes();
    EXPECT_GT(rss_bytes, 0u);
}

/*****************************************************************************/
TEST(TestMemoryUtility, get_peak_rss_bytes) {
    const std::size_t peak_bytes = utility::get_peak_rss_bytes();
    EXPECT_GT(peak_bytes, 0u);
}

/*****************************************************************************/
TEST(TestMemoryUtility, get_current_rss_mb) {
    const std::size_t rss_bytes = utility::get_current_rss_bytes();
    const double      rss_mb    = utility::get_current_rss_mb();
    EXPECT_GT(rss_mb, 0.0);
    EXPECT_NEAR(rss_mb, static_cast<double>(rss_bytes) / (1024.0 * 1024.0),
                1e-6);
}

/*****************************************************************************/
TEST(TestMemoryUtility, get_peak_rss_mb) {
    const std::size_t peak_bytes = utility::get_peak_rss_bytes();
    const double      peak_mb    = utility::get_peak_rss_mb();
    EXPECT_GT(peak_mb, 0.0);
    EXPECT_NEAR(peak_mb, static_cast<double>(peak_bytes) / (1024.0 * 1024.0),
                1e-6);
}

/*****************************************************************************/
TEST(TestMemoryUtility, allocation_increase) {
    const double before_mb = utility::get_current_rss_mb();
    {
        std::vector<char> large_buffer(20 * 1024 * 1024, 1);  // 20MB
        const double      during_mb = utility::get_current_rss_mb();
        EXPECT_GE(during_mb, before_mb);
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

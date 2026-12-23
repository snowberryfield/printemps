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
    const std::size_t RSS_BYTES = utility::get_current_rss_bytes();
    EXPECT_GT(RSS_BYTES, 0u);
}

/*****************************************************************************/
TEST(TestMemoryUtility, get_peak_rss_bytes) {
    const std::size_t PEAK_BYTES = utility::get_peak_rss_bytes();
    EXPECT_GT(PEAK_BYTES, 0u);
}

/*****************************************************************************/
TEST(TestMemoryUtility, get_current_rss_mb) {
    const std::size_t RSS_BYTES = utility::get_current_rss_bytes();
    const double      RSS_MB    = utility::get_current_rss_mb();
    EXPECT_GT(RSS_MB, 0.0);
    EXPECT_NEAR(RSS_MB, static_cast<double>(RSS_BYTES) / (1024.0 * 1024.0),
                1e-6);
}

/*****************************************************************************/
TEST(TestMemoryUtility, get_peak_rss_mb) {
    const std::size_t PEAK_BYTES = utility::get_peak_rss_bytes();
    const double      PEAK_MB    = utility::get_peak_rss_mb();
    EXPECT_GT(PEAK_MB, 0.0);
    EXPECT_NEAR(PEAK_MB, static_cast<double>(PEAK_BYTES) / (1024.0 * 1024.0),
                1e-6);
}

/*****************************************************************************/
TEST(TestMemoryUtility, allocation_increase) {
    const double BEFORE_MB = utility::get_current_rss_mb();
    {
        std::vector<char> large_buffer(20 * 1024 * 1024, 1);  // 20MB
        const double      DURING_MB = utility::get_current_rss_mb();
        EXPECT_GE(DURING_MB, BEFORE_MB);
    }
}

}  // namespace
/*****************************************************************************/
// END
/*****************************************************************************/

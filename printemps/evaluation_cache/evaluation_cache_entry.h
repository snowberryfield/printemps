/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_EVALUATION_CACHE_EVALUATION_CACHE_ENTRY_H__
#define PRINTEMPS_EVALUATION_CACHE_EVALUATION_CACHE_ENTRY_H__

#include <cstdint>

namespace printemps::evaluation_cache {
/*****************************************************************************/
struct alignas(4) EvaluationCacheTag {
    std::uint16_t cached_iteration             = 0;
    std::uint16_t direct_invalidated_iteration = 0;

    /*************************************************************************/
    inline void set_cached_iteration(const std::uint16_t a_ITERATION) noexcept {
        this->cached_iteration = a_ITERATION;
    }
};

static_assert(sizeof(EvaluationCacheTag) == 4,
              "EvaluationCacheTag size must be 4 bytes");

using EvaluationCacheEntry = EvaluationCacheTag;

}  // namespace printemps::evaluation_cache

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

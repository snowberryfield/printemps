/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_PROFILER_PROFILE_SCOPE_H__
#define PRINTEMPS_UTILITY_PROFILER_PROFILE_SCOPE_H__

#include "profile_node.h"

namespace printemps::utility::profiler {
/*****************************************************************************/
class Profiler;
Profiler* get_active_profiler(void) noexcept;

/*****************************************************************************/
class ProfileScope {
   private:
    ProfileNode* m_node_ptr;
    ProfileNode* m_previous_parent_ptr;
    Profiler*    m_profiler_ptr;

   public:
    inline ProfileScope(const char*   a_NAME,
                        ProfileNode** a_cached_node_ptr) noexcept;

    inline ~ProfileScope(void) noexcept;
};

}  // namespace printemps::utility::profiler

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

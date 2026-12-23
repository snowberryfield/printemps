/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_PROFILER_PROFILER_H__
#define PRINTEMPS_UTILITY_PROFILER_PROFILER_H__

#include <cstdio>
#include <string>
#include <vector>

#include "../console_utility.h"
#include "../json/json.h"
#include "../time_keeper.h"
#include "profile_node.h"
#include "profile_scope.h"

#if defined(__GNUC__) || defined(__clang__)
#define PRINTEMPS_PROFILER_LIKELY(x) __builtin_expect(!!(x), 1)
#define PRINTEMPS_PROFILER_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
#define PRINTEMPS_PROFILER_LIKELY(x) (x)
#define PRINTEMPS_PROFILER_UNLIKELY(x) (x)
#endif

namespace printemps::utility::profiler {
/*****************************************************************************/
class Profiler {
   private:
    ProfileNode  m_root;
    ProfileNode* m_current_node_ptr;
    bool         m_is_enabled;

    static constexpr std::size_t SECTION_CONTENT_WIDTH = 44;
    static constexpr const char* PROFILER_SEPARATOR =
        "----------------------------------------------+-----------+-----------"
        "+---------";
    static constexpr const char* PROFILER_HEADER =
        " Section                                      |  Time (s) |  Avg. (s) "
        "|  Ratio  ";

    /*************************************************************************/
    static inline std::string format_section_name(const std::string& a_INDENT,
                                                  const std::string& a_NAME) {
        const std::string DISPLAY_NAME = a_INDENT + a_NAME;
        if (DISPLAY_NAME.size() > SECTION_CONTENT_WIDTH) {
            return DISPLAY_NAME.substr(0, SECTION_CONTENT_WIDTH - 3) + "...";
        }
        return DISPLAY_NAME;
    }

    /*************************************************************************/
    inline json::JSONObject node_to_json(const ProfileNode* a_NODE_PTR) const {
        json::JSONObject object;
        object.emplace_back("name", a_NODE_PTR->name);
        object.emplace_back("total_time", a_NODE_PTR->total_time);
        if (!a_NODE_PTR->children.empty()) {
            object.emplace_back("other_time", a_NODE_PTR->other_time());
        }
        object.emplace_back("count", a_NODE_PTR->count);

        if (!a_NODE_PTR->children.empty()) {
            json::JSONArray children_array;
            for (const auto* child : a_NODE_PTR->children) {
                children_array.emplace_back(this->node_to_json(child));
            }
            object.emplace_back("children", children_array);
        }
        return object;
    }

    /*************************************************************************/
    inline void append_node_recursive(std::string*       a_output_ptr,
                                      const ProfileNode* a_NODE_PTR,
                                      const int          a_DEPTH,
                                      const double       a_TOTAL_TIME) const {
        const std::string INDENT(static_cast<std::size_t>(a_DEPTH), ' ');
        const std::string DISPLAY_NAME =
            format_section_name(INDENT, a_NODE_PTR->name);

        const double AVERAGE = a_NODE_PTR->count > 0
                                   ? a_NODE_PTR->total_time /
                                         static_cast<double>(a_NODE_PTR->count)
                                   : 0.0;
        const double RATIO   = a_TOTAL_TIME > 0.0
                                   ? a_NODE_PTR->total_time / a_TOTAL_TIME * 100.0
                                   : 0.0;

        char row[160];
        std::snprintf(row, sizeof(row), " %-44s | %9.3e | %9.3e | %6.2f%% \n",
                      DISPLAY_NAME.c_str(), a_NODE_PTR->total_time, AVERAGE,
                      RATIO);
        a_output_ptr->append(row);

        // Recursively append children
        for (const auto* child : a_NODE_PTR->children) {
            this->append_node_recursive(a_output_ptr, child, a_DEPTH + 1,
                                        a_TOTAL_TIME);
        }

        // Append (other) time if the node has children and unaccounted time
        if (!a_NODE_PTR->children.empty()) {
            const double OTHER = a_NODE_PTR->other_time();
            const double OTHER_RATIO =
                a_TOTAL_TIME > 0.0 ? OTHER / a_TOTAL_TIME * 100.0 : 0.0;
            const double OTHER_AVERAGE =
                a_NODE_PTR->count > 0
                    ? OTHER / static_cast<double>(a_NODE_PTR->count)
                    : 0.0;

            const std::string OTHER_NAME =
                format_section_name(INDENT, " (other)");
            char other_row[160];
            std::snprintf(other_row, sizeof(other_row),
                          " %-44s | %9.3e | %9.3e | %6.2f%% \n",
                          OTHER_NAME.c_str(), OTHER, OTHER_AVERAGE,
                          OTHER_RATIO);
            a_output_ptr->append(other_row);
        }
    }

   public:
    /*************************************************************************/
    Profiler(void)
        : m_root("root", nullptr),
          m_current_node_ptr(&m_root),
          m_is_enabled(true) {
    }

    /*************************************************************************/
    Profiler(const Profiler& a_OTHER)
        : m_root(a_OTHER.m_root, nullptr),
          m_current_node_ptr(&m_root),
          m_is_enabled(a_OTHER.m_is_enabled) {
    }

    /*************************************************************************/
    Profiler& operator=(const Profiler& a_OTHER) {
        if (this != &a_OTHER) {
            m_root.~ProfileNode();
            new (&m_root) ProfileNode(a_OTHER.m_root, nullptr);
            m_current_node_ptr = &m_root;
            m_is_enabled       = a_OTHER.m_is_enabled;
        }
        return *this;
    }

    /*************************************************************************/
    inline void set_enabled(const bool a_IS_ENABLED) noexcept {
        m_is_enabled = a_IS_ENABLED;
    }

    /*************************************************************************/
    inline bool is_enabled(void) const noexcept {
        return m_is_enabled;
    }

    /*************************************************************************/
    inline ProfileNode* root(void) noexcept {
        return &m_root;
    }

    /*************************************************************************/
    inline const ProfileNode* root(void) const noexcept {
        return &m_root;
    }

    /*************************************************************************/
    inline ProfileNode* current_node(void) noexcept {
        return m_current_node_ptr;
    }

    /*************************************************************************/
    inline void reset(void) noexcept {
        m_root.reset();
        m_current_node_ptr = &m_root;
    }

    /*************************************************************************/
    inline ProfileNode* resolve_node(const char*   a_NAME,
                                     ProfileNode** a_cached_node_ptr) {
        ProfileNode* cached_ptr = *a_cached_node_ptr;
        if (PRINTEMPS_PROFILER_LIKELY(cached_ptr != nullptr &&
                                      cached_ptr->parent_ptr ==
                                          m_current_node_ptr)) {
            return cached_ptr;
        }
        ProfileNode* resolved_ptr =
            m_current_node_ptr->find_or_create_child(a_NAME);
        *a_cached_node_ptr = resolved_ptr;
        return resolved_ptr;
    }

    /*************************************************************************/
    inline void start_node(ProfileNode* a_node_ptr) noexcept {
        m_current_node_ptr     = a_node_ptr;
        a_node_ptr->start_time = TimeKeeper::get_time();
        a_node_ptr->count++;
    }

    /*************************************************************************/
    inline void stop_node(ProfileNode* a_node_ptr,
                          ProfileNode* a_previous_node_ptr) noexcept {
        const double NOW = TimeKeeper::get_time();
        a_node_ptr->total_time += (NOW - a_node_ptr->start_time);
        m_current_node_ptr = a_previous_node_ptr;
    }

    /*************************************************************************/
    inline double total_time(void) const noexcept {
        return m_root.children_total_time();
    }

    /*************************************************************************/
    inline json::JSONObject to_json(void) const {
        json::JSONObject object;
        json::JSONArray  root_children;
        for (const auto* child : m_root.children) {
            root_children.emplace_back(this->node_to_json(child));
        }
        object.emplace_back("profiler", root_children);
        return object;
    }

    /*************************************************************************/
    inline std::string create_report_table(void) const {
        if (m_root.children.empty()) {
            return "";
        }

        const double TOTAL = this->total_time();
        std::string  output;

        output.append(PROFILER_SEPARATOR);
        output.push_back('\n');
        output.append(PROFILER_HEADER);
        output.push_back('\n');
        output.append(PROFILER_SEPARATOR);
        output.push_back('\n');

        for (const auto* child : m_root.children) {
            this->append_node_recursive(&output, child, 0, TOTAL);
        }

        output.append(PROFILER_SEPARATOR);
        output.push_back('\n');
        char total_row[160];
        std::snprintf(total_row, sizeof(total_row),
                      " %-44s | %9.3e |           | %6.2f%% \n", "Total", TOTAL,
                      100.0);
        output.append(total_row);
        output.append(PROFILER_SEPARATOR);

        return output;
    }

    /*************************************************************************/
    inline void print_report(const bool a_IS_ENABLED_PRINT) const {
        if (!a_IS_ENABLED_PRINT || m_root.children.empty()) {
            return;
        }

        print_message("Profiling report.", a_IS_ENABLED_PRINT);
        std::cout << this->create_report_table() << std::endl;
    }

    /*************************************************************************/
    inline void write_json(const std::string& a_FILE_NAME) const {
        json::write_json_object(this->to_json(), a_FILE_NAME);
    }
};

/*****************************************************************************/
inline thread_local Profiler* g_active_profiler_ptr = nullptr;

/*****************************************************************************/
inline Profiler* get_active_profiler(void) noexcept {
    return g_active_profiler_ptr;
}

/*****************************************************************************/
inline void set_active_profiler(Profiler* a_profiler_ptr) noexcept {
    g_active_profiler_ptr = a_profiler_ptr;
}

/*****************************************************************************/
inline ProfileScope::ProfileScope(const char*   a_NAME,
                                  ProfileNode** a_cached_node_ptr) noexcept
    : m_node_ptr(nullptr),
      m_previous_parent_ptr(nullptr),
      m_profiler_ptr(g_active_profiler_ptr) {
    if (PRINTEMPS_PROFILER_LIKELY(m_profiler_ptr != nullptr &&
                                  m_profiler_ptr->is_enabled())) {
        m_previous_parent_ptr = m_profiler_ptr->current_node();
        m_node_ptr = m_profiler_ptr->resolve_node(a_NAME, a_cached_node_ptr);
        m_profiler_ptr->start_node(m_node_ptr);
    }
}

/*****************************************************************************/
inline ProfileScope::~ProfileScope(void) noexcept {
    if (PRINTEMPS_PROFILER_LIKELY(m_node_ptr != nullptr)) {
        m_profiler_ptr->stop_node(m_node_ptr, m_previous_parent_ptr);
    }
}

/*****************************************************************************/
#define PRINTEMPS_PROFILER_CONCAT_INNER(a, b) a##b
#define PRINTEMPS_PROFILER_CONCAT(a, b) PRINTEMPS_PROFILER_CONCAT_INNER(a, b)

#define PROFILE(NAME)                                                      \
    static ::printemps::utility::profiler::ProfileNode*                    \
        PRINTEMPS_PROFILER_CONCAT(_prof_cached_node_, __LINE__) = nullptr; \
    if (::printemps::utility::profiler::ProfileScope                       \
            PRINTEMPS_PROFILER_CONCAT(_prof_scope_, __LINE__)(             \
                NAME,                                                      \
                &PRINTEMPS_PROFILER_CONCAT(_prof_cached_node_, __LINE__)); \
        true)

}  // namespace printemps::utility::profiler

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

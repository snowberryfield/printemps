/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_PROFILER_PROFILE_NODE_H__
#define PRINTEMPS_UTILITY_PROFILER_PROFILE_NODE_H__

#include <algorithm>
#include <string>
#include <vector>

namespace printemps::utility::profiler {
/*****************************************************************************/
struct ProfileNode {
    std::string               name;
    ProfileNode*              parent_ptr;
    std::vector<ProfileNode*> children;
    double                    total_time;
    double                    start_time;
    long long                 count;

    /*************************************************************************/
    ProfileNode(const std::string& a_NAME       = "",
                ProfileNode*       a_parent_ptr = nullptr)
        : name(a_NAME),
          parent_ptr(a_parent_ptr),
          children(),
          total_time(0.0),
          start_time(0.0),
          count(0) {
    }

    /*************************************************************************/
    ProfileNode(const ProfileNode& a_OTHER, ProfileNode* a_parent_ptr = nullptr)
        : name(a_OTHER.name),
          parent_ptr(a_parent_ptr),
          children(),
          total_time(a_OTHER.total_time),
          start_time(a_OTHER.start_time),
          count(a_OTHER.count) {
        for (const auto* child : a_OTHER.children) {
            this->children.push_back(new ProfileNode(*child, this));
        }
    }

    /*************************************************************************/
    ~ProfileNode(void) {
        for (auto* child : this->children) {
            delete child;
        }
        this->children.clear();
    }

    ProfileNode& operator=(const ProfileNode&) = delete;

    /*************************************************************************/
    inline ProfileNode* find_or_create_child(const char* a_NAME) {
        for (auto* child : this->children) {
            if (child->name == a_NAME) {
                return child;
            }
        }
        auto* new_child = new ProfileNode(a_NAME, this);
        this->children.push_back(new_child);
        return new_child;
    }

    /*************************************************************************/
    inline void reset(void) noexcept {
        this->total_time = 0.0;
        this->start_time = 0.0;
        this->count      = 0;
        for (auto* child : this->children) {
            child->reset();
        }
    }

    /*************************************************************************/
    inline double children_total_time(void) const noexcept {
        double sum = 0.0;
        for (const auto* child : this->children) {
            sum += child->total_time;
        }
        return sum;
    }

    /*************************************************************************/
    inline double other_time(void) const noexcept {
        if (this->children.empty()) {
            return 0.0;
        }
        const double DIFF = this->total_time - this->children_total_time();
        return DIFF > 0.0 ? DIFF : 0.0;
    }
};

}  // namespace printemps::utility::profiler

#endif
/*****************************************************************************/
// END
/*****************************************************************************/

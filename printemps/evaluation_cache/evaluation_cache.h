/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_EVALUATION_CACHE_EVALUATION_CACHE_H__
#define PRINTEMPS_EVALUATION_CACHE_EVALUATION_CACHE_H__

#include <vector>
#include <string>
#include <algorithm>
#include <cstdint>
#include <unordered_map>

#include "evaluation_cache_disabled_reason.h"
#include "evaluation_cache_entry.h"
#include "../neighborhood/move.h"
#include "../model_component/variable.h"
#include "../solution/evaluation_score_diff.h"
#include "../option/option.h"
#include "../utility/bit_array.h"

namespace printemps::model {
template <class T_Variable, class T_Expression>
class Model;
}  // namespace printemps::model

namespace printemps::evaluation_cache {

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class EvaluationCache {
   private:
    bool                          m_is_enabled             = true;
    double                        m_expected_survival_rate = 1.0;
    EvaluationCacheDisabledReason m_disabled_reason =
        EvaluationCacheDisabledReason::None;
    std::string m_disabled_reason_detail = "";

    std::vector<int> m_global_to_mutable_variable_indices;
    std::vector<int> m_mutable_to_global_variable_indices;

    int m_number_of_binary_variables        = 0;
    int m_number_of_integer_variables       = 0;
    int m_number_of_univariable_moves       = 0;
    int m_number_of_static_bivariable_moves = 0;
    int m_dynamic_move_capacity             = 0;
    int m_registered_dynamic_move_count     = 0;

    std::vector<EvaluationCacheTag>            m_tags;
    std::vector<solution::EvaluationScoreDiff> m_differences;
    std::vector<std::pair<int, int>> m_bivariable_variable_global_indices;
    std::vector<std::uint16_t>       m_variable_invalidated_iterations;
    std::uint16_t                    m_global_invalidated_iteration = 0;

    std::vector<int>  m_interference_variable_offsets;
    std::vector<int>  m_interference_variable_indices;
    utility::BitFlags m_is_dense_variable;

    model::Model<T_Variable, T_Expression> *m_model_ptr = nullptr;

    int64_t m_cache_hits   = 0;
    int64_t m_cache_misses = 0;

   public:
    /*************************************************************************/
    EvaluationCache(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_is_enabled             = true;
        m_expected_survival_rate = 1.0;
        m_disabled_reason        = EvaluationCacheDisabledReason::None;
        m_disabled_reason_detail.clear();
        m_global_to_mutable_variable_indices.clear();
        m_mutable_to_global_variable_indices.clear();
        m_number_of_binary_variables        = 0;
        m_number_of_integer_variables       = 0;
        m_number_of_univariable_moves       = 0;
        m_number_of_static_bivariable_moves = 0;
        m_dynamic_move_capacity             = 0;
        m_registered_dynamic_move_count     = 0;
        m_tags.clear();
        m_differences.clear();
        m_bivariable_variable_global_indices.clear();
        m_variable_invalidated_iterations.clear();
        m_global_invalidated_iteration = 0;
        m_interference_variable_offsets.clear();
        m_interference_variable_indices.clear();
        m_is_dense_variable.clear();
        m_model_ptr    = nullptr;
        m_cache_hits   = 0;
        m_cache_misses = 0;
    }

    /*************************************************************************/
    inline void setup(
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            &a_MUTABLE_BINARY_VARIABLE_PTRS,
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            &a_MUTABLE_INTEGER_VARIABLE_PTRS,
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            &a_MUTABLE_SELECTION_VARIABLE_PTRS,
        model::Model<T_Variable, T_Expression> *a_model_ptr,
        const option::Option                   &a_OPTION) {
        this->initialize();
        m_model_ptr = a_model_ptr;
        m_number_of_binary_variables =
            static_cast<int>(a_MUTABLE_BINARY_VARIABLE_PTRS.size());
        m_number_of_integer_variables =
            static_cast<int>(a_MUTABLE_INTEGER_VARIABLE_PTRS.size());
        const int NUMBER_OF_SELECTION_VARIABLES =
            static_cast<int>(a_MUTABLE_SELECTION_VARIABLE_PTRS.size());
        const int NUMBER_OF_MUTABLE_VARIABLES = m_number_of_binary_variables +
                                                m_number_of_integer_variables +
                                                NUMBER_OF_SELECTION_VARIABLES;
        m_number_of_univariable_moves =
            m_number_of_binary_variables + 4 * m_number_of_integer_variables;
        m_number_of_static_bivariable_moves = 0;
        m_dynamic_move_capacity             = 0;
        m_registered_dynamic_move_count     = 0;

        std::vector<model_component::Variable<T_Variable, T_Expression> *>
            mutable_variable_ptrs;
        mutable_variable_ptrs.reserve(NUMBER_OF_MUTABLE_VARIABLES);
        mutable_variable_ptrs.insert(mutable_variable_ptrs.end(),
                                     a_MUTABLE_BINARY_VARIABLE_PTRS.begin(),
                                     a_MUTABLE_BINARY_VARIABLE_PTRS.end());
        mutable_variable_ptrs.insert(mutable_variable_ptrs.end(),
                                     a_MUTABLE_INTEGER_VARIABLE_PTRS.begin(),
                                     a_MUTABLE_INTEGER_VARIABLE_PTRS.end());
        mutable_variable_ptrs.insert(mutable_variable_ptrs.end(),
                                     a_MUTABLE_SELECTION_VARIABLE_PTRS.begin(),
                                     a_MUTABLE_SELECTION_VARIABLE_PTRS.end());

        const int TOTAL_MODEL_VARIABLES =
            (a_model_ptr != nullptr)
                ? a_model_ptr->reference().number_of_variables()
                : 0;

        m_global_to_mutable_variable_indices.assign(TOTAL_MODEL_VARIABLES, -1);
        m_mutable_to_global_variable_indices.assign(NUMBER_OF_MUTABLE_VARIABLES,
                                                    -1);
        for (int i = 0; i < NUMBER_OF_MUTABLE_VARIABLES; i++) {
            const auto &VARIABLE     = *mutable_variable_ptrs[i];
            const int   GLOBAL_INDEX = VARIABLE.global_index();
            if (GLOBAL_INDEX >= 0 && GLOBAL_INDEX < TOTAL_MODEL_VARIABLES) {
                m_global_to_mutable_variable_indices[GLOBAL_INDEX] = i;
            }
            m_mutable_to_global_variable_indices[i] = GLOBAL_INDEX;
        }

        this->setup_cache_parameters(
            a_OPTION.evaluation_cache.is_enabled,
            a_OPTION.evaluation_cache.max_edge_count,
            a_OPTION.evaluation_cache.survival_rate_threshold,
            a_OPTION.evaluation_cache.screening_rate_threshold,
            a_OPTION.evaluation_cache.dense_variable_rate_threshold,
            a_OPTION.parallel.is_enabled_preprocess_parallelization,
            a_OPTION.parallel.number_of_threads_preprocess,
            mutable_variable_ptrs);
    }

    /*************************************************************************/
    inline void setup(
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            &a_MUTABLE_BINARY_VARIABLE_PTRS,
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
                                               &a_MUTABLE_INTEGER_VARIABLE_PTRS,
        model::Model<T_Variable, T_Expression> *a_model_ptr,
        const option::Option                   &a_OPTION) {
        this->setup(a_MUTABLE_BINARY_VARIABLE_PTRS,
                    a_MUTABLE_INTEGER_VARIABLE_PTRS, {}, a_model_ptr, a_OPTION);
    }

    /*************************************************************************/
    inline bool is_enabled(void) const noexcept {
        return m_is_enabled && !m_tags.empty();
    }

    /*************************************************************************/
    inline void set_enabled(const bool a_IS_ENABLED) noexcept {
        m_is_enabled = a_IS_ENABLED;
    }

    /*************************************************************************/
    inline void disable(const EvaluationCacheDisabledReason a_REASON =
                            EvaluationCacheDisabledReason::UserDisabled,
                        const std::string &a_DETAIL = "") noexcept {
        m_is_enabled             = false;
        m_disabled_reason        = a_REASON;
        m_disabled_reason_detail = a_DETAIL;
        m_tags.clear();
        m_differences.clear();
        m_bivariable_variable_global_indices.clear();
        m_variable_invalidated_iterations.clear();
        m_mutable_to_global_variable_indices.clear();
        m_interference_variable_offsets.clear();
        m_interference_variable_indices.clear();
        m_is_dense_variable.clear();
    }

    /*************************************************************************/
    inline EvaluationCacheDisabledReason disabled_reason(void) const noexcept {
        return m_disabled_reason;
    }

    /*************************************************************************/
    inline std::string disabled_reason_detail(void) const noexcept {
        return m_disabled_reason_detail;
    }

    /*************************************************************************/
    inline std::string disabled_reason_message(void) const {
        if (m_disabled_reason == EvaluationCacheDisabledReason::None) {
            return "None";
        }
        const std::string NAME =
            EvaluationCacheDisabledReasonInverseMap.at(m_disabled_reason);
        if (m_disabled_reason_detail.empty()) {
            return NAME;
        }
        return NAME + " (" + m_disabled_reason_detail + ")";
    }

    /*************************************************************************/
    inline void setup_cache_parameters(
        const bool a_IS_ENABLED, const int64_t a_MAXIMUM_EDGE_COUNT,
        const double a_SURVIVAL_RATE_THRESHOLD,
        const double a_SCREENING_RATE_THRESHOLD,
        const double a_DENSE_VARIABLE_RATE_THRESHOLD,
        const bool a_IS_ENABLED_PARALLEL, const int a_NUMBER_OF_THREADS,
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            &a_MUTABLE_VARIABLE_PTRS = {}) noexcept {
        m_is_enabled = a_IS_ENABLED;
        if (!m_is_enabled) {
            if (m_disabled_reason == EvaluationCacheDisabledReason::None) {
                this->disable(EvaluationCacheDisabledReason::OptionDisabled);
            }
            return;
        }

        if (m_interference_variable_offsets.empty() &&
            !a_MUTABLE_VARIABLE_PTRS.empty()) {
            this->analyze_variable_interference(
                a_MAXIMUM_EDGE_COUNT, a_SURVIVAL_RATE_THRESHOLD,
                a_SCREENING_RATE_THRESHOLD, a_DENSE_VARIABLE_RATE_THRESHOLD,
                a_IS_ENABLED_PARALLEL, a_NUMBER_OF_THREADS,
                a_MUTABLE_VARIABLE_PTRS);
        }

        if (!m_is_enabled || m_tags.empty()) {
            return;
        }

        if (m_expected_survival_rate < a_SURVIVAL_RATE_THRESHOLD) {
            this->disable(
                EvaluationCacheDisabledReason::LowSurvivalRate,
                "survival_rate=" +
                    utility::to_string(m_expected_survival_rate, "%.6f") +
                    " < " +
                    utility::to_string(a_SURVIVAL_RATE_THRESHOLD, "%.6f"));
        }
    }

    /*************************************************************************/
    inline void setup_bivariable_moves(
        const std::vector<neighborhood::Move<T_Variable, T_Expression> *>
                 &a_BIVARIABLE_MOVE_PTRS,
        const int a_DYNAMIC_MOVE_CAPACITY = 0) {
        if (!m_is_enabled) {
            return;
        }

        m_number_of_static_bivariable_moves =
            static_cast<int>(a_BIVARIABLE_MOVE_PTRS.size());
        m_dynamic_move_capacity         = std::max(0, a_DYNAMIC_MOVE_CAPACITY);
        m_registered_dynamic_move_count = 0;

        const int TOTAL_NUMBER_OF_MOVES = m_number_of_univariable_moves +
                                          m_number_of_static_bivariable_moves +
                                          m_dynamic_move_capacity;

        constexpr int MAXIMUM_ALLOWED_ENTRIES = 1000000;
        if (TOTAL_NUMBER_OF_MOVES > MAXIMUM_ALLOWED_ENTRIES) {
            this->disable(EvaluationCacheDisabledReason::MaximumMovesExceeded,
                          "moves=" + std::to_string(TOTAL_NUMBER_OF_MOVES) +
                              " > " + std::to_string(MAXIMUM_ALLOWED_ENTRIES));
            return;
        }

        m_tags.resize(TOTAL_NUMBER_OF_MOVES, EvaluationCacheTag{});
        m_differences.resize(TOTAL_NUMBER_OF_MOVES);
        const int TOTAL_BIVARIABLE_CAPACITY =
            m_number_of_static_bivariable_moves + m_dynamic_move_capacity;
        m_bivariable_variable_global_indices.resize(TOTAL_BIVARIABLE_CAPACITY,
                                                    {-1, -1});

        for (int i = 0; i < m_number_of_static_bivariable_moves; i++) {
            auto &move = *a_BIVARIABLE_MOVE_PTRS[i];
            if (move.is_bivariable_move) {
                const int MOVE_INDEX       = m_number_of_univariable_moves + i;
                move.bivariable.move_index = MOVE_INDEX;

                m_tags[MOVE_INDEX].cached_iteration             = 0;
                m_tags[MOVE_INDEX].direct_invalidated_iteration = 1;
                m_bivariable_variable_global_indices[i]         = {
                    move.is_selection_move
                                ? -1
                                : move.bivariable.alterations[0].first->global_index(),
                    move.bivariable.alterations[1].first->global_index()};
            }
        }
    }

    /*************************************************************************/
    inline void reset_cache(void) noexcept {
        std::fill(m_variable_invalidated_iterations.begin(),
                  m_variable_invalidated_iterations.end(), 1);
        m_global_invalidated_iteration = 1;
        for (auto &&tag : m_tags) {
            tag.cached_iteration             = 0;
            tag.direct_invalidated_iteration = 1;
        }
    }

    /*************************************************************************/
    inline bool is_cachable(const int a_MOVE_INDEX) const noexcept {
        return a_MOVE_INDEX >= 0;
    }

    /*************************************************************************/
    inline bool is_valid(const int a_MOVE_INDEX) const noexcept {
        if (a_MOVE_INDEX < 0 ||
            a_MOVE_INDEX >= static_cast<int>(m_tags.size())) {
            return false;
        }
        const auto &TAG = m_tags[a_MOVE_INDEX];
        if (TAG.cached_iteration < m_global_invalidated_iteration) {
            return false;
        }

        // Univariable moves: direct validation tag comparison without
        // indirection.
        if (a_MOVE_INDEX < m_number_of_univariable_moves) {
            return TAG.cached_iteration >= TAG.direct_invalidated_iteration;
        }

        // Bivariable moves: validate against related variable invalidation
        // tags from the side table.
        const int BIVARIABLE_INDEX =
            a_MOVE_INDEX - m_number_of_univariable_moves;
        if (BIVARIABLE_INDEX >= 0 &&
            BIVARIABLE_INDEX <
                static_cast<int>(m_bivariable_variable_global_indices.size())) {
            const auto &INDICES =
                m_bivariable_variable_global_indices[BIVARIABLE_INDEX];
            const int VARIABLE_INDEX_0 = INDICES.first;
            if (VARIABLE_INDEX_0 >= 0 &&
                VARIABLE_INDEX_0 <
                    static_cast<int>(
                        m_variable_invalidated_iterations.size()) &&
                TAG.cached_iteration <
                    m_variable_invalidated_iterations[VARIABLE_INDEX_0]) {
                return false;
            }
            const int VARIABLE_INDEX_1 = INDICES.second;
            if (VARIABLE_INDEX_1 >= 0 &&
                VARIABLE_INDEX_1 <
                    static_cast<int>(
                        m_variable_invalidated_iterations.size()) &&
                TAG.cached_iteration <
                    m_variable_invalidated_iterations[VARIABLE_INDEX_1]) {
                return false;
            }
        }
        return true;
    }

    /*************************************************************************/
    inline const solution::EvaluationScoreDiff &difference(
        const int a_MOVE_INDEX) const noexcept {
        return m_differences[a_MOVE_INDEX];
    }

    /*************************************************************************/
    inline void set_difference(
        const int                            a_MOVE_INDEX,
        const solution::EvaluationScoreDiff &a_DIFFERENCE,
        const std::uint16_t                  a_ITERATION) noexcept {
        m_differences[a_MOVE_INDEX]           = a_DIFFERENCE;
        m_tags[a_MOVE_INDEX].cached_iteration = a_ITERATION;
    }

    /*************************************************************************/
    inline EvaluationCacheTag &entry_reference(
        const int a_MOVE_INDEX) noexcept {
        return m_tags[a_MOVE_INDEX];
    }

    /*************************************************************************/
    inline EvaluationCacheTag &tag(const int a_MOVE_INDEX) noexcept {
        return m_tags[a_MOVE_INDEX];
    }

    /*************************************************************************/
    inline const EvaluationCacheTag &tag(
        const int a_MOVE_INDEX) const noexcept {
        return m_tags[a_MOVE_INDEX];
    }

    /*************************************************************************/
    inline int number_of_moves(void) const noexcept {
        return static_cast<int>(m_tags.size());
    }

    /*************************************************************************/
    inline int dynamic_move_capacity(void) const noexcept {
        return m_dynamic_move_capacity;
    }

    /*************************************************************************/
    inline int number_of_static_bivariable_moves(void) const noexcept {
        return m_number_of_static_bivariable_moves;
    }

    /*************************************************************************/
    inline void register_dynamic_move(
        neighborhood::Move<T_Variable, T_Expression> *a_move_ptr) noexcept {
        if (!m_is_enabled || !a_move_ptr->is_bivariable_move) {
            return;
        }
        if (m_registered_dynamic_move_count >= m_dynamic_move_capacity) {
            a_move_ptr->bivariable.move_index = -1;
            return;
        }
        const int BIVARIABLE_INDEX = m_number_of_static_bivariable_moves +
                                     m_registered_dynamic_move_count++;
        const int MOVE_INDEX = m_number_of_univariable_moves + BIVARIABLE_INDEX;
        a_move_ptr->bivariable.move_index = MOVE_INDEX;

        m_tags[MOVE_INDEX].cached_iteration                    = 0;
        m_tags[MOVE_INDEX].direct_invalidated_iteration        = 1;
        m_bivariable_variable_global_indices[BIVARIABLE_INDEX] = {
            a_move_ptr->is_selection_move
                ? -1
                : a_move_ptr->bivariable.alterations[0].first->global_index(),
            a_move_ptr->bivariable.alterations[1].first->global_index()};
    }

    /*************************************************************************/
    inline void reset_dynamic_cache(void) noexcept {
        const int BASE_OFFSET =
            m_number_of_univariable_moves + m_number_of_static_bivariable_moves;
        for (int i = 0; i < m_registered_dynamic_move_count; i++) {
            const int INDEX                            = BASE_OFFSET + i;
            m_tags[INDEX].cached_iteration             = 0;
            m_tags[INDEX].direct_invalidated_iteration = 1;
        }
        m_registered_dynamic_move_count = 0;
    }

    /*************************************************************************/
    inline void reindex_dynamic_moves(
        std::vector<neighborhood::Move<T_Variable, T_Expression>>
            *a_dynamic_moves_ptr) noexcept {
        if (!m_is_enabled) {
            return;
        }
        this->reset_dynamic_cache();
        const int NUMBER_OF_MOVES =
            static_cast<int>(a_dynamic_moves_ptr->size());
        for (int i = 0; i < NUMBER_OF_MOVES; i++) {
            auto &move = (*a_dynamic_moves_ptr)[i];
            if (move.is_bivariable_move) {
                this->register_dynamic_move(&move);
            }
        }
    }

    /*************************************************************************/
    inline void record_cache_access(const int64_t a_HITS,
                                    const int64_t a_MISSES) noexcept {
        m_cache_hits += a_HITS;
        m_cache_misses += a_MISSES;
    }

    /*************************************************************************/
    inline int64_t cache_hits(void) const noexcept {
        return m_cache_hits;
    }

    /*************************************************************************/
    inline int64_t cache_misses(void) const noexcept {
        return m_cache_misses;
    }

    /*************************************************************************/
    inline int64_t cache_accesses(void) const noexcept {
        return m_cache_hits + m_cache_misses;
    }

    /*************************************************************************/
    inline double cache_hit_rate(void) const noexcept {
        const int64_t TOTAL_ACCESSES = this->cache_accesses();
        return (TOTAL_ACCESSES > 0) ? static_cast<double>(m_cache_hits) /
                                          static_cast<double>(TOTAL_ACCESSES)
                                    : 0.0;
    }

    /*************************************************************************/
    inline void reset_hit_statistics(void) noexcept {
        m_cache_hits   = 0;
        m_cache_misses = 0;
    }

    /*************************************************************************/
    inline void invalidate_entire_cache(
        const std::uint16_t a_NEXT_ITERATION) noexcept {
        if (!m_is_enabled) {
            return;
        }
        m_global_invalidated_iteration = a_NEXT_ITERATION;
    }

    /*************************************************************************/
    inline void invalidate_cache(
        const model_component::Variable<T_Variable, T_Expression> &a_VARIABLE,
        const std::uint16_t a_NEXT_ITERATION) noexcept {
        if (!m_is_enabled) {
            return;
        }
        this->invalidate_interference_scope(a_VARIABLE.global_index(),
                                            a_NEXT_ITERATION);
    }

    /*************************************************************************/
    inline void invalidate_cache(
        const model_component::Variable<T_Variable, T_Expression>
                           *a_variable_ptr,
        const std::uint16_t a_NEXT_ITERATION) noexcept {
        if (a_variable_ptr != nullptr) {
            this->invalidate_cache(*a_variable_ptr, a_NEXT_ITERATION);
        }
    }

    /*************************************************************************/
    inline void invalidate_cache(
        const neighborhood::Move<T_Variable, T_Expression> &a_MOVE,
        const std::uint16_t a_NEXT_ITERATION) noexcept {
        if (!m_is_enabled) {
            return;
        }
        if (a_MOVE.is_univariable_move) {
            this->invalidate_interference_scope(
                a_MOVE.univariable.variable_ptr->global_index(),
                a_NEXT_ITERATION);
        } else if (a_MOVE.is_bivariable_move) {
            this->invalidate_interference_scope(
                a_MOVE.bivariable.alterations[0].first->global_index(),
                a_NEXT_ITERATION);
            this->invalidate_interference_scope(
                a_MOVE.bivariable.alterations[1].first->global_index(),
                a_NEXT_ITERATION);
        } else {
            for (const auto &alteration : a_MOVE.general.alterations) {
                this->invalidate_interference_scope(
                    alteration.first->global_index(), a_NEXT_ITERATION);
            }
        }
    }

   private:
    /*************************************************************************/
    inline int mutable_variable_index(
        const model_component::Variable<T_Variable, T_Expression>
            *a_variable_ptr) const noexcept {
        if (a_variable_ptr == nullptr || !a_variable_ptr->has_global_index()) {
            return -1;
        }
        const int GLOBAL_INDEX = a_variable_ptr->global_index();
        if (GLOBAL_INDEX >= 0 &&
            GLOBAL_INDEX <
                static_cast<int>(m_global_to_mutable_variable_indices.size())) {
            return m_global_to_mutable_variable_indices[GLOBAL_INDEX];
        }
        return -1;
    }

    /*************************************************************************/
    inline void invalidate_univariable_cache_entries(
        const int           a_MUTABLE_VARIABLE_INDEX,
        const std::uint16_t a_NEXT_ITERATION) noexcept {
        if (a_MUTABLE_VARIABLE_INDEX < m_number_of_binary_variables) {
            m_tags[a_MUTABLE_VARIABLE_INDEX].direct_invalidated_iteration =
                a_NEXT_ITERATION;
        } else if (a_MUTABLE_VARIABLE_INDEX <
                   m_number_of_binary_variables +
                       m_number_of_integer_variables) {
            const int INTEGER_VARIABLE_INDEX =
                a_MUTABLE_VARIABLE_INDEX - m_number_of_binary_variables;
            const int BASE_INDEX =
                m_number_of_binary_variables + 4 * INTEGER_VARIABLE_INDEX;
            if (BASE_INDEX + 3 < static_cast<int>(m_tags.size())) {
                m_tags[BASE_INDEX + 0].direct_invalidated_iteration =
                    a_NEXT_ITERATION;
                m_tags[BASE_INDEX + 1].direct_invalidated_iteration =
                    a_NEXT_ITERATION;
                m_tags[BASE_INDEX + 2].direct_invalidated_iteration =
                    a_NEXT_ITERATION;
                m_tags[BASE_INDEX + 3].direct_invalidated_iteration =
                    a_NEXT_ITERATION;
            }
        }
    }

    /*************************************************************************/
    inline void invalidate_interference_scope(
        const int           a_GLOBAL_VARIABLE_INDEX,
        const std::uint16_t a_NEXT_ITERATION) noexcept {
        if (a_GLOBAL_VARIABLE_INDEX < 0 ||
            a_GLOBAL_VARIABLE_INDEX >=
                static_cast<int>(m_variable_invalidated_iterations.size())) {
            return;
        }

        m_variable_invalidated_iterations[a_GLOBAL_VARIABLE_INDEX] =
            a_NEXT_ITERATION;

        const int MUTABLE_VARIABLE_INDEX =
            (a_GLOBAL_VARIABLE_INDEX <
             static_cast<int>(m_global_to_mutable_variable_indices.size()))
                ? m_global_to_mutable_variable_indices[a_GLOBAL_VARIABLE_INDEX]
                : -1;

        if (MUTABLE_VARIABLE_INDEX >= 0) {
            this->invalidate_univariable_cache_entries(MUTABLE_VARIABLE_INDEX,
                                                       a_NEXT_ITERATION);

            if (MUTABLE_VARIABLE_INDEX < m_is_dense_variable.size() &&
                m_is_dense_variable.get(MUTABLE_VARIABLE_INDEX)) {
                this->invalidate_entire_cache(a_NEXT_ITERATION);
                return;
            }

            if (MUTABLE_VARIABLE_INDEX + 1 <
                static_cast<int>(m_interference_variable_offsets.size())) {
                const int START_OFFSET =
                    m_interference_variable_offsets[MUTABLE_VARIABLE_INDEX];
                const int END_OFFSET =
                    m_interference_variable_offsets[MUTABLE_VARIABLE_INDEX + 1];
                for (int k = START_OFFSET; k < END_OFFSET; k++) {
                    const int NEIGHBOR_MUTABLE_INDEX =
                        m_interference_variable_indices[k];
                    this->invalidate_univariable_cache_entries(
                        NEIGHBOR_MUTABLE_INDEX, a_NEXT_ITERATION);
                    if (NEIGHBOR_MUTABLE_INDEX >= 0 &&
                        NEIGHBOR_MUTABLE_INDEX <
                            static_cast<int>(
                                m_mutable_to_global_variable_indices.size())) {
                        const int NEIGHBOR_GLOBAL_INDEX =
                            m_mutable_to_global_variable_indices
                                [NEIGHBOR_MUTABLE_INDEX];
                        if (NEIGHBOR_GLOBAL_INDEX >= 0 &&
                            NEIGHBOR_GLOBAL_INDEX <
                                static_cast<int>(
                                    m_variable_invalidated_iterations.size())) {
                            m_variable_invalidated_iterations
                                [NEIGHBOR_GLOBAL_INDEX] = a_NEXT_ITERATION;
                        }
                    }
                }
            }
        }
    }

    /*************************************************************************/
    inline void analyze_variable_interference(
        const int64_t               a_MAXIMUM_EDGE_COUNT,
        const double                a_SURVIVAL_RATE_THRESHOLD,
        const double                a_SCREENING_RATE_THRESHOLD,
        const double                a_DENSE_VARIABLE_RATE_THRESHOLD,
        [[maybe_unused]] const bool a_IS_ENABLED_PARALLEL,
        [[maybe_unused]] const int  a_NUMBER_OF_THREADS,
        const std::vector<model_component::Variable<T_Variable, T_Expression> *>
            &a_MUTABLE_VARIABLE_PTRS) {
        (void)a_SCREENING_RATE_THRESHOLD;
        const int NUMBER_OF_MUTABLE_VARIABLES =
            static_cast<int>(a_MUTABLE_VARIABLE_PTRS.size());
        if (m_model_ptr == nullptr || NUMBER_OF_MUTABLE_VARIABLES == 0) {
            this->disable(EvaluationCacheDisabledReason::NoVariables);
            return;
        }

        const int64_t TOTAL_VARIABLE_PAIRS =
            static_cast<int64_t>(NUMBER_OF_MUTABLE_VARIABLES) *
            NUMBER_OF_MUTABLE_VARIABLES;
        const int64_t MAXIMUM_ALLOWED_PAIRS_UPPER = static_cast<int64_t>(
            std::max(0.0, 1.0 - a_SURVIVAL_RATE_THRESHOLD) *
            TOTAL_VARIABLE_PAIRS);

        std::vector<int> maximum_constraint_size(NUMBER_OF_MUTABLE_VARIABLES,
                                                 0);
        bool             is_screened_out = false;
        EvaluationCacheDisabledReason screening_reason_type =
            EvaluationCacheDisabledReason::None;
        std::string screening_reason_detail = "";
        int64_t     maximum_single_pairs    = 0;

        for (auto &&proxy : m_model_ptr->constraint_proxies()) {
            for (auto &&constraint : proxy.flat_indexed_constraints()) {
                std::vector<int> constraint_variable_indices;
                for (auto &&sensitivity :
                     constraint.expression().sensitivities()) {
                    auto     *variable_ptr = sensitivity.first;
                    const int INDEX =
                        this->mutable_variable_index(variable_ptr);
                    if (INDEX >= 0) {
                        constraint_variable_indices.push_back(INDEX);
                    }
                }
                const int VARIABLE_COUNT =
                    static_cast<int>(constraint_variable_indices.size());
                if (VARIABLE_COUNT > 1) {
                    const int64_t PAIRS = static_cast<int64_t>(VARIABLE_COUNT) *
                                          (VARIABLE_COUNT - 1);
                    maximum_single_pairs =
                        std::max(maximum_single_pairs, PAIRS);
                    if (PAIRS > MAXIMUM_ALLOWED_PAIRS_UPPER ||
                        PAIRS > a_MAXIMUM_EDGE_COUNT) {
                        is_screened_out       = true;
                        screening_reason_type = EvaluationCacheDisabledReason::
                            SingleConstraintScreening;
                        screening_reason_detail =
                            "pairs=" + std::to_string(PAIRS) + " > limit";
                        break;
                    }
                    for (const int INDEX : constraint_variable_indices) {
                        if (VARIABLE_COUNT > maximum_constraint_size[INDEX]) {
                            maximum_constraint_size[INDEX] = VARIABLE_COUNT;
                        }
                    }
                }
            }
            if (is_screened_out) {
                break;
            }
        }

        if (!is_screened_out) {
            int64_t degree_lower_bound = 0;
            for (int i = 0; i < NUMBER_OF_MUTABLE_VARIABLES; i++) {
                if (maximum_constraint_size[i] > 1) {
                    degree_lower_bound += (maximum_constraint_size[i] - 1);
                }
            }
            if (degree_lower_bound > a_MAXIMUM_EDGE_COUNT) {
                is_screened_out = true;
                screening_reason_type =
                    EvaluationCacheDisabledReason::DegreeLowerBoundScreening;
                screening_reason_detail =
                    "edges=" + std::to_string(degree_lower_bound) + " > " +
                    std::to_string(a_MAXIMUM_EDGE_COUNT);
            } else {
                const double SURVIVAL_LOWER_BOUND =
                    1.0 - static_cast<double>(degree_lower_bound) /
                              TOTAL_VARIABLE_PAIRS;
                if (SURVIVAL_LOWER_BOUND < a_SURVIVAL_RATE_THRESHOLD) {
                    is_screened_out       = true;
                    screening_reason_type = EvaluationCacheDisabledReason::
                        DegreeLowerBoundScreening;
                    screening_reason_detail =
                        "survival_rate=" +
                        utility::to_string(SURVIVAL_LOWER_BOUND, "%.6f") +
                        " < " +
                        utility::to_string(a_SURVIVAL_RATE_THRESHOLD, "%.6f");
                }
            }
        }

        if (is_screened_out) {
            m_expected_survival_rate =
                1.0 - static_cast<double>(maximum_single_pairs) /
                          TOTAL_VARIABLE_PAIRS;
            this->disable(screening_reason_type, screening_reason_detail);
            return;
        }

        std::vector<std::vector<int>> temporary_affected(
            NUMBER_OF_MUTABLE_VARIABLES);
        m_is_dense_variable.resize(NUMBER_OF_MUTABLE_VARIABLES);
        std::vector<int> affected_counts(NUMBER_OF_MUTABLE_VARIABLES, 0);

        const int DENSE_VARIABLE_THRESHOLD = static_cast<int>(
            NUMBER_OF_MUTABLE_VARIABLES * a_DENSE_VARIABLE_RATE_THRESHOLD);

#ifdef _OPENMP
        const int NUMBER_OF_THREADS = (a_NUMBER_OF_THREADS > 0)
                                          ? a_NUMBER_OF_THREADS
                                          : omp_get_max_threads();
#pragma omp parallel if (a_IS_ENABLED_PARALLEL) num_threads(NUMBER_OF_THREADS)
#endif
        {
            std::vector<int> counter(NUMBER_OF_MUTABLE_VARIABLES, 0);
#ifdef _OPENMP
#pragma omp for schedule(dynamic, 64)
#endif
            for (int i = 0; i < NUMBER_OF_MUTABLE_VARIABLES; i++) {
                const auto      &VARIABLE = *a_MUTABLE_VARIABLE_PTRS[i];
                std::vector<int> affected;
                for (const auto *constraint_ptr :
                     VARIABLE.related_constraint_ptrs()) {
                    for (const auto &sensitivity :
                         constraint_ptr->expression().sensitivities()) {
                        const auto *other_variable_ptr = sensitivity.first;
                        const int   OTHER_INDEX =
                            this->mutable_variable_index(other_variable_ptr);
                        if (OTHER_INDEX >= 0 && OTHER_INDEX != i) {
                            if (counter[OTHER_INDEX]++ == 0) {
                                affected.push_back(OTHER_INDEX);
                            }
                        }
                    }
                }

                for (const int INDEX : affected) {
                    counter[INDEX] = 0;
                }

                const int AFFECTED_SIZE = static_cast<int>(affected.size());
                affected_counts[i]      = AFFECTED_SIZE;

                if (AFFECTED_SIZE > DENSE_VARIABLE_THRESHOLD) {
                    m_is_dense_variable.set(i, true);
                } else {
                    temporary_affected[i] = std::move(affected);
                }
            }
        }

        int64_t total_affected_count = 0;
        for (int i = 0; i < NUMBER_OF_MUTABLE_VARIABLES; i++) {
            total_affected_count += affected_counts[i];
        }

        m_expected_survival_rate =
            1.0 - static_cast<double>(total_affected_count) /
                      (static_cast<double>(NUMBER_OF_MUTABLE_VARIABLES) *
                       NUMBER_OF_MUTABLE_VARIABLES);

        if (total_affected_count > a_MAXIMUM_EDGE_COUNT) {
            this->disable(
                EvaluationCacheDisabledReason::MaximumEdgeCountExceeded,
                "edges=" + std::to_string(total_affected_count) + " > " +
                    std::to_string(a_MAXIMUM_EDGE_COUNT));
            return;
        }

        if (m_expected_survival_rate < a_SURVIVAL_RATE_THRESHOLD) {
            this->disable(
                EvaluationCacheDisabledReason::LowSurvivalRate,
                "survival_rate=" +
                    utility::to_string(m_expected_survival_rate, "%.6f") +
                    " < " +
                    utility::to_string(a_SURVIVAL_RATE_THRESHOLD, "%.6f"));
            return;
        }

        const int TOTAL_MODEL_VARIABLES =
            (m_model_ptr != nullptr)
                ? m_model_ptr->reference().number_of_variables()
                : 0;
        m_variable_invalidated_iterations.assign(TOTAL_MODEL_VARIABLES, 1);

        m_tags.assign(m_number_of_univariable_moves, EvaluationCacheTag{});
        m_differences.resize(m_number_of_univariable_moves);
        for (int i = 0; i < m_number_of_binary_variables; i++) {
            m_tags[i].direct_invalidated_iteration = 1;
        }
        for (int i = 0; i < m_number_of_integer_variables; i++) {
            const int BASE_INDEX = m_number_of_binary_variables + 4 * i;
            for (int k = 0; k < 4; k++) {
                m_tags[BASE_INDEX + k].direct_invalidated_iteration = 1;
            }
        }
        m_global_invalidated_iteration = 1;

        m_interference_variable_offsets.assign(NUMBER_OF_MUTABLE_VARIABLES + 1,
                                               0);
        int total_elements = 0;
        for (int i = 0; i < NUMBER_OF_MUTABLE_VARIABLES; i++) {
            total_elements += temporary_affected[i].size();
        }
        m_interference_variable_indices.reserve(total_elements);

        for (int i = 0; i < NUMBER_OF_MUTABLE_VARIABLES; i++) {
            m_interference_variable_offsets[i] =
                static_cast<int>(m_interference_variable_indices.size());
            m_interference_variable_indices.insert(
                m_interference_variable_indices.end(),
                temporary_affected[i].begin(), temporary_affected[i].end());
        }
        m_interference_variable_offsets[NUMBER_OF_MUTABLE_VARIABLES] =
            static_cast<int>(m_interference_variable_indices.size());
        m_is_enabled = true;
    }
};

}  // namespace printemps::evaluation_cache
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
